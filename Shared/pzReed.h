/*
 * AllAlike - a reed on a bore, the part ProphAlike and Z1Alike share.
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

#include "pzParts.h"

// notes §2: what an instrument type is made of
typedef struct {
    double damping;       // of the reed itself
    double open;          // how far it stands open at rest, -1..1
    double widest;        // notes §3: where it is widest open
    double strength;      // how much the pressure over it moves it
    double hole;          // notes §4: how much of the two returning waves' difference crosses over
    double bellShare;     // notes §5: the bell's low-pass
    double bellReturn;    // and what it sends back
} tPzReedBody;

typedef struct {
    tPzReedBody body;
    double      pressure, noise, strength;   // noise as a share of the pressure
    double      tuning;                      // the reed's own pitch, from pz_two_pole_at()
    double      noiseShare;                  // the noise low-pass
} tPzReedSet;

typedef struct {
    tPzNoise   noise;
    double     hiss;
    double     breath, strength;
    tPzTwoPole reed;
    double     bell;
} tPzReed;

void pz_reed_reset(tPzReed * r, uint32_t seed);

// notes §4: what crosses at the hole, from the waves coming back from the near side and from the bell
static inline double pz_reed_crossing(const tPzReedSet * s, double near, double bell) {
    return s->body.hole * pz_clip(near - bell);
}

double pz_reed_blow(tPzReed * r, const tPzReedSet * s, double arriving);   // notes §3: one sample into the bore
double pz_reed_bell(tPzReed * r, const tPzReedSet * s, double end);        // notes §5: what the far end sends back

#endif // __PZ_REED_H__
