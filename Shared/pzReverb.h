/*
 * ProphAlike and Z1Alike - the program's Reverb.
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
#include "pzFixed.h"

#define PZ_REVERB_COMBS            (4)
#define PZ_REVERB_PRE_DELAY_MAX    (9600u)   // samples: 200 ms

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
    int32_t line[PZ_REVERB_ALLPASS_LINE];
} tPzReverbAllpass;

typedef struct {
    int32_t line[PZ_REVERB_COMB_LINE];
    int32_t feedback;
    int32_t dampIn, dampKeep;   // notes §6: the damping lowpass, 1 - d and d
    int32_t damped;             // its last output
    int32_t residue;            // notes §2: what the line's 16 bits left over
} tPzReverbComb;

typedef struct {
    uint32_t         now;       // the frame count every line is written at
    uint32_t         preDelay;
    int32_t          inputLast, blocked;
    int32_t          preResidue;
    int32_t          preLine[PZ_REVERB_PRE_LINE];
    tPzReverbAllpass input[2];
    tPzReverbComb    comb[PZ_REVERB_COMBS];
    tPzReverbAllpass output[2]; // left, right
    tPzGlide         balance;
    tPzGlide         pan[2];
} tPzReverb;

void pz_reverb_reset(tPzReverb * r);
void pz_reverb_set(tPzReverb * r, const tPzReverbSound * s);
// One 24-bit sample at 48 kHz, to left and right
void pz_reverb_frame(tPzReverb * r, int32_t in, int32_t * left, int32_t * right);

#endif // __PZ_REVERB_H__
