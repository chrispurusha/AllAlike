/*
 * ProphAlike - the instrument's signal processor, for its programs run instruction by instruction.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the
 * GNU General Public License as published by the Free Software Foundation, either version 3 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without
 * even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If
 * not, see <https://www.gnu.org/licenses/>.
 */
// notes: Docs/code-notes/prophDsp.md

#ifndef PROPH_DSP_H
#define PROPH_DSP_H

#include <stdbool.h>
#include <stdint.h>

// notes §1: the instrument's signal processor, its registers and memories, for programs run instruction by instruction
typedef struct {
    int32_t   c[256];     // coefficient words
    int32_t   d[256];     // 24-bit data words, addressed from base
    int64_t   m, mr, mw;  // the 52-bit product register and what its output reads (§2)
    int32_t   a;
    int       ca, id;     // the coefficient and data pointers
    int32_t   xrd;        // the last word read from the delay memory
    unsigned  base;       // the data words' base, one down every frame
    uint32_t  xba;        // the delay memory's base, one down every frame
    int32_t * mem;        // the delay memory: memMask + 1 words
    uint32_t  memMask;
#ifdef PROPH_DSP_CHECK
    uint32_t  wrote[16][2];
    int       writes;
#endif
} tProphDsp;

#define DSP_D(s, a)    ((s)->d[((unsigned)(a) + (s)->base) & 0xFF])

static inline int32_t dsp_s24(int32_t v) {
    return (int32_t)((uint32_t)v << 8) >> 8;
}

static inline int32_t dsp_d32(int32_t v) {
    return (int32_t)((uint32_t)v << 8);
}

static inline int64_t dsp_s52(int64_t v) {
    return (int64_t)((uint64_t)v << 12) >> 12;
}

// notes §2: the product register's output, shifted by the mode in force, clipped when the mode says so
static inline int64_t dsp_mo(int64_t mr, int mode, int clip) {
    static const int64_t kPre[3] = {0xF800000000000LL, 0xFE00000000000LL, 0xFF80000000000LL};
    bool                 over    = (mode < 3) && ((mr & kPre[mode]) != 0) && ((mr & kPre[mode]) != kPre[mode]);
    int64_t              m       = (mode == 3) ? (mr >> 8) : (int64_t)((uint64_t)mr << (2 * mode));

    over = over || (((m & 0xF800000000000LL) != 0) && ((m & 0xF800000000000LL) != 0xF800000000000LL));

    if (over && clip) {
        m = (mr & 0x8000000000000LL) ? -0x800000000000LL : 0x7FFFFFFFFFFFLL;
    }
    return m;
}

static inline int64_t dsp_shift_left(int64_t m) {
    uint64_t u = (uint64_t)m & 0xFFFFFFFFFFFFFULL;

    return dsp_s52((int64_t)((u & 0x8000000000000ULL) | ((u << 1) & 0x7FFFFFFFFFFFFULL)));
}

static inline int64_t dsp_shift_right(int64_t m) {
    uint64_t u = (uint64_t)m & 0xFFFFFFFFFFFFFULL;

    return dsp_s52((int64_t)((u & 0x8000000000000ULL) | ((u >> 1) & 0x7FFFFFFFFFFFFULL)));
}

static inline int32_t dsp_read(const tProphDsp * s, uint32_t adr) {
    return s->mem[(s->xba + adr) & s->memMask];
}

static inline void dsp_write(tProphDsp * s, uint32_t adr, int32_t value) {
#ifdef PROPH_DSP_CHECK
    if (s->writes < 16) {
        s->wrote[s->writes][0] = adr;
        s->wrote[s->writes][1] = (uint32_t)value & 0xFFFFFF;
        s->writes++;
    }
#endif
    s->mem[(s->xba + adr) & s->memMask] = value & 0xFFFFFF;
}

#endif
