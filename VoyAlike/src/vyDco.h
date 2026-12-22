/*
 * VoyAlike - the digitally controlled oscillator.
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
// Notes: Docs/code-notes/vyDco.md - "// notes §k" refers there.

#ifndef __P2_DCO_H__
#define __P2_DCO_H__

#include <stdbool.h>
#include <stdint.h>

#include "vyVco.h"

#define VY_DCO_CLOCK_HZ          (12000000.0)
#define VY_PITCH_PER_SEMITONE    (256)
#define VY_PITCH_MIDI_ZERO       (36 * VY_PITCH_PER_SEMITONE)   // notes §1
#define VY_PITCH_MAX             (196 * VY_PITCH_PER_SEMITONE)
#define VY_WIDTH_MAX             (0x7E00)
#define VY_WIDTH_SQUARE          (0x8000)   // notes §4: osc 3's SQR, an exact half cycle

typedef enum {
    eVyShapePulse = 0,
    eVyShapeSaw,
    eVyShapeTriangle,
    eVyShapeApw,         // notes §7: the width alternates w, 1 - w each cycle
    eVyShapeCount
} tVyShape;

typedef struct {
    double      phase;         // 0..1, wrapping at the main edge
    double      increment;     // cycles per sample
    double      pulseFraction; // of the cycle, ending at the main edge
    int         cycle;         // counts main edges, for APW
    bool        syncHold;      // notes §8: synced - after one cycle, hold until the master restarts it
    bool        held;
    bool        wrapped;       // the last vy_dco_next() crossed the main edge
    tVyShape    shape;
    double      readOffset;    // notes §10: where the wave is read against the cycle's timing (synced osc 2)
    double      edgeCoef;      // notes §11: a pulse's edges, softer than the saw's
    double      edgeState;
    bool        anomalies;     // notes §12: set by the caller - the toggle flip below is one of the instrument's quirks
    bool        longPeriod;    // notes §12: the period is over the timer's reach, counted out in steps
    bool        flipped;       // notes §12: the pulse came up complemented on leaving the long-period range
    uint32_t    flipSeed;
    bool        voyager;       // notes §13: the Voyager's Wave from vyVco, in place of the shape
    tVyVcoShape vco;           // the cycle, from the Wave
    double      lastOut;       // the last sample given
    bool        syncNext;      // notes §16: a master's edge comes before the next sample but one
    bool        syncJust;      // and came just before this one
    double      syncSince;     // samples from it to the sample after it, 0-1
    double      syncTail;
} tVyDco;

int32_t vy_pitch_from_midi_note(double note);
uint32_t vy_dco_period_ticks(int32_t pitch);
double vy_dco_pulse_fraction(int32_t width);   // notes §4: of the cycle the pulse is high

void vy_dco_set(tVyDco * dco, int32_t pitch, int32_t width, tVyShape shape, double sampleRate);
float vy_dco_next(tVyDco * dco);
void vy_dco_restart(tVyDco * dco);                    // the master's edge: start a new cycle now
void vy_dco_sync(tVyDco * dco, double since);         // notes §16: before vy_dco_next(), the Voyager's 1-2 Sync
void vy_dco_reset(tVyDco * dco, double phase);        // notes §15: a new note's start, every cycle's state with it
float vy_dco_gate(const tVyDco * dco, bool halfRate); // notes §9: a 50 % square on its edges, now

#endif // __P2_DCO_H__
