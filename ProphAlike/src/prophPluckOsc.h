/*
 * ProphAlike - the Pluck oscillator, in the instrument's fixed point and in floating point.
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

// Notes: Docs/code-notes/prophPluckOsc.md - "// notes §k" refers there.

#ifndef __PROPH_PLUCK_OSC_H__
#define __PROPH_PLUCK_OSC_H__

#include <stdbool.h>
#include <stdint.h>

#define PROPH_PLUCK_LINE    (8192)   // notes §1: each of the string's two lines

// The Pluck oscillator's controls, in the panel's units
typedef struct {
    double attackLevel, attackLevelVelocity;       // 0..99, -99..99
    double noiseLevel, noiseLevelVelocity;
    int    noiseFilterType;                        // 0 LPF, 1 HPF, 2 BPF
    double noiseFc, noiseFcVelocity, noiseResonance;
    double curveUp, curveUpVelocity, curveDown, curveDownVelocity;
    double edge;
    double position, positionVelocity;
    int    positionSource;
    double positionAmount;
    double loss, lossTrack;
    int    lossSource;
    double lossAmount;
    double inharmonicity, inharmonicityTrack;
    double decay, decayTrack, release, releaseTrack;
} tProphPluckOscSound;

// notes §2: the words the host sets; 1.0 is 2^31, the lengths in samples x 65536
typedef struct {
    int32_t lengthA, lengthB;      // C0, C4
    int32_t gain;                  // C8: the loop's gain, negative; Decay while held, Release after
    int32_t dispersion;            // CB: the inharmonicity allpasses' coefficient
    int32_t loss;                  // E9: the loss low-pass
    int32_t noiseLevel, level;     // D7, D8
    int32_t noiseIn, pick;         // D9, DA: the noise's gain into its filter, which output it takes
    int32_t fc, damping;           // DE, DF
    int32_t up, down, edge;        // E1, E5, E6: the attack pulse
    int32_t gate;                  // E0: a rise starts the pulse
    int32_t noiseLpf;              // the mixer noise's one-pole, which the attack noise is taken from
} tProphPluckOscWords;

typedef struct {
    int32_t  lcg, noise;
    int32_t  c[256];                      // the program's own words, by their addresses (notes §1)
    int32_t  d[256];                      // its data words, 24-bit, moving one place a sample
    int32_t  line[2][PROPH_PLUCK_LINE];
    double   f[256], fd[256], fnoise;
    float    fline[2][PROPH_PLUCK_LINE];
    uint32_t at, base;
    bool     started;
} tProphPluckOsc;

tProphPluckOscWords proph_pluck_osc_words(const tProphPluckOscSound * sound, double increment, int note, double velocity, bool held, int32_t positionMod, int32_t lossMod, int32_t noiseLpf);

double proph_pluck_osc_fixed(tProphPluckOsc * o, const tProphPluckOscWords * w);
double proph_pluck_osc_float(tProphPluckOsc * o, const tProphPluckOscWords * w);

void proph_pluck_osc_reset(tProphPluckOsc * o);
void proph_pluck_osc_strike(tProphPluckOsc * o);   // notes §6: the next gate is a rise

#endif // __PROPH_PLUCK_OSC_H__
