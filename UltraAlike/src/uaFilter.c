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

#include <complex.h>
#include <math.h>
#include <string.h>

#include "uaFilter.h"

#define TYPE_4_POLE         (0x00)
#define TYPE_2_POLE         (0x01)
#define TYPE_6_POLE         (0x02)
#define STAGE_RATE          (44100.0)     // notes §3: the rate the coefficients are measured at
#define B2_SCALE            (2.96885e-05) // notes §3: the two decoded coefficients' scales
#define DIFF_SCALE          (0.000126775)
#define CORRECTION_QS       (8)
#define CORRECTION_FREQS    (11)

// notes §2: a pair of frames a Q step: X and F at the frequency's bottom, then at its top
static const uint8_t kLowpassFrames[16][4]                           = {
    {0x84, 0x08, 0xFF, 0xCF}, {0x80, 0x08, 0xFB, 0xD2}, {0x7D, 0x08, 0xF8, 0xD4}, {0x7A, 0x08, 0xF5, 0xD6},
    {0x77, 0x08, 0xF2, 0xD9}, {0x73, 0x08, 0xEF, 0xDB}, {0x70, 0x08, 0xEC, 0xDD}, {0x6D, 0x07, 0xE9, 0xE0},
    {0x6A, 0x07, 0xE6, 0xE2}, {0x67, 0x07, 0xE3, 0xE4}, {0x63, 0x07, 0xE0, 0xE7}, {0x60, 0x06, 0xDD, 0xE9},
    {0x5D, 0x06, 0xDA, 0xEB}, {0x5A, 0x05, 0xD7, 0xED}, {0x52, 0x05, 0xD4, 0xEF}, {0x52, 0x05, 0xD4, 0xEF},
};

// notes §5: the passband's fall in dB a Q step, for the 4-pole (the 2-pole half of it rounded up, the 6-pole twice)
static const int     kLossDb[16]                                     = {0, 1, 2, 3, 5, 6, 7, 9, 10, 12, 13, 15, 17, 19, 21, 21};

// notes §4: measured offsets to X and F, by Q and by frequency
static const double  kCorrectionQ[CORRECTION_QS]                     = {0, 8, 16, 24, 32, 64, 96, 127};
static const double  kCorrectionFreq[CORRECTION_FREQS]               = {0, 64, 96, 128, 160, 192, 208, 224, 240, 248, 255};
static const double  kCorrection[CORRECTION_QS][CORRECTION_FREQS][2] = {
    {{1.83, -0.66}, {1.83, -0.66}, {1.56,  0.07}, {1.71, 0.06}, {1.52,  0.18}, {0.67, -0.13}, {-3.08, -0.00}, {-6.83,  0.13}, {-10.59,  0.25}, {-12.43, -0.00}, {  0.00,  0.00}},
    {{1.99, -0.72}, {1.99, -0.72}, {1.62,  0.02}, {2.34, 0.01}, {1.92,  0.13}, {1.86,  0.38}, {-1.10,  0.00}, {-4.91,  0.01}, { -8.72,  0.05}, {-10.45,  0.00}, {-12.37,  0.07}},
    {{2.16, -0.78}, {2.16, -0.78}, {1.69, -0.02}, {2.28, 0.00}, {1.82,  0.08}, {1.77,  0.33}, { 0.38,  0.00}, {-3.42,  0.00}, { -7.20,  0.05}, { -8.96,  0.00}, {-10.80,  0.06}},
    {{2.32, -0.84}, {2.32, -0.84}, {1.75, -0.07}, {2.23, 0.50}, {1.71,  0.01}, {1.68,  0.28}, { 1.78,  0.38}, {-1.95,  0.00}, { -5.72,  0.02}, { -7.60,  0.35}, { -9.28,  0.06}},
    {{2.48, -0.90}, {2.48, -0.90}, {1.81, -0.12}, {2.16, 0.53}, {1.63, -0.05}, {1.59,  0.18}, { 1.80,  0.29}, {-0.52,  0.38}, { -4.27, -0.10}, { -6.11,  0.24}, { -7.75,  0.05}},
    {{3.16, -0.77}, {3.16, -0.77}, {2.08, -0.15}, {1.80, 0.14}, {1.75,  0.36}, {1.69, -0.06}, { 1.45,  0.03}, { 1.66,  0.11}, {  1.62,  0.17}, {  0.00,  0.00}, { -2.00, -1.07}},
    {{0.00,  0.00}, {0.00,  0.00}, {0.00,  0.00}, {0.00, 0.00}, {0.00,  0.00}, {1.81,  0.29}, { 1.56,  0.35}, { 1.80, -0.03}, {  1.62, -0.15}, {  1.56, -2.52}, {  1.29, -5.66}},
    {{0.00,  0.00}, {0.00,  0.00}, {0.00,  0.00}, {0.00, 0.00}, {0.00,  0.00}, {1.61,  0.18}, { 1.84,  0.24}, { 1.62,  0.28}, {  2.03, -0.78}, {  1.37, -4.53}, { -3.41, -6.53}},
};

int ua_filter_stages(uint8_t type) {
    return (type == TYPE_2_POLE) ? 1 : ((type == TYPE_4_POLE) ? 2 : ((type == TYPE_6_POLE) ? 3 : 0));
}

bool ua_filter_modelled(uint8_t type) {
    return ua_filter_stages(type) > 0;
}

static int knot(const double * at, int count, double v, double * t) {
    int i = 0;

    while (i < count - 2 && v > at[i + 1]) {
        i++;
    }
    *t = fmin(1.0, fmax(0.0, (v - at[i]) / (at[i + 1] - at[i])));
    return i;
}

static double correction(double q, double freq, int which) {
    double tq, tf;
    int    iq = knot(kCorrectionQ, CORRECTION_QS, q, &tq);
    int    jf = knot(kCorrectionFreq, CORRECTION_FREQS, freq, &tf);
    double lo = kCorrection[iq][jf][which] + (tf * (kCorrection[iq][jf + 1][which] - kCorrection[iq][jf][which]));
    double hi = kCorrection[iq + 1][jf][which] + (tf * (kCorrection[iq + 1][jf + 1][which] - kCorrection[iq + 1][jf][which]));

    return lo + (tq * (hi - lo));
}

// notes §3: an 8-bit code (fractional when interpolated) as a 4-bit exponent and a 4-bit mantissa, 16 a doubling
static double decode(double code) {
    double exponent = floor(code / 16.0);

    return (16.0 + (code - (16.0 * exponent))) * exp2(exponent) / 16.0;
}

void ua_filter_set(tUaFilter * f, uint8_t type, double freq, int q, double rate) {
    const uint8_t * frame;
    int             stepQ, cq;
    double          m, x, fb, b2, a1, a2, k, lossDb;
    double complex  p1, p2, root;

    f->stages = ua_filter_stages(type);

    if (f->stages == 0) {
        return;
    }
    q         = (q < 0) ? 0 : ((q > 127) ? 127 : q);
    stepQ     = (f->stages == 3) ? (q - (q >> 2)) : q; // notes §2: the 6-pole's stages take three quarters of Q
    freq      = fmin(255.0, fmax(0.0, freq));
    m         = freq / 255.0;
    frame     = kLowpassFrames[stepQ >> 3];
    cq        = ((stepQ >> 3) == 15) ? 127 : ((stepQ >> 3) << 3);   // notes §2: Q acts in steps of eight, its offsets too
    x         = frame[0] + ((frame[2] - frame[0]) * m) + correction(cq, freq, 0);
    fb        = frame[1] + ((frame[3] - frame[1]) * m) + correction(cq, freq, 1);
    b2        = fmin(1.0, B2_SCALE * decode(x));                   // notes §3: 1 - a2, held so the poles stay real
    a2        = 1.0 - b2;
    a1        = b2 + (DIFF_SCALE * decode(fb)) - 2.0;
    k         = STAGE_RATE / rate;                                  // notes §3: the same poles at the host's rate
    root      = csqrt((double complex)((a1 * a1) - (4.0 * a2)));
    p1        = cpow((-a1 + root) / 2.0, k);
    p2        = cpow((-a1 - root) / 2.0, k);
    f->a1     = -creal(p1 + p2);
    f->a2     = creal(p1 * p2);
    f->g0     = 1.0 + f->a1 + f->a2;
    lossDb    = (f->stages == 1) ? ((kLossDb[stepQ >> 3] + 1) / 2) : (kLossDb[stepQ >> 3] * (f->stages - 1)); // notes §5
    lossDb   *= 1.0 + (0.123 * (192.0 - freq) / 159.0);                                                       // notes §5: a little less at the top
    f->gain   = pow(10.0, -lossDb / 20.0);
    f->glide  = 0;
}

void ua_filter_glide(tUaFilter * f, uint8_t type, double freq, int q, double rate, int frames) {
    tUaFilter to = *f;

    ua_filter_set(&to, type, freq, q, rate);

    if ((to.stages != f->stages) || (frames <= 0)) {   // a new type, or nothing sounding yet: at once
        *f = to;
        return;
    }
    f->step[0] = (to.a1 - f->a1) / frames;
    f->step[1] = (to.a2 - f->a2) / frames;
    f->step[2] = (to.g0 - f->g0) / frames;
    f->step[3] = (to.gain - f->gain) / frames;
    f->glide   = frames;
}

void ua_filter_reset(tUaFilter * f) {
    memset(f->y1, 0, sizeof(f->y1));
    memset(f->y2, 0, sizeof(f->y2));
}

// notes §3: one stage, a pole pair with unity gain at DC
static double stage(const tUaFilter * f, double x, double * y1, double * y2) {
    double y = (f->g0 * x) - (f->a1 * *y1) - (f->a2 * *y2);

    *y2 = *y1;
    *y1 = y;
    return y;
}

void ua_filter_process(tUaFilter * f, float * l, float * r) {
    double y[2] = {*l, (r != NULL) ? *r : 0.0};

    if (f->glide > 0) {   // notes §6
        f->a1   += f->step[0];
        f->a2   += f->step[1];
        f->g0   += f->step[2];
        f->gain += f->step[3];
        f->glide--;
    }

    for (int c = 0; c < ((r != NULL) ? 2 : 1); c++) {
        for (int s = 0; s < f->stages; s++) {
            y[c] = stage(f, y[c], &f->y1[c][s], &f->y2[c][s]);
        }
    }

    *l = (float)(y[0] * f->gain);

    if (r != NULL) {
        *r = (float)(y[1] * f->gain);
    }
}
