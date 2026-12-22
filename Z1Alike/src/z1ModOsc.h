/*
 * Z1Alike - the MOD oscillator (Ring, Cross, Sync), in the instrument's fixed point and in floating point.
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

// Notes: Docs/code-notes/z1ModOsc.md - "// notes §k" refers there.

#ifndef __Z1_MOD_OSC_H__
#define __Z1_MOD_OSC_H__

#include <stdbool.h>
#include <stdint.h>

#define Z1_MOD_RING_HEADROOM    (4.0) // notes §7: the Ring leaves the oscillator this far down; the voice restores it

// The MOD oscillator's controls, in the panel's units (0..99 unless said)
typedef struct {
    int    type;            // 0 Ring, 1 Cross, 2 Sync
    int    input;           // 0 the other OSC, 1 F.B., 2 Noise, 3 Sub (notes §6)
    int    ringCarrier;     // 0 Sin, 1 Saw, 2 Squ, 3 Tri
    int    crossCarrier;
    double depth;           // Cross Modulation Depth
    int    depthEg;         // a mod source number, 1..6 EG1..A.EG
    double depthEgAmount;   // -99..99
    int    depthSource;
    double depthAmount;
    int    slaveWave;       // 0 Saw, 1 Tri, 2 Squ, 3 Sin
    double syncShape;       // Sync Modulator Shape
    int    ringType;        // notes §7: 0 Type 1, 1 Type 2
    double sawEdge;         // notes §7, §8: Wave Edge, the Ring's and Cross's Saw carrier's
} tZ1ModOscSound;

// notes §2: the words; 1.0 is 2^31
typedef struct {
    int32_t inc;            // the oscillator's step, a cycle being 2^32
    int32_t depth;
    int32_t edge;           // Sync, notes §12: how a cycle's start softens, from the master's last sample
    int32_t fade;           // Sync: and from the slave's phase
    int32_t sawEdge;        // notes §7, §13: the Saw carrier's Edge word
    double  perHz;          // notes §8: the phase step (a cycle being 2) of one hertz
    int     type, input, ringCarrier, crossCarrier, slaveWave, ringType;
} tZ1ModOscWords;

// The other signals MOD reads, -1..1 (notes §4)
typedef struct {
    double osc1;            // the other oscillator's sample
    double osc1Phase;       // and its phase, -1..1 a cycle
    double feedback;
    double noise;
    double sub, subPhase;   // notes §6
} tZ1ModOscInputs;

typedef struct {
    int32_t last, syncPhase, depth, crossPhase, ringPhase;
    double  flast, fsyncPhase, fdepth, fcrossPhase, fringPhase;
    bool    started;
} tZ1ModOsc;

// notes §2: increment is the step a sample with a cycle running -1..1, note its pitch as a MIDI note, masterNote that of what a Sync follows (§12); egValue and
// sourceValue are the depth's modulators, 15-bit signed
tZ1ModOscWords z1_mod_osc_words(const tZ1ModOscSound * sound, double increment, double note, double masterNote, int32_t egValue, int32_t sourceValue);

// notes §1: one sample, -1..1
double z1_mod_osc_fixed(tZ1ModOsc * o, const tZ1ModOscWords * w, const tZ1ModOscInputs * in);
double z1_mod_osc_float(tZ1ModOsc * o, const tZ1ModOscWords * w, const tZ1ModOscInputs * in);

void z1_mod_osc_reset(tZ1ModOsc * o);
void z1_mod_osc_restart(tZ1ModOsc * o);   // voices notes §70: Osc Reset - the phases as a start leaves them; the depth glides on

#endif // __Z1_MOD_OSC_H__
