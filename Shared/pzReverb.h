/*
 * AllAlike - the reverb ProphAlike and Z1Alike share.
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

// Notes: Docs/code-notes/pzReverb.md - "// notes §k" refers there.

#ifndef __PZ_REVERB_H__
#define __PZ_REVERB_H__

#include <stdint.h>

#define PZ_REVERB_COMBS            (4)
#define PZ_REVERB_PRE_DELAY_MAX    (9600)     // samples: 200 ms

// Line sizes, powers of two past the longest delay each holds
#define PZ_REVERB_PRE_LINE         (16384u)
#define PZ_REVERB_COMB_LINE        (8192u)
#define PZ_REVERB_ALLPASS_LINE     (2048u)

typedef struct {
    double preDelay;     // samples at 48 kHz, 1..PZ_REVERB_PRE_DELAY_MAX
    double time;         // 0..99: the decay, 0.1 s a step from 0.1 s
    double damp;         // 0..99
    double balance;      // 0..100
    double level;        // 0..127
    double pan;          // radians: 0 all right, a quarter circle all left
} tPzReverbSound;

typedef struct {
    float line[PZ_REVERB_ALLPASS_LINE];
} tPzReverbAllpass;

typedef struct {
    float  line[PZ_REVERB_COMB_LINE];
    double feedback, damp;                   // notes §4
    double damped;
} tPzReverbComb;

typedef struct {
    uint32_t         now;                    // the frame count every line is written at
    uint32_t         preDelay;
    double           lastIn, blocked;
    float            preLine[PZ_REVERB_PRE_LINE];
    tPzReverbAllpass spread[2];              // before the combs
    tPzReverbComb    comb[PZ_REVERB_COMBS];
    tPzReverbAllpass side[2];                // after them: left, right
    double           toBalance, balance;     // where a control is going, and where it has got to
    double           toGain[2], gain[2];
} tPzReverb;

void pz_reverb_reset(tPzReverb * r);
void pz_reverb_set(tPzReverb * r, const tPzReverbSound * s);
void pz_reverb_next(tPzReverb * r, double x, double * left, double * right);   // one sample at 48 kHz, -1..1

#endif // __PZ_REVERB_H__
