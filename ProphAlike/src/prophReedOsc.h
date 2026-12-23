/*
 * ProphAlike - the Reed oscillator, in the instrument's fixed point and in floating point.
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

// Notes: Docs/code-notes/prophReedOsc.md - "// notes §k" refers there.

#ifndef __PROPH_REED_OSC_H__
#define __PROPH_REED_OSC_H__

#include <stdbool.h>
#include <stdint.h>

#define PROPH_REED_LINE     (16384)   // notes §1: the bore's words
#define PROPH_REED_TYPES    (13)

// The Reed oscillator's controls, in the panel's units
typedef struct {
    int    instrumentType;      // 0..12
    int    pressureEg;          // a mod source number, 0 Off, 1..4 EG1..EG4, 5 Pitch EG
    double pressureEgAmount;    // 0..99
    int    pressureEgModSource; // 0..111, the Prophecy's mod sources
    double pressureEgModAmount; // -99..99
    int    pressureLfo;         // a mod source number
    double pressureLfoAmount;   // -99..99
    int    pressureSource;
    double pressureAmount;      // -99..99
    int    reedSource;
    double reedAmount;          // -99..99
    double noiseLevel;          // 0..99, breath noise into the pressure
} tProphReedOscSound;

// notes §3: the modulators, each a 15-bit signed value (32767 is full)
typedef struct {
    int32_t pressureEg, pressureEgMod, pressureLfo, pressureSource, reedSource;
    double  smooth;   // notes §8: Smooth Bending, semitones
    double  note;     // the whole key OSC 1 sounds, which scales the breath and its pitch (notes §3b, §10)
} tProphReedOscMods;

// notes §2: the words the controls and the pitch set; 1.0 is 2^31
typedef struct {
    int32_t table[17];             // notes §4: the instrument type's words
    int32_t pressure, noise, filter, reed, noiseLpf;
    int32_t whole[2], fraction[2]; // the two taps
} tProphReedOscWords;

typedef struct {
    int32_t  lcg, noise;
    int32_t  c[256];                      // the program's own words, by their addresses (notes §1)
    int32_t  line[PROPH_REED_LINE];
    double   f[256], fnoise;
    float    fline[PROPH_REED_LINE];
    uint32_t at;
    double   length[2];                   // notes §5: set as the note starts
    bool     primed;                      // notes §11: it has the rest state, or a note's
} tProphReedOsc;

// notes §2: increment is the note's step a sample with a cycle running -1..1, held as the note starts (notes §5);
// moving is the same with the pitch's modulation, which reaches only the pressure filter
// noiseLpf is the mixer's Noise filter word, which the breath noise passes (notes §6)
tProphReedOscWords proph_reed_osc_words(tProphReedOsc * o, const tProphReedOscSound * sound, double increment, double moving, const tProphReedOscMods * mods, int32_t noiseLpf);

double proph_reed_osc_fixed(tProphReedOsc * o, const tProphReedOscWords * w);
double proph_reed_osc_float(tProphReedOsc * o, const tProphReedOscWords * w);

void proph_reed_osc_reset(tProphReedOsc * o);

// notes §11: the bore as a program load leaves it, already sounding, one for every voice, worked out a slice at a time
typedef struct {
    tProphReedOsc      osc;
    tProphReedOscWords words;
    uint32_t           left;     // frames still to run; 0 with ready set when it can be copied
    bool               ready;
    bool               fixedPoint;
} tProphReedRest;

void proph_reed_rest_set(tProphReedRest * r, const tProphReedOscSound * sound, double increment, bool fixedPoint);
void proph_reed_rest_run(tProphReedRest * r, uint32_t frames);
void proph_reed_osc_prime(tProphReedOsc * o, const tProphReedRest * r);

#endif // __PROPH_REED_OSC_H__
