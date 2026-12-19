/*
 * Z1Alike - the Resonance oscillator: four band-passes on the harmonics of the note.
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

// Notes: Docs/code-notes/z1ResonOsc.md - "// notes §k" refers there.

#ifndef __Z1_RESON_OSC_H__
#define __Z1_RESON_OSC_H__

#include <stdbool.h>
#include <stdint.h>

#define Z1_RESON_BANDS    (4)

// The Resonance oscillator's controls, in the panel's units
typedef struct {
    double resonance;       // 0..99
    double harmonics;       // 0..15: harmonic 1..16 of the note (notes §1)
    int    harmonicsSource; // an engine mod source number
    double harmonicsAmount; // -15..15 harmonics
    double fine;            // -99..99
    double level;           // 0..99
} tZ1ResonBand;

typedef struct {
    int          input;     // 0 OSC (the tone), 1 Sub, 2 Noise, 3 Filter 1, 4 Filter 2
    double       inputLevel;
    int          inputSource[2];
    double       inputAmount[2]; // -99..99
    tZ1ResonBand band[Z1_RESON_BANDS];
    int          resonanceSource;
    double       resonanceAmount;
} tZ1ResonOscSound;

// notes §2: the per-block values, from the controls, the pitch and the modulators
typedef struct {
    double toneInc;                 // the tone's step a sample, a cycle being 1
    double inputGain;
    double g[Z1_RESON_BANDS];       // each band's tan(pi f / rate)
    double k[Z1_RESON_BANDS];       // 1 / Q
    double out[Z1_RESON_BANDS];     // level and gain
    int    input;
} tZ1ResonOscWords;

typedef struct {
    double tone;
    double s1[Z1_RESON_BANDS], s2[Z1_RESON_BANDS];
} tZ1ResonOsc;

// The signals the input can take, -1..1
typedef struct {
    double sub, noise, filtered;
    double other;   // notes §2: the other oscillator, the input OSC
} tZ1ResonOscInputs;

// notes §2: increment is the note's step a sample with a cycle running -1..1; the modulators are 15-bit signed values
// (32767 full): inputMods[2] the input level's, harmonicsMods[band], resonanceMod
tZ1ResonOscWords z1_reson_osc_words(const tZ1ResonOscSound * sound, double increment, double rate, const int32_t inputMods[2], const int32_t harmonicsMods[Z1_RESON_BANDS], int32_t resonanceMod);

// notes §1: one sample, -1..1, in floating point in both arithmetics (notes §4)
double z1_reson_osc_next(tZ1ResonOsc * o, const tZ1ResonOscWords * w, const tZ1ResonOscInputs * in);

double z1_reson_osc_phase(const tZ1ResonOsc * o);   // the tone's phase, -1..1

void z1_reson_osc_reset(tZ1ResonOsc * o);

#endif // __Z1_RESON_OSC_H__
