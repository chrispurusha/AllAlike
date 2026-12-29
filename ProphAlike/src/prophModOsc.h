/*
 * ProphAlike - the MOD oscillator (ring, cross and sync modulation).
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
// Notes: Docs/code-notes/prophModOsc.md - "// notes §k" refers there.

#ifndef __PROPH_MOD_OSC_H__
#define __PROPH_MOD_OSC_H__

#include <stdbool.h>

// The MOD oscillator's controls, in the panel's units (0..99 unless said)
typedef struct {
    int    type;            // 0 Ring, 1 Cross, 2 Sync
    int    input;           // 0 OSC1, 1 F.B., 2 Noise
    int    ringCarrier;     // 0 Sin, 1 Saw, 2 Squ
    int    crossCarrier;
    double depth;           // Cross Modulation Depth
    int    depthEg;         // a mod source number, 1..6 EG1..A.EG
    double depthEgAmount;   // -99..99
    int    depthSource;
    double depthAmount;
    int    slaveWave;       // 0 Saw, 1 Tri
    double syncShape;       // Sync Modulator Shape
} tProphModOscSound;

// notes §2: what the controls and the pitch ask
typedef struct {
    double step;            // of the phase, a cycle being 2
    double depth;           // Cross
    double onset, ending;   // Sync: how sharply the slave's cycle starts and ends
    int    type, input, ringCarrier, crossCarrier, slaveWave;
} tProphModOscSet;

// The other signals MOD reads, -1..1 (notes §4)
typedef struct {
    double osc1;            // OSC 1's sample
    double osc1Phase;       // OSC 1's phase, -1..1 a cycle
    double feedback;
    double noise;
} tProphModOscInputs;

typedef struct {
    double phase;           // the carrier's, or the slave's
    double depth;           // as it glides
    double master;          // Sync: the last sample it followed
    bool   started;
} tProphModOsc;

// increment: the step a sample, a cycle running -1..1; note: its pitch as a MIDI note; eg and source: the depth's
// modulators, -1..1
tProphModOscSet proph_mod_osc_set(const tProphModOscSound * sound, double increment, double note, double eg, double source);

// notes §1: one sample, -1..1
double proph_mod_osc_next(tProphModOsc * o, const tProphModOscSet * s, const tProphModOscInputs * in);

void proph_mod_osc_reset(tProphModOsc * o);

// voices notes §49: Osc Reset - the phase and what Sync followed back to a note's start; the depth glides on
void proph_mod_osc_restart(tProphModOsc * o);

#endif // __PROPH_MOD_OSC_H__
