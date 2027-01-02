/*
 * WavAlike - sample instruments, and the reader for the instrument's own files.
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
// Notes: Docs/code-notes/waSample.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "waSample.h"

#define HEADER        (24)              // of a file
#define LATER         (20)              // more of it in files made since
#define CHUNK         (9)               // of a chunk: three letters, 0, version, length
#define UNIT          (3)               // bytes: blocks start on these
#define ORDERS        (8)
#define FULL_SCALE    (-8388608.0f)     // its loudest, before what it was turned down by is put back; and the way round it plays
#define ONE           (8388608.0)       // of a 24-bit fraction
#define UNITY         (1048576.0)       // of the map's overall level
#define MOST          (256)             // recordings
#define TUNE_STEPS    (256.0)           // a semitone

struct tWaInst {
    int          count;
    bool         fixed;
    size_t       bytes;
    float        level[WA_KEYS];
    double       tune[WA_KEYS];
    tWaRecording recording[MOST];
};

typedef struct {
    const uint8_t * bytes;
    size_t          size, at, from;     // from: where the places in it are counted from
} tFile;

typedef struct {
    int             version;
    const uint8_t * data;
    size_t          length;
} tChunk;

static uint32_t number(const uint8_t * p, int bytes) {
    uint32_t v = 0;

    for (int i = 0; i < bytes; i++) {
        v = (v << 8) | p[i];
    }

    return v;
}

static double signed3(const uint8_t * p) {
    int32_t v = (int32_t)(number(p, 3) << 8);

    return (double)(v >> 8);
}

static bool next_chunk(tFile * f, const char * tag, size_t least, bool inside, tChunk * c) {   // inside: what follows is in it, past the least
    if ((f->at + CHUNK > f->size) || (memcmp(f->bytes + f->at, tag, 3) != 0)) {
        return false;
    }
    c->version = f->bytes[f->at + 4];
    c->length  = number(f->bytes + f->at + 5, 4);
    c->data    = f->bytes + f->at + CHUNK;
    f->at     += CHUNK;

    if (inside) {
        f->at += least;
        return f->at <= f->size;
    }

    if ((c->length < least) || (c->length > f->size - f->at)) {
        return false;
    }
    f->at     += c->length;
    return true;
}

// ---- The packed blocks - notes §2 ------------------------------------------------------------------------------

typedef struct {
    float * data;
    size_t  used, room;
    int32_t past[2][ORDERS];
} tUnpacked;

static bool grow(tUnpacked * u, size_t more) {
    if (u->used + more > u->room) {
        size_t  room = (u->used + more) * 2;
        float * data = realloc(u->data, room * sizeof(float));

        if (data == NULL) {
            return false;
        }
        u->data = data;
        u->room = room;
    }
    return true;
}

static int32_t predicted(const int32_t past[ORDERS], int order) {   // as if its order-th difference were nothing
    int64_t sum = 0, by = 1;

    for (int k = 1; k <= order; k++) {
        by   = (by * (order - k + 1)) / k;
        sum += (k & 1) ? (by * past[k - 1]) : -(by * past[k - 1]);
    }

    return (int32_t)sum;
}

static int32_t packed(const uint8_t * p, size_t bit, int width) {   // signed
    uint32_t v = 0;

    for (int i = 0; i < width; i++, bit++) {
        v = (v << 1) | ((p[bit >> 3] >> (7 - (bit & 7))) & 1u);
    }

    return (int32_t)(v << (32 - width)) >> (32 - width);
}

static size_t unpack_block(tUnpacked * u, const tFile * f, size_t at, int channels) {   // the next block's place, 0 for bad data, at itself at the end
    if (at + UNIT > f->size) {
        return 0;
    }
    uint32_t head   = number(f->bytes + at, 3);
    bool     plain  = (head >> 23) != 0;
    int      width  = (int)((head >> 19) & 15) + 1;
    int      order  = (int)((head >> 14) & 15);
    int      count  = (int)(head & 0x3fff);
    size_t   length = ((((size_t)count * (size_t)width) + 23) / 24) * UNIT;

    if (count == 0) {
        return at;
    }

    if ((at + UNIT + length > f->size) || (order >= ORDERS) || !grow(u, (size_t)count)) {
        return 0;
    }

    for (int i = 0; i < count; i++) {
        int32_t * past  = u->past[i % channels];
        int32_t   value = packed(f->bytes + at + UNIT, (size_t)i * (size_t)width, width) + (plain ? 0 : predicted(past, order));

        memmove(past + 1, past, (ORDERS - 1) * sizeof(past[0]));
        past[0]            = value;
        u->data[u->used++] = (float)value / FULL_SCALE;
    }

    return at + UNIT + length;
}

static bool unpack(tWaRecording * r, const tFile * f, const uint32_t place[4]) {   // start, start without the attack, loop, end
    tUnpacked u = {0};
    size_t    at = f->from + ((size_t)place[0] * UNIT), end = f->from + ((size_t)place[3] * UNIT);
    bool      skip = false, loop = false;

    while (at < end) {
        if (at == f->from + ((size_t)place[1] * UNIT)) {
            r->skip = (uint32_t)(u.used / (size_t)r->channels);
            skip    = true;
        }

        if (at == f->from + ((size_t)place[2] * UNIT)) {
            r->loop = (uint32_t)(u.used / (size_t)r->channels);
            loop    = true;
        }
        size_t next = unpack_block(&u, f, at, r->channels);

        if (next == at) {
            break;
        }

        if (next == 0) {
            at = end + 1;
            break;
        }
        at = next;
    }
    r->data   = u.data;
    r->frames = (uint32_t)(u.used / (size_t)r->channels);
    r->looped = loop && (r->loop < r->frames);
    return (at == end) && skip && (loop || (place[2] == place[3])) && (r->frames > 0);
}

// ---- A file - notes §1 -----------------------------------------------------------------------------------------

static bool read_map(tWaInst * inst, tFile * f, const tChunk * c) {
    const uint8_t * p = c->data;
    size_t          each = (c->version >= 10) ? 15 : 12, fixed = 15 + (6 * WA_KEYS) + 3;
    double          level, tune;

    if (f->size - f->at < fixed) {
        return false;
    }
    level       = number(p, 3) / UNITY;
    tune        = signed3(p + 3);

    for (int k = 0; k < WA_KEYS; k++) {
        const uint8_t * key = p + 15 + (6 * k);

        inst->level[k] = (float)(level * number(key, 3) / ONE);
        inst->tune[k]  = (tune + signed3(key + 3)) / TUNE_STEPS;
    }

    inst->count = (int)number(p + fixed - 3, 3);

    if ((inst->count < 1) || (inst->count > MOST) || (f->size - f->at < fixed + ((size_t)inst->count * each))) {
        return false;
    }

    for (int i = 0; i < inst->count; i++) {
        const uint8_t * zone = p + fixed + ((size_t)i * each);

        inst->recording[i].id  = number(zone, 3);
        inst->recording[i].top = zone[9];
    }

    f->at      += fixed + ((size_t)inst->count * each);
    return true;
}

static bool read_recording(tWaInst * inst, const tFile * f, const tChunk * c) {
    static const uint8_t kPlace[4] = {0x12, 0x1b, 0x24, 0x2d};
    const uint8_t *      p         = c->data;
    uint32_t             place[4];
    tWaRecording *       r         = NULL;
    float                boost;

    for (int i = 0; (r == NULL) && (i < inst->count); i++) {
        if (inst->recording[i].id == number(p, 4)) {
            r = &inst->recording[i];
        }
    }

    if (r == NULL) {
        return true;                    // the map does not ask for it
    }
    r->root      = p[5];
    r->rate      = number(p + 6, 2);
    r->channels  = p[8];
    r->gain      = (float)(2.0 * number(p + 9, 3) / ONE);
    boost        = (float)(1u << (p[12] & 31));

    for (int i = 0; i < 4; i++) {
        place[i] = number(p + kPlace[i], 4);
    }

    if ((r->data != NULL) || (r->channels < 1) || (r->channels > 2) || (r->rate < 1000.0)) {
        return false;
    }
    bool ok = unpack(r, f, place);

    for (size_t i = 0; i < (size_t)r->frames * (size_t)r->channels; i++) {
        r->data[i] *= boost;
    }

    inst->bytes += (size_t)r->frames * (size_t)r->channels * sizeof(float);
    return ok;
}

static const char * read_file(tWaInst * inst, tFile * f) {
    tChunk whole, c;

    if ((f->size < HEADER + LATER + CHUNK) || (memcmp(f->bytes, "CBIN", 4) != 0) || ((memcmp(f->bytes + 8, "nwi", 3) != 0) && (memcmp(f->bytes + 8, "nsmp", 4) != 0))) {
        return "not a sample instrument";
    }
    f->from     = ((f->bytes[4] == 1) && (memcmp(f->bytes + HEADER + LATER, "NWS", 3) == 0)) ? (HEADER + LATER) : HEADER;
    f->at       = f->from;

    if (!next_chunk(f, "NWS", 0, true, &whole)) {
        return "no samples in the file";
    }
    bool   later = (whole.version == 11);

    if (!later && (whole.version != 8)) {
        return "a version of the format that is not known";
    }

    if (!next_chunk(f, "hdr", 18, !later, &c)) {
        return "the header is damaged";
    }
    inst->fixed = !later && ((c.data[9] == 1) || (c.data[9] == 2));

    if (later && !next_chunk(f, "cat", 0, false, &c)) {
        return "the header is damaged";
    }

    if (!next_chunk(f, "map", 0, true, &c) || !read_map(inst, f, &c)) {
        return "the key map is damaged";
    }

    while ((f->at + CHUNK <= f->size) && (memcmp(f->bytes + f->at, "stk", 3) == 0)) {
        if (!next_chunk(f, "stk", 0x31, false, &c) || !read_recording(inst, f, &c)) {
            return "a sample is damaged";
        }
    }

    for (int i = 0; i < inst->count; i++) {
        if (inst->recording[i].data == NULL) {
            return "a sample is missing";
        }
    }

    return NULL;
}

tWaInst * wa_inst_open(const uint8_t * bytes, size_t size, const char ** problem) {
    tFile        f    = {bytes, size, 0, 0};
    tWaInst *    inst = calloc(1, sizeof(tWaInst));
    const char * why  = (inst == NULL) ? "out of memory" : read_file(inst, &f);

    if (problem != NULL) {
        *problem = why;
    }

    if (why != NULL) {
        wa_inst_free(inst);
        return NULL;
    }
    return inst;
}

tWaInst * wa_inst_build(const tWaRecording * from, int count) {
    tWaInst * inst = calloc(1, sizeof(tWaInst));

    for (int i = 0; i < count; i++) {
        if ((inst == NULL) || (i >= MOST)) {
            free(from[i].data);
            continue;
        }
        inst->recording[inst->count++] = from[i];
        inst->bytes                   += (size_t)from[i].frames * (size_t)from[i].channels * sizeof(float);
    }

    for (int k = 0; (inst != NULL) && (k < WA_KEYS); k++) {
        inst->level[k] = 1.0f;
    }

    return inst;
}

void wa_inst_free(tWaInst * inst) {
    for (int i = 0; (inst != NULL) && (i < inst->count); i++) {
        free(inst->recording[i].data);
    }

    free(inst);
}

bool wa_inst_key(const tWaInst * inst, int key, tWaKey * out) {
    const tWaRecording * best = NULL;

    key  = (key < 0) ? 0 : ((key >= WA_KEYS) ? WA_KEYS - 1 : key);

    for (int i = 0; i < inst->count; i++) {
        const tWaRecording * r = &inst->recording[i];

        if ((key <= r->top) && ((best == NULL) || (r->top <= best->top))) {
            best = r;
        }
    }

    if (best == NULL) {
        return false;
    }
    *out = (tWaKey){
        best, inst->fixed ? 0.0 : (inst->tune[key] - best->root), fminf(best->gain * inst->level[key], 1.0f), inst->fixed
    };
    return true;
}

int wa_inst_count(const tWaInst * inst) {
    return inst->count;
}

size_t wa_inst_bytes(const tWaInst * inst) {
    return inst->bytes;
}
