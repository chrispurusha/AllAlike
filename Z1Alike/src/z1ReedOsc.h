/*
 * Z1Alike - the Reed oscillator.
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

// Notes: Docs/code-notes/z1ReedOsc.md - "// notes §k" refers there.

#ifndef __Z1_REED_OSC_H__
#define __Z1_REED_OSC_H__

#include <stdbool.h>
#include <stdint.h>
#include "../../Shared/pzReed.h"

#define Z1_REED_LINE     (16384) // notes §1: each of the bore's two sections, in samples
#define Z1_REED_TYPES    (17)    // notes §10: the Z1's instrument types

// The Reed oscillator's controls, in the panel's units
typedef struct {
    int    instrumentType;      // 0..16
    int    pressureEg;          // a mod source number, 0 Off, 1..4 EG1..EG4, 5 Pitch EG
    double pressureEgAmount;    // 0..99
    int    pressureEgModSource; // 0..111, a mod source
    double pressureEgModAmount; // -99..99
    int    pressureLfo;         // a mod source number
    double pressureLfoAmount;   // -99..99
    int    pressureSource;
    double pressureAmount;      // -99..99
    int    pressureSource2;     // the Z1's Pressure Mod2
    double pressureAmount2;
    int    reedSource;
    double reedAmount;          // -99..99
    double noiseLevel;          // 0..99, breath noise into the pressure
} tZ1ReedOscSound;

// notes §3: the modulators, -1..1
typedef struct {
    double pressureEg, pressureEgMod, pressureLfo, pressureSource, reedSource;
    double smooth;            // notes §8: Smooth Bending, semitones
    double pressureSource2;
} tZ1ReedOscMods;

// notes §2: what the controls and the pitch ask
typedef struct {
    tPzReedSet model;
    double     length[2];     // the two sections, in samples
    double     gain;          // notes §10: the level at the output
} tZ1ReedOscSet;

typedef struct {
    tPzReed  model;
    double   hole, bell;                       // notes §1: the two waves coming back to the junction
    float    line[2][Z1_REED_LINE];            // to the hole, and on to the bell
    uint32_t at;
} tZ1ReedOsc;

// notes §2: increment is the note's step a sample with a cycle running -1..1, held as the note starts (notes §5);
// moving is the same with the pitch's modulation, which reaches only the reed's own pitch
// noiseShare is the noise low-pass the breath noise passes (notes §6)
tZ1ReedOscSet z1_reed_osc_set(const tZ1ReedOscSound * sound, double increment, double moving, const tZ1ReedOscMods * mods, double noiseShare);
double z1_reed_osc_next(tZ1ReedOsc * o, const tZ1ReedOscSet * s);
void z1_reed_osc_reset(tZ1ReedOsc * o, uint32_t seed);

#endif // __Z1_REED_OSC_H__
