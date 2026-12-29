/*
 * ProphAlike - the Brass oscillator: the shared brass model (Shared/pzBrass), set from the panel's controls and the pitch.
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

// Notes: Docs/code-notes/prophBrassOsc.md - "// notes §k" refers there.

#ifndef __PROPH_BRASS_OSC_H__
#define __PROPH_BRASS_OSC_H__

#include <stdbool.h>
#include <stdint.h>
#include "../../Shared/pzBrass.h"

#define PROPH_BRASS_TYPES    (4)

// The Brass oscillator's controls, in the panel's units
typedef struct {
    int    instrumentType;                      // 0..3
    int    pressureEg;                          // notes §4: a mod source number, 0 Off, 1..4 EG1..EG4, 5 Pitch EG
    double pressureEgAmount;                    // -99..99
    int    pressureEgModSource;
    double pressureEgModAmount;                 // -99..99
    int    pressureLfo;                         // 0..3, LFO1..LFO4
    double pressureLfoAmount;                   // -99..99
    int    pressureSource;
    double pressureAmount;                      // -99..99
    double lip;                                 // 0..99
    int    lipSource;
    double lipAmount;                           // -99..99
    int    bellType;                            // 0 open, 1 mute
    double bellTone, bellResonance, noiseLevel; // 0..99
} tProphBrassOscSound;

// notes §4: the modulators, each -1..1
typedef struct {
    double pressureEg, pressureEgMod, pressureLfo, pressureSource, lipSource;
    double smooth;    // notes §7: Smooth Bending, semitones
} tProphBrassOscMods;

typedef tPzBrassSet tProphBrassOscSet;   // notes §2

typedef struct {
    tPzBrass model;
    double   periods;  // notes §3: of the note, that the bore holds; chosen as the note starts
    bool     primed;   // notes §6: has the rest state, or a note's
} tProphBrassOsc;

// notes §2: increment is the note's step a sample, a cycle running -1..1, with its modulation; held is the same without the
// bender or any modulation, which reach only the filters (notes §7). noiseShare is the mixer's Noise low-pass
tProphBrassOscSet proph_brass_osc_set(const tProphBrassOsc * o, const tProphBrassOscSound * sound, double increment, double held, const tProphBrassOscMods * mods, double noiseShare);

static inline double proph_brass_osc_next(tProphBrassOsc * o, const tProphBrassOscSet * s) {
    return pz_brass_next(&o->model, s);
}

void proph_brass_osc_start(tProphBrassOsc * o, const tProphBrassOscSound * sound, double increment);   // notes §3: a note starts
void proph_brass_osc_reset(tProphBrassOsc * o, uint32_t seed);

// notes §6: the bore as a program load leaves it, one for every voice, worked out a slice at a time
typedef struct {
    tProphBrassOsc    osc;
    tProphBrassOscSet set;
    uint32_t          left;    // frames still to run; 0 with ready set when it can be copied
    bool              ready;
} tProphBrassRest;

// restEg is the Pressure EG where it rests, 0..1; starts again if the settings have changed
void proph_brass_rest_set(tProphBrassRest * r, const tProphBrassOscSound * sound, double increment, double restEg);
void proph_brass_rest_run(tProphBrassRest * r, uint32_t frames);
void proph_brass_osc_prime(tProphBrassOsc * o, const tProphBrassRest * r);

#endif // __PROPH_BRASS_OSC_H__
