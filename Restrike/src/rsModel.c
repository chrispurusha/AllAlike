/*
 * Restrike - a sound as numbers: ringing modes and bands of noise.
 *
 * Copyright (C) 2027 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/rsModel.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "rsModel.h"

#define LOWEST     (50.0f)
#define BETWEEN    (1.29f)     // one band to the next
#define REACH      (0.65f)     // octaves: two modes further apart do not become one another

static const float kAt[RS_POINTS] = {
    0.0f,   1.0f,   2.0f,   4.0f,   6.0f,   9.0f,  12.0f,  16.0f,  20.0f,  25.0f,  30.0f,  36.0f,  43.0f,  51.0f,   60.0f, 70.0f,
    82.0f, 96.0f, 112.0f, 131.0f, 154.0f, 180.0f, 212.0f, 250.0f, 300.0f, 360.0f, 440.0f, 540.0f, 680.0f, 860.0f, 1100.0f, 1500.0f
};

float rs_point_ms(const tRsModel * m, int point) {
    return (kAt[point] <= 100.0f) ? kAt[point] : (100.0f + ((kAt[point] - 100.0f) * m->span));
}

float rs_curve_at(const tRsModel * m, const float curve[RS_POINTS], float ms) {
    int   p = 0;

    while ((p < (RS_POINTS - 1)) && (rs_point_ms(m, p + 1) <= ms)) {
        p++;
    }

    if (p >= (RS_POINTS - 1)) {
        return 0.0f;
    }
    float from = rs_point_ms(m, p), to = rs_point_ms(m, p + 1);

    return curve[p] + ((curve[p + 1] - curve[p]) * (ms - from) / fmaxf(to - from, 1e-6f));
}

void rs_glide(tRsModel * m, float semitones, float ms) {
    for (int p = 0; p < RS_POINTS; p++) {
        float bend = semitones * expf(-rs_point_ms(m, p) / fmaxf(ms, 0.1f));

        m->bend[p] = ((fabsf(bend) < 0.01f) || (p == (RS_POINTS - 1))) ? 0.0f : bend;
    }
}

float rs_band_hz(int band) {
    return LOWEST * powf(BETWEEN, (float)band);
}

void rs_model_clear(tRsModel * m, const char * name) {
    memset(m, 0, sizeof(*m));
    snprintf(m->name, sizeof(m->name), "%s", name);
    m->span = 1.0f;
    m->left = m->right = m->alike = 1.0f;

    for (int p = 0; p < RS_POINTS; p++) {
        for (int b = 0; b < RS_BANDS; b++) {
            m->noise[p][b] = RS_SILENT;
        }
    }
}

static bool within(float x, float least, float most) {
    return (x >= least) && (x <= most);                  // false for what is not a number
}

bool rs_model_sound(const tRsModel * m) {
    bool good = (memchr(m->name, 0, sizeof(m->name)) != NULL) && (m->modes >= 0) && (m->modes <= RS_MODES) && within(m->span, 0.001f, 100.0f)
                && within(m->attack, 0.0f, 1000.0f) && within(m->left, 0.0f, 10.0f)
                && within(m->right, 0.0f, 10.0f) && within(m->alike, -1.0f, 1.0f);

    for (int k = 0; good && (k < m->modes); k++) {
        const tRsMode * q = &m->mode[k];

        good = within(q->hz, 1.0f, 100000.0f) && within(q->level, 0.0f, 100.0f) && within(q->ms, 0.1f, 1000000.0f)
               && within(q->phase, -1000.0f, 1000.0f) && within(q->start, 0.0f, 100000.0f) && within(q->side, 0.0f, 1.0f);
    }

    for (int p = 0; good && (p < RS_POINTS); p++) {
        good = within(m->bend[p], -96.0f, 96.0f) && within(m->swell[p], -200.0f, 60.0f);

        for (int b = 0; good && (b < RS_BANDS); b++) {
            good = within(m->noise[p][b], -400.0f, 60.0f);
        }
    }

    return good;
}

static float between(float a, float b, float at) {
    return a + ((b - a) * at);
}

static float between_log(float a, float b, float at) {
    return a * powf(b / a, at);
}

void rs_model_morph(tRsModel * out, const tRsModel * a, const tRsModel * b, float at) {
    bool taken[RS_MODES] = {false};

    *out        = *a;

    if (at <= 0.0f) {
        return;
    }

    if (at >= 1.0f) {
        *out = *b;
        return;
    }
    out->modes  = 0;
    out->span   = between_log(a->span, b->span, at);
    out->attack = between(a->attack, b->attack, at);
    out->left   = between(a->left, b->left, at);
    out->right  = between(a->right, b->right, at);
    out->alike  = between(a->alike, b->alike, at);

    for (int k = 0; k < a->modes; k++) {                 // the loudest first, each to the nearest of the other's
        const tRsMode * p    = &a->mode[k];
        tRsMode *       q    = &out->mode[out->modes++];
        int             best = -1;
        float           near = REACH;

        for (int j = 0; j < b->modes; j++) {
            float far = fabsf(log2f(b->mode[j].hz / p->hz));

            if (!taken[j] && (far < near)) {
                near = far;
                best = j;
            }
        }

        *q          = *p;

        if (best < 0) {
            q->level *= 1.0f - at;
            continue;
        }
        const tRsMode * r    = &b->mode[best];

        taken[best] = true;
        q->hz       = between_log(p->hz, r->hz, at);
        q->level    = between_log(fmaxf(p->level, 1e-6f), fmaxf(r->level, 1e-6f), at);
        q->ms       = between_log(p->ms, r->ms, at);
        q->phase    = (at < 0.5f) ? p->phase : r->phase;
        q->start    = between(p->start, r->start, at);
        q->side     = between(p->side, r->side, at);
    }

    for (int j = 0; (j < b->modes) && (out->modes < RS_MODES); j++) {
        if (!taken[j]) {
            out->mode[out->modes]          = b->mode[j];
            out->mode[out->modes++].level *= at;
        }
    }

    for (int p = 0; p < RS_POINTS; p++) {
        out->bend[p]  = between(a->bend[p], b->bend[p], at);
        out->swell[p] = between(a->swell[p], b->swell[p], at);

        for (int k = 0; k < RS_BANDS; k++) {
            out->noise[p][k] = between(a->noise[p][k], b->noise[p][k], at);
        }
    }
}
