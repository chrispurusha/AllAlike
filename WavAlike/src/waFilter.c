/*
 * WavAlike - the filter of one voice: low, high and band pass, comb, and two sets of peaks.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If not, see
 * <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/waFilter.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "waFilter.h"

#define RESONANCE_MOST    (0.992f)
#define DAMPING           (0.7071f)     // two sections' at rest
#define COMB_LONGEST      (0.00576)     // seconds
#define COMB_FED          (0.915f)
#define COMB_WET          (0.99f)
#define MULTI_DAMPING     (0.7f)
#define MULTI_FED         (0.92f)

void wa_filter_start(tWaFilter * f) {
    memset(f, 0, sizeof(*f));
    f->law = -1;
}

// ---- Sections - notes §1 ---------------------------------------------------------------------------------------

typedef struct {
    float low, band, high;
} tOuts;

static inline tOuts section(tWaFilter * f, int side, int i, float x, float g, float d) {   // d: twice the damping
    float h    = 1.0f / (1.0f + (g * (g + d)));
    float high = h * (x - ((g + d) * f->band[side][i]) - f->low[side][i]);
    float band = (g * high) + f->band[side][i];
    float low  = (g * band) + f->low[side][i];

    f->band[side][i] = (g * high) + band;
    f->low[side][i]  = (g * band) + low;
    return (tOuts){
        low, band, high
    };
}

static void plain(tWaFilter * f, const tWaFilterSet * s, const float * g, const float * d, const float * in, float * x, int side, int count) {
    int sections = s->slope ? 1 : 2;

    for (int i = 0; i < count; i++) {
        float y = x[i] * in[i];

        for (int k = 0; k < sections; k++) {
            tOuts o = section(f, side, k, y, g[i], d[i]);

            y = (s->type == eWaLow) ? o.low : ((s->type == eWaHigh) ? o.high : o.band);
        }

        x[i] = y;
    }
}

static void peaks(tWaFilter * f, const tWaFilterSet * s, const float * g, const float * d, float r, float * x, int side, int count) {   // notes §3
    bool  multi    = (s->type == eWaMulti);
    int   sections = multi ? 3 : 2;
    float fed      = multi ? (s->slope ? (-MULTI_FED * r) : (MULTI_FED * r)) : (s->slope ? -0.65f : -0.87f);
    float dry      = multi ? (s->slope ? -1.0f : 1.0f) : (s->slope ? -0.4f : -0.53f);
    float wet      = multi ? fminf(2.0f * r, 1.0f) : 1.0f;

    for (int i = 0; i < count; i++) {
        float y = x[i] + (f->fed[side] * fed);

        for (int k = 0; k < sections; k++) {
            tOuts o = section(f, side, k, y, g[i], d[i]);

            y = o.high + o.low - (d[i] * o.band);
        }

        f->fed[side] = y;
        x[i]         = (y * wet) + (x[i] * dry);
    }
}

static void comb(tWaFilter * f, const tWaFilterSet * s, float delay, float x[2][WA_SPAN], int count) {   // notes §2
    float r = fminf(s->resonance, RESONANCE_MOST), sign = s->slope ? -1.0f : 1.0f;
    float mix = fminf(r, 0.5f), fed = sign * COMB_FED * fmaxf(0.0f, (2.0f * r) - 1.0f);
    float by = (delay - f->delay) / (float)count;

    for (int i = 0; i < count; i++) {
        f->delay += by;
        int   n = (int)f->delay;
        float t = f->delay - (float)n;

        for (int side = 0; side < s->sides; side++) {
            float * line = f->line[side];

            line[f->at & (WA_COMB - 1)] = x[side][i] + (f->fed[side] * fed);
            float   a = line[(f->at - n + 1) & (WA_COMB - 1)], b = line[(f->at - n) & (WA_COMB - 1)];
            float   c = line[(f->at - n - 1) & (WA_COMB - 1)], e = line[(f->at - n - 2) & (WA_COMB - 1)];
            float   y    = b + (0.5f * t * (c - a + (t * ((2.0f * a) - (5.0f * b) + (4.0f * c) - e + (t * ((3.0f * (b - c)) + e - a))))));

            f->fed[side]                = y;
            x[side][i]                  = (y * sign * COMB_WET * mix) + (x[side][i] * (1.0f - mix));
        }

        f->at     = (f->at + 1) & (WA_COMB - 1);
    }
}

void wa_filter_render(tWaFilter * f, const tWaFilterSet * s, float x[2][WA_SPAN], int count) {
    float g[WA_SPAN], d[WA_SPAN], in[WA_SPAN];
    float r = fmaxf(0.0f, fminf(s->resonance, RESONANCE_MOST)), rest = 1.0f - r;
    float to_g  = tanf((float)M_PI * fminf(s->hertz / (float)s->rate, 0.49f));
    float to_d  = 2.0f * (s->slope ? (rest * rest) : (DAMPING * rest));
    float to_in = (s->type == eWaBand) ? (1.98f * rest) : fminf(1.0f, 1.98f * rest);

    if (s->type == eWaBand) {                               // notes §1: it loses level as it opens
        float half = 0.5f * to_d, loss = 1.0f / (1.0f + ((to_g * (1.0f - half)) / (1.0f + (0.5f * to_g * half))));

        to_in *= s->slope ? loss : (loss * loss);
    }
    float delay = (float)fmax(2.0, fmin(COMB_LONGEST, 1.0 / (4.0 * M_PI * fmax(1.0, (double)s->hertz))) * s->rate);

    if (s->type == eWaMulti) {
        to_g = tanf((float)M_PI * fminf((s->slope ? 2.0f : 1.0f) * s->hertz / (float)s->rate, 0.49f));
        to_d = 2.0f * MULTI_DAMPING;
    } else if (s->type == eWaVocal) {
        to_d = 4.0f * rest;
    }

    if (f->law != (int)s->type) {
        f->law   = (int)s->type;
        f->g     = to_g;
        f->d     = to_d;
        f->in    = to_in;
        f->delay = delay;
    }

    if (s->type == eWaComb) {
        comb(f, s, delay, x, count);
    } else {
        for (int i = 0; i < count; i++) {
            float part = (float)(i + 1) / (float)count;

            g[i]  = f->g + (part * (to_g - f->g));
            d[i]  = f->d + (part * (to_d - f->d));
            in[i] = f->in + (part * (to_in - f->in));
        }

        for (int side = 0; side < s->sides; side++) {
            if (s->type < eWaComb) {
                plain(f, s, g, d, in, x[side], side, count);
            } else {
                peaks(f, s, g, d, r, x[side], side, count);
            }
        }
    }
    f->g     = to_g;
    f->d     = to_d;
    f->in    = to_in;
    f->delay = (s->type == eWaComb) ? f->delay : delay;
}
