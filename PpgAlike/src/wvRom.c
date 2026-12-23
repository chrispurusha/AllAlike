/*
 * PpgAlike - the user's own ROM: its waves and the control program's tables.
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
// Notes: Docs/code-notes/wvRom.md - "// notes §k" refers there.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "wvRom.h"

#define CHIP           (8192)
#define DIRECTORY      (0x4000)
#define HALF_WAVES     (0x4300)
#define END_SLOT       (60)    // 60 to 63 are the same four waves in every table
#define TABLES_HASH    (0x3efe31a3b932fca9ull)

static bool read_file(const char * path, uint8_t * out, size_t size) {   // exactly that size
    FILE * f  = fopen(path, "rb");
    bool   ok = (f != NULL) && (fread(out, 1, size, f) == size) && (fgetc(f) == EOF);

    if (f != NULL) {
        fclose(f);
    }
    return ok;
}

static uint64_t hash(uint64_t h, const uint8_t * p, size_t n) {   // FNV-1a
    while (n-- > 0) {
        h = (h ^ *p++) * 0x100000001b3ull;
    }
    return h;
}

static bool known(const tWvRom * rom) {   // notes §1: the tables the control law reads
    uint64_t h = hash(0xcbf29ce484222325ull, &rom->m[0xA6FA], 0x50);

    h = hash(h, &rom->m[0x9A8A], 0x3C);
    return hash(h, &rom->m[0xD57D], 8) == TABLES_HASH;
}

static bool read_chips(tWvRom * rom, const char * path) {   // notes §1: ..64.bin to ..6e1.bin, or ..6e.bin
    static const char *const kEnds[6][3] = {
        {"64.bin", NULL, NULL}, {"66.bin", NULL, NULL}, {"68.bin", NULL, NULL}, {"6a.bin", NULL, NULL}, {"6c.bin", NULL, NULL}, {"6e0.bin", "6e1.bin", "6e.bin"}
    };
    size_t                   len = strlen(path), stem = 0;

    for (int c = 0; c < 6; c++) {
        for (int e = 0; (e < 3) && (kEnds[c][e] != NULL); e++) {
            size_t n = strlen(kEnds[c][e]);

            if ((len > n) && (strcmp(path + len - n, kEnds[c][e]) == 0)) {
                stem = len - n;
            }
        }
    }

    if ((stem == 0) || (stem > 1000)) {
        return false;
    }

    for (int c = 0; c < 6; c++) {
        bool got = false;

        for (int e = 0; !got && (e < 3) && (kEnds[c][e] != NULL); e++) {
            char name[1040];

            snprintf(name, sizeof(name), "%.*s%s", (int)stem, path, kEnds[c][e]);
            got = read_file(name, &rom->m[0x4000 + c * CHIP], CHIP);
        }

        if (!got) {
            return false;
        }
    }

    return true;
}

static bool directory_ok(const tWvRom * rom) {   // every table ends before the waves, so the loader cannot run away
    int at = DIRECTORY;

    for (int t = 0; t <= 28; t++) {
        at++;

        while (rom->m[at + 1] != END_SLOT) {
            if ((rom->m[at + 1] > END_SLOT) || (rom->m[at + 3] <= rom->m[at + 1]) || (at > HALF_WAVES - 4)) {
                return false;
            }
            at += 2;
        }
        at += 2;
    }

    return true;
}

tWvRom * wv_rom_load(const char * path, const char ** why) {
    tWvRom * rom = calloc(1, sizeof(tWvRom));

    *why = NULL;

    if (rom == NULL) {
        *why = "Out of memory.";
        return NULL;
    }

    if (!read_file(path, rom->m, sizeof(rom->m)) && !read_chips(rom, path)) {
        *why = "Choose the 64 KB image, or one of the six 8 KB chip files (their names end in 64, 66, 68, 6a, 6c and 6e0) with the others beside it.";
    } else if (!known(rom) || !directory_ok(rom)) {
        *why = "This is not the Wave 2.3 V6 ROM, the only one supported so far.";
    }

    if (*why != NULL) {
        free(rom);
        return NULL;
    }
    return rom;
}

// ---- The loader - notes §2 -------------------------------------------------------------------------------------

#define WORK          (0x3000)   // the loader's work area: 64 marks, then the waves; the ROM follows it
#define WORK_WAVES    (0x3040)

static const uint8_t * at_work(const uint8_t * m, const uint8_t * work, int address) {   // it reads on past the end, notes §2
    return (address < DIRECTORY) ? &work[address - WORK] : &m[address];
}

static void stored_table(const tWvRom * rom, int table, uint8_t out[WV_WAVES][WV_STEPS]) {
    const uint8_t * m     = rom->m;
    int             at = DIRECTORY, slot = 0;
    uint8_t         work[DIRECTORY - WORK];
    uint8_t *       waves = &work[WORK_WAVES - WORK];

    for (int t = 0; t < table; t++) {
        at++;

        while (m[at + 1] != END_SLOT) {
            at += 2;
        }
        at += 2;
    }

    memset(work, 0, sizeof(work));

    for (at++; m[at + 1] != END_SLOT; at += 2) {
        int span = m[at + 3] - m[at + 1];

        memset(work, 0, WV_WAVES);
        work[0]    = m[at];
        work[span] = m[at + 2];
        memcpy(waves, &m[HALF_WAVES + m[at] * 64], 64);
        memcpy(&waves[span * 64], &m[HALF_WAVES + m[at + 2] * 64], 64);

        for (int guard = 0; guard < WV_WAVES; guard++) {
            int lo = 0, hi, mid;

            while ((lo < 126) && ((work[lo] == 0) || (work[lo + 1] != 0))) {   // a filled slot with an empty one after it
                lo++;
            }

            if ((lo == span) || (lo >= WV_WAVES - 1)) {
                break;
            }

            for (hi = lo + 1; (hi < 127) && (work[hi] == 0); hi++) {
            }

            mid       = lo + ((hi - lo) >> 1);

            if (mid >= WV_WAVES - 1) {
                break;
            }
            work[mid] = 255;

            for (int i = 0; i < 64; i++) {
                int a = *at_work(m, work, WORK_WAVES + lo * 64 + i), b = *at_work(m, work, WORK_WAVES + hi * 64 + i);

                waves[mid * 64 + i] = (uint8_t)((a + b) >> 1);
            }
        }

        for (int s = 0; (s < span) && (slot < END_SLOT); s++, slot++) {
            for (int i = 0; i < 64; i++) {
                out[slot][i]       = waves[s * 64 + i];
                out[slot][127 - i] = (uint8_t)(255 - waves[s * 64 + i]);
            }
        }
    }
}

static void ramp_table(uint8_t out[WV_WAVES][WV_STEPS]) {   // table 28: ramps restarting ever faster in the cycle
    for (int w = 0; w < END_SLOT; w++) {
        uint32_t d = 0x8000, step = 234u + 22u * (uint32_t)(w + 1);

        for (int i = 0; i < WV_STEPS; i++) {
            out[w][i] = (uint8_t)((d >> 8) - 64);
            d        += step;

            if (d > 0xFFFF) {
                d = 0x8000;
            }
        }
    }
}

static void pulse_table(uint8_t out[WV_WAVES][WV_STEPS]) {   // table 29: pulse widths
    for (int w = 0; w < END_SLOT; w++) {
        for (int i = 0; i < WV_STEPS; i++) {
            out[w][i] = (i < 128 - (END_SLOT - w)) ? 0xA0 : 0x60;
        }
    }
}

void wv_rom_table(const tWvRom * rom, int table, uint8_t out[WV_WAVES][WV_STEPS]) {
    if (table == 28) {
        ramp_table(out);
    } else if (table == 29) {
        pulse_table(out);
    } else {
        stored_table(rom, (table == WV_UPPER) ? 28 : table, out);
    }

    for (int i = 0; i < WV_STEPS; i++) {   // triangle, pulse, square, saw
        out[60][i] = (uint8_t)((i < 64) ? 0x20 + 3 * i : 0x20 + 3 * (128 - i));
        out[61][i] = (i < 126) ? 0x50 : 0xFF;
        out[62][i] = (i < 64) ? 0x20 : 0xE0;
        out[63][i] = (uint8_t)(0x40 + i);
    }
}
