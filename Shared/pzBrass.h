/*
 * AllAlike - lips on a brass bore, the part ProphAlike and Z1Alike share.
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

#ifndef __PZ_BRASS_H__
#define __PZ_BRASS_H__

#include <stdbool.h>

#include "pzParts.h"

#define PZ_BRASS_LINE       (8192)
#define PZ_BRASS_LONGEST    (PZ_BRASS_LINE - 2)
#define PZ_BRASS_JOINTS     (3)

// Tunings are from pz_two_pole_at()
typedef struct {
    double length;                       // notes §4: of the bore, in samples
    double lengthGlide;                  // the share of the way it goes each sample
    double pressure, breath, noise;      // notes §1: the steady breath, and the noise the pressure weighs
    double noiseShare;                   // the noise low-pass
    double lipPush, lipTuning, lipDamping, lipGain;
    double lip;                          // notes §2: the lip's character, 0..1
    double joint[PZ_BRASS_JOINTS];       // notes §3: what each step in the bore reflects
    double boreTuning, boreDamping, boreReturn;
    double bellTuning, bellDamping;
    bool   mute;                         // notes §5
} tPzBrassSet;

typedef struct {
    tPzNoise   noise;
    double     hiss;
    double     pressure, breath, lipGain, lip, length;
    tPzTwoPole lips, bore, bell;
    double     back[PZ_BRASS_JOINTS + 1];   // notes §3: coming back at the lips, at each joint and from the bore
    float      line[2][PZ_BRASS_LINE];
    uint32_t   at;
    int        playing;                     // notes §4: the line in use, and how far the change to it has got
    double     change;
} tPzBrass;

void pz_brass_reset(tPzBrass * b, uint32_t seed);
void pz_brass_other_line(tPzBrass * b);     // notes §4: the next length is another partial's
double pz_brass_next(tPzBrass * b, const tPzBrassSet * s);

#endif // __PZ_BRASS_H__
