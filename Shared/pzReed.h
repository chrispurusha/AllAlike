/*
 * Shared by ProphAlike and Z1Alike - the reed model: breath, a reed and the bell, in fixed and floating point.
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

// Notes: Docs/code-notes/pzReed.md - "// notes §k" refers there.

#ifndef __PZ_REED_H__
#define __PZ_REED_H__

#include <stdint.h>

#include "pzFixed.h"

// notes §2: what the instrument type sets; 1.0 is 2^31
typedef struct {
    int32_t junction;          // notes §4: how much of the two waves' difference crosses over
    int32_t damping;           // the reed's filter
    int32_t reed;              // the reed's strength before any modulation
    int32_t open;              // the opening at rest
    int32_t curve;             // notes §3: the bend below the knee
    int32_t slope, top, knee;  // and the line above it
    int32_t lowPass, keep;     // the bell's one-pole: the new share and the old
    int32_t reflection;        // what the bell sends back
    int32_t filterBend;        // the filter's tuning, with its square
} tPzReedTone;

typedef struct {
    tPzReedTone tone;
    int32_t     pressure, noise, filter, reed, noiseFilter;
} tPzReedWords;

typedef struct {
    int32_t breath, strength;  // following the words' pressure and reed
    int32_t low, band;         // the reed's filter
    int32_t bell;
} tPzReedState;

typedef struct {
    double breath, strength, low, band, bell;
} tPzReedFloat;

typedef struct {
    tPzNoise     noise;
    tPzReedState fixed;
    tPzReedFloat floating;
} tPzReed;

void pz_reed_init(tPzReed * r);    // of zeroed memory
void pz_reed_reset(tPzReed * r);

// notes §4: what crosses the junction, from the waves back from the near tap and the bell
int32_t pz_reed_crossing(const tPzReedWords * w, int32_t hole, int32_t bell);

// notes §3: a sample of the reed on the wave arriving at it, 24 bits
int32_t pz_reed_blow(tPzReed * r, const tPzReedWords * w, int32_t arriving);
double pz_reed_blow_float(tPzReed * r, const tPzReedWords * w, double arriving);

// notes §5: the bell's reflection of the wave at the bore's end
int32_t pz_reed_bell(tPzReed * r, const tPzReedWords * w, int32_t end);
double pz_reed_bell_float(tPzReed * r, const tPzReedWords * w, double end);

// notes §6: between a sample and the next one older, by a fraction of 2^31
int32_t pz_reed_between(int32_t newer, int32_t older, int32_t fraction);

#endif // __PZ_REED_H__
