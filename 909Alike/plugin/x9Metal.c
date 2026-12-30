/*
 * 909Alike - hats and cymbals of our own, for the sample memories a user has no samples for.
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
// Notes: Docs/code-notes/x9Metal.md - "// notes §k" refers there.
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "x9Metal.h"
#include "x9MetalDials.h"

#define TWO_PI    (6.283185307179586)
#define BRONZE    (3400.0)      // notes §1: the speed of sound in it, m/s
#define LOW       (150.0)       // Hz: where the bands start
#define TOP       (0.485)       // of the clock: where they end
#define LANES     (8)
#define BLOCK     (16)          // samples between steps of level and of phase
#define FADE      (64)
#define KNEE      (0.75f)

static const double kMoment[X9M_MOMENTS] = {   // seconds
    0.0, 0.001, 0.002, 0.0035, 0.005, 0.007, 0.010, 0.015, 0.022, 0.035, 0.060, 0.100, 0.180, 0.320, 0.550, 1.0
};

static const struct {           // notes §1: one plate or a pair, metres and millimetres
    double size[2], thick[2];
}                   kPlate[4]            = {{{0.356, 0.356}, {1.0, 1.3}}, {{0.356, 0.356}, {1.0, 1.3}}, {{0.406, 0.0}, {0.9, 0.0}}, {{0.508, 0.0}, {1.4, 0.0}}};

typedef struct {                // the modes side by side: what they are now, and what turns them on a sample
    float * re, * im, * c, * s;
    int     count, room;
    int     from[X9M_BANDS + 1], loose[X9M_BANDS]; // each band's, and where its tones begin
} tModes;

static double uniform(uint32_t * r) {   // 0..1
    *r = *r * 1664525u + 1013904223u;
    return (double)(*r >> 8) / 16777216.0;
}

static double level_of(int dial) {
    return (dial == 0) ? 0.0 : pow(10.0, (dial * 0.5 - 90.0) / 20.0);
}

static double fall_keep(int dial, double clock) {   // what is left a sample on: 2 ms x 2^(dial / 8) to fall 60 dB
    return pow(10.0, -3.0 / (0.002 * pow(2.0, dial / 8.0) * clock));
}

static double mode_gap(int drum, int plate) {   // notes §1: Hz between a thin plate's modes
    double area = TWO_PI * kPlate[drum].size[plate] * kPlate[drum].size[plate] / 8.0;

    return BRONZE * kPlate[drum].thick[plate] * 1e-3 / (sqrt(3.0) * area);
}

static void mode_add(tModes * m, double hz, double size, double keep, double clock, uint32_t * r) {
    double at = TWO_PI * uniform(r), w = TWO_PI * hz / clock;
    int    i = m->count;

    if (i < m->room) {
        m->re[i] = (float)(size * cos(at));
        m->im[i] = (float)(size * sin(at));
        m->c[i]  = (float)(keep * cos(w));
        m->s[i]  = (float)(keep * sin(w));
        m->count++;
    }
}

static void group_end(tModes * m, int group) {
    m->count           = (m->count + LANES - 1) / LANES * LANES;
    m->from[group + 1] = m->count;
}

static void band_even(tModes * m, int from) {   // the band's modes add up to an rms of 1
    double sum = 1e-12;

    for (int i = from; i < m->count; i++) {
        sum += 0.5 * (m->re[i] * m->re[i] + m->im[i] * m->im[i]);
    }

    for (int i = from; i < m->count; i++) {
        m->re[i] /= (float)sqrt(sum);
        m->im[i] /= (float)sqrt(sum);
    }
}

static bool modes_make(tModes * m, const tX9Metal * d, int drum, double clock, uint32_t * r) {
    double high = TOP * clock, wide = pow(high / LOW, 1.0 / X9M_BANDS), edge = LOW, next[2];

    m->room = X9M_BANDS * LANES + X9M_TONES;

    for (int p = 0; p < 2; p++) {
        bool is = kPlate[drum].size[p] > 0.0;

        next[p]  = is ? LOW + uniform(r) * mode_gap(drum, p) : 2.0 * high;
        m->room += is ? (int)(high / mode_gap(drum, p) * 1.5) : 0;
    }

    m->room = (m->room + LANES - 1) / LANES * LANES;
    m->re   = calloc((size_t)m->room * 4, sizeof(float));

    if (m->re == NULL) {
        return false;
    }
    m->im   = m->re + m->room;
    m->c    = m->im + m->room;
    m->s    = m->c + m->room;

    uint32_t at = d->start;
    int      t  = 0;

    for (int b = 0; b < X9M_BANDS; b++) {
        edge       *= wide;

        while (fmin(next[0], next[1]) < edge) {
            int p = (next[1] < next[0]) ? 1 : 0;

            mode_add(m, next[p], sqrt(-log(1.0 - uniform(r) * 0.999)), fall_keep(d->hiss[b], clock), clock, r); // where on it the stick fell
            next[p] += mode_gap(drum, p) * (0.35 + 1.3 * uniform(r));                                           // near neighbours keep apart
        }
        band_even(m, m->from[b]);
        m->loose[b] = m->count;

        for ( ; (t < X9M_TONES) && (d->tone[t].hz != 0) && (d->tone[t].hz * 0.5 < edge); t++) {
            mode_add(m, d->tone[t].hz * 0.5, level_of(d->tone[t].level + 90), fall_keep(d->tone[t].time, clock), clock, &at);
        }

        band_even(m, m->from[b]);
        group_end(m, b);
    }

    return true;
}

static float group_step(tModes * m, int group) {   // every mode one sample on; what they add up to
    float sum[LANES] = {0.0f}, all = 0.0f;

    for (int i = m->from[group]; i < m->from[group + 1]; i += LANES) {
        float * re = &m->re[i], * im = &m->im[i], * c = &m->c[i], * s = &m->s[i];

        for (int k = 0; k < LANES; k++) {
            float a = re[k] * c[k] - im[k] * s[k];

            im[k]   = re[k] * s[k] + im[k] * c[k];
            re[k]   = a;
            sum[k] += a;
        }
    }

    for (int k = 0; k < LANES; k++) {
        all += sum[k];
    }

    return all;
}

static void modes_stray(tModes * m, double step, uint32_t * r) {   // notes §1: a struck cymbal is not quite periodic
    for (int b = 0; b < X9M_BANDS; b++) {
        for (int i = m->from[b]; i < m->loose[b]; i++) {
            double a = step * (uniform(r) - 0.5), c = cos(a), s = sin(a), re = m->re[i];

            m->re[i] = (float)(re * c - m->im[i] * s);
            m->im[i] = (float)(re * s + m->im[i] * c);
        }
    }
}

static double band_level(const uint8_t * level, double t) {   // straight in dB from moment to moment
    int    k    = 1;

    while ((k < X9M_MOMENTS - 1) && (t > kMoment[k])) {
        k++;
    }
    double part = fmin((t - kMoment[k - 1]) / (kMoment[k] - kMoment[k - 1]), 1.0);

    return pow(10.0, ((level[k - 1] + (level[k] - level[k - 1]) * part) * 0.5 - 90.0) / 20.0);
}

static float bent(float v) {   // straight to the knee, then over to 1
    float a = fabsf(v);

    return (a <= KNEE) ? v : copysignf(KNEE + (1.0f - KNEE) * tanhf((a - KNEE) / (1.0f - KNEE)), v);
}

bool x9_metal_from(const tX9Metal * d, int drum, double clock, uint8_t * code, int length) {
    uint32_t r = d->seed;
    tModes   m = {0};
    float    gain[X9M_BANDS], step[X9M_BANDS] = {0.0f};

    if (!modes_make(&m, d, drum, clock, &r)) {
        return false;
    }

    for (int b = 0; b < X9M_BANDS; b++) {
        gain[b] = (float)band_level(d->level[b], 0.0);
    }

    for (int i = 0; i < length; i++) {
        float x = 0.0f;

        if (i % BLOCK == 0) {
            for (int b = 0; b < X9M_BANDS; b++) {
                step[b] = ((float)band_level(d->level[b], (i + BLOCK) / clock) - gain[b]) / BLOCK;
            }

            if (d->stray > 0) {
                modes_stray(&m, d->stray * 0.02, &r);
            }
        }

        for (int b = 0; b < X9M_BANDS; b++) {
            gain[b] += step[b];
            x       += gain[b] * group_step(&m, b);
        }

        code[i] = (uint8_t)(32 + lroundf(31.0f * fminf(1.0f, (float)(length - i) / FADE) * bent(x)));
    }

    free(m.re);
    return true;
}

bool x9_metal_make(int drum, double clock, uint8_t * code, int length) {
    return x9_metal_from(&kX9Metal[drum & 3], drum & 3, clock, code, length);
}
