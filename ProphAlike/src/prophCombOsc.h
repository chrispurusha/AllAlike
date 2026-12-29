/*
 * ProphAlike - the Comb Filter oscillator.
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
// Notes: Docs/code-notes/prophCombOsc.md - "// notes §k" refers there.

#ifndef __PROPH_COMB_OSC_H__
#define __PROPH_COMB_OSC_H__

#include <stdbool.h>
#include <stdint.h>

#include "../../Shared/pzParts.h"

#define PROPH_COMB_LINE    (8192)   // samples, a power of two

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
} tProphCombOscSound;

// notes §2: what the controls and the pitch ask
typedef struct {
    double step;                      // of the input wave's phase, a cycle being 2
    double length;                    // each delay, in samples
    double feedback, gain;
    double waveLevel, noiseLevel;
    double centre, sides;             // the loop low-pass's taps
    double noiseCorner;
    int    inputForm;
} tProphCombOscSet;

// One comb: a line, the last two samples read out of it
typedef struct {
    double last, before;
    float  line[PROPH_COMB_LINE];
} tProphComb;

typedef struct {
    tPzNoise   noise;
    double     noiseLow, phase;
    double     feedback, length;      // as they glide
    tProphComb first, second;
    uint32_t   at;                    // where this sample is written
    bool       started;
} tProphCombOsc;

// increment: the input wave's step a sample, a cycle running -1..1; notes §9: the feedback's two modulators, -1..1
tProphCombOscSet proph_comb_osc_set(const tProphCombOscSound * sound, double increment, double eg, double source);

// notes §1: one sample, -1..1
double proph_comb_osc_next(tProphCombOsc * o, const tProphCombOscSet * s);

// clears the delay lines; the next sample starts the glides at their targets
void proph_comb_osc_reset(tProphCombOsc * o);

// notes §7: runs the comb on the program's rest settings, as if it had been running since the last note
void proph_comb_osc_prime(tProphCombOsc * o, const tProphCombOscSound * sound, double increment, uint32_t * budget);

// voices notes §49: Osc Reset - the input wave's phase to where a primed comb leaves it; the lines ring on
void proph_comb_osc_restart(tProphCombOsc * o, const tProphCombOscSound * sound, double increment);

#endif // __PROPH_COMB_OSC_H__
