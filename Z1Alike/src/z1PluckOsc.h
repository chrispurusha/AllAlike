/*
 * Z1Alike - the Pluck oscillator, in the instrument's fixed point and in floating point.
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

// Notes: Docs/code-notes/z1PluckOsc.md - "// notes §k" refers there.

#ifndef __Z1_PLUCK_OSC_H__
#define __Z1_PLUCK_OSC_H__

#include <stdbool.h>
#include <stdint.h>

#define Z1_PLUCK_HEADROOM    (4.0)  // notes §17b: the voice's word this far above the Pluck's output
#define Z1_PLUCK_LINE        (8192) // notes §1: each of the string's two lines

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
    int    inharmonicitySource;                    // notes §18
    double inharmonicityAmount;
    double harmonicsPosition;                      // notes §15: 0..99, 99 off
    int    harmonicsSource;
    double harmonicsAmount;                        // -99..99, its sign no matter
    double decay, decayTrack, release, releaseTrack;
} tZ1PluckOscSound;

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
    double  touchMix, touchAge;    // notes §15: the Harmonics' second read of line A, and how much of it
    double  back;                  // notes §17d: the near-end round trip, samples
    double  reflect;               // notes §17b: the push less its near-end reflection, into the string
    double  pole;                  // notes §17e, §17k: the strike's high-pass, slower with line B's end the nearer
} tZ1PluckOscWords;

typedef struct {
    int32_t  lcg, noise;
    int32_t  c[256];                      // the program's own words, by their addresses (notes §1)
    int32_t  d[256];                      // its data words, 24-bit, moving one place a sample
    int32_t  line[2][Z1_PLUCK_LINE];
    double   f[256], fd[256], fnoise;
    float    fline[2][Z1_PLUCK_LINE];
    uint32_t at, base;
    int32_t  strikeBase;                   // notes §17a: where the push stood at the strike
    double   fstrikeBase;
    uint32_t since, fsince;                // samples since the strike
    int64_t  strikeIn, strikeOut;          // notes §17e: the strike's high-pass
    double   fstrikeIn, fstrikeOut;
    int32_t  pushAgo[Z1_PLUCK_LINE];
    float    fpushAgo[Z1_PLUCK_LINE];
    double   generator;                    // notes §5a: the noise generator's output this sample, as the mixer hears it
    bool     generatorFiltered;            // and whether its High or Band Pass feeds the string
    bool     started;
} tZ1PluckOsc;

tZ1PluckOscWords z1_pluck_osc_words(const tZ1PluckOscSound * sound, double increment, int note, double velocity, bool held, int32_t positionMod, int32_t lossMod, int32_t inharmonicityMod, int32_t harmonicsMod, int32_t noiseLpf);

double z1_pluck_osc_fixed(tZ1PluckOsc * o, const tZ1PluckOscWords * w);
double z1_pluck_osc_float(tZ1PluckOsc * o, const tZ1PluckOscWords * w);

void z1_pluck_osc_reset(tZ1PluckOsc * o);
void z1_pluck_osc_strike(tZ1PluckOsc * o);   // notes §6: the next gate is a rise

#endif // __Z1_PLUCK_OSC_H__
