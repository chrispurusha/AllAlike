/*
 * UltraAlike - a sampler (a placeholder on a sample player's engine), as a VST3 and Audio Unit instrument.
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
// Notes: Docs/code-notes/uaFilter.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "uaFilter.h"

#define TYPE_4_POLE        (0x00)
#define TYPE_2_POLE        (0x01)
#define TYPE_6_POLE        (0x02)
#define F_CENTRE_HZ        (1398.5)   // notes §3: a stage's frequency at F 0x80
#define F_PER_OCTAVE       (31.42)
#define X_PER_OCTAVE       (16.0)     // notes §3: below the lowest measured damping
#define MOST_OF_NYQUIST    (0.49)

// notes §2: a pair of frames a Q step: X and F at the morph's bottom, then at its top
static const uint8_t kLowpassFrames[16][4]             = {
    {0x84, 0x08, 0xFF, 0xCF}, {0x80, 0x08, 0xFB, 0xD2}, {0x7D, 0x08, 0xF8, 0xD4}, {0x7A, 0x08, 0xF5, 0xD6},
    {0x77, 0x08, 0xF2, 0xD9}, {0x73, 0x08, 0xEF, 0xDB}, {0x70, 0x08, 0xEC, 0xDD}, {0x6D, 0x07, 0xE9, 0xE0},
    {0x6A, 0x07, 0xE6, 0xE2}, {0x67, 0x07, 0xE3, 0xE4}, {0x63, 0x07, 0xE0, 0xE7}, {0x60, 0x06, 0xDD, 0xE9},
    {0x5D, 0x06, 0xDA, 0xEB}, {0x5A, 0x05, 0xD7, 0xED}, {0x52, 0x05, 0xD4, 0xEF}, {0x52, 0x05, 0xD4, 0xEF},
};

// notes §3: a stage's damping in hertz against X
static const double  kDampingX[]                       = {0x60, 0x80, 0xA0, 0xC0, 0xE0, 0xF0, 0xFF};
static const double  kDampingHz[]                      = {21.0, 61.0, 233.0, 1015.0, 4053.0, 6209.0, 8104.0};

// notes §4: the passband's fall at Q 127, by the number of stages
static const double  kQ127LossDb[UA_FILTER_MAX_STAGES] = {11.5, 23.5, 36.5};

int ua_filter_stages(uint8_t type) {
    return (type == TYPE_2_POLE) ? 1 : ((type == TYPE_4_POLE) ? 2 : ((type == TYPE_6_POLE) ? 3 : 0));
}

bool ua_filter_modelled(uint8_t type) {
    return ua_filter_stages(type) > 0;
}

static double damping_hz(double x) {
    const int last = (int)(sizeof(kDampingX) / sizeof(kDampingX[0])) - 1;

    if (x <= kDampingX[0]) {
        return kDampingHz[0] * exp2((x - kDampingX[0]) / X_PER_OCTAVE);
    }

    for (int i = 0; i < last; i++) {
        if (x <= kDampingX[i + 1]) {
            double t = (x - kDampingX[i]) / (kDampingX[i + 1] - kDampingX[i]);

            return exp(log(kDampingHz[i]) + (t * (log(kDampingHz[i + 1]) - log(kDampingHz[i]))));
        }
    }

    return kDampingHz[last];
}

void ua_filter_set(tUaFilter * f, uint8_t type, double morph, int q, double rate) {
    const uint8_t * frame;
    double          m, x, hz, w0, b;

    f->stages = ua_filter_stages(type);

    if (f->stages == 0) {
        return;
    }
    q         = (q < 0) ? 0 : ((q > 127) ? 127 : q);
    m         = fmin(1.0, fmax(0.0, morph));
    frame     = kLowpassFrames[q >> 3];
    x         = frame[0] + ((frame[2] - frame[0]) * m);
    hz        = F_CENTRE_HZ * exp2(((frame[1] + ((frame[3] - frame[1]) * m)) - 0x80) / F_PER_OCTAVE);
    w0        = 2.0 * M_PI * hz;
    b         = 2.0 * M_PI * damping_hz(x);
    f->g      = tan(M_PI * fmin(hz, MOST_OF_NYQUIST * rate) / rate); // notes §3: the stage's own analogue law, prewarped
    f->k      = b / w0;
    f->gain   = pow(10.0, -kQ127LossDb[f->stages - 1] * q / 127.0 / 20.0);
}

void ua_filter_reset(tUaFilter * f) {
    memset(f->s1, 0, sizeof(f->s1));
    memset(f->s2, 0, sizeof(f->s2));
}

// notes §3: one two-pole lowpass stage, state-variable
static double stage(const tUaFilter * f, double x, double * s1, double * s2) {
    double h  = 1.0 / (1.0 + (f->g * (f->g + f->k)));
    double hp = (x - ((f->g + f->k) * *s1) - *s2) * h;
    double bp = (f->g * hp) + *s1;
    double lp = (f->g * bp) + *s2;

    *s1 = (f->g * hp) + bp;
    *s2 = (f->g * bp) + lp;
    return lp;
}

void ua_filter_process(tUaFilter * f, float * l, float * r) {
    double y[2] = {*l, (r != NULL) ? *r : 0.0};

    for (int c = 0; c < ((r != NULL) ? 2 : 1); c++) {
        for (int s = 0; s < f->stages; s++) {
            y[c] = stage(f, y[c], &f->s1[c][s], &f->s2[c][s]);
        }
    }

    *l = (float)(y[0] * f->gain);

    if (r != NULL) {
        *r = (float)(y[1] * f->gain);
    }
}
