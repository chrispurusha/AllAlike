/*
 * Pulse2Alike - the digitally controlled oscillator.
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
// Notes: Docs/code-notes/p2Dco.md - "// notes §k" refers there.

#ifndef __P2_DCO_H__
#define __P2_DCO_H__

#include <stdbool.h>
#include <stdint.h>

#include "../../Shared/pvDco.h"

#define P2_PITCH_MIDI_ZERO    (36 * PV_PITCH_PER_SEMITONE)      // notes §1

typedef enum {
    eP2ShapePulse = 0,
    eP2ShapeSaw,
    eP2ShapeTriangle,
    eP2ShapeApw,         // notes §7: the width alternates w, 1 - w each cycle
    eP2ShapeCount
} tP2Shape;

typedef struct {
    double   phase;            // 0..1, wrapping at the main edge
    double   increment;        // cycles per sample
    double   pulseFraction;    // of the cycle, ending at the main edge
    int      cycle;            // counts main edges, for APW
    bool     syncHold;         // notes §8: synced - after one cycle, hold until the master restarts it
    bool     held;
    bool     wrapped;          // the last p2_dco_next() crossed the main edge
    tP2Shape shape;
    double   readOffset;       // notes §10: where the wave is read against the cycle's timing (synced osc 2)
    double   edgeCoef;         // notes §11: a pulse's edges, softer than the saw's
    double   edgeState;
    bool     anomalies;        // notes §12: set by the caller - the toggle flip below is one of the instrument's quirks
    bool     longPeriod;       // notes §12: the period is over the timer's reach, counted out in steps
    bool     flipped;          // notes §12: the pulse came up complemented on leaving the long-period range
    uint32_t flipSeed;
} tP2Dco;

int32_t p2_pitch_from_midi_note(double note);

void p2_dco_set(tP2Dco * dco, int32_t pitch, int32_t width, tP2Shape shape, double sampleRate);
float p2_dco_next(tP2Dco * dco);
void p2_dco_restart(tP2Dco * dco);                    // the master's edge: start a new cycle now
void p2_dco_reset(tP2Dco * dco, double phase);        // notes §13: a new note's start, every cycle's state with it
float p2_dco_gate(const tP2Dco * dco, bool halfRate); // notes §9: a 50 % square on its edges, now

#endif // __P2_DCO_H__
