/*
 * ProphAlike and Z1Alike - the small parts their oscillators are made of.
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
// Notes: Docs/code-notes/pzParts.md - "// notes §k" refers there.

#ifndef __PZ_PARTS_H__
#define __PZ_PARTS_H__

#include <math.h>
#include <stdint.h>

#include "synthlibSynthParts.h"

#define PZ_GLIDE    (1.0 / 128.0)   // notes §3

static inline double pz_limit(double v, double low, double high) {
    return (v < low) ? low : ((v > high) ? high : v);
}

static inline double pz_clip(double v) {
    return pz_limit(v, -1.0, 1.0);
}

// notes §1: a phase brought back into -1..1, a cycle being 2
static inline double pz_wrap(double phase) {
    return phase - (2.0 * floor(0.5 * (phase + 1.0)));
}

static inline void pz_step(double * phase, double step) {
    *phase += step;

    if ((*phase >= 1.0) || (*phase < -1.0)) {
        *phase = pz_wrap(*phase);
    }
}

// notes §1: the wave shapes, from a phase
static inline double pz_triangle(double phase) {   // 0 at phase 0, going up
    return 1.0 - (2.0 * fabs(pz_wrap(phase - 0.5)));
}

static inline double pz_round_sine(double phase) {   // two parabolas
    return 4.0 * phase * (1.0 - fabs(phase));
}

static inline double pz_square(double wave, double steepness) {
    return pz_clip(steepness * wave);
}

// notes §2: rises from 0 at 0 to 1 at 1, and eases into it
static inline double pz_ease(double x) {
    double left = 1.0 - pz_limit(x, 0.0, 1.0);

    return 1.0 - (left * left);
}

static inline double pz_ease_twice(double x) {
    double left = 1.0 - pz_limit(x, 0.0, 1.0);

    left *= left;
    return 1.0 - (left * left);
}

static inline void pz_glide(double * now, double to, double share) {
    *now += share * (to - *now);
}

// notes §4: a dial 0..99 or -99..99 as a share of full, its 50 exactly a half
static inline double pz_share(double dial) {
    double size = fmin(99.0, fabs(round(dial)));

    return copysign((size == 50.0) ? 0.5 : (size / 99.0), dial);
}

static inline double pz_share_up(double dial) {   // the same of a dial with no negative half
    return pz_share(fmax(0.0, dial));
}

// notes §5: noise that leans a little to the lows
typedef struct {
    uint32_t seed;
    double   value;
} tPzNoise;

static inline void pz_noise_start(tPzNoise * n, uint32_t seed) {
    n->seed  = (seed * 2654435761u) ^ 0x5bd1e995u;
    n->seed  = n->seed ? n->seed : 1u;
    n->value = 0.0;
}

static inline double pz_noise_next(tPzNoise * n) {
    uint32_t x = n->seed ? n->seed : 1u;

    x       ^= x << 13;
    x       ^= x >> 17;
    x       ^= x << 5;
    n->seed  = x;
    n->value = (0.2 * n->value) + (0.4 * ((double)(((uint64_t)x * 5u) >> 32) - 2.0));
    return n->value;
}

// notes §6: a two-pole filter, every node stopping at full scale; returns the high-pass
typedef struct {
    double low, band;
} tPzTwoPole;

static inline double pz_two_pole(tPzTwoPole * f, double x, double tuning, double damping) {
    f->low  = pz_clip(f->low + (tuning * f->band));

    double high = pz_clip(x - f->low - (damping * f->band));

    f->band = pz_clip(f->band + (tuning * high));
    return high;
}

// notes §6: its tuning for a pitch, in cycles a sample
static inline double pz_two_pole_at(double cycles) {
    return 2.0 * sin(M_PI * pz_limit(cycles, 0.0, 0.45));
}

// notes §7: a line is written backwards, so that `now` plus an age is what went in that long ago
static inline double pz_line_read(const float * line, uint32_t mask, uint32_t now, double age) {
    uint32_t whole = (uint32_t)age;
    double   newer = line[(now + whole) & mask];

    return newer + ((age - whole) * (line[(now + whole + 1) & mask] - newer));
}

// notes §8: a random value that keeps half of the last one, 0..1: it wanders where a fresh draw would jump
static inline double pz_wander(double last, uint32_t * seed) {
    return 0.5 * (last + ((synthlib_next_random(seed) < 0.0) ? 0.0 : 1.0));
}

static inline double pz_wander_signed(double chance) {   // the same, -1..1
    return pz_wrap(2.0 * chance);
}

#endif // __PZ_PARTS_H__
