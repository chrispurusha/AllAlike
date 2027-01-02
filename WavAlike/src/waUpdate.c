/*
 * WavAlike - the waves in the instrument's own OS update file, which the user brings.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If not, see
 * <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/waUpdate.md - "// notes §k" refers there.

#include "waUpdate.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define FILE_LEAST     (0x1000)
#define FILE_MOST      (64u << 20)
#define IMAGE_MOST     (32u << 20)
#define PART_HEAD      (0x2c0)          // from the word that names a part to its data
#define ENTRY          (16)             // one table's line in the list of them
#define TABLE_HEAD     (5)              // words
#define GUARD          (4)              // words repeated before and after a cycle
#define SLOT           (0x18000)
#define SLOT_HEAD      (6)
#define SAMPLE_AT      (0x183)          // in a first slot
#define SAMPLE_LESS    (360)            // of its size, what is not samples
#define SAMPLE_HEAD    (24)
#define NAME           (24)

static const char*const kKnown[] = {"86770d846b68edeae45f25bf01390a4a"};     // v2.14

typedef struct {
    uint8_t* bytes;
    size_t   size;
} tBlock;

typedef struct {
    size_t at;                          // its first cycle, in the image
    int    count;
    char   name[NAME];
} tTablePlace;

struct tWaUpdate{
    bool        known;
    tBlock      image;
    tTablePlace table[WA_TABLES];
    tBlock      sample[WA_SWAVES];
    char        sampleName[WA_SWAVES][NAME];
};

static uint32_t word32(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static int word16(const uint8_t* p) {
    return (int16_t)(uint16_t)((p[0] << 8) | p[1]);
}

// ---- MD5 (RFC 1321) ---------------------------------------------------------------------------------------------------

static void sum_block(uint32_t h[4],const uint8_t* p) {
    static const int turn[4][4] = {{7,12,17,22},{5,9,14,20},{4,11,16,23},{6,10,15,21}};
    uint32_t         a = h[0],b = h[1],c = h[2],d = h[3];

    for (int i = 0; i < 64; i++) {
        uint32_t f;
        int      k;

        switch (i / 16) {
            case 0:  f = (b & c) | (~b & d);
                k      = i;
                break;
            case 1:  f = (d & b) | (~d & c);
                k      = ((5 * i) + 1) % 16;
                break;
            case 2:  f = b ^ c ^ d;
                k      = ((3 * i) + 5) % 16;
                break;
            default: f = c ^ (b | ~d);
                k      = (7 * i) % 16;
                break;
        }
        int      s = turn[i / 16][i % 4];
        uint32_t x = (uint32_t)p[4 * k] | ((uint32_t)p[(4 * k) + 1] << 8) | ((uint32_t)p[(4 * k) + 2] << 16) | ((uint32_t)p[(4 * k) + 3] << 24);

        f += a + x + (uint32_t)floor(fabs(sin(i + 1.0)) * 4294967296.0);
        a  = d;
        d  = c;
        c  = b;
        b += (f << s) | (f >> (32 - s));
    }

    h[0] += a;
    h[1] += b;
    h[2] += c;
    h[3] += d;
}

void wa_update_sum(const uint8_t* bytes,size_t size,char out[33]) {
    static const char digit[]   = "0123456789abcdef";
    uint32_t          h[4]      = {0x67452301u,0xefcdab89u,0x98badcfeu,0x10325476u};
    uint8_t           last[128] = {0};
    size_t            whole = size & ~(size_t)63,rest = size - whole,end = (rest < 56) ? 64 : 128;
    uint64_t          bits      = (uint64_t)size * 8;

    for (size_t i = 0; i < whole; i += 64) {
        sum_block(h,bytes + i);
    }

    if (rest > 0) {
        memcpy(last,bytes + whole,rest);
    }
    last[rest] = 0x80;

    for (int i = 0; i < 8; i++) {
        last[end - 8 + (size_t)i] = (uint8_t)(bits >> (8 * i));
    }

    for (size_t i = 0; i < end; i += 64) {
        sum_block(h,last + i);
    }

    for (int i = 0; i < 16; i++) {
        uint8_t v = (uint8_t)(h[i / 4] >> (8 * (i % 4)));

        out[2 * i]       = digit[v >> 4];
        out[(2 * i) + 1] = digit[v & 15];
    }

    out[32]    = '\0';
}

// ---- Unpacking: notes §2 ----------------------------------------------------------------------------------------------

typedef struct {
    const uint8_t* in;
    uint8_t*       out;
    size_t         inSize,outSize,at,used;
    bool           bad;
} tPack;

static uint32_t next(tPack* p) {
    if (p->at >= p->inSize) {
        p->bad = true;
        return 1;                                            // not 0: a long count would go on
    }
    return p->in[p->at++];
}

static void plain(tPack* p,size_t count) {
    if ((count > p->inSize - p->at) || (count > p->outSize - p->used)) {
        p->bad = true;
        return;
    }
    memcpy(p->out + p->used,p->in + p->at,count);
    p->at   += count;
    p->used += count;
}

static void again(tPack* p,size_t back,size_t count) {       // may overlap itself
    if ((back > p->used) || (count > p->outSize - p->used)) {
        p->bad = true;
        return;
    }

    for ( ; count > 0; count--,p->used++) {
        p->out[p->used] = p->out[p->used - back];
    }
}

static size_t count_of(tPack* p,uint32_t code,uint32_t mask) {
    size_t count = code & mask;

    if (count == 0) {
        uint32_t v;

        for (count = mask; (v = next(p)) == 0; count += 255) {
        }

        count += v;
    }
    return count;
}

static bool unpack(tPack* p) {
    uint32_t code  = next(p);
    size_t   after = 0;                                      // plain bytes the last step ended with; 4 for a run of them

    if (code > 17) {
        after = (code - 17 < 4) ? (code - 17) : 4;
        plain(p,code - 17);
        code  = next(p);
    }

    while (!p->bad) {
        uint32_t tail = code;

        if ((code < 16) && (after == 0)) {
            plain(p,count_of(p,code,15) + 3);
            after = 4;
            code  = next(p);
            continue;
        } else if (code < 16) {
            size_t back = (code >> 2) + ((size_t)next(p) << 2) + 1;

            again(p,(after == 4) ? (back + 0x800) : back,(after == 4) ? 3 : 2);
        } else if (code >= 64) {
            size_t back = ((code >> 2) & 7) + ((size_t)next(p) << 3) + 1;

            again(p,back,(code >> 5) + 1);
        } else {
            bool     far   = code < 32;
            size_t   count = count_of(p,code,far ? 7 : 31) + 2;
            uint32_t low   = next(p);
            size_t   back  = (low | (next(p) << 8)) >> 2;

            tail = low;

            if (far) {
                back += (size_t)(code & 8) << 11;

                if (back == 0) {
                    return !p->bad && (p->used == p->outSize);    // the end mark
                }
                back += 0x3fff;
            }
            again(p,back + 1,count);
        }
        after = tail & 3;
        plain(p,after);
        code  = next(p);
    }
    return false;
}

static const char * read_image(tWaUpdate* u,const uint8_t* bytes,size_t size,uint32_t* base) {
    for (size_t at = 0; (at < FILE_LEAST) && (at + PART_HEAD < size); at += 4) {
        const uint8_t* h = bytes + at;
        uint32_t       full = word32(h + 8),packed = word32(h + 20);

        if (memcmp(h,"CODE",4) != 0) {
            continue;
        }

        if ((word32(h + 4) != PART_HEAD + 20) || (full == 0) || (full > IMAGE_MOST) || (packed > size - at - PART_HEAD)) {
            return "the file is cut short or damaged";
        }
        *base          = word32(h + 12);
        u->image.size  = full;
        u->image.bytes = malloc(full);

        tPack          p = {.in = h + PART_HEAD,.inSize = packed,.out = u->image.bytes,.outSize = full};

        return ((u->image.bytes != NULL) && unpack(&p) && (p.at == p.inSize)) ? NULL : "the file is damaged";
    }

    return "this is not a Nord Wave OS update";
}

// ---- The tables: notes §3 ---------------------------------------------------------------------------------------------

static bool read_name(const tBlock* from,size_t at,char out[NAME]) {
    int n = 0;

    while ((n < NAME - 1) && (at + (size_t)n < from->size) && (from->bytes[at + (size_t)n] >= ' ') && (from->bytes[at + (size_t)n] < 127)) {
        out[n] = (char)from->bytes[at + (size_t)n];
        n++;
    }
    out[n] = '\0';

    while ((n > 0) && (out[n - 1] == ' ')) {
        out[--n] = '\0';
    }
    return n > 0;
}

static bool cycle_wraps(const uint8_t* p,int length) {       // p: its own first word
    for (int k = 0; k < GUARD; k++) {
        if ((word16(p + (2 * (k - GUARD))) != word16(p + (2 * (length + k - GUARD)))) || (word16(p + (2 * (length + k))) != word16(p + (2 * k)))) {
            return false;
        }
    }

    return true;
}

static bool read_table(const tBlock* image,uint32_t base,size_t entry,tTablePlace* t) {
    const uint8_t* e    = image->bytes + entry;
    size_t         at = word32(e) - (size_t)base,size = word32(e + 4), name = word32(e + 8) - (size_t)base;
    int            last = 0;

    if ((word32(e) < base) || (at >= image->size) || (size < 2 * TABLE_HEAD) || (size > image->size - at) || ((size | at) & 1) != 0) {
        return false;
    }
    const uint8_t* p = image->bytes + at, * end = p + size;

    if ((word16(p) != 1) || (word16(p + 4) != 8) || (word16(p + 6) != GUARD) || (word16(p + 8) != GUARD)) {
        return false;
    }
    t->count = word16(p + 2);
    t->at    = at + (2 * TABLE_HEAD);
    p       += 2 * TABLE_HEAD;

    if ((t->count < 1) || (t->count > WA_CYCLES) || (word32(e + 8) < base) || !read_name(image, name, t->name)) {
        return false;
    }

    for (int i = 0; i < t->count; i++) {
        int all    = (end - p >= 2) ? word16(p) : 0;
        int length = all - (2 * GUARD);

        if ((length < GUARD) || (length < last) || (end - p < 2 + (2 * (ptrdiff_t)all)) || !cycle_wraps(p + 2 + (2 * GUARD), length)) {
            return false;
        }
        last = length;
        p   += 2 + (2 * all);
    }

    return p == end;
}

static const char * read_tables(tWaUpdate* u, uint32_t base) {
    int found = 0;

    for (size_t at = 0; at + (ENTRY * WA_TABLES) <= u->image.size; at += 4) {
        tTablePlace table[WA_TABLES];
        int         n = 0;

        while ((n < WA_TABLES) && read_table(&u->image, base, at + ((size_t)n * ENTRY), &table[n])) {
            n++;
        }

        if (n == WA_TABLES) {
            memcpy(u->table, table, sizeof(table));
            found++;
        }
    }

    return (found == 1) ? NULL : "its wavetables are not where they were looked for";
}

// ---- The sampled waves: notes §4 --------------------------------------------------------------------------------------

static bool slot_is(const uint8_t* p, int wave, int part) {
    return (p[0] == 0) && (p[1] == wave + 1) && (p[2] == 0xff) && (p[3] == 0) && (p[4] == part) && (p[5] == 0xff);
}

static bool read_sample(tWaUpdate* u, const tBlock * file, size_t * at, int wave) {
    if (*at + SLOT > file->size || !slot_is(file->bytes + *at,wave,0)) {
        return false;
    }
    const uint8_t* first = file->bytes + *at;
    size_t         size  = word32(first + SLOT_HEAD);
    tBlock*        to    = &u->sample[wave];
    size_t         done  = SAMPLE_HEAD;

    if ((size <= SAMPLE_LESS) || (size > FILE_MOST) || (memcmp(first + SAMPLE_AT,"NWS",3) != 0) || !read_name(file,*at + 0x1b,u->sampleName[wave])) {
        return false;
    }
    size     -= SAMPLE_LESS;
    to->size  = size + SAMPLE_HEAD;
    to->bytes = calloc(1,to->size);

    if (to->bytes == NULL) {
        return false;
    }
    memcpy(to->bytes,"CBIN",4);
    memcpy(to->bytes + 8,"nwi",3);

    for (int part = 0; done < to->size; part++) {
        size_t from = (part == 0) ? SAMPLE_AT : SLOT_HEAD,count = SLOT - from;

        if ((*at + SLOT > file->size) || !slot_is(file->bytes + *at,wave,part)) {
            return false;
        }
        count = (count > to->size - done) ? (to->size - done) : count;
        memcpy(to->bytes + done,file->bytes + *at + from,count);
        done += count;
        *at  += SLOT;
    }

    return true;
}

static void free_samples(tWaUpdate* u) {
    for (int i = 0; i < WA_SWAVES; i++) {
        free(u->sample[i].bytes);
        u->sample[i] = (tBlock){
            0
        };
    }
}

static const char * read_samples(tWaUpdate* u,const tBlock* file) {
    for (size_t start = 0; start + SLOT <= file->size; start += SLOT) {
        size_t at = start;
        int    n  = 0;

        if (!slot_is(file->bytes + start,0,0)) {
            continue;
        }

        while ((n < WA_SWAVES) && read_sample(u,file,&at,n)) {
            n++;
        }

        if (n == WA_SWAVES) {
            return NULL;
        }
        free_samples(u);
    }

    return "its sampled waves are not where they were looked for";
}

static const char * try_samples(const tWaUpdate* u) {
    for (int i = 0; i < WA_SWAVES; i++) {
        tWaInst* inst = wa_update_swave(u,i);

        if (inst == NULL) {
            return "one of its sampled waves is damaged";
        }
        wa_inst_free(inst);
    }

    return NULL;
}

// ---- The whole --------------------------------------------------------------------------------------------------------

tWaUpdate * wa_update_open(const uint8_t* bytes,size_t size,const char** problem) {
    const tBlock file = {(uint8_t*)bytes,size};
    tWaUpdate*   u    = calloc(1,sizeof(*u));
    const char*  why  = (u == NULL) ? "there is not enough memory" : NULL;
    uint32_t     base = 0;
    char         sum[33];

    if ((why == NULL) && ((size < FILE_LEAST) || (size > FILE_MOST))) {
        why = "this is not a Nord Wave OS update";
    }
    why = (why == NULL) ? read_image(u,bytes,size,&base) : why;
    why = (why == NULL) ? read_tables(u,base) : why;
    why = (why == NULL) ? read_samples(u,&file) : why;
    why = (why == NULL) ? try_samples(u) : why;

    if (problem != NULL) {
        *problem = why;
    }

    if (why != NULL) {
        wa_update_free(u);
        return NULL;
    }
    wa_update_sum(bytes,size,sum);

    for (size_t i = 0; i < sizeof(kKnown) / sizeof(kKnown[0]); i++) {
        u->known = u->known || (strcmp(sum,kKnown[i]) == 0);
    }

    return u;
}

void wa_update_free(tWaUpdate* u) {
    if (u != NULL) {
        free_samples(u);
        free(u->image.bytes);
        free(u);
    }
}

bool wa_update_known(const tWaUpdate* u) {
    return u->known;
}

const char * wa_update_table_name(const tWaUpdate* u,int i) {
    return u->table[i].name;
}

const char * wa_update_swave_name(const tWaUpdate* u,int i) {
    return u->sampleName[i];
}

tWaTable * wa_update_table(const tWaUpdate* u,int i) {
    const tTablePlace* t    = &u->table[i];
    const uint8_t*     p    = u->image.bytes + t->at;
    tWaCycles          from = {.count = t->count};
    size_t             all  = 0;
    int16_t*           sample;
    tWaTable*          made;

    for (int k = 0; k < t->count; k++,p += 2 + (2 * word16(p))) {
        from.length[k] = word16(p) - (2 * GUARD);
        all           += (size_t)from.length[k];
    }

    if ((sample = malloc(all * sizeof(*sample))) == NULL) {
        return NULL;
    }
    from.sample = sample;
    p           = u->image.bytes + t->at;

    for (int k = 0; k < t->count; k++) {
        p += 2 + (2 * GUARD);

        for (int n = 0; n < from.length[k]; n++,p += 2) {
            *sample++ = (int16_t)word16(p);
        }

        p += 2 * GUARD;
    }

    made        = wa_table_from(&from);
    free((void*)from.sample);
    return made;
}

tWaInst * wa_update_swave(const tWaUpdate* u,int i) {
    const char* problem = NULL;

    return wa_inst_open(u->sample[i].bytes,u->sample[i].size,&problem);
}
