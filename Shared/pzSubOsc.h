/*
 * AllAlike - the sub oscillator ProphAlike and Z1Alike share.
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

typedef struct {
    int    source;      // 0 OSC1, 1 OSC2
    double semitone;    // -24..24
    double fine;        // -50..50
    int    wave;        // 0 Sin, 1 Saw, 2 Squ, 3 Tri
} tPzSubOscSound;

typedef struct {
    double step;        // a cycle being 2
    int    wave;
} tPzSubOscSet;

typedef struct {
    double phase;       // -1..1
} tPzSubOsc;

// notes §2: increment is the source oscillator's step a sample, a cycle running -1..1
tPzSubOscSet pz_sub_osc_set(const tPzSubOscSound * sound, double increment);
double pz_sub_osc_next(tPzSubOsc * o, const tPzSubOscSet * s);   // notes §1: -0.5..0.5

#endif // __PZ_SUB_OSC_H__
