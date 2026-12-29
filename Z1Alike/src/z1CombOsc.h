/*
 * Z1Alike - the Comb Filter oscillator.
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

// Notes: Docs/code-notes/z1CombOsc.md - "// notes §k" refers there.

#ifndef __Z1_COMB_OSC_H__
#define __Z1_COMB_OSC_H__

#include <stdbool.h>
#include <stdint.h>

#define Z1_COMB_LINE    (8192)   // notes §1: each delay line's samples

// The Comb oscillator's controls, in the Z1's units (0..99 unless said)
typedef struct {
    int    input;            // notes §11: 0 OSC (the other oscillator), 1 Sub, 2 Filter 1, 3 Filter 2, each with the noise; 4 Pulse Noise, 5 Impulse
    double waveLevel;
    double noiseLevel;
    double width;
    int    levelSource;      // the voice's mod source numbers (0 none)
    double levelAmount;      // -99..99
    double feedback;
    int    feedbackSource[2];
    double feedbackAmount[2];
    double highDamp;
    int    highDampSource;
    double highDampAmount;
} tZ1CombOscSound;

// notes §9: the modulators' values, -1..1
typedef struct {
    double level, feedback[2], highDamp;
} tZ1CombOscMods;

// notes §2: what the controls and the pitch ask
typedef struct {
    double step;                  // of a cycle a sample, which another oscillator may follow
    double length;                // each delay, in samples
    double feedback, gain;
    double waveLevel, noiseLevel;
    double centre, sides;         // the loop low-pass's taps
    double kick;                  // notes §13: the Pulse Noise's or the Impulse's height, and the samples its shape is drawn over
    double kickSpan;
    int    input;
} tZ1CombOscSet;

// notes §11: what the input can take, -1..1
typedef struct {
    double other, sub, filtered;
    double noise;   // notes §12: the voice's Noise Generator, after its filter
} tZ1CombOscInputs;

// One comb: a line, and the last two samples read out of it
typedef struct {
    double last, before;
    float  line[Z1_COMB_LINE];
} tZ1Comb;

typedef struct {
    double   phase;
    double   feedback, length;    // as they glide
    int32_t  kickLeft;
    tZ1Comb  first, second;
    uint32_t at;                  // where this sample is written
    bool     started, armed;
} tZ1CombOsc;

// notes §2: increment is the note's step a sample with a cycle running -1..1
tZ1CombOscSet z1_comb_osc_set(const tZ1CombOscSound * sound, double increment, double rate, const tZ1CombOscMods * mods);
double z1_comb_osc_next(tZ1CombOsc * o, const tZ1CombOscSet * s, const tZ1CombOscInputs * in); // notes §1: one sample
void z1_comb_osc_reset(tZ1CombOsc * o);                                                        // an empty line; the glides start at their targets
void z1_comb_osc_trigger(tZ1CombOsc * o);                                                      // notes §13: a note starts, and the next sample fires its kick

#endif // __Z1_COMB_OSC_H__
