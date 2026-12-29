/*
 * Z1Alike - the sub oscillator's saw and square, with their edges softened.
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
// Notes: Docs/code-notes/z1SubOsc.md - "// notes §k" refers there.

#ifndef __Z1_SUB_OSC_H__
#define __Z1_SUB_OSC_H__

#include "../../Shared/pzSubOsc.h"

typedef struct {
    tPzSubOscSet plain;
    double       stretch;     // notes §1: the saw's edge
    double       width;       // notes §2: the square's, in cycles
} tZ1SubOscSet;

tZ1SubOscSet z1_sub_osc_set(const tPzSubOscSound * sound, double increment, double rate);
// one sample, half scale at most; edge is the oscillators' edge table
double z1_sub_osc_next(tPzSubOsc * o, const tZ1SubOscSet * s, const double * edge);

#endif // __Z1_SUB_OSC_H__
