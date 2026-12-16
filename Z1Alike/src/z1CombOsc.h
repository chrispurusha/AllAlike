/*
 * Z1Alike - the Comb Filter oscillator, in the instrument's fixed point and in floating point.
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

// The Comb oscillator's controls, in the panel's units (0..99 unless said)
typedef struct {
    int    inputForm;    // 0 Saw, 1 Square, 2 Triangle
    double noiseLevel;
    double inputLevel;
    double inputGain;
    double feedback;
    double loopLpf;
    int    feedbackEg;          // notes §9: 0..5 EG1..EG4, P.EG, A.EG
    double feedbackEgAmount;    // -99..99
    int    feedbackSource;      // 0..111, the Prophecy's mod sources (0 Off)
    double feedbackAmount;      // -99..99
} tZ1CombOscSound;

// notes §2: the words the controls and the pitch set; 1.0 is 2^31
typedef struct {
    int32_t inc;          // the input wave's step a sample, a cycle being 2^32
    int32_t length;       // the delay, in samples x 2^16
    int32_t feedback;
    int32_t gain;
    int32_t inputLevel;
    int32_t noiseLevel;
    int32_t lpfOuter;     // the loop low-pass's taps: outer pair, centre
    int32_t lpfCentre;
    int32_t noiseLpf;     // the noise's one-pole, following the note
    int     inputForm;
} tZ1CombOscWords;

// One oscillator's running state, for both arithmetics (notes §1)
typedef struct {
    int32_t  lcg, noise, feedback, length, phase;
    int32_t  allpassA[2], allpassB[2];   // the last two outputs of each comb's interpolator
    int32_t  lineA[Z1_COMB_LINE], lineB[Z1_COMB_LINE];
    double   fnoise, ffeedback, flength, fphase;
    double   fallpassA[2], fallpassB[2];
    float    flineA[Z1_COMB_LINE], flineB[Z1_COMB_LINE];
    uint32_t at;                         // where this sample is written; a read d back is at + d
    bool     started;
} tZ1CombOsc;

// notes §2: increment is the input wave's step a sample with a cycle running -1..1; notes §9: the feedback's two
// modulators, each a 15-bit signed value (32767 is full)
tZ1CombOscWords z1_comb_osc_words(const tZ1CombOscSound * sound, double increment, int32_t egValue, int32_t sourceValue);

// notes §1: one sample, -1..1, in the instrument's arithmetic or in floating point
double z1_comb_osc_fixed(tZ1CombOsc * o, const tZ1CombOscWords * w);
double z1_comb_osc_float(tZ1CombOsc * o, const tZ1CombOscWords * w);

// clears the delay lines; the next sample starts the glides at their targets
void z1_comb_osc_reset(tZ1CombOsc * o);

// notes §7: run the comb on the program's rest words, as the instrument's runs between notes
void z1_comb_osc_prime(tZ1CombOsc * o, const tZ1CombOscSound * sound, double increment, bool fixedPoint);

#endif // __Z1_COMB_OSC_H__
