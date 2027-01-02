/*
 * Z1Alike - the Pluck oscillator.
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
    bool   pickup;                                 // notes §5b: with the Pickup on, the noise counts for half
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

// notes §2: what the controls and the pitch ask
typedef struct {
    tPzPluckSet string;
    double      up, down;             // notes §17a: the push's slopes a sample; an up of 0 starts it at its top
    bool        held;
    double      touchMix, touchAge;   // notes §15: the Harmonics' second read of the near side, and how much of it
    double      back;                 // notes §17d: the near-end round trip, samples
    double      reflect;              // notes §17b: the push less its near-end reflection, into the string
    double      pole;                 // notes §17e, §17k: the strike's high-pass
} tZ1PluckOscSet;

typedef struct {
    tPzPluck string;
    bool     held;
    double   climb, push;                  // notes §17a
    uint32_t since;                        // samples since the strike
    double   strikeBase;                   // where the push stood at the strike
    double   strikeIn, strikeOut;          // notes §17e
    float    pushAgo[PZ_PLUCK_LINE];
    double   generator;                    // notes §5a: the noise generator's output this sample, as the mixer hears it
    bool     generatorFiltered;            // and whether it is filtered at all (not Thru)
} tZ1PluckOsc;

// the four modulators are -1..1
tZ1PluckOscSet z1_pluck_osc_set(const tZ1PluckOscSound * sound, double increment, int note, double velocity, bool held, double positionMod, double lossMod, double inharmonicityMod, double harmonicsMod, double noiseShare);
double z1_pluck_osc_next(tZ1PluckOsc * o, const tZ1PluckOscSet * s);
void z1_pluck_osc_reset(tZ1PluckOsc * o, uint32_t seed);
void z1_pluck_osc_strike(tZ1PluckOsc * o);   // notes §6: the next sample held is a strike

#endif // __Z1_PLUCK_OSC_H__
