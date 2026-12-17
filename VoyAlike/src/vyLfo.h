/*
 * VoyAlike - the LFOs.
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
// Notes: Docs/code-notes/vyLfo.md - "// notes §k" refers there.

#ifndef __P2_LFO_H__
#define __P2_LFO_H__

#include <stdint.h>

typedef struct {
    double   phase;      // 0..1
    double   held;       // S&H's current value
    uint32_t random;     // xorshift state
} tVyLfo;

typedef enum {
    eVyLfoPhaseFree = 0,       // never reset
    eVyLfoPhaseRandom,         // anywhere, at each note
    eVyLfoPhase0,
    eVyLfoPhase90,
    eVyLfoPhase180,
    eVyLfoPhase270
} tVyLfoPhase;

double vy_lfo_hz(double speed);
void vy_lfo_note(tVyLfo * l, tVyLfoPhase phase);     // notes §3: a note's start, as the Phase setting says
// One step of dt seconds; shape is the instrument's list (SINE, TRI, SAW, SQR, S&H, then the slow five).
// Returns -1..+1.
double vy_lfo_step(tVyLfo * l, double dt, double speed, int shape);

#endif // __P2_LFO_H__
