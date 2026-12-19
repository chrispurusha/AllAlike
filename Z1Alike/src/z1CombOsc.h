/*
 * Z1Alike - the Comb Filter oscillator, in fixed point and in floating point.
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

#define Z1_COMB_LINE    (8192)   // notes §1: each delay line's words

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

// notes §9: the modulators' values, each 15-bit signed (32767 full)
typedef struct {
    int32_t level, feedback[2], highDamp;
} tZ1CombOscMods;

// notes §2: the words the controls and the pitch set; 1.0 is 2^31
typedef struct {
    int32_t inc;          // the note's step a sample, a cycle being 2^32 (the phase another oscillator may follow)
    int32_t length;       // the delay, in samples x 2^16
    int32_t feedback;
    int32_t gain;
    int32_t waveLevel;
    int32_t noiseLevel;
    int32_t lpfOuter;     // the loop low-pass's taps: outer pair, centre
    int32_t lpfCentre;
    int32_t kick;         // notes §13: the Pulse Noise's or the Impulse's height, its length in samples, and the span its shape is drawn over
    int32_t kickLength;
    double  kickSpan;
    int     input;
} tZ1CombOscWords;

// notes §11: what the input can take, -1..1
typedef struct {
    double other, sub, filtered;
    double noise;   // notes §12: the voice's Noise Generator, after its filter
} tZ1CombOscInputs;

// One oscillator's running state, for both arithmetics (notes §1)
typedef struct {
    int32_t  lcg, feedback, length, phase, kickLeft;
    int32_t  allpassA[2], allpassB[2];   // the last two outputs of each comb's interpolator
    int32_t  lineA[Z1_COMB_LINE], lineB[Z1_COMB_LINE];
    double   ffeedback, flength, fphase;
    double   fallpassA[2], fallpassB[2];
    float    flineA[Z1_COMB_LINE], flineB[Z1_COMB_LINE];
    uint32_t at;                         // where this sample is written; a read d back is at + d
    bool     started, armed;
} tZ1CombOsc;

// notes §2: increment is the note's step a sample with a cycle running -1..1
tZ1CombOscWords z1_comb_osc_words(const tZ1CombOscSound * sound, double increment, double rate, const tZ1CombOscMods * mods);

// notes §1: one sample, -1..1, in fixed point or in floating point
double z1_comb_osc_fixed(tZ1CombOsc * o, const tZ1CombOscWords * w, const tZ1CombOscInputs * in);
double z1_comb_osc_float(tZ1CombOsc * o, const tZ1CombOscWords * w, const tZ1CombOscInputs * in);

// clears the delay lines; the next sample starts the glides at their targets and fires a Pulse Noise or an Impulse
void z1_comb_osc_reset(tZ1CombOsc * o);

// notes §13: a note starts - the next sample fires a Pulse Noise or an Impulse
void z1_comb_osc_trigger(tZ1CombOsc * o);

#endif // __Z1_COMB_OSC_H__
