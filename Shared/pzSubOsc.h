/*
 * ProphAlike and Z1Alike - the sub oscillator, in fixed point and in floating point.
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

// Notes: Docs/code-notes/pzSubOsc.md - "// notes §k" refers there.

#ifndef __PZ_SUB_OSC_H__
#define __PZ_SUB_OSC_H__

#include <stdint.h>

typedef struct {
    int    source;      // 0 OSC1, 1 OSC2
    double semitone;    // -24..24
    double fine;        // -50..50
    int    wave;        // 0 Sin, 1 Saw, 2 Squ, 3 Tri
} tPzSubOscSound;

typedef struct {
    int32_t inc;        // a cycle being 2^32
    int     wave;
} tPzSubOscWords;

typedef struct {
    int32_t phase;
    double  fphase;
} tPzSubOsc;

// notes §2: increment is the source oscillator's step a sample, a cycle running -1..1
tPzSubOscWords pz_sub_osc_words(const tPzSubOscSound * sound, double increment);

// notes §1: one sample, -1..1 of the mixer's input word (half scale at most)
double pz_sub_osc_fixed(tPzSubOsc * o, const tPzSubOscWords * w);
double pz_sub_osc_float(tPzSubOsc * o, const tPzSubOscWords * w);

void pz_sub_osc_reset(tPzSubOsc * o);

#endif // __PZ_SUB_OSC_H__
