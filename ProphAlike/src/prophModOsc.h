/*
 * ProphAlike - the MOD oscillator (Ring, Cross, Sync), in the instrument's fixed point and in floating point.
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
#include <stdint.h>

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

// notes §2: the words; 1.0 is 2^31
typedef struct {
    int32_t inc;            // the oscillator's step, a cycle being 2^32
    int32_t depth;
    int32_t edge;           // Sync: how the reset softens, from the master's last sample
    int32_t fade;           // Sync: and from the slave's phase
    int     type, input, ringCarrier, crossCarrier, slaveWave;
} tProphModOscWords;

// The other signals MOD reads, -1..1 (notes §4)
typedef struct {
    double osc1;            // OSC 1's sample
    double osc1Phase;       // OSC 1's phase, -1..1 a cycle
    double feedback;
    double noise;
} tProphModOscInputs;

typedef struct {
    int32_t last, syncPhase, depth, crossPhase, ringPhase;
    double  flast, fsyncPhase, fdepth, fcrossPhase, fringPhase;
    bool    started;
} tProphModOsc;

// notes §2: increment is the step a sample with a cycle running -1..1, note its pitch as a MIDI note; egValue and
// sourceValue are the depth's modulators, 15-bit signed
tProphModOscWords proph_mod_osc_words(const tProphModOscSound * sound, double increment, double note, int32_t egValue, int32_t sourceValue);

// notes §1: one sample, -1..1
double proph_mod_osc_fixed(tProphModOsc * o, const tProphModOscWords * w, const tProphModOscInputs * in);
double proph_mod_osc_float(tProphModOsc * o, const tProphModOscWords * w, const tProphModOscInputs * in);

void proph_mod_osc_reset(tProphModOsc * o);

// voices notes §49: Osc Reset - the phases and Sync's last master sample back to a note's start; the depth glides on
void proph_mod_osc_restart(tProphModOsc * o);

#endif // __PROPH_MOD_OSC_H__
