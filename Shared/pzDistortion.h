/*
 * ProphAlike and Z1Alike - the program's Distortion.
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
// Notes: Docs/code-notes/pzDistortion.md - "// notes §k" refers there.

#ifndef __PZ_DISTORTION_H__
#define __PZ_DISTORTION_H__

#include <stdbool.h>
#include <stdint.h>
#include "pzFixed.h"

typedef struct {
    double gain, tone, level;   // 0..99
    double balance;             // 0..100
} tPzDistortionSound;

typedef struct {
    tPzGlide gain, balance;
    int32_t  level;
    int32_t  toneGain, toneZero, tonePole; // notes §4
    int32_t  highpassIn, highpassOut;
    int32_t  toneIn, toneOut;
    int32_t  peakIn[2], peakOut[2];
    bool     fresh;                        // nothing has run since the reset
} tPzDistortion;

void pz_distortion_reset(tPzDistortion * d);
void pz_distortion_set(tPzDistortion * d, const tPzDistortionSound * s);
// notes §6: false once the balance has come to rest at 0
bool pz_distortion_sounding(const tPzDistortion * d);
// One 24-bit sample at 48 kHz
int32_t pz_distortion_frame(tPzDistortion * d, int32_t in);

#endif // __PZ_DISTORTION_H__
