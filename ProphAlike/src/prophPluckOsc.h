/*
 * ProphAlike - the Pluck oscillator.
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
#include "../../Shared/pzPluck.h"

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

// notes §2: what the controls and the pitch ask of the string, and of the push that plucks it
typedef struct {
    tPzPluckSet string;
    double      up, down;    // notes §4: a sample
    bool        held;
} tProphPluckOscSet;

typedef struct {
    tPzPluck string;
    double   climb, push;
    bool     held;
} tProphPluckOsc;

tProphPluckOscSet proph_pluck_osc_set(const tProphPluckOscSound * sound, double increment, int note, double velocity, bool held, double positionMod, double lossMod, double noiseShare);
double proph_pluck_osc_next(tProphPluckOsc * o, const tProphPluckOscSet * s);

void proph_pluck_osc_reset(tProphPluckOsc * o, uint32_t seed);
void proph_pluck_osc_strike(tProphPluckOsc * o);   // notes §4: a held key plucks it again

#endif // __PROPH_PLUCK_OSC_H__
