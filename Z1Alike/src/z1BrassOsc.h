/*
 * Z1Alike - the Brass oscillator, the instrument's own program run instruction by instruction.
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

// Notes: Docs/code-notes/z1BrassOsc.md - "// notes §k" refers there.

#ifndef __Z1_BRASS_OSC_H__
#define __Z1_BRASS_OSC_H__

#include <stdbool.h>
#include <stdint.h>
#include "z1Dsp.h"

#define Z1_BRASS_MEMORY    (16384) // notes §1: the two bore lines' words
#define Z1_BRASS_TYPES     (6)     // notes §8: the Z1's instrument types
#define Z1_BRASS_MODELS    (4)     // notes §8: the bore models they are played on
#define Z1_BRASS_KEYS      (85)    // notes §3: keys 24..108

// The Brass oscillator's controls, in the panel's units
typedef struct {
    int    instrumentType;                      // 0..5
    int    pressureEg;                          // notes §4: a mod source number, 0 Off, 1..4 EG1..EG4, 5 Pitch EG
    double pressureEgAmount;                    // -99..99
    int    pressureEgModSource;
    double pressureEgModAmount;                 // -99..99
    int    pressureLfo;                         // 0..3, LFO1..LFO4
    double pressureLfoAmount;                   // -99..99
    int    pressureSource;
    double pressureAmount;                      // -99..99
    int    pressureSource2;     // the Z1's Pressure Mod2
    double pressureAmount2;
    double lip;                                 // 0..99
    int    lipSource;
    double lipAmount;                           // -99..99
    int    bellType;                            // 0 open, 1 mute
    double bellTone, bellResonance, noiseLevel; // 0..99
} tZ1BrassOscSound;

// notes §4: the modulators, each a 15-bit signed value (32767 is full)
typedef struct {
    int32_t pressureEg, pressureEgMod, pressureLfo, pressureSource, lipSource;
    double  smooth;   // notes §7: Smooth Bending, semitones
    int32_t pressureSource2;
} tZ1BrassOscMods;

// notes §2: the words the controls and the pitch set; 1.0 is 2^31
typedef struct {
    int32_t length, lipFilter, boreFilter, pressure, lipGain, breath, noise, lip, bellFilter, bellDamping, bellTap, noiseLpf;
    int32_t type[8];   // notes §3: the instrument type's words
    double  gain;      // notes §8: the type's level by key
} tZ1BrassOscWords;

typedef struct {
    tZ1Dsp  dsp;
    int32_t memory[Z1_BRASS_MEMORY];
    double  ratio;     // notes §3: the length's fraction of the period, chosen as the note starts
    int     key;
    bool    primed;    // notes §6: has run on the rest words since it became a Brass
} tZ1BrassOsc;

// notes §2: increment is the note's step a sample with a cycle running -1..1, with its modulation
// held is the same without the bender, which reaches only the filters (notes §7)
tZ1BrassOscWords z1_brass_osc_words(const tZ1BrassOsc * o, const tZ1BrassOscSound * sound, double increment, double held, const tZ1BrassOscMods * mods, int32_t noiseLpf);

double z1_brass_osc_fixed(tZ1BrassOsc * o, const tZ1BrassOscWords * w);

// notes §3: a note starts; the bore's lines cross over when its length jumps to another partial
void z1_brass_osc_start(tZ1BrassOsc * o, const tZ1BrassOscSound * sound, double increment);
void z1_brass_osc_reset(tZ1BrassOsc * o);

// notes §6: the program loaded - run the bore on the words the instrument leaves between notes
void z1_brass_osc_prime(tZ1BrassOsc * o, const tZ1BrassOscSound * sound);

#endif // __Z1_BRASS_OSC_H__
