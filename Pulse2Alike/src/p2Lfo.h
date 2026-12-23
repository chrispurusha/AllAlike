/*
 * Pulse2Alike - the LFOs.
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
// Notes: Docs/code-notes/p2Lfo.md - "// notes §k" refers there.

#ifndef __P2_LFO_H__
#define __P2_LFO_H__

#include <stdint.h>

typedef struct {
    double   phase;      // 0..1: how far it has run since it was last restarted
    double   offset;     // 0..1: where the last note put its start (synced shapes: notes §5)
    double   last;       // the phase last heard, -0.5..0.5, for S&H's draws
    double   held;       // S&H's current value
    uint32_t random;     // the generator's state
    double   from;       // synced shapes: the beat the running cycle is counted from
    double   barFrom;    //   and the last four-beat mark
    int      division;   //   the division playing, -1 for none yet
} tP2Lfo;

typedef enum {
    eP2LfoPhaseFree = 0,       // never reset
    eP2LfoPhaseRandom,         // anywhere, at each note
    eP2LfoPhase0,
    eP2LfoPhase90,
    eP2LfoPhase180,
    eP2LfoPhase270
} tP2LfoPhase;

#define P2_LFO_SYNCED_FROM    (5)   // sSIN on: locked to the tempo

double p2_lfo_hz(double value);
double p2_lfo_beats(double speed);                                                // notes §5: a synced cycle's length in beats
void p2_lfo_restart_sync(tP2Lfo * l);                                             // notes §5: the song has started or jumped
void p2_lfo_note(tP2Lfo * l, tP2LfoPhase phase, double speed, int shape);         // notes §3: a note's start, as the Phase setting says
void p2_lfo2_note(tP2Lfo * l, tP2LfoPhase phase);                                 // LFO 2's own (notes §3)
// One step of dt seconds; shape is the instrument's list (SINE, TRI, SAW, SQR, S&H, then the same five synced to
// the beat). Returns -1..+1.
double p2_lfo_step(tP2Lfo * l, double dt, double speed, int shape, double beats);
double p2_lfo2_step(tP2Lfo * l, double dt, double speed);                         // a triangle from its bottom

#endif // __P2_LFO_H__
