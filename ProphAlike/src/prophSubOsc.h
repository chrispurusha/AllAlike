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

#ifndef __PROPH_SUB_OSC_H__
#define __PROPH_SUB_OSC_H__

#include <stdint.h>

typedef struct {
    int    source;      // 0 OSC1, 1 OSC2
    double semitone;    // -24..24
    double fine;        // -50..50
    int    wave;        // 0 Sin, 1 Saw, 2 Squ, 3 Tri
} tProphSubOscSound;

typedef struct {
    int32_t inc;        // a cycle being 2^32
    int     wave;
} tProphSubOscWords;

typedef struct {
    int32_t phase;
    double  fphase;
} tProphSubOsc;

// notes §2: increment is the source oscillator's step a sample, a cycle running -1..1
tProphSubOscWords proph_sub_osc_words(const tProphSubOscSound * sound, double increment);

// notes §1: one sample, -1..1 of the mixer's input word (half scale at most)
double proph_sub_osc_fixed(tProphSubOsc * o, const tProphSubOscWords * w);
double proph_sub_osc_float(tProphSubOsc * o, const tProphSubOscWords * w);

void proph_sub_osc_reset(tProphSubOsc * o);

#endif // __PROPH_SUB_OSC_H__
