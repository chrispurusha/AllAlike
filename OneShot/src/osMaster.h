/*
 * OneShot - a one-sample player, as a VST3 and Audio Unit instrument.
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
// Notes: Docs/code-notes/osMaster.md - "// notes §k" refers there.

#ifndef __OS_MASTER_H__
#define __OS_MASTER_H__

#include <stdbool.h>
#include <stdint.h>

// The Global tab: what acts on every layer together, in this order
typedef struct {
    double punch;      // notes §2: -1..1, the first 18 ms after a note
    double clip;       // notes §3: 0..6, the ceiling 1 - clip/8; 0 is off
    double shelfDb;    // notes §4: at 2 kHz
    double eqDb;       // notes §4: a bell two octaves wide
    double eqHz;
    double level;      // linear
} tOsMaster;

typedef struct {
    double x1, x2, y1, y2;
} tOsBiquadState;

typedef struct {
    double b0, b1, b2, a1, a2;
} tOsBiquad;

typedef struct {
    tOsBiquad      shelf, bell;
    tOsBiquadState shelfState[2], bellState[2];
    double         shelfDb, eqDb, eqHz, rate;   // what the filters were worked out for
    int64_t        punchFrame;                  // frames since the last note; -1 before any
} tOsMasterState;

void os_master_reset(tOsMasterState * s);
void os_master_trigger(tOsMasterState * s);   // a note began
void os_master_process(tOsMasterState * s, const tOsMaster * m, double rate, float * left, float * right, uint32_t frames);
bool os_master_is_neutral(const tOsMaster * m);

#endif // __OS_MASTER_H__
