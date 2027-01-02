/*
 * AllAlike - a layer's filter and saturation, as OneShot and UltraAlike have them.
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
// Notes: Docs/code-notes/layerFx.md - "// notes §k" refers there.

#ifndef __LAYER_FX_H__
#define __LAYER_FX_H__

#include <stdbool.h>
#include <stdint.h>

#include "kaiserHalf.h"

// notes §5: Soft is a gentle shape - Low Cut 12 dB/octave from two one-pole stages, High Cut 6 dB/octave from one
typedef enum {
    eLayerSlopeSoft = 0,
    eLayerSlope12,
    eLayerSlope24
} tLayerSlope;

typedef enum {
    eLayerSatClassic = 0,
    eLayerSatDrums,
    eLayerSatTape
} tLayerSatMode;

// What a layer's effects are set to, read once a block
typedef struct {
    bool          filter;       // notes §1: Low Cut and High Cut
    double        lowHz, highHz;
    tLayerSlope   slope;
    bool          saturate;     // notes §3
    tLayerSatMode mode;
    double        gainDb, outputDb;
    double        warmthDb;     // Tape: the lows, up or down
    double        hfHz;         // Tape: its low-pass
    bool          oversample;   // notes §6: the curve at twice the rate - and every layer LAYER_FX_LATENCY late
    bool          minimumPhase; // notes §7: oversampling through all-pass half-bands instead: no latency to report
} tLayerFx;

#define LAYER_FX_LATENCY    (23)               // notes §6: frames, with oversampling on, saturating or not
#define LAYER_FX_HALF       (KAISER_HALF_TAPS) // the half-band filter's taps a phase
#define LAYER_FX_ALLPASS    (8)                // notes §7: the minimum-phase half-band's all-pass sections, both branches

// A 2-pole state-variable filter's two integrators
typedef struct {
    double ic1, ic2;
} tLayerSvf;

// One layer's effects, both channels
typedef struct {
    tLayerSvf low[2][2], high[2][2]; // [channel][stage]
    tLayerSvf tapeHf[2];
    double    shelf[2];              // Tape Warmth's one-pole low-pass
    double    dc[2][2];              // Tape's DC blocker: last in, last out
    double    last[2];               // notes §4: the shaper's previous input, for its antiderivative
    double    lowHz, highHz, hfHz;   // smoothed
    double    gain, output, warmth;  // smoothed, linear
    bool      started;
    int       quick;                 // notes §8: sub-blocks left of the quick glide
    // notes §6: oversampling - the base-rate inputs, the curve's two output phases, and the plain delay
    double    up[2][LAYER_FX_HALF], even[2][LAYER_FX_HALF], odd[2][LAYER_FX_HALF];
    double    delay[2][LAYER_FX_LATENCY];
    int       at;                   // where the newest of each ring is
    int       delayAt;
    bool      ranMinimum;
    int       filterKind;           // what the filter was in the last sample: 0 off, 1 Soft, 2 12 dB, 3 24 dB
    bool      tape;                 // and whether Tape ran
    bool      ran;                  // the oversampled curve, in the last sample
    // notes §7: minimum phase - each all-pass section's last input and output, up and down
    double    apUp[2][LAYER_FX_ALLPASS][2], apDown[2][LAYER_FX_ALLPASS][2];
} tLayerFxState;

void layer_fx_reset(tLayerFxState * s);
void layer_fx_strike(tLayerFxState * s);   // notes §8: a note has moved the cutoffs: get there at once

// In place; right may be NULL (mono)
void layer_fx_process(tLayerFxState * s, const tLayerFx * fx, double rate, float * left, float * right, uint32_t frames);

#endif // __LAYER_FX_H__
