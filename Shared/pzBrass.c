/*
 * ProphAlike and Z1Alike - the brass model: a lip, a bore of delay lines and a bell, in fixed point.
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

// Notes: Docs/code-notes/pzBrass.md - "// notes §k" refers there.

#include <string.h>

#include "pzBrass.h"

#define ONE              ((int32_t)0x7FFFFFFF)
#define MINUS_ONE        (-ONE)
#define HALF             ((int32_t)0x3FFFFFFF)
#define WIDE_TOP         ((int64_t)0x7FFFFFFFFFFF)
#define LINE_APART       (PZ_BRASS_MEMORY / 2)     // notes §5
#define FADE_RATE        ((int32_t)0x03000000)     // notes §2: how fast each control is followed
#define CONTROL_RATE     ((int32_t)0x00880000)
#define PRESSURE_RATE    ((int32_t)0x00100000)
#define LIP_OPENING      ((int32_t)0x3D000000)     // notes §3
#define OUTPUT_LEVEL     ((int32_t)0x2052BF5A)     // notes §6: a quarter, and a little

// notes §1: products and sums are kept wide, 1.0 being 2^47, and clipped only when they are stored
static inline int64_t wide32(int32_t x) {
    return (int64_t)x * 65536;
}

static inline int64_t wide24(int32_t x) {
    return (int64_t)x * 16777216;
}

static inline int64_t scaled(int32_t by, int32_t x) {   // x is a 24-bit sample
    return ((int64_t)by * x) >> 7;
}

static inline int64_t clip(int64_t x) {
    return (x > WIDE_TOP) ? WIDE_TOP : ((x < -WIDE_TOP - 1) ? (-WIDE_TOP - 1) : x);
}

static inline int32_t store32(int64_t x) {
    return (int32_t)(clip(x) >> 16);
}

static inline int32_t store24(int64_t x) {
    return (int32_t)(clip(x) >> 24);
}

static inline int32_t to24(int32_t x) {
    return x >> 8;
}

static inline int32_t add_scaled(int32_t base, int32_t by, int32_t x) {
    return store24(wide24(base) + scaled(by, x));
}

static inline int32_t blend(int32_t by, int32_t x, int32_t y) {   // x at 1, y at 0
    return store24(scaled(by, x) + scaled(ONE - by, y));
}

static inline int32_t follow(int32_t * value, int32_t target, int32_t rate) {   // notes §2: returns all 32 bits
    int64_t next = scaled(rate, to24(target)) + scaled(ONE - rate, *value);

    *value = store24(next);
    return store32(next);
}

static inline int32_t filter(tPzBrassFilter * f, int64_t in, int32_t tune, int32_t damping) {   // notes §3: the high-pass
    f->low  = store32(wide32(f->low) + scaled(tune, to24(f->band)));

    int32_t high = store32(in + scaled(MINUS_ONE, to24(f->low)) + scaled(damping, to24(f->band)));

    f->band = store32(wide32(f->band) + scaled(tune, to24(high)));
    return high;
}

static inline int32_t breath_noise(tPzBrass * b, int32_t tune) {   // notes §2
    b->seed  = (b->seed * 5u) + 1u;
    b->noise = add_scaled(b->noise, tune, store24(wide32((int32_t)b->seed) + scaled(MINUS_ONE, b->noise)));
    return b->noise;
}

static inline int32_t mouth(tPzBrass * b, const tPzBrassWords * w) {   // notes §2: the air blown at the lip
    int32_t noise = store32(scaled(w->noise, breath_noise(b, w->noiseFilter)));

    follow(&b->pressure, w->pressure, PRESSURE_RATE);
    return store24(wide32(follow(&b->breath, w->breath, CONTROL_RATE)) + scaled(noise, b->pressure));
}

static inline int32_t lip_opening(tPzBrass * b, const tPzBrassWords * w, int32_t air) {   // notes §3
    int32_t lip   = follow(&b->lip, w->lip, CONTROL_RATE);
    int32_t moved = filter(&b->lipFilter, wide32(store32(scaled(w->lipDrive, air))), w->lipFilter, w->lipDamping);

    follow(&b->lipGain, w->lipGain, CONTROL_RATE);

    int32_t x     = store32(scaled(moved, b->lipGain));
    int32_t size  = to24((x < 0) ? -x : x);   // a gain of 0 up to 1 keeps x off the one value with no negative
    int32_t bent  = x - store32(scaled(x, size) >> 1);
    int32_t shape = store24(scaled(lip, to24(bent)) * 8);

    return HALF + store32(scaled(LIP_OPENING, shape));
}

static inline int32_t sections(tPzBrass * b, const tPzBrassWords * w, int32_t flow) {   // notes §4
    int32_t ahead = flow;

    for (int i = 0; i < PZ_BRASS_SECTIONS; i++) {
        int     last    = (i == PZ_BRASS_SECTIONS - 1);
        int32_t back    = last ? b->reflected : b->returning[i + 1];   // both still the last sample's
        int32_t between = add_scaled(ahead, MINUS_ONE, back);

        b->returning[i] = add_scaled(back, w->section[i], between);
        ahead           = add_scaled(last ? flow : ahead, w->section[i], between);
    }

    return ahead;
}

static inline int32_t read_line(const tPzBrass * b, int line, int32_t length) {   // notes §5
    uint32_t at       = b->now + (uint32_t)(line * LINE_APART) + (uint32_t)(length >> 16);
    int32_t  fraction = (int32_t)((uint32_t)(length & 0xFFFF) << 15);

    return blend(fraction, b->memory[(at + 1) & (PZ_BRASS_MEMORY - 1)], b->memory[at & (PZ_BRASS_MEMORY - 1)]);
}

static inline void write_line(tPzBrass * b, int line, int32_t x) {
    b->memory[(b->now + (uint32_t)(line * LINE_APART)) & (PZ_BRASS_MEMORY - 1)] = x;
}

static inline int32_t bore(tPzBrass * b, const tPzBrassWords * w, int32_t in) {   // notes §5
    b->length = store32(scaled(w->length, to24(w->glide)) + scaled(b->length, to24(ONE - w->glide)));

    int32_t fade   = follow(&b->fade, b->first ? ONE : 0, FADE_RATE);
    int32_t first  = read_line(b, 0, b->length);
    int32_t second = read_line(b, 1, b->length);

    write_line(b, 0, store24(scaled(fade, in)));
    write_line(b, 1, store24(scaled(ONE - fade, in)));
    b->now--;
    return blend(fade, first, second);
}

void pz_brass_reset(tPzBrass * b) {
    memset(b, 0, sizeof(*b));
    b->seed = 1;
}

void pz_brass_swap_lines(tPzBrass * b) {
    b->first = !b->first;
}

int32_t pz_brass_step(tPzBrass * b, const tPzBrassWords * w) {
    int32_t air  = add_scaled(b->returning[0], ONE, mouth(b, w));
    int32_t flow = store24(scaled(lip_opening(b, w, air), air));
    int32_t end  = bore(b, w, sections(b, w, flow));   // the wave at the bore's far end

    filter(&b->boreFilter, wide32(store32(scaled(ONE, end))), w->boreFilter, w->boreDamping);
    b->reflected = store24(scaled(w->feedback, to24(b->boreFilter.low)));

    int32_t high = filter(&b->bell, wide24(end), w->bellFilter, w->bellDamping);

    return store24(scaled(OUTPUT_LEVEL, to24(w->mute ? b->bell.band : high)) * 4);   // notes §6
}
