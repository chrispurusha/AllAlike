/*
 * AllAlike - the distortion ProphAlike and Z1Alike share.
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

typedef struct {
    double gain, tone, level;   // 0..99
    double balance;             // 0..100
} tPzDistortionSound;

typedef struct {
    double toDrive, drive;      // where a control is going, and where it has got to
    double toBalance, balance;
    double level;
    double shelfIn, shelfPast, shelfKeep;        // notes §4
    double peakNow, peakMid, peakPast, peakKeep; // notes §5
    double lastIn, blocked;
    double shelfLast, shelved;
    double peakIn[2], peakOut[2];
    bool   fresh;                           // nothing has run since the reset
} tPzDistortion;

void pz_distortion_reset(tPzDistortion * d);
void pz_distortion_set(tPzDistortion * d, const tPzDistortionSound * s);
bool pz_distortion_sounding(const tPzDistortion * d);    // notes §6: false once the balance has come to rest at 0
double pz_distortion_next(tPzDistortion * d, double x);  // one sample at 48 kHz, -1..1

#endif // __PZ_DISTORTION_H__
