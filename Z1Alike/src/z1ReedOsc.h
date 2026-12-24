/*
 * Z1Alike - the Reed oscillator, in fixed point and in floating point.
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
    int    pressureEgModSource; // 0..111, the Prophecy's mod sources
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

// notes §3: the modulators, each a 15-bit signed value (32767 is full)
typedef struct {
    int32_t pressureEg, pressureEgMod, pressureLfo, pressureSource, reedSource;
    double  smooth;   // notes §8: Smooth Bending, semitones
    int32_t pressureSource2;
} tZ1ReedOscMods;

// notes §2: the words the controls and the pitch set; 1.0 is 2^31
typedef struct {
    tPzReedWords model;
    int32_t      whole[2], fraction[2]; // the two sections, in samples
    double       gain;                  // notes §10: the level at the output
} tZ1ReedOscWords;

typedef struct {
    tPzReed  model;
    int32_t  hole, bell;                       // notes §1: the two waves coming back to the junction
    double   holeFloat, bellFloat;
    int32_t  line[2][Z1_REED_LINE];            // notes §1: to the hole, and on to the bell
    float    lineFloat[2][Z1_REED_LINE];
    uint32_t at;
    double   length[2];                        // notes §5: set as the note starts
} tZ1ReedOsc;

// notes §2: increment is the note's step a sample with a cycle running -1..1, held as the note starts (notes §5);
// moving is the same with the pitch's modulation, which reaches only the pressure filter
// noiseLpf is the mixer's Noise filter word, which the breath noise passes (notes §6)
tZ1ReedOscWords z1_reed_osc_words(tZ1ReedOsc * o, const tZ1ReedOscSound * sound, double increment, double moving, const tZ1ReedOscMods * mods, int32_t noiseLpf);

double z1_reed_osc_fixed(tZ1ReedOsc * o, const tZ1ReedOscWords * w);
double z1_reed_osc_float(tZ1ReedOsc * o, const tZ1ReedOscWords * w);

void z1_reed_osc_init(tZ1ReedOsc * o);    // of zeroed memory
void z1_reed_osc_reset(tZ1ReedOsc * o);

#endif // __Z1_REED_OSC_H__
