/*
 * ProphAlike - the VPM oscillator (variable phase modulation).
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
// Notes: Docs/code-notes/prophVpmOsc.md - "// notes §k" refers there.

#ifndef __PROPH_VPM_OSC_H__
#define __PROPH_VPM_OSC_H__

#include <stdbool.h>

// The VPM oscillator's controls, in the panel's units (0..99 unless said)
typedef struct {
    int    carrierWave;        // 0 Sin, 1 Saw, 2 Tri, 3 Squ
    double carrierLevel;
    int    carrierEg;          // a mod source number, 1..6 EG1..A.EG (notes §4)
    double carrierEgAmount;    // -99..99
    int    carrierSource;      // 0..111, 0 Off
    double carrierAmount;
    double tableShape;
    int    shapeLfo;           // a mod source number, 7..10 LFO1..LFO4
    double shapeLfoAmount;
    int    shapeSource;
    double shapeAmount;
    double feedback;
    double semitone;           // -12..96
    double fine;               // -50..50
    double keyTrack;           // -99..99
    int    pitchSource;
    double pitchAmount;
    int    modulatorWave;      // 0 Sin, 1 Saw, 2 Tri, 3 Squ, 4 the other oscillator
    double modulatorLevel;
    int    modulatorEg;
    double modulatorEgAmount;
    double modulatorEgKeyTrack;   // notes §4a: Int.KTrk, -99..99
    int    modulatorSource;
    double modulatorAmount;
} tProphVpmOscSound;

// The modulators' values this block, -1..1 - notes §4
typedef struct {
    double carrierEg, carrierSource, shapeLfo, shapeSource, pitchSource, modulatorEg, modulatorSource;
} tProphVpmOscMods;

// notes §2: what the controls and the pitch ask of the pair
typedef struct {
    double carrierStep, modulatorStep;   // a cycle being 2
    double carrierLevel, modulatorLevel, feedback;
    double folds;                        // how many times the carrier's phase runs through its wave
    int    carrierWave, modulatorWave;
} tProphVpmOscSet;

typedef struct {
    double carrier, modulator;                    // phases
    double carrierLevel, modulatorLevel, folds;   // as they glide
    double out;
    bool   started;
} tProphVpmOsc;

// increment: the carrier's step a sample, a cycle running -1..1; note: its pitch as a MIDI note
tProphVpmOscSet proph_vpm_osc_set(const tProphVpmOscSound * sound, double increment, double note, const tProphVpmOscMods * mods);

// notes §1: one sample, -1..1; other is the other oscillator's latest sample, for modulator wave 4
double proph_vpm_osc_next(tProphVpmOsc * o, const tProphVpmOscSet * s, double other);

void proph_vpm_osc_reset(tProphVpmOsc * o);

// voices notes §49: Osc Reset - both phases and the feedback back to a note's start; the levels glide on
void proph_vpm_osc_restart(tProphVpmOsc * o);

#endif // __PROPH_VPM_OSC_H__
