/*
 * Z1Alike - the Pluck oscillator, in fixed point and in floating point.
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
#include "../../Shared/pzPluck.h"

#define Z1_PLUCK_HEADROOM    (4.0)  // notes §17b: the voice's word this far above the Pluck's output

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

// notes §2: what the controls and the pitch set
typedef struct {
    tPzPluckWords string;
    double        touchMix, touchAge; // notes §15: the Harmonics' second read of line A, and how much of it
    double        back;               // notes §17d: the near-end round trip, samples
    double        reflect;            // notes §17b: the push less its near-end reflection, into the string
    double        pole;               // notes §17e, §17k: the strike's high-pass, slower with line B's end the nearer
} tZ1PluckOscWords;

typedef struct {
    tPzPluck string;
    uint32_t since, sinceFloat;            // samples since the strike
    int32_t  strikeBase;                   // notes §17a: where the push stood at the strike
    double   strikeBaseFloat;
    int64_t  strikeIn, strikeOut;          // notes §17e: the strike's high-pass
    double   strikeInFloat, strikeOutFloat;
    int32_t  pushAgo[PZ_PLUCK_LINE];
    float    pushAgoFloat[PZ_PLUCK_LINE];
    double   generator;                    // notes §5a: the noise generator's output this sample, as the mixer hears it
    bool     generatorFiltered;            // and whether it is filtered at all (not Thru)
} tZ1PluckOsc;

tZ1PluckOscWords z1_pluck_osc_words(const tZ1PluckOscSound * sound, double increment, int note, double velocity, bool held, int32_t positionMod, int32_t lossMod, int32_t inharmonicityMod, int32_t harmonicsMod, int32_t noiseLpf);

double z1_pluck_osc_fixed(tZ1PluckOsc * o, const tZ1PluckOscWords * w);
double z1_pluck_osc_float(tZ1PluckOsc * o, const tZ1PluckOscWords * w);

void z1_pluck_osc_init(tZ1PluckOsc * o);     // of zeroed memory
void z1_pluck_osc_reset(tZ1PluckOsc * o);
void z1_pluck_osc_strike(tZ1PluckOsc * o);   // notes §6: the next gate is a rise

#endif // __Z1_PLUCK_OSC_H__
