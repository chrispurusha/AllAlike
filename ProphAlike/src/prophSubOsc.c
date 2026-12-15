/*
 * ProphAlike - the sub oscillator, in the instrument's fixed point and in floating point.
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

// Notes: Docs/code-notes/prophSubOsc.md - "// notes §k" refers there.

#include <math.h>
#include <stdbool.h>
#include <string.h>

#include "prophSubOsc.h"

#define ONE     ((int32_t)0x7FFFFFFF)
#define HALF    ((int32_t)0x40000000)
#define Q31     (2147483648.0)
#define Q32     (4294967296.0)
#define M52     ((int64_t)0xFFFFFFFFFFFFF)
#define TOP     ((int64_t)0x7FFFFFFFFFFF)

tProphSubOscWords proph_sub_osc_words(const tProphSubOscSound * s, double increment) {
    tProphSubOscWords w;
    double            semis = fmin(24.0, fmax(-24.0, round(s->semitone))) + (fmin(50.0, fmax(-50.0, round(s->fine))) / 100.0);

    w.inc  = (int32_t)lround(fmin(fmax(increment * Q31 * pow(2.0, semis / 12.0), 1.0), 2147483647.0));
    w.wave = (s->wave < 0) ? 0 : ((s->wave > 3) ? 3 : s->wave);
    return w;
}

static int32_t wrap(int64_t v) {
    return (int32_t)(uint32_t)(uint64_t)v;
}

static int64_t wrap52(int64_t m) {
    return (int64_t)((uint64_t)m << 12) >> 12;
}

static int32_t sine(int32_t p) {   // notes §1: 4 p (1 - |p|), the accumulator shifted up twice and saturated
    int32_t mag  = ((p < 0) && (p != INT32_MIN)) ? -p : p;
    int64_t m    = wrap52(((int64_t)p * (int32_t)((uint32_t)wrap((int64_t)ONE - mag) & 0xFFFFFF00u)) >> 15);
    int64_t u    = m & M52;
    bool    over = ((u & 0xFE00000000000) != 0) && ((u & 0xFE00000000000) != 0xFE00000000000);

    return over ? ((m < 0) ? INT32_MIN : ONE) : wrap((m * 4) >> 16);
}

static int32_t triangle(int32_t p) {
    int32_t mag = ((p < 0) && (p != INT32_MIN)) ? -p : p;

    return wrap(((int64_t)mag - HALF) * 2);
}

static int32_t square(int32_t tri) {   // notes §1: the triangle times 256, saturated
    int64_t v = (int64_t)tri * 256;

    return (v > ONE) ? ONE : ((v < INT32_MIN) ? INT32_MIN : (int32_t)v);
}

double proph_sub_osc_fixed(tProphSubOsc * o, const tProphSubOscWords * w) {
    o->phase = wrap((int64_t)o->phase + w->inc);

    int32_t tri = triangle(o->phase);
    int32_t v   = (w->wave == 1) ? o->phase : ((w->wave == 2) ? square(tri) : ((w->wave == 3) ? tri : sine(o->phase)));

    return (double)(v >> 9) / 8388608.0;   // notes §1: half scale into the 24-bit word
}

double proph_sub_osc_float(tProphSubOsc * o, const tProphSubOscWords * w) {
    o->fphase += w->inc / Q31;
    o->fphase -= (o->fphase >= 1.0) ? 2.0 : 0.0;

    double p   = o->fphase;
    double tri = 2.0 * (fabs(p) - 0.5);
    double v   = (w->wave == 1) ? p : ((w->wave == 2) ? fmin(1.0, fmax(-1.0, 256.0 * tri)) : ((w->wave == 3) ? tri : fmin(1.0, fmax(-1.0, 4.0 * p * (1.0 - fabs(p))))));

    return 0.5 * v;
}

void proph_sub_osc_reset(tProphSubOsc * o) {
    memset(o, 0, sizeof(*o));
}
