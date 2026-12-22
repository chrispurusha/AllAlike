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
// Notes: Docs/code-notes/tiVocoder.md

#include <math.h>
#include <string.h>

#include "tiVocoder.h"

#define INDEX_TOP        (0.5)
#define SPECTRAL_AT      (0.28125)  // notes §3: the band Spectral Balance turns about
#define SPECTRAL_REST    (0.1875)
#define GATE_OPEN        (3750u)    // notes §4: blocks
#define GATE_LEVEL       (0.0625)

void ti_vocoder_reset(tTiVocoder * v) {
    memset(v, 0, sizeof(*v));
}

// notes §2: a band's filter - its place 0..0.5, up from the table's point first, and the gain that goes with its width
static void band_filter(const tTiFilterTables * t, double place, double first, double width, double q, double widthTop, bool fixed, tTiFilterCoeffs * c) {
    double point = first + (25.0 * 2.0 * place);
    double res   = 128.0 * fmin(width, 0.999);
    double gain  = 0.5 * (0.25 + (q / 4.0) + fmax(widthTop * (width - 0.8125), 0.0));

    double rate  = t->rate;

    while (rate > 50000.0) {
        rate *= 0.5;
    }
    // notes §2: undoes the filters' own correction for the rate, which the bands do not have
    ti_filter_coeffs(t, eTiFilterBandPass, (128.0 * (point - 1.0) / 30.0) - (12.8 * log2(46875.0 / rate)), res, 0.0, c);
    double k     = 64.0 * gain / ti_filter_row_gain(eTiFilterBandPass, res);

    c->b0 *= k;
    c->b2 *= k;

    if (fixed) {
        ti_filter_set_words(c);
    }
}

static void tune(tTiVocoder * v, const tTiFilterTables * t, const tTiVocoderSettings * s, bool fixed) {
    double between = fmax(s->bands - 1, 1);
    double mStep   = s->modulatorSpread / between;
    double cStep   = fabs(s->carrierSpread) / between;
    double m       = (0.5 * (s->modulatorCentre + s->modulatorSpread)) + ((mStep < 0.0) ? (0.25 * s->offset) : (-0.25 * s->offset));
    double c       = 0.5 * (s->carrierCentre + fabs(s->carrierSpread));
    double mWidth  = (s->modulatorQ / 4.0) + 0.5 + (s->bands / 512.0);
    double cWidth  = (s->carrierQ / 4.0) + 0.5 + (s->bands / 256.0);

    for (int i = v->bands; i < s->bands; i++) {   // a band that joins starts from silence
        memset(&v->band[i], 0, sizeof(v->band[i]));
    }

    v->bands = s->bands;

    for (int i = 0; i < s->bands; i++) {
        double mAt = m - (i * mStep), cAt = c - (i * cStep);

        v->on[i] = (mAt >= 0.0) && (mAt <= INDEX_TOP) && (cAt >= 0.0) && (cAt <= INDEX_TOP);

        if (v->on[i]) {
            band_filter(t, mAt, 6.0, mWidth, s->modulatorQ, 2.0, fixed, &v->analysis[i]);
            band_filter(t, cAt, 3.0, cWidth, s->carrierQ, 4.0, fixed, &v->synthesis[i]);   // notes §2: an octave down, for it runs at the whole rate
        } else {
            v->band[i].step = 0.0;
        }
    }
}

// notes §3: Spectral Balance, 3 dB a step of its line across the bands
static double spectral_gain(const tTiVocoderSettings * s, double place) {
    double off  = place - SPECTRAL_AT;
    double rest = (s->mode == eTiVocoderNoise) ? (2.0 * SPECTRAL_REST) : SPECTRAL_REST;
    double at   = 44.0 * off * (s->spectral - rest);
    double low  = floor(at);

    return 0.0625 * (exp2(low / 2.0) + ((at - low) * (exp2((low + 1.0) / 2.0) - exp2(low / 2.0))));
}

// notes §3: the block just heard sets each band's level for the next
static void block(tTiVocoder * v, const tTiVocoderSettings * s) {
    double cStep = fabs(s->carrierSpread) / fmax(s->bands - 1, 1);
    double c     = 0.5 * (s->carrierCentre + fabs(s->carrierSpread));

    for (int i = 0; i < v->bands; i++) {
        tTiVocoderBand * b = &v->band[i];

        if (v->on[i]) {
            double now  = fmin(2.0 * (b->sum / (TI_VOCODER_BLOCK / 2u)) * spectral_gain(s, c - (i * cStep)), 1.0);
            double peak = fmax(b->peak, now);

            b->peak   = peak * (1.0 - s->release);
            double to   = fmin(b->smooth + (s->attack * (peak - b->smooth)), peak);

            b->level  = b->smooth;
            b->step   = (to - b->smooth) / TI_VOCODER_BLOCK;
            b->smooth = to;
        }
        b->sum = 0.0;
    }

    if (v->heard > GATE_LEVEL) {
        v->open = GATE_OPEN;
    } else if (v->open > 0u) {
        v->open--;
    }
    v->heard = 0.0;
}

void ti_vocoder_render(tTiVocoder * v, const tTiFilterTables * t, const tTiVocoderSettings * s, bool fixed, const float * modulator, float * io, uint32_t frames) {
    double wet      = 1.0 - fabs(s->balance);
    double direct   = (s->balance > 0.0) ? (s->balance / 4.0) : 0.0;
    double unvoiced = (s->balance < 0.0) ? (-s->balance / 2.0) : 0.0;

    tune(v, t, s, fixed);

    for (uint32_t f = 0; f < frames; f++) {
        double m   = modulator[f];
        double c   = io[f];
        double sum = 0.0;

        v->heard += fabs(m);

        for (int i = 0; i < v->bands; i++) {
            tTiVocoderBand * b = &v->band[i];

            if (!v->on[i]) {
                continue;
            }

            if ((v->at & 1u) == 0u) {
                b->sum += fabs(ti_filter_process(&b->analysis, &v->analysis[i], m / TI_FIXED_UNIT)) * TI_FIXED_UNIT;
            }
            sum      += 2.0 * fmin(b->level, 0.5) * ti_filter_process(&b->synthesis, &v->synthesis[i], c / TI_FIXED_UNIT) * TI_FIXED_UNIT;
            b->level += b->step;
        }

        if (++v->at >= TI_VOCODER_BLOCK) {
            v->at = 0u;
            block(v, s);
        }
        io[f]     = (v->open > 0u) ? (float)((wet * sum) + (direct * m) + (unvoiced * c)) : 0.0f;
    }
}
