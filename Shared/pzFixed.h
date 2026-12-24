/*
 * ProphAlike and Z1Alike - fixed-point arithmetic of the models they share.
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
// Notes: Docs/code-notes/pzFixed.md - "// notes §k" refers there.

#ifndef __PZ_FIXED_H__
#define __PZ_FIXED_H__

#include <math.h>
#include <stdint.h>

// notes §1: a sample has 23 fraction bits, a gain 31, a sum of products 47
#define PZ_UNITY         (2147483648LL) // a gain of exactly one, for sums only: it does not fit 32 bits
#define PZ_ALMOST_ONE    (INT32_MAX)
#define PZ_SUM_MAX       ((1LL << 47) - 1)
#define PZ_GAIN(x)    ((int32_t)(((x) * 2147483648.0) + 0.5))    // a constant gain, 0..1

static inline int64_t pz_mul(int64_t gain, int32_t sample) {
    return (gain * sample) >> 7;
}

static inline int64_t pz_clip(int64_t sum) {
    return (sum > PZ_SUM_MAX) ? PZ_SUM_MAX : ((sum < -PZ_SUM_MAX - 1) ? (-PZ_SUM_MAX - 1) : sum);
}

// A sum as a sample, clipped and rounded down
static inline int32_t pz_sample(int64_t sum) {
    return (int32_t)(pz_clip(sum) >> 24);
}

// The same with a gain's 31 fraction bits
static inline int32_t pz_fine(int64_t sum) {
    return (int32_t)(pz_clip(sum) >> 16);
}

// Back into a sum: a sample, and a gain-sized value
static inline int64_t pz_from_sample(int32_t v) {
    return (int64_t)v * 16777216;
}

static inline int64_t pz_from_fine(int32_t v) {
    return (int64_t)v * 65536;
}

// 24 bits, wrapping round
static inline int32_t pz_wrap(int32_t v) {
    return (int32_t)((uint32_t)v << 8) >> 8;
}

// notes §2: a 16-bit value as a gain
static inline int32_t pz_spread(int h) {
    return (int32_t)((((uint32_t)h & 0xFFFFu) << 16) | (((uint32_t)h << 1) & 0xFFFFu));
}

static inline int32_t pz_spread_full(int h) {
    return (h >= 32767) ? PZ_ALMOST_ONE : pz_spread(h);
}

// notes §2: a 0..99 setting in 16 bits, 50 exactly a half
static inline int pz_step16(double v) {
    int n = (int)fmin(99.0, fmax(0.0, floor(v)));

    return (n == 50) ? 16384 : ((n * 32767) / 99);
}

// notes §2: 0..100, the steps between included
static inline int32_t pz_balance_gain(double b) {
    double c = fmin(100.0, fmax(0.0, b));

    return (c >= 100.0) ? PZ_ALMOST_ONE : pz_spread((int)floor((c * 32767.0) / 100.0));
}

// notes §3: a control's gain and where it has got to
typedef struct {
    int32_t target, now;
} tPzGlide;

static inline int32_t pz_glide(tPzGlide * g) {
    const int32_t keep = PZ_GAIN(127.0 / 128.0), step = PZ_GAIN(1.0 / 128.0) - 1;

    g->now = pz_fine(pz_mul(step, g->target >> 8) + pz_mul(keep, g->now >> 8));
    return g->now;
}

// The same for floating point
static inline double pz_unit(int32_t gain) {
    return gain / 2147483648.0;
}

static inline double pz_clip1(double x) {
    return fmin(1.0, fmax(-1.0, x));
}

// notes §4: white noise through a one-pole low-pass; filter is its gain
typedef struct {
    uint32_t seed;
    int32_t  low;
    double   lowFloat;
} tPzNoise;

static inline int32_t pz_noise(tPzNoise * n, int32_t filter) {
    n->seed = (n->seed * 5u) + 1u;
    n->low  = pz_sample(pz_from_sample(n->low) + pz_mul(filter, pz_fine(pz_from_fine((int32_t)n->seed) + pz_mul(-PZ_ALMOST_ONE, n->low)) >> 8));
    return n->low;
}

static inline double pz_noise_float(tPzNoise * n, int32_t filter) {
    n->seed     = (n->seed * 5u) + 1u;
    n->lowFloat = pz_clip1(n->lowFloat + (pz_unit(filter) * (pz_unit((int32_t)n->seed) - n->lowFloat)));
    return n->lowFloat;
}

#endif // __PZ_FIXED_H__
