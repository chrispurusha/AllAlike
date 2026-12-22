/*
 * TiAlike - the vocoder.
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
// Notes: Docs/code-notes/tiVocoder.md - "// notes §k" refers there.

#ifndef __TI_VOCODER_H__
#define __TI_VOCODER_H__

#include <stdbool.h>
#include <stdint.h>

#include "tiFilter.h"

#define TI_VOCODER_BANDS    (32)
#define TI_VOCODER_BLOCK    (64u)

// notes §1: Vocoder Mode - where the carrier comes from
typedef enum {
    eTiVocoderOff = 0,
    eTiVocoderOsc,
    eTiVocoderOscHold,
    eTiVocoderNoise,
    eTiVocoderInLeft,
    eTiVocoderInBoth,
    eTiVocoderInRight,
    eTiVocoderModes
} tTiVocoderMode;

typedef struct {
    double    peak, smooth;    // notes §3
    double    level, step;
    double    sum;             // of the block being measured
    tTiFilter analysis, synthesis;
} tTiVocoderBand;

// notes §2: the dials, 0..1 but for bands; the spreads -0.5..0.5
typedef struct {
    tTiVocoderMode mode;
    int            bands;
    double         carrierCentre, carrierSpread, carrierQ;
    double         modulatorCentre, modulatorSpread, modulatorQ;
    double         offset;          // -1..1
    double         spectral;
    double         balance;         // -1..1: carrier, vocoder, modulator
    double         attack, release; // notes §3: shares per block
} tTiVocoderSettings;

typedef struct {
    tTiVocoderBand  band[TI_VOCODER_BANDS];
    tTiFilterCoeffs analysis[TI_VOCODER_BANDS], synthesis[TI_VOCODER_BANDS];
    bool            on[TI_VOCODER_BANDS];
    int             bands;
    uint32_t        at;        // in the block
    double          heard;     // notes §4: the modulator's sum over the block
    uint32_t        open;      // blocks until silence closes it
    bool            running;
} tTiVocoder;

void ti_vocoder_reset(tTiVocoder * v);
// carrier and modulator on the instrument's full scale; io is the carrier in, the output out
void ti_vocoder_render(tTiVocoder * v, const tTiFilterTables * t, const tTiVocoderSettings * s, bool fixed, const float * modulator, float * io, uint32_t frames);

#endif // __TI_VOCODER_H__
