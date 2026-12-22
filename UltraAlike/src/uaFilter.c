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
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "uaFilter.h"

#define TYPE_4_POLE         (0x00)
#define TYPE_2_POLE         (0x01)
#define TYPE_6_POLE         (0x02)
#define STAGE_RATE          (44100.0)     // notes §3: the rate the coefficients are measured at
#define B2_SCALE            (2.96885e-05) // notes §3: the two decoded coefficients' scales
#define DIFF_SCALE          (0.000126775)
#define CEILING             (7.0)         // notes §8: where the sections clip, a full-scale sample being 1
#define MATCH_HZ            (1000.0)      // notes §7: where a section's level is kept at another rate
#define NEUTRAL             (0xFFCFFFCFu) // notes §7: a pair of frames that does nothing
#define VOCAL_ZERO          (0xFFC0FFC0u)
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
    switch (type) {
        case TYPE_2_POLE:                  return 1;

        case TYPE_4_POLE:                  return 2;

        case TYPE_6_POLE:                  return 3;

        case 0x08: case 0x09:
        case 0x10: case 0x11: case 0x12:
        case 0x20: case 0x21: case 0x22:
        case 0x40: case 0x41: case 0x42: case 0x48:
        case 0x50: case 0x51:
        case 0x60: case 0x61: case 0x62: case 0x68: return UA_FILTER_SECTIONS;

        default:                           return 0;
    }
}

bool ua_filter_modelled(uint8_t type) {
    return ua_filter_stages(type) > 0;
}

bool ua_filter_morphs(uint8_t type) {
    return (type >= 0x60) && (type <= 0x68) && ua_filter_modelled(type);
}

static bool lowpass(uint8_t type) {
    return type <= TYPE_6_POLE;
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

static void set_lowpass(tUaFilter * f, double freq, int q, double rate) {
    const uint8_t * frame;
    int             stepQ, cq;
    double          m, x, fb, b2, a1, a2, k, lossDb;
    double complex  p1, p2, root;

    stepQ       = (f->stages == 3) ? (q - (q >> 2)) : q; // notes §2: the 6-pole's stages take three quarters of Q
    m           = freq / 255.0;
    frame       = kLowpassFrames[stepQ >> 3];
    cq          = ((stepQ >> 3) == 15) ? 127 : ((stepQ >> 3) << 3); // notes §2: Q acts in steps of eight, its offsets too
    x           = frame[0] + ((frame[2] - frame[0]) * m) + correction(cq, freq, 0);
    fb          = frame[1] + ((frame[3] - frame[1]) * m) + correction(cq, freq, 1);
    b2          = fmin(1.0, B2_SCALE * decode(x));                  // notes §3: 1 - a2, held so the poles stay real
    a2          = 1.0 - b2;
    a1          = b2 + (DIFF_SCALE * decode(fb)) - 2.0;
    k           = STAGE_RATE / rate;                                // notes §3: the same poles at the host's rate
    root        = csqrt((double complex)((a1 * a1) - (4.0 * a2)));
    p1          = cpow((-a1 + root) / 2.0, k);
    p2          = cpow((-a1 - root) / 2.0, k);
    f->now.a1   = -creal(p1 + p2);
    f->now.a2   = creal(p1 * p2);
    f->now.g0   = 1.0 + f->now.a1 + f->now.a2;
    lossDb      = (f->stages == 1) ? ((kLossDb[stepQ >> 3] + 1) / 2) : (kLossDb[stepQ >> 3] * (f->stages - 1)); // notes §5
    lossDb     *= 1.0 + (0.123 * (192.0 - freq) / 159.0);                                                       // notes §5: a little less at the top
    f->now.gain = pow(10.0, -lossDb / 20.0);
}

// notes §7: what a type and its Q make of the five pairs of frames, bottom X and F then top X and F
typedef struct {
    uint32_t pole[UA_FILTER_SECTIONS];
    uint32_t zero[UA_FILTER_SECTIONS];   // the first section has none
    bool     unity;                      // notes §8: every pole pair at unity at DC, not only the first
    int      level;                      // dB
} tFrames;

static uint32_t frames(int xLow, int fLow, int xHigh, int fHigh) {
    return ((uint32_t)(xLow & 0xFF) << 24) | ((uint32_t)(fLow & 0xFF) << 16) | ((uint32_t)(xHigh & 0xFF) << 8) | (uint32_t)(fHigh & 0xFF);
}

static int limit(int v, int lo, int hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

// notes §9: one of a morphing EQ's bands - its frequency at either end, its gain in the same steps at both
static void morph_band(tFrames * w, int section, int low, int high, int gain) {
    int fLow = ((low * 0xD2) >> 7) + 7, fHigh = ((high * 0xD2) >> 7) + 7;
    int xLow = (fLow >> 1) + 0x74, xHigh = (fHigh >> 1) + 0x74;
    int g = limit(gain, -32, 31);

    w->zero[section] = frames(xLow + g, fLow, xHigh + g, fHigh);
    w->pole[section] = frames(xLow - g, fLow, xHigh - g, fHigh);
}

// notes §9: a band of Peak/Shelf - its zeros and poles apart by the shelf
static int shelf_band(int freq, int shelf, int gain, uint32_t * low, uint32_t * high) {
    int f = ((freq * 0xD2) >> 7) + 7, d = (shelf >> 1) - 32;
    int from, to;

    d    -= d >> 2;
    from  = f - d;
    to    = f + d;

    if (f - abs(d) < 2) {
        from = (d > 0) ? 2 : (2 - (2 * d));
        to   = (d > 0) ? (2 + (2 * d)) : 2;
    } else if (f + abs(d) > 0xDD) {
        from = (d > 0) ? (0xDD - (2 * d)) : 0xDD;
        to   = (d > 0) ? 0xDD : (0xDD + (2 * d));
    }
    *low  = ((uint32_t)limit(((from * 0x7C) >> 8) + 0x89 + gain, 0, 255) << 8) | (uint32_t)from;
    *high = ((uint32_t)limit(((to * 0x7C) >> 8) + 0x89 - gain, 0, 255) << 8) | (uint32_t)to;
    return limit((d * freq) >> 6, -255, 32);
}

static tFrames type_frames(uint8_t type, int q, const uint8_t * morph) {
    static const uint8_t kMorph[UA_FILTER_MORPHS] = {0, 64, 64, 64, 127, 64};
    static const int     kEqX[3]                  = {0x77, 0x91, 0xA4};
    const uint8_t *      p                        = (morph != NULL) ? morph : kMorph;
    tFrames              w                        = {
        .pole = {NEUTRAL, NEUTRAL, NEUTRAL}, .zero = {NEUTRAL, NEUTRAL, NEUTRAL}
    };
    int                  half = q >> 1, i = (q - 64) >> 1;

    switch (type) {
        case 0x09:   // 4th order highpass, the second pair; then as the 2nd order
            w.zero[2] = 0x80048004u;
            w.pole[2] = 0x8004FFCFu - ((uint32_t)(q >> 2) * 0x01000100u);
        // fall through
        case 0x08:   // 2nd order highpass
            w.zero[1] = 0x80048004u;
            w.pole[1] = 0x8004FFCFu - ((uint32_t)(q >> 2) * 0x01000100u);
            break;

        case 0x10:   // 2nd order bandpass
            w.pole[0] = 0xFF68FFCFu;
            w.zero[1] = 0xFF68FFCFu;
            w.zero[2] = 0xFF04FF90u;
            w.pole[2] = 0x8808F8C8u - ((uint32_t)half * 0x01000100u);
            w.level   = -(q >> 3);
            break;

        case 0x11:   // 4th order bandpass
            w.pole[0] = 0x8808F8C8u - ((uint32_t)half * 0x01000100u);
            w.zero[1] = 0xFF04FF90u;
            w.zero[2] = 0xFF04FF90u;
            w.pole[2] = w.pole[0];
            w.level   = -(q >> 2);
            break;

        case 0x12:   // contrary bandpass
            w.pole[0] = 0x8808D0C8u - ((uint32_t)q * 0x01000100u);
            w.zero[2] = 0xFFD0FF20u;
            break;

        case 0x20:   // swept EQ: 1 octave, 2 to 1, 3 to 1
        case 0x21:
        case 0x22:
            w.zero[2] = frames(kEqX[type - 0x20] + i, 0x07, 0xDF + i, 0xD7);
            w.pole[2] = frames(kEqX[type - 0x20] - i, 0x07, 0xDF - i, 0xD7);
            w.level   = -3;
            break;

        case 0x40:   // the phasers: the poles closer in and a little lower as Q rises
            w.zero[1] = 0x309030D0u;
            w.pole[1] = 0xC090C0D0u - ((uint32_t)half * 0x01000100u) - ((uint32_t)(q >> 3) * 0x00010001u);
            w.zero[2] = 0x30503090u;
            w.pole[2] = 0xC050C090u - ((uint32_t)half * 0x01000100u) - ((uint32_t)(q >> 3) * 0x00010001u);
            w.level   = -(q >> 3);
            break;

        case 0x41:
            w.zero[1] = 0x309830F2u;
            w.pole[1] = 0xC098C0F2u - ((uint32_t)half * 0x01000100u) - ((uint32_t)(q >> 3) * 0x00010001u);
            w.zero[2] = 0x303030B0u;
            w.pole[2] = 0xC030C0B0u - ((uint32_t)half * 0x01000100u) - ((uint32_t)(q >> 3) * 0x00010001u);
            w.level   = -(q >> 3);
            break;

        case 0x42:   // Bat-Phaser
            w.zero[1] = 0x001000C0u;
            w.pole[1] = 0x7014B0C4u - ((uint32_t)half * 0x01000100u);
            w.zero[2] = 0x003000E0u;
            w.pole[2] = 0x702CB0DCu - ((uint32_t)half * 0x01000100u);
            break;

        case 0x48:   // Flanger Lite
            w.pole[0] = 0xFFCFFAC0u;
            w.zero[1] = 0x240F546Fu;
            w.pole[1] = 0x8F13C074u - ((uint32_t)(q >> 2) * 0x01000100u) + ((uint32_t)(q >> 4) * 0x00010001u);
            w.zero[2] = 0x1403444Fu;
            w.pole[2] = 0x7803A852u - ((uint32_t)(q >> 2) * 0x01000100u) + ((uint32_t)(q >> 4) * 0x00010001u);
            break;

        case 0x50:   // Vocal Ah-Ay-Ee, then Oo-Ah: three formants, Q the size of the body
        case 0x51:
            w.pole[0] = ((type == 0x50) ? 0x709570B1u : 0x90A39099u) + ((uint32_t)(q >> 2) * 0x00010001u);
            w.pole[1] = ((type == 0x50) ? 0x706F709Du : 0x8060908Au) + ((uint32_t)(q >> 2) * 0x00010001u);
            w.pole[2] = ((type == 0x50) ? 0x70547035u : 0x50347060u) + ((uint32_t)(q >> 2) * 0x00010001u);
            w.zero[1] = VOCAL_ZERO;
            w.unity   = true;
            w.level   = 3;
            break;

        case 0x60:   // notes §9: two morphing EQs; with a lowpass; with a lowpass its Q moves
        case 0x61:
        case 0x62:
            morph_band(&w, 1, p[0], p[1], ((p[2] - 64) >> 1) + ((type == 0x60) ? i : 0));
            morph_band(&w, 2, p[3], p[4], ((p[5] - 64) >> 1) + ((type == 0x60) ? i : 0));

            if (type == 0x61) {
                static const uint8_t kTop[16][2] = {
                    {0xFF, 0xCF}, {0xFB, 0xD2}, {0xF8, 0xD5}, {0xF5, 0xD8}, {0xF2, 0xDB}, {0xF0, 0xDD}, {0xEE, 0xE0}, {0xEC, 0xE2},
                    {0xE8, 0xE4}, {0xE4, 0xE7}, {0xE2, 0xE8}, {0xE0, 0xE9}, {0xDF, 0xEB}, {0xDE, 0xEC}, {0xDC, 0xED}, {0xDC, 0xED},
                };
                w.pole[0] = frames(kLowpassFrames[q >> 3][0], kLowpassFrames[q >> 3][1], kTop[q >> 3][0], kTop[q >> 3][1]);
            } else if (type == 0x62) {
                int x = 0x84 + ((q * 0x7B) >> 7), fb = 8 + ((q * 0xC7) >> 7);

                w.pole[0] = frames(x, fb, x, fb);
            }
            w.level   = -3;
            break;

        case 0x68:   // notes §9: Peak/Shelf Morph
        {
            uint32_t zeroLow, poleLow, zeroHigh, poleHigh;
            int      one = shelf_band(p[0], p[1], limit(i + ((p[2] - 64) >> 1), -32, 31), &zeroLow, &poleLow);
            int      two = shelf_band(p[3], p[4], limit(i + ((p[5] - 64) >> 1), -32, 31), &zeroHigh, &poleHigh);

            w.zero[2] = (zeroLow << 16) | zeroHigh;
            w.pole[2] = (poleLow << 16) | poleHigh;
            w.pole[0] = 0xDFCFDFCFu + (uint32_t)(one * 0x10000) + (uint32_t)two;
            w.zero[1] = w.pole[0];
            break;
        }

        default:
            break;
    }
    return w;
}

// notes §7: a pair of roots between its two frames, at 44.1 kHz; returns its level at DC
static double pair_at(uint32_t w, double m, bool pole, double * c1, double * c2) {
    double x    = (double)(w >> 24) + (((double)((w >> 8) & 0xFF) - (double)(w >> 24)) * m);
    double fb   = (double)((w >> 16) & 0xFF) + (((double)(w & 0xFF) - (double)((w >> 16) & 0xFF)) * m);
    double b    = fmin(1.0, B2_SCALE * decode(x));
    double diff = DIFF_SCALE * decode(fb);

    *c2 = 1.0 - b;
    *c1 = b + diff - 2.0;

    if (pole) {   // notes §7: no higher than half the rate
        *c1 = fmin(*c1, fmax(2.0 * sqrt(*c2), 0.9 * (1.0 + *c2)));
    }
    return 1.0 + *c1 + *c2;
}

// notes §7: a negative real root has no partner to keep at another rate - one with the same fall at 10 kHz
static double real_root(double p, double rate) {
    double k = STAGE_RATE / rate;

    if (p >= 0.0) {
        return pow(p, k);
    }
    double r = fmin(-p, 0.98), c0 = cos(2.0 * M_PI * 10000.0 / STAGE_RATE), c = cos(2.0 * M_PI * 10000.0 / rate);
    double t = (1.0 + (r * r) + (2.0 * r * c0)) / ((1.0 + r) * (1.0 + r));
    double half = (t - c) / fmax(1.0 - t, 1e-12), root = (half * half) - 1.0;

    return -fmin(0.98, half - sqrt(fmax(0.0, root)));
}

static void to_rate(double * c1, double * c2, double rate) {
    double under = (*c1 * *c1) - (4.0 * *c2);

    if (rate == STAGE_RATE) {
        return;
    }

    if (under >= 0.0) {
        double p1 = real_root((-*c1 + sqrt(under)) / 2.0, rate), p2 = real_root((-*c1 - sqrt(under)) / 2.0, rate);

        *c1 = -(p1 + p2);
        *c2 = p1 * p2;
    } else {
        double radius = pow(sqrt(*c2), STAGE_RATE / rate), angle = acos(fmax(-1.0, -*c1 / (2.0 * sqrt(*c2)))) * STAGE_RATE / rate;

        *c1 = -2.0 * radius * cos(angle);
        *c2 = radius * radius;
    }
}

// the size of 1 + c1 z^-1 + c2 z^-2 on the unit circle, squared
static double size2(double c1, double c2, double w) {
    double re = 1.0 + (c1 * cos(w)) + (c2 * cos(2.0 * w)), im = (c1 * sin(w)) + (c2 * sin(2.0 * w));

    return (re * re) + (im * im);
}

static void set_sections(tUaFilter * f, uint8_t type, double freq, int q, const uint8_t * morph, double rate) {
    tFrames w     = type_frames(type, q, morph);
    double  m     = freq / 255.0;
    double  match = 2.0 * M_PI * MATCH_HZ;
    double  change = 1.0, level = 1.0;

    memset(&f->now, 0, sizeof(f->now));
    f->used   = 0;
    f->now.g0 = 1.0;

    if (w.pole[0] != NEUTRAL) {
        (void)pair_at(w.pole[0], m, true, &f->now.a1, &f->now.a2);
        to_rate(&f->now.a1, &f->now.a2, rate);
        f->now.g0 = 1.0 + f->now.a1 + f->now.a2;
        f->used  |= 1;
    }

    for (int s = 0; s < UA_FILTER_SECTIONS - 1; s++) {
        tUaFilterSection * c = &f->now.section[s];
        double             was;

        if ((w.zero[s + 1] == NEUTRAL) && (w.pole[s + 1] == NEUTRAL)) {
            continue;
        }
        f->used |= (uint8_t)(2 << s);

        if (w.zero[s + 1] != NEUTRAL) {
            (void)pair_at(w.zero[s + 1], m, false, &c->b1, &c->b2);
        }

        if (w.pole[s + 1] != NEUTRAL) {
            double dc = pair_at(w.pole[s + 1], m, true, &c->a1, &c->a2);

            level *= w.unity ? dc : 1.0;
        }
        was      = size2(c->b1, c->b2, match / STAGE_RATE) / size2(c->a1, c->a2, match / STAGE_RATE);
        to_rate(&c->b1, &c->b2, rate);
        to_rate(&c->a1, &c->a2, rate);
        change  *= was * size2(c->a1, c->a2, match / rate) / fmax(1e-30, size2(c->b1, c->b2, match / rate));
    }

    f->now.g0  *= level * sqrt(change);
    f->now.gain = pow(10.0, w.level / 20.0);
}

void ua_filter_set(tUaFilter * f, uint8_t type, double freq, int q, const uint8_t * morph, double rate) {
    f->stages   = ua_filter_stages(type);
    f->sections = (f->stages > 0) && !lowpass(type);
    f->glide    = 0;

    if (f->stages == 0) {
        return;
    }
    q           = (q < 0) ? 0 : ((q > 127) ? 127 : q);
    freq        = fmin(255.0, fmax(0.0, freq));

    if (f->sections) {
        set_sections(f, type, freq, q, morph, rate);
    } else {
        set_lowpass(f, freq, q, rate);
    }
}

void ua_filter_glide(tUaFilter * f, uint8_t type, double freq, int q, const uint8_t * morph, double rate, int frames) {
    tUaFilter to = *f;

    ua_filter_set(&to, type, freq, q, morph, rate);

    for (int k = 0; to.sections && (k < UA_FILTER_SECTIONS); k++) {   // notes §7: one that starts to act starts empty
        for (int c = 0; ((to.used & ~f->used & (1 << k)) != 0) && (c < 2); c++) {
            to.y1[c][k] = to.y2[c][k] = 0.0;
        }
    }

    if ((to.stages != f->stages) || (to.sections != f->sections) || (to.used != f->used) || (frames <= 0)) {   // a new type, or nothing sounding yet: at once
        *f = to;
        return;
    }

    for (int n = to.sections ? 0 : offsetof(tUaFilterSet, a1) / sizeof(double); n < UA_FILTER_NUMBERS; n++) {
        f->step.number[n] = (to.now.number[n] - f->now.number[n]) / frames;
    }

    f->glide = frames;
}

void ua_filter_reset(tUaFilter * f) {
    memset(f->y1, 0, sizeof(f->y1));
    memset(f->y2, 0, sizeof(f->y2));
}

// notes §3: one stage, a pole pair with unity gain at DC
static double stage(const tUaFilterSet * f, double x, double * y1, double * y2) {
    double y = (f->g0 * x) - (f->a1 * *y1) - (f->a2 * *y2);

    *y2 = *y1;
    *y1 = y;
    return y;
}

// notes §7: one frame of a channel through the sections, clipped as notes §8 has it
static double through_sections(const tUaFilter * f, double x, double * s1, double * s2) {
    x *= f->now.g0;

    if (f->used & 1) {
        double y = x - (f->now.a1 * s1[0]) - (f->now.a2 * s2[0]);

        s2[0] = s1[0];
        s1[0] = y;
        x     = y;
    }

    for (int s = 0; s < UA_FILTER_SECTIONS - 1; s++) {
        const tUaFilterSection * c = &f->now.section[s];

        if (!(f->used & (2 << s))) {
            continue;
        }
        double                   y = x + s1[s + 1];

        s1[s + 1] = (c->b1 * x) - (c->a1 * y) + s2[s + 1];
        s2[s + 1] = (c->b2 * x) - (c->a2 * y);
        x         = y;
    }

    return fmax(-CEILING, fmin(CEILING, x));
}

static void glide(tUaFilter * f) {
    if (f->sections) {
        for (int n = 0; n < UA_FILTER_NUMBERS; n++) {
            f->now.number[n] += f->step.number[n];
        }
    } else {
        f->now.a1   += f->step.a1;
        f->now.a2   += f->step.a2;
        f->now.g0   += f->step.g0;
        f->now.gain += f->step.gain;
    }
    f->glide--;
}

void ua_filter_process(tUaFilter * f, float * l, float * r) {
    double y[2] = {*l, (r != NULL) ? *r : 0.0};

    if (f->glide > 0) {   // notes §6
        glide(f);
    }

    for (int c = 0; c < ((r != NULL) ? 2 : 1); c++) {
        if (f->sections) {
            y[c] = through_sections(f, y[c], f->y1[c], f->y2[c]);
            continue;
        }

        for (int s = 0; s < f->stages; s++) {
            y[c] = stage(&f->now, y[c], &f->y1[c][s], &f->y2[c][s]);
        }
    }

    *l = (float)(y[0] * f->now.gain);

    if (r != NULL) {
        *r = (float)(y[1] * f->now.gain);
    }
}

double ua_filter_response(const tUaFilter * f, double hz, double rate) {
    double w = 2.0 * M_PI * hz / rate, level;

    if (f->stages == 0) {
        return 1.0;
    }

    if (!f->sections) {
        return f->now.gain * pow((f->now.g0 * f->now.g0) / fmax(1e-30, size2(f->now.a1, f->now.a2, w)), f->stages / 2.0);
    }
    level = f->now.g0 * f->now.g0 / ((f->used & 1) ? size2(f->now.a1, f->now.a2, w) : 1.0);

    for (int s = 0; s < UA_FILTER_SECTIONS - 1; s++) {
        const tUaFilterSection * c = &f->now.section[s];

        level *= size2(c->b1, c->b2, w) / size2(c->a1, c->a2, w);
    }

    return f->now.gain * sqrt(level);
}
