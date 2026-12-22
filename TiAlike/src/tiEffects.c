/*
 * TiAlike - the effects.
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
// Notes: Docs/code-notes/tiEffects.md - "// notes §k" refers there.

#include <math.h>
#include <stdbool.h>
#include <string.h>

#include "tiEffects.h"
#include "tiLfo.h"
#include "tiVoices.h"

#define DELAY_COLOR_OFFSET    (0.5)  // notes §25a: third-octave points, fitted to reference renders at 44.1 kHz
#define SHELF_SLOPE           (0.5)  // notes §1
#define LOW_CORNER            (1.75)
#define DIST_UNIT             (0.54)
#define DIST_HIGH_PASS        (14.7)
#define DIST_QUANTISED        (1.026)
#define VERB_LEVEL            (0.87)
#define BANK_LEVEL            (1.0)
#define BANK_FLAT             (1.0) // a section\'s damping at its lowest Q
#define PHASER_TICK           (64u) // notes §14

void ti_effects_init(tTiEffects * e, double rate) {
    memset(e, 0, sizeof(*e));
    e->rate          = rate;
    ti_chorus_init(&e->chorusType, rate);
    e->delayColour   = -1.0;
    e->delaySendDial = -1.0;
    e->delayTime     = -1.0;
}

// notes §15: empty lines and filters for a new sound; the rate and the plug-in's settings stay
void ti_effects_reset(tTiEffects * e) {
    double rate          = e->rate;
    double bpm           = e->bpm;
    bool   delayAllowed  = e->delayAllowed;
    bool   reverbAllowed = e->reverbAllowed;

    ti_effects_init(e, rate);
    e->bpm           = bpm;
    e->delayAllowed  = delayAllowed;
    e->reverbAllowed = reverbAllowed;
}

static void set_coeffs(tTiBiquad * q, double b0, double b1, double b2, double a0, double a1, double a2) {
    q->b0 = b0 / a0;
    q->b1 = b1 / a0;
    q->b2 = b2 / a0;
    q->a1 = a1 / a0;
    q->a2 = a2 / a0;
}

// notes §1: the cookbook's shelves
static void low_shelf(tTiBiquad * q, double hz, double dB, double rate) {
    double A  = pow(10.0, dB / 40.0);
    double w  = 2.0 * M_PI * hz / rate;
    double c  = cos(w);
    double al = (sin(w) / 2.0) * sqrt(((A + (1.0 / A)) * ((1.0 / SHELF_SLOPE) - 1.0)) + 2.0);
    double s  = 2.0 * sqrt(A) * al;

    set_coeffs(q, A * ((A + 1.0) - ((A - 1.0) * c) + s), 2.0 * A * ((A - 1.0) - ((A + 1.0) * c)), A * ((A + 1.0) - ((A - 1.0) * c) - s),
               (A + 1.0) + ((A - 1.0) * c) + s, -2.0 * ((A - 1.0) + ((A + 1.0) * c)), (A + 1.0) + ((A - 1.0) * c) - s);
}

static void high_shelf(tTiBiquad * q, double hz, double dB, double rate) {
    double A  = pow(10.0, dB / 40.0);
    double w  = 2.0 * M_PI * hz / rate;
    double c  = cos(w);
    double al = (sin(w) / 2.0) * sqrt(((A + (1.0 / A)) * ((1.0 / SHELF_SLOPE) - 1.0)) + 2.0);
    double s  = 2.0 * sqrt(A) * al;

    set_coeffs(q, A * ((A + 1.0) + ((A - 1.0) * c) + s), -2.0 * A * ((A - 1.0) + ((A + 1.0) * c)), A * ((A + 1.0) + ((A - 1.0) * c) - s),
               (A + 1.0) - ((A - 1.0) * c) + s, 2.0 * ((A - 1.0) - ((A + 1.0) * c)), (A + 1.0) - ((A - 1.0) * c) - s);
}

// the cookbook's peak, for the Character types
static void peak(tTiBiquad * q, double hz, double dB, double Q, double rate) {
    double A  = pow(10.0, dB / 40.0);
    double w  = 2.0 * M_PI * hz / rate;
    double c  = cos(w);
    double al = sin(w) / (2.0 * Q);

    set_coeffs(q, 1.0 + (al * A), -2.0 * c, 1.0 - (al * A), 1.0 + (al / A), -2.0 * c, 1.0 - (al / A));
}

// notes §1: the middle band's Q rows, in dB - the filters' rows with two broader ones below them
static const double kMidRowQdB[6] = {-11.0, -7.0, -3.0103, -1.0, 4.0, 9.0};

static double mid_point_hz(int p) {
    return (p >= 31) ? 22968.8 : (1000.0 * pow(2.0, (p - 17) / 3.0));
}

// between the points: the panel's reading, the band's own lines being its cosine's
static double mid_point_hz_at(double point) {
    int p = (int)point;

    return mid_point_hz(p) * pow(mid_point_hz(p + 1) / mid_point_hz(p), point - p);
}

static double mid_half_r2(int row, int p, double rate) {
    double w     = 2.0 * M_PI * fmin(mid_point_hz(p), 0.49 * rate) / rate;
    double alpha = sin(w) / (2.0 * pow(10.0, kMidRowQdB[row] / 20.0));

    return 0.5 * (1.0 - alpha) / (1.0 + alpha);
}

static double mid_lerp(double a, double b, double f) {
    return a + (f * (b - a));
}

// notes §1: a band pass of unit peak added to the signal, (G - 1) of it, on the filters' third-octave points and Q rows
static void mid_band(tTiBiquad * q, uint8_t frequency, double dB, uint8_t width, double rate) {
    double point = fmin(fmax((frequency / 4.0) - 1.0, 0.0), 30.999);
    double row   = fmin((5.0 * width / 128.0), 4.999);
    int    p = (int)point, r = (int)row;
    double pf = point - p, rf = row - r;
    double cs    = mid_lerp(cos(2.0 * M_PI * fmin(mid_point_hz(p), 0.49 * rate) / rate),
                            cos(2.0 * M_PI * fmin(mid_point_hz(p + 1), 0.49 * rate) / rate), pf);
    double half  = mid_lerp(mid_lerp(mid_half_r2(r, p, rate), mid_half_r2(r, p + 1, rate), pf),
                            mid_lerp(mid_half_r2(r + 1, p, rate), mid_half_r2(r + 1, p + 1, rate), pf), rf);
    double r2    = 2.0 * half;
    double k     = (pow(10.0, dB / 20.0) - 1.0) * (1.0 - r2) / 2.0;

    q->b0 = 1.0 + k;
    q->b1 = -cs * (1.0 + r2);
    q->b2 = r2 - k;
    q->a1 = -cs * (1.0 + r2);
    q->a2 = r2;
}

static void run(tTiBiquad * q, float * io, uint32_t frames, int ch) {
    double x1 = q->x1[ch], x2 = q->x2[ch], y1 = q->y1[ch], y2 = q->y2[ch];

    for (uint32_t f = 0; f < frames; f++) {
        double x = io[f];
        double y = (q->b0 * x) + (q->b1 * x1) + (q->b2 * x2) - (q->a1 * y1) - (q->a2 * y2);

        x2    = x1;
        x1    = x;
        y2    = y1;
        y1    = y + 1e-30;
        io[f] = (float)y;
    }

    q->x1[ch] = x1;
    q->x2[ch] = x2;
    q->y1[ch] = y1;
    q->y2[ch] = y2;
}

double ti_eq_db(uint8_t byte) {
    return ((double)byte - 64.0) * 0.25;
}

double ti_eq_low_hz(double dial) {
    return 32.0 * pow(1.02117, dial);
}

double ti_eq_mid_hz(double dial) {
    return mid_point_hz_at(fmin(fmax((dial / 4.0) - 1.0, 0.0), 30.999));
}

double ti_eq_high_hz(double dial) {
    return 1831.0 * pow(1.02045, dial);
}

// notes §1
static void equalise(tTiEffects * e, const uint8_t * b, float * left, float * right, uint32_t frames) {
    double nyquist = 0.45 * e->rate;

    if (!e->ready || (e->lowKey[0] != b[95]) || (e->lowKey[1] != b[45])) {
        low_shelf(&e->low, LOW_CORNER * ti_eq_low_hz(b[45]), ti_eq_db(b[95]), e->rate);
        e->lowKey[0] = b[95];
        e->lowKey[1] = b[45];
    }

    if (!e->ready || (e->highKey[0] != b[96]) || (e->highKey[1] != b[46])) {
        high_shelf(&e->high, fmin(ti_eq_high_hz(b[46]) / LOW_CORNER, nyquist), ti_eq_db(b[96]), e->rate);
        e->highKey[0] = b[96];
        e->highKey[1] = b[46];
    }

    if (!e->ready || (e->midKey[0] != b[92]) || (e->midKey[1] != b[93]) || (e->midKey[2] != b[94])) {
        mid_band(&e->mid, b[93], ti_eq_db(b[92]), b[94], e->rate);
        e->midKey[0] = b[92];
        e->midKey[1] = b[93];
        e->midKey[2] = b[94];
    }
    e->ready = 1u;

    if (b[95] != 64) {
        run(&e->low, left, frames, 0);
        run(&e->low, right, frames, 1);
    }

    if (b[92] != 64) {
        run(&e->mid, left, frames, 0);
        run(&e->mid, right, frames, 1);
    }

    if (b[96] != 64) {
        run(&e->high, left, frames, 0);
        run(&e->high, right, frames, 1);
    }
}

// notes §2: Low Pass and High Pass are first-order filters, their corners moved by Intensity
static double corner_of(const double * hz, double intensity) {
    static const double kAt[6] = {0, 16, 48, 80, 112, 127};

    for (int i = 1; i < 6; i++) {
        if (intensity <= kAt[i]) {
            return hz[i - 1] * pow(hz[i] / hz[i - 1], (intensity - kAt[i - 1]) / (kAt[i] - kAt[i - 1]));
        }
    }

    return hz[5];
}

double ti_dist_corner(bool low, double intensity) {
    static const double kLow[6]  = {20000.0, 15000.0, 1700.0, 285.0, 47.0, 21.0};
    static const double kHigh[6] = {10.0, 50.0, 280.0, 1900.0, 10500.0, 44000.0};

    return corner_of(low ? kLow : kHigh, intensity);
}

static void one_pole(double hz, bool low, double mix, double rate, double * state, float * io, uint32_t frames) {
    double a = 1.0 - exp(-2.0 * M_PI * fmin(hz, 0.45 * rate) / rate);

    for (uint32_t f = 0; f < frames; f++) {
        double x = io[f];

        *state += a * (x - *state);
        io[f]   = (float)(x + (mix * ((low ? *state : (x - *state)) - x)));
    }
}

// notes §12
double ti_dist_high_pass_pole(double amount, double rate) {
    double hz = (amount <= 0.0) ? 0.0 : fmin(711.0 * pow(6.0, (amount - 64.0) / 32.0), 0.4715 * 48000.0) * rate / 48000.0;
    double t  = tan(M_PI * hz / rate);

    return (1.0 - t) / (1.0 + t);
}

static void high_pass(double amount, double mix, double rate, double * state, double * last, float * io, uint32_t frames) {
    double p = ti_dist_high_pass_pole(amount, rate);
    double g = 0.5 * (1.0 + p);

    for (uint32_t f = 0; f < frames; f++) {
        double x = io[f];

        *state = (g * (x - *last)) + (p * *state);
        *last  = x;
        io[f]  = (float)(x + (mix * (*state - x)));
    }
}

// notes §2: every curve but the filters and the Overdrives, as its parameters at one Intensity
typedef struct {
    uint8_t curve;
    double  drive;
    double  w, level;
    double  step;
    double  hold;
} tDistShape;

static double breakpoints(const double * at, const double * log2To, int n, double intensity) {
    for (int i = 1; i < n; i++) {
        if (intensity <= at[i]) {
            return exp2(log2To[i - 1] + (((intensity - at[i - 1]) / (at[i] - at[i - 1])) * (log2To[i] - log2To[i - 1])));
        }
    }

    return exp2(log2To[n - 1]);
}

#define HOLD_SCALE    (1.03)   // tiVoices notes §25

static void shape_at(uint8_t curve, double intensity, tDistShape * d) {
    static const double kOldStepAt[] = {0, 24, 32, 40, 48, 56, 64, 72, 80, 88, 96, 104, 112, 120, 127};
    static const double kOldStep[]   = {-9.5, -6.74, -6.15, -5.74, -5.16, -4.89, -4.57, -4.38, -4.16, -3.89, -3.57, -3.38, -3.16, -2.74, -2.24};
    static const double kOldHoldAt[] = {0, 8, 16, 127};
    static const double kOldHold[]   = {0.0, 1.63, 2.18, 6.99};
    static const double kHoldAt[]    = {0, 24, 112, 127};
    static const double kHold[]      = {0.0, 1.52, 8.85, 10.1};

    d->curve = curve;
    d->drive = intensity / 127.0;
    d->w     = 7.3 * pow(10.0, (intensity - 48.0) / 32.0);
    d->level = 0.14 + (0.415 * pow(3.2, (32.0 - intensity) / 16.0));

    if (curve == 6) {
        d->w     = 14.0 * pow(10.0, 0.9 * d->drive);
        d->level = 0.1148 * (1.0 - (0.245 * d->drive));
    } else if (curve == 8) {
        d->step = breakpoints(kOldStepAt, kOldStep, 15, intensity);
    } else if (curve == 9) {
        d->hold = breakpoints(kOldHoldAt, kOldHold, 4, intensity);
    } else if (curve == 18) {
        d->hold = breakpoints(kHoldAt, kHold, 4, intensity);
    } else if (curve == 19) {
        d->step = (intensity <= 64.0) ? (0.04317 * exp2((intensity - 64.0) / 12.0)) : (0.04317 * exp2((intensity - 64.0) / 24.0));
    }
}

double ti_dist_step(double intensity) {
    tDistShape d;

    shape_at(8, intensity, &d);
    return d.step;
}

double ti_dist_hold(double intensity) {
    tDistShape d;

    shape_at(9, intensity, &d);
    return HOLD_SCALE * d.hold;
}

static double triangle(double phase) {
    return (2.0 / M_PI) * asin(sin(phase));
}

// notes §2
static double dist_shape(const tDistShape * d, double x) {
    double v = d->w * x;

    switch (d->curve) {
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
            return ti_saturate_curve(x, d->curve, d->drive, DIST_UNIT);

        case 6:
        case 15:
            return d->level * sin(v);

        case 7:
            return ((1.0 - (d->drive * d->drive)) * x) + (d->drive * (1.0 + (0.95 * d->drive)) * (0.18 - fabs(x)));

        case 8:
        case 19:
            return DIST_QUANTISED * floor((x / d->step) + 0.5) * d->step;

        case 25:
            return d->level * sin(fmin(fmax(v, -0.5 * M_PI), 0.5 * M_PI));

        case 13:
            return d->level * sin(fmin(fmax(v, -1.5 * M_PI), 1.5 * M_PI));

        case 14:
            return d->level * triangle(fmin(fmax(0.5 * M_PI * v, -1.5 * M_PI), 1.5 * M_PI));

        case 16:
            return d->level * triangle(0.5 * M_PI * v);

        case 17:
            return d->level * ((2.0 * (((0.5 * v) + 0.5) - floor((0.5 * v) + 0.5))) - 1.0);

        default:
            return x;
    }
}

// notes §2: a low Intensity where nothing has reached the curve yet runs straight through
static bool dist_direct(uint8_t curve, double intensity) {
    switch (curve) {
        case 7:
        case 8:
        case 9:
        case 18:
        case 19:
            return true;

        case 14:
        case 16:
        case 17:
            return intensity <= 36.0;

        case 13:
        case 15:
            return intensity <= 16.0;

        default:
            return false;
    }
}

// notes §2b: the Overdrives, each the instrument's own chain of first-order filters around a shaper
#define OD_UNIT           (3.73)   // our level against the instrument's at the shaper
#define OD_TILT_CENTRE    (82.42)
#define OD_MAX_STAGES     (6)

enum {
    OD_LP,
    OD_HP,
    OD_TILT,
    OD_BAND,
    OD_SPLIT,
    OD_TABLE,
    OD_PARABOLA
};

typedef struct {
    uint8_t kind;
    double  b0, b1, b2, a1, a2;   // OD_SPLIT: b0..b1 the low-pass half, b2/a2 the high-pass half's gains
} tOdStage;

typedef struct {
    tOdStage stage[OD_MAX_STAGES];
    int      n;
    double   y34, y35;   // the shaper's drive and output level
} tOdChain;

static const double kOdCurve[65] = {
    0.000000, 0.116243, 0.216864, 0.304305, 0.380573, 0.447325, 0.505937, 0.557556, 0.603145, 0.643516, 0.679354,
    0.711244, 0.739681, 0.765091, 0.787840, 0.808244, 0.826576, 0.843070, 0.857934, 0.871346, 0.883464, 0.894426,
    0.904351, 0.913349, 0.921511, 0.928923, 0.935657, 0.941781, 0.947351, 0.952421, 0.957038, 0.961243, 0.965073,
    0.968563, 0.971743, 0.974640, 0.977279, 0.979681, 0.981869, 0.983858, 0.985667, 0.987310, 0.988801, 0.990152,
    0.991375, 0.992480, 0.993476, 0.994373, 0.995177, 0.995897, 0.996539, 0.997109, 0.997612, 0.998055, 0.998441,
    0.998774, 0.999060, 0.999301, 0.999501, 0.999663, 0.999791, 0.999885, 0.999951, 0.999988, 1.000000,
};

// notes §2b: five points over 0..4, linear in the value or in its logarithm
static double od_points(const double * v, double at, bool logarithmic) {
    int    i = (int)fmin(floor(fmax(at, 0.0)), 3.0);
    double f = fmin(fmax(at, 0.0), 4.0) - i;

    return logarithmic ? (v[i] * pow(v[i + 1] / v[i], f)) : (v[i] + (f * (v[i + 1] - v[i])));
}

static double od_k(double hz, double rate) {
    return tan(M_PI * fmin(hz, 0.49 * rate) / rate);
}

static void od_add(tOdChain * o, uint8_t kind, double hz, double gain, double rate) {
    tOdStage * s = &o->stage[o->n++];
    double     k = od_k(hz, rate);

    s->kind = kind;
    s->a1   = (1.0 - k) / (1.0 + k);
    s->b0   = gain * ((kind == OD_LP) ? (k / (1.0 + k)) : (1.0 / (1.0 + k)));
    s->b1   = (kind == OD_LP) ? s->b0 : -s->b0;
}

static void od_tilt(tOdChain * o, double hz, double rate) {
    tOdStage * s = &o->stage[o->n++];
    double     k = od_k(hz, rate);
    double     r = sqrt(hz / OD_TILT_CENTRE);

    s->kind = OD_TILT;
    s->a1   = (1.0 - k) / (1.0 + k);
    s->b0   = ((k / r) + r) / (1.0 + k);
    s->b1   = ((k / r) - r) / (1.0 + k);
}

static void od_split(tOdChain * o, double lowHz, double lowGain, double highHz, double highGain, double rate) {
    tOdStage * s = &o->stage[o->n++];
    double     k = od_k(lowHz, rate), h = od_k(highHz, rate);

    s->kind = OD_SPLIT;
    s->b0   = lowGain * k / (1.0 + k);
    s->a1   = (1.0 - k) / (1.0 + k);
    s->b2   = highGain / (1.0 + h);
    s->a2   = (1.0 - h) / (1.0 + h);
}

static void od_band(tOdChain * o, double hz, double q, double rate) {
    tOdStage * s  = &o->stage[o->n++];
    double     w  = 2.0 * M_PI * fmin(hz, 0.49 * rate) / rate;
    double     al = sin(w) / (2.0 * q);

    s->kind = OD_BAND;
    s->b0   = al / (1.0 + al);
    s->a1   = 2.0 * cos(w) / (1.0 + al);
    s->a2   = -(1.0 - al) / (1.0 + al);
}

// notes §2b: the shaper's drive and level from Intensity
static void od_drive(tOdChain * o, double intensity, double offset) {
    double d  = fmax(0.0, -0.1875 + (0.625 * intensity / 128.0) + 0.173828125);
    double a0 = fmax(0.0, 0.408203125 - d);
    double g  = (a0 <= 0.375) ? ((4.0 / 3.0) * a0 * a0) : (a0 - 0.1875);

    o->y34 = exp2((64.0 / 3.0) * (d - offset - 0.703125));
    o->y35 = exp2((64.0 / 3.0) * (g - 0.220703125));
}

static void od_chain(uint8_t curve, double intensity, double tone, double rate, tOdChain * o) {
    static const double kMintTone[]    = {440.12, 622.2, 784.2, 1108.3, 3520.7};
    static const double kCurryTilt[]   = {82.42, 151.17, 246.99, 359.54, 932.5};
    static const double kSaffronLow[]  = {1.0, 0.640625, 0.546875, 0.3125, 0.140625};
    static const double kSaffronHigh[] = {0.0, 0.15625, 0.34375, 0.546875, 0.6875};
    static const double kOnionLow[]    = {1.0, 0.75, 0.5625, 0.3359375, 0.125};
    static const double kOnionHigh[]   = {0.0, 0.1640625, 0.390625, 0.625, 0.90625};
    static const double kPepperTilt[]  = {1760.28, 1760.28, 1046.69, 523.36, 82.42};
    static const double kPepperQ[]     = {0.031384, 0.195092, 0.195092, 0.489069, 0.695501};
    static const double kPepperTone[]  = {413.9, 696.2, 2628.3, 3508.3, 9366.3};
    double              i = intensity / 32.0, t = tone / 32.0;

    o->n = 0;
    od_drive(o, intensity, ((curve == 12) || (curve >= 23)) ? 0.046875 : 0.140625);

    switch (curve) {
        case 12:   // Wide: the parabola alone, and straight through at Intensity 0

            if (intensity > 0.0) {
                o->stage[o->n++].kind = OD_PARABOLA;
            }
            break;

        case 20:   // Mint
            od_tilt(o, 1077.38, rate);
            od_add(o, OD_LP, 5275.08, 1.0, rate);
            o->stage[o->n++].kind = OD_TABLE;
            od_add(o, OD_LP, od_points(kMintTone, 2.0 * t, true), 1.0, rate);
            od_add(o, OD_HP, 49.01, 1.0, rate);
            break;

        case 21:   // Curry
            od_tilt(o, od_points(kCurryTilt, i, true), rate);
            od_add(o, OD_LP, 2217.5, 1.0, rate);
            od_add(o, OD_HP, 87.0, 1.0, rate);
            o->stage[o->n++].kind = OD_TABLE;
            break;

        case 22:   // Saffron
            od_tilt(o, 830.76, rate);
            o->stage[o->n++].kind = OD_TABLE;
            od_split(o, 292.7, od_points(kSaffronLow, t, false), 984.5, od_points(kSaffronHigh, t, false), rate);
            od_add(o, OD_LP, 14035.8, M_SQRT2 * 2.0, rate);
            break;

        case 23:   // Onion
            od_add(o, OD_LP, 464.64, 1.0, rate);
            od_add(o, OD_HP, 155.1, 1.0, rate);
            o->stage[o->n++].kind = OD_PARABOLA;
            od_split(o, 521.5, od_points(kOnionLow, t, false), 1314.2, od_points(kOnionHigh, t, false), rate);
            od_add(o, OD_LP, 11139.0, 2.0, rate);
            break;

        default:   // Pepper
            od_tilt(o, od_points(kPepperTilt, i, true), rate);
            od_band(o, 585.56, od_points(kPepperQ, i, true), rate);
            o->stage[o->n++].kind = OD_PARABOLA;
            od_add(o, OD_LP, od_points(kPepperTone, 2.0 * t, true), 1.0, rate);
            break;
    }
}

static double od_run(const tOdChain * o, double(*st)[4], double x) {
    for (int k = 0; k < o->n; k++) {
        const tOdStage * s = &o->stage[k];
        double *         m = st[k];
        double           y;

        switch (s->kind) {
            case OD_TABLE:
            {
                double v = 64.0 * fmin(fabs(32768.0 * o->y34 * x / OD_UNIT), 1.0);
                int    j = (int)fmin(v, 63.0);

                y = copysign(OD_UNIT * o->y35 * (kOdCurve[j] + ((v - j) * (kOdCurve[j + 1] - kOdCurve[j]))), x);
                break;
            }

            case OD_PARABOLA:
            {
                double u = fmin(fmax(32768.0 * o->y34 * x / OD_UNIT, -1.0), 1.0);

                y = OD_UNIT * o->y35 * ((2.0 * u) - (u * fabs(u)));
                break;
            }

            case OD_BAND:
                y    = (s->b0 * (x - m[1])) + (s->a1 * m[2]) + (s->a2 * m[3]);
                m[1] = m[0];
                m[0] = x;
                m[3] = m[2];
                m[2] = y;
                break;

            case OD_SPLIT:
                m[2] = (s->b0 * (x + m[0])) + (s->a1 * m[2]);
                m[3] = (s->b2 * (x - m[0])) + (s->a2 * m[3]);
                m[0] = x;
                y    = m[2] + m[3];
                break;

            default:
                y    = (s->b0 * x) + (s->b1 * m[0]) + (s->a1 * m[1]);
                m[0] = x;
                m[1] = y;
                break;
        }
        x = y;
    }

    return x;
}

// notes §2a: the Bit Reducer's share of the reduced signal against Quality, 0..1
static double dist_quality_share(double q) {
    return fmin(1.0, ((1.0947 * q) + (1.0389 * q * q) - (1.1529 * q * q * q)) / 0.9894);
}

// notes §2: the shaper, a delay and a high-pass
static void shaped(tTiEffects * e, int ch, uint8_t curve, double intensity, double mix, const uint8_t * c, float * io, uint32_t frames) {
    tDistShape d;
    double     a       = 1.0 - exp(-2.0 * M_PI * DIST_HIGH_PASS / e->rate);
    bool       direct  = dist_direct(curve, intensity);
    double     quality = (c[73] >= 127) ? 1.0 : (c[73] / 128.0);           // notes §2a
    double     share   = dist_quality_share(quality);

    bool       od      = (curve == 12) || ((curve >= 20) && (curve <= 24));   // notes §2b
    tOdChain   chain;

    shape_at(curve, intensity, &d);

    // notes §2: Treble Booster tilts what goes in, High Cut smooths what comes out
    double     m       = c[70] / 127.0;
    double     lows    = 1.0 - (0.75 * m);
    double     highs   = 1.0 + (2.4 * m);
    double     tilt    = 1.0 - exp(-2.0 * M_PI * 130.0 * pow(fmax(m, 0.01) / 0.25, 1.2) / e->rate);
    double     w       = 2.0 * M_PI * fmin(750.0 * pow(2.0, (127.0 - (double)c[71]) / 21.0), 0.45 * e->rate) / e->rate;
    double     al      = sin(w) / 1.414;
    double     co      = cos(w);
    double     n0      = 1.0 + al;
    double     cutB    = 0.5 * (1.0 - co) / n0;
    double     cutA1   = -2.0 * co / n0;
    double     cutA2   = (1.0 - al) / n0;
    bool       reducer = (curve == 8) || (curve == 9) || (curve == 18) || (curve == 19);           // notes §2
    bool       useTilt = (c[70] != 0) && !reducer;
    bool       useCut  = (c[71] != 0) && !reducer;

    if (od) {
        od_chain(curve, intensity, c[74], e->rate, &chain);
    }

    for (uint32_t f = 0; f < frames; f++) {
        double x = io[f];
        double y;

        if ((curve == 9) || (curve == 18)) {
            e->distHeld[ch] += 1.0;

            double held = e->distState[ch];

            if (curve == 18) {   // notes §2a: Quality glides to each new value, over a share of the hold
                double glide = (1.0 - quality) * (1.0 - quality) * d.hold * e->rate / 48000.0;

                held             = (e->distRamp[ch] < glide) ? (e->distFrom[ch] + ((e->distState[ch] - e->distFrom[ch]) * (e->distRamp[ch] / glide))) : e->distState[ch];
                e->distRamp[ch] += 1.0;
            }

            if (e->distHeld[ch] >= (d.hold * e->rate / 48000.0)) {
                e->distHeld[ch] -= d.hold * e->rate / 48000.0;
                e->distFrom[ch]  = held;
                e->distRamp[ch]  = 0.0;
                e->distState[ch] = x;
            }
            e->distHigh[ch] += a * (held - e->distHigh[ch]);
            y                = held - e->distHigh[ch];
        } else {
            double in = x;

            if (useTilt) {
                e->treble[ch] += tilt * (in - e->treble[ch]);
                in             = (lows * e->treble[ch]) + (highs * (in - e->treble[ch]));
            }
            y = od ? od_run(&chain, e->odState[ch], in) : dist_shape(&d, in);
            y = (curve == 19) ? (in + (share * (y - in))) : y;   // notes §2a: Quality fades the Bit Reducer in
        }

        if (!direct) {
            double out = e->distLine[ch][e->distAt[ch]];

            e->distLine[ch][e->distAt[ch]] = (float)y;
            e->distAt[ch]                  = (e->distAt[ch] + 1u) % TI_DIST_DELAY;
            e->distHigh[ch]               += a * (out - e->distHigh[ch]);
            y                              = out - e->distHigh[ch];
        } else if (curve == 7) {
            e->distHigh[ch] += a * (y - e->distHigh[ch]);   // notes §2: the Rectifier keeps the high-pass, though not the delay
            y                = y - e->distHigh[ch];
        }

        if (useCut) {
            double * h   = e->highCut[ch];
            double   out = (cutB * y) + h[0];

            h[0] = (2.0 * cutB * y) - (cutA1 * out) + h[1];
            h[1] = (cutB * y) - (cutA2 * out);
            y    = out;
        }
        io[f] = (float)(x + (mix * (y - x)));
    }
}

static void distort(tTiEffects * e, int ch, const uint8_t * b, const uint8_t * c, float * io, uint32_t frames) {
    int    curve = (int)b[100];
    double mix   = c[72] / 127.0;

    if ((curve < 1) || (curve > TI_DIST_CURVES) || (mix == 0.0)) {
        return;
    }

    if (curve == 10) {
        one_pole(ti_dist_corner(true, b[101]), true, mix, e->rate, &e->distState[ch], io, frames);
    } else if (curve == 11) {
        high_pass(b[101], mix, e->rate, &e->distState[ch], &e->distLast[ch], io, frames);
    } else {
        shaped(e, ch, (uint8_t)curve, b[101], mix, c, io, frames);
    }
}

// notes §13: the chorus's and the phaser's rate
double ti_chorus_rate(double dial) {
    return 0.5 * ti_lfo_rate_hz(dial);
}

#define FX_GLIDE_SECONDS    (0.01)       // notes §25

// notes §25: each value one step of a 10 ms glide toward its target - or onto it, the first time
static void glide_all(double * now, const double * target, int n, bool * gliding, double rate) {
    double g = *gliding ? (1.0 - exp(-1.0 / (FX_GLIDE_SECONDS * rate))) : 1.0;

    for (int i = 0; i < n; i++) {
        now[i] += g * (target[i] - now[i]);
    }

    *gliding = true;
}

#define PHASER_RIGHT     (2.0 / 128.0)         // notes §14
#define PHASER_OFFSET    (69238.0 / 8388608.0)
#define PHASER_EVEN      (0.707)               // notes §3: either side's level at Mix 64

static const double kPhaserWidthDb[7] = {11.0, 7.0, 3.0, 1.0, -4.0, -9.0, -14.0};   // notes §14: 1/Q down the Spread rows

// notes §14: column k's centre, three columns to the octave
static double phaser_column_hz(int k, double rate) {
    return fmin(fmin(18.52 * exp2(k / 3.0), 21609.0), 0.49 * rate);
}

static double phaser_a2(int k, int row, double rate) {
    double t = tan(M_PI * phaser_column_hz(k, rate) / rate);
    double w = t * pow(10.0, kPhaserWidthDb[row] / 20.0);

    return (1.0 - w + (t * t)) / (1.0 + w + (t * t));
}

// notes §14: once every 64 samples, both sides' coefficients from the sweep, Frequency, Depth and Spread
static void phaser_tune(tTiEffects * e, const uint8_t * b) {
    e->phaseLfo += ti_chorus_rate(b[86]) * PHASER_TICK / e->rate;
    e->phaseLfo -= floor(e->phaseLfo);

    double p      = e->phaseLfo;
    double up     = (p < 0.5) ? (1.0 - (2.0 * p)) : ((2.0 * p) - 1.0);
    double floor_ = e->phaserNow[2] / 128.0;
    double word   = floor_ + (up * (1.0 - floor_) * e->phaserNow[1] / 128.0);
    double row    = 5.0 * (1.0 - (e->phaserNow[4] / 128.0));
    int    r      = (int)fmin(row, 5.0);
    double rf     = row - r;

    for (int ch = 0; ch < 2; ch++) {
        double at  = fmin(fmax(word + (ch * PHASER_RIGHT) + PHASER_OFFSET, 0.0), 1.0 - (1.0 / 8388608.0));
        double pos = (512.0 + floor(at * 7424.0)) / 256.0;
        int    k   = (int)pos;
        double kf  = pos - k;
        double a2  = mid_lerp(mid_lerp(phaser_a2(k, r, e->rate), phaser_a2(k + 1, r, e->rate), kf),
                              mid_lerp(phaser_a2(k, r + 1, e->rate), phaser_a2(k + 1, r + 1, e->rate), kf), rf);
        double c   = mid_lerp(cos(2.0 * M_PI * phaser_column_hz(k, e->rate) / e->rate),
                              cos(2.0 * M_PI * phaser_column_hz(k + 1, e->rate) / e->rate), kf);

        e->apA2[ch] = a2;
        e->apA1[ch] = -c * (1.0 + a2);
    }
}

static void phaser(tTiEffects * e, const uint8_t * b, float * left, float * right, uint32_t frames) {
    if (b[85] == 0) {
        return;
    }
    int    sections  = ((b[84] > 5) ? 5 : b[84]) + 1;
    double target[5] = {b[85], b[87], b[88], b[89], b[90]};

    for (uint32_t f = 0; f < frames; f++) {
        glide_all(e->phaserNow, target, 5, &e->phaserGliding, e->rate);                         // notes §25
        double mix      = (e->phaserNow[0] >= 127.0) ? 1.0 : ((e->phaserNow[0] - 64.0) / 64.0); // notes §3
        double dry      = (mix < 0.0) ? (PHASER_EVEN - ((1.0 - PHASER_EVEN) * mix)) : (PHASER_EVEN * (1.0 - mix));
        double wet      = (mix < 0.0) ? (PHASER_EVEN * (1.0 + mix)) : (PHASER_EVEN + ((1.0 - PHASER_EVEN) * mix));
        double feedback = 0.9375 * (e->phaserNow[3] - 64.0) / 64.0;

        if (e->phaserLeft == 0u) {
            e->phaserLeft = PHASER_TICK;
            phaser_tune(e, b);
        }
        e->phaserLeft--;

        for (int ch = 0; ch < 2; ch++) {
            float * io = (ch == 0) ? left : right;
            double  x  = io[f];
            double  y  = x + (feedback * e->phaserLast[ch]);   // notes §3
            double  a1 = e->apA1[ch];
            double  a2 = e->apA2[ch];

            for (int i = 0; i < sections; i++) {
                double * st  = e->apState[ch][i];
                double   out = (a2 * y) + (a1 * st[0]) + st[1] - (a1 * st[2]) - (a2 * st[3]);

                st[1] = st[0];
                st[0] = y;
                st[3] = st[2];
                st[2] = out + 1e-30;
                y     = out;
            }

            e->phaserLast[ch] = y;
            io[f]             = (float)((dry * x) + (wet * y));
        }
    }
}

// notes §13: 1 at the longest delay, all starting from phase 0
static double chorus_wave(double phase, uint8_t shape) {
    switch (shape) {
        case 0:  return cos(2.0 * M_PI * phase);

        case 2:  return 1.0 - (2.0 * ((phase < 0.5) ? (phase + 0.5) : (phase - 0.5)));

        case 3:  return (phase < 0.5) ? -1.0 : 1.0;

        default: return (phase < 0.5) ? (1.0 - (4.0 * phase)) : ((4.0 * phase) - 3.0);
    }
}

// notes §4: a line read at a moving delay, the two sides in antiphase
static bool chorus_active(const uint8_t * a) {
    return (a[105] != 0) && (a[103] != eTiChorusOff) && !((a[103] > eTiChorusClassic) && (a[103] <= eTiChorusRotary));
}

#define CHORUS_GLIDE_SECONDS    (0.01)   // notes §13

static void chorus(tTiEffects * e, const uint8_t * a, float * left, float * right, uint32_t frames) {
    if (ti_chorus_runs(a)) {
        ti_chorus_render(&e->chorusType, a, left, right, frames);
        return;
    }

    if (!chorus_active(a)) {
        return;
    }
    double m     = a[105] / 127.0;
    double dry   = cos(0.5 * M_PI * m);
    double wet   = sin(0.5 * M_PI * m);
    double delay = 8.0 * a[108] * e->rate / 48000.0;
    double swing = 0.5 * delay * (a[107] / 127.0);   // notes §13
    double rate  = ti_chorus_rate(a[106]);
    double back  = 0.85 * ((double)a[109] - 64.0) / 64.0;
    double glide = 1.0 - exp(-1.0 / (CHORUS_GLIDE_SECONDS * e->rate));

    if (!e->chorusGliding) {
        e->chorusDelay   = delay;
        e->chorusSwing   = swing;
        e->chorusGliding = true;
    }

    for (uint32_t f = 0; f < frames; f++) {
        e->chorusDelay += glide * (delay - e->chorusDelay);
        e->chorusSwing += glide * (swing - e->chorusSwing);

        for (int ch = 0; ch < 2; ch++) {
            float *  io   = (ch == 0) ? left : right;
            double   wave = chorus_wave(e->chorusLfo, a[110]);
            double   at   = e->chorusDelay - e->chorusSwing + (((ch == 0) ? e->chorusSwing : -e->chorusSwing) * wave);
            double   from = (double)e->chorusAt + TI_CHORUS_LINE - fmin(fmax(at, 1.0), TI_CHORUS_LINE - 2.0);
            uint32_t i    = (uint32_t)from;
            double   frac = from - i;
            double   x    = io[f];
            double   y    = e->chorusLine[ch][i % TI_CHORUS_LINE] + (frac * (e->chorusLine[ch][(i + 1u) % TI_CHORUS_LINE] - e->chorusLine[ch][i % TI_CHORUS_LINE]));

            e->chorusLine[ch][e->chorusAt] = (float)(x + (back * y));
            io[f]                          = (float)((dry * x) + (wet * y));
        }

        e->chorusAt     = (e->chorusAt + 1u) % TI_CHORUS_LINE;
        e->chorusLfo   += rate / e->rate;
        e->chorusLfo   -= floor(e->chorusLfo);
    }
}

// notes §5: each type's level in dB at octaves from 33 Hz
static const double kCharacter[7][8]   = {
    { 0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0},
    { 0.0,  0.2,  0.5,  0.9,  1.0,  0.9,  0.6,  0.0},
    {-1.8, -1.3, -0.1,  1.1,  1.5,  1.0, -0.4, -2.7},
    { 0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0},
    {-1.3, -3.5, -1.0, -2.5, -1.7, -0.1,  1.1,  2.8},
    {-0.3,  0.9,  0.9,  0.1, -1.4, -2.1, -0.3,  4.7},
    {-5.3, -8.1, -3.3,  1.9,  2.5,  3.3,  0.5, -2.4},
};

// notes §5: Speaker Cabinet's fixed low pair, and laws in Tune for its numerator and moving pair
static const double kCabinetWarp[3]    = {0.111888, 1.345870, -2.023352};
static const double kCabinetQ[3]       = {0.001521, 0.004340, 0.698055};
static const double kCabinetSoft[3][6] = {
    {-0.03210485,  0.02930774, -0.03684868, 0.08745830, 0.17507678, 0.19011669},
    { 0.00274723, -0.00111108,  0.00660622, 0.00538059, 0.00497473, 0.00197482},
    {-0.02980966,  0.02698614, -0.03276562, 0.07901201, 0.15947394, 0.17608467},
};
static const double kCabinetHard[3][6] = {
    {-0.07503038,  0.03336402, -0.05890525, 0.24020877, 0.52565904, 0.47848226},
    { 0.00088862, -0.00033098,  0.00222439, 0.00185638, 0.00180595, 0.00077184},
    {-0.07434968,  0.03589706, -0.05980793, 0.23377588, 0.50980170, 0.46442431},
};

// notes §10: moves a filter designed at 48 kHz to the running rate, keeping its response in hertz
static void at_this_rate(double * num, double * den, int order, double rate) {
    if (rate == 48000.0) {
        return;
    }
    double k           = rate / 48000.0;
    double alpha       = (1.0 - k) / (1.0 + k);
    double power[7][7] = {{0.0}};         // (z^-1 + alpha)^i (1 + alpha z^-1)^(order - i)
    double outN[7] = {0.0}, outD[7] = {0.0};

    for (int i = 0; i <= order; i++) {
        double p[7] = {1.0};

        for (int f = 0; f < i; f++) {
            for (int j = order; j >= 0; j--) {
                p[j] = (alpha * p[j]) + ((j > 0) ? p[j - 1] : 0.0);
            }
        }

        for (int f = i; f < order; f++) {
            for (int j = order; j >= 0; j--) {
                p[j] = p[j] + (alpha * ((j > 0) ? p[j - 1] : 0.0));
            }
        }

        memcpy(power[i], p, sizeof(p));
    }

    for (int i = 0; i <= order; i++) {
        for (int j = 0; j <= order; j++) {
            outN[j] += num[i] * power[i][j];
            outD[j] += den[i] * power[i][j];
        }
    }

    for (int j = 0; j <= order; j++) {
        num[j] = outN[j] / outD[0];
        den[j] = outD[j] / outD[0];
    }
}

static double in_tune(const double * c, double t) {
    double v = c[0];

    for (int i = 1; i < 6; i++) {
        v = (v * t) + c[i];
    }

    return v;
}

static void cabinet(tTiEffects * e, const uint8_t * b, float * left, float * right, uint32_t frames) {
    double t      = b[98] / 127.0;
    double d      = b[97] / 127.0;
    double warp   = exp((((kCabinetWarp[0] * t) + kCabinetWarp[1]) * t) + kCabinetWarp[2]);
    double q      = (((kCabinetQ[0] * t) + kCabinetQ[1]) * t) + kCabinetQ[2];
    double n      = 1.0 + (warp / q) + (warp * warp);
    double hi1    = 2.0 * ((warp * warp) - 1.0) / n;
    double hi2    = (1.0 - (warp / q) + (warp * warp)) / n;
    double lo1    = -2.0 * 0.9887003 * cos(2.0 * M_PI * 83.610 / 48000.0);
    double lo2    = 0.9887003 * 0.9887003;
    double a1     = hi1 + lo1;
    double a2     = hi2 + (hi1 * lo1) + lo2;
    double a3     = (hi2 * lo1) + (hi1 * lo2);
    double a4     = hi2 * lo2;
    double z[3];

    for (int i = 0; i < 3; i++) {
        z[i] = in_tune(kCabinetSoft[i], t) + (d * (in_tune(kCabinetHard[i], t) - in_tune(kCabinetSoft[i], t)));
    }

    double middle = z[1] - z[0] - z[2];   // notes §5: the terms nearly cancel, so the law holds their sum
    double num[5] = {z[0], middle, z[2] - z[0], -middle, -z[2]};
    double den[5] = {1.0, a1, a2, a3, a4};

    at_this_rate(num, den, 4, e->rate);

    for (int ch = 0; ch < 2; ch++) {
        float *  io = (ch == 0) ? left : right;
        double * w  = e->cabinet[ch];

        for (uint32_t f = 0; f < frames; f++) {
            double x = io[f];
            double y = (num[0] * x) + w[0];

            w[0]  = (num[1] * x) - (den[1] * y) + w[1];
            w[1]  = (num[2] * x) - (den[2] * y) + w[2];
            w[2]  = (num[3] * x) - (den[3] * y) + w[3];
            w[3]  = (num[4] * x) - (den[4] * y);
            io[f] = (float)y;
        }
    }
}

// notes §5: Stereo Widener's side filter, three pole pairs and a numerator, each a law in Tune
static const double kWidenerPoles[3][6] = {
    {-0.0799941, 1.1338536, 4.5229289, -0.0093234, -0.0021558, 0.9864422},
    { 0.5881325, 0.1163568, 6.2031198, -0.0051098, -0.0595339, 0.9591141},
    { 0.0610413, 0.8428732, 7.2279988, -0.0256161, -0.1043953, 0.8983116},
};
static const double kWidenerZeros[7][6] = {
    {-0.0026156,  0.0146206, -0.0159690, -0.0239697, -0.1025519, -0.1274251},
    { 0.0190306, -0.0771527,  0.0933414,  0.0776216,  0.3937632,  0.5029760},
    {-0.0701172,  0.2020045, -0.2352061, -0.0232256, -0.4621030, -0.6186805},
    { 0.1482932, -0.3375678,  0.3402351, -0.1996537, -0.0277203, -0.0036338},
    {-0.1769985,  0.3538109, -0.3055811,  0.3207078,  0.4554851,  0.6044364},
    { 0.1108148, -0.2057345,  0.1610401, -0.1939180, -0.3328536, -0.4735733},
    {-0.0284047,  0.0500137, -0.0378571,  0.0424366,  0.0759803,  0.1159004},
};

static void widener(tTiEffects * e, const uint8_t * b, float * left, float * right, uint32_t frames) {
    double   t      = b[98] / 127.0;
    double   amount = b[97] / 127.0;
    double   den[7] = {1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
    double   num[7];
    double * w      = e->widener;

    for (int k = 0; k < 3; k++) {
        const double * c  = kWidenerPoles[k];
        double         hz = exp((((c[0] * t) + c[1]) * t) + c[2]);
        double         r  = (((c[3] * t) + c[4]) * t) + c[5];
        double         p1 = -2.0 * r * cos(2.0 * M_PI * hz / 48000.0);
        double         p2 = r * r;

        for (int i = 6; i >= 2; i--) {
            den[i] += (p1 * den[i - 1]) + (p2 * den[i - 2]);
        }

        den[1] += p1;
    }

    for (int i = 0; i < 7; i++) {
        num[i] = amount * in_tune(kWidenerZeros[i], t);
    }

    at_this_rate(num, den, 6, e->rate);

    for (uint32_t f = 0; f < frames; f++) {
        double x    = 0.5 * ((double)left[f] + (double)right[f]);
        double side = (num[0] * x) + w[0];

        for (int i = 0; i < 5; i++) {
            w[i] = (num[i + 1] * x) - (den[i + 1] * side) + w[i + 1];
        }

        w[5]      = (num[6] * x) - (den[6] * side);
        left[f]  += (float)side;
        right[f] -= (float)side;
    }
}

// notes §5: Analog Boost, a low shelf after the distortion; its corner follows Tune and its lift falls as the corner rises
static void analog_boost(tTiEffects * e, const uint8_t * b, float * left, float * right, uint32_t frames) {
    double intensity = b[97] / 127.0;
    double tune      = b[98] / 127.0;

    if (intensity <= 0.0) {
        return;
    }
    double dB        = 5.96 * ((intensity < 0.504) ? (1.55 * intensity) : (0.78 + (0.44 * (intensity - 0.504))));
    double side      = (tune < 0.252) ? 1.0 : ((tune < 0.504) ? (1.0 - (1.11 * (tune - 0.252))) : (0.72 - (1.03 * (tune - 0.504))));
    double gain      = pow(10.0, dB * side / 20.0) - 1.0;
    double a         = 1.0 - exp(-2.0 * M_PI * (130.0 * pow(23.0, tune)) / e->rate);

    for (uint32_t f = 0; f < frames; f++) {
        e->boost[0] += a * (left[f] - e->boost[0]);
        e->boost[1] += a * (right[f] - e->boost[1]);
        left[f]     += (float)(gain * e->boost[0]);
        right[f]    += (float)(gain * e->boost[1]);
    }
}

static void character(tTiEffects * e, const uint8_t * b, const uint8_t * c, float * left, float * right, uint32_t frames) {
    uint8_t type = c[26];

    if (type == 0) {
        analog_boost(e, b, left, right, frames);
        return;
    }

    if (type == 8) {
        cabinet(e, b, left, right, frames);
        return;
    }

    if (type == 7) {
        if (b[97] != 0) {
            widener(e, b, left, right, frames);
        }
        return;
    }

    if (type == 3) {
        return;
    }

    if (e->characterType != type) {
        e->characterType = type;

        for (int i = 0; i < 8; i++) {
            peak(&e->character[i], 32.7 * exp2(i), kCharacter[type][i], 1.41, e->rate);
        }
    }

    for (int i = 0; i < 8; i++) {
        run(&e->character[i], left, frames, 0);
        run(&e->character[i], right, frames, 1);
    }
}

// notes §6: two allpass chains whose outputs stay 90 degrees apart across the audio band
static void hilbert(tTiEffects * e, int ch, double x, double * i, double * q) {
    static const double kA[4] = {0.6923878, 0.9360654322959, 0.9882295226860, 0.9987488452737};
    static const double kB[4] = {0.4021921162426, 0.8561710882420, 0.9722909545651, 0.9952884791278};
    double              u     = x;
    double              v     = x;

    for (int k = 0; k < 4; k++) {
        double * ua = e->hilbert[ch][k];
        double * va = e->hilbert[ch][k + 4];
        double   yu = (kA[k] * kA[k] * (u + ua[3])) - ua[1];
        double   yv = (kB[k] * kB[k] * (v + va[3])) - va[1];

        ua[1] = ua[0];
        ua[0] = u;
        ua[3] = ua[2];
        ua[2] = yu;
        va[1] = va[0];
        va[0] = v;
        va[3] = va[2];
        va[2] = yv;
        u     = yu;
        v     = yv;
    }

    *q                  = v;
    *i                  = e->hilbertDelay[ch];
    e->hilbertDelay[ch] = u;
}

// notes §6: Ring Modulator and Frequency Shifter
static void bank_shift(tTiEffects * e, const uint8_t * c, float * left, float * right, uint32_t frames) {
    double d    = (double)c[21] - 64.0;
    double hz   = (d == 0.0) ? 0.0 : (12000.0 * pow(2.0, -3.0 * (64.0 - fabs(d)) / 16.0));
    double step = ((d < 0.0) ? -hz : hz) / e->rate;
    double m    = c[20] / 127.0;
    double turn = 0.5 * M_PI * ((c[19] == 1) ? pow(m, 1.39) : m);   // notes §6
    double wet  = sin(turn);
    double dry  = cos(turn);
    double side[2];

    for (int ch = 0; ch < 2; ch++) {
        side[ch] = (c[19] == 1) ? 0.0 : (((double)c[23 + ch] - 64.0) / 64.0);
    }

    for (uint32_t f = 0; f < frames; f++) {
        double co = cos(2.0 * M_PI * e->bankPhase);
        double si = sin(2.0 * M_PI * e->bankPhase);

        for (int ch = 0; ch < 2; ch++) {
            float * io   = (ch == 0) ? left : right;
            double  x = io[f], i, q;

            hilbert(e, ch, x, &i, &q);
            double  gain = BANK_LEVEL * sqrt(2.0 / (1.0 + (side[ch] * side[ch])));

            io[f] = (float)((dry * x) + (wet * gain * ((i * co) + (side[ch] * q * si))));
        }

        e->bankPhase += step;
        e->bankPhase -= floor(e->bankPhase);
    }
}

// notes §6: a state-variable section; low, band scaled to unity at its peak, and high
typedef struct {
    double low, band, high;
} tBankTaps;

static tBankTaps bank_section(double * st, double g, double r, double x) {
    double    d  = 1.0 / (1.0 + (2.0 * r * g) + (g * g));
    double    hp = (x - (((2.0 * r) + g) * st[0]) - st[1]) * d;
    double    v1 = g * hp;
    double    bp = v1 + st[0];
    double    v2 = g * bp;
    double    lp = v2 + st[1];
    tBankTaps t  = {lp, 2.0 * r * bp, hp};

    st[0] = bp + v1;
    st[1] = lp + v2;
    return t;
}

static double bank_morph(tBankTaps t, int type, double m, double boost) {
    if (type == 5) {
        double high = fmin(2.0 * m, 1.0);
        double low  = fmin(2.0 - (2.0 * m), 1.0);

        return (low * t.low) + (high * t.high) + (boost * t.band * (0.5 + fmin(m, 1.0 - m)));
    }
    double turn = M_PI * m;   // equal power between neighbours

    if (m < 0.5) {
        return (cos(turn) * t.low) + (sin(turn) * boost * t.band);
    }
    return (sin(turn) * boost * t.band) - (cos(turn) * t.high);
}

// notes §6: VariSlope, from a section towards one more pole, or for band pass towards three sections
static double bank_slope(tTiEffects * e, int ch, int type, double m, double g, double r, double boost, double x) {
    tBankTaps a     = bank_section(e->bankState[ch][0], g, r, x);

    if (type == 11) {
        tBankTaps b = bank_section(e->bankState[ch][1], g, r, boost * a.band);
        tBankTaps c = bank_section(e->bankState[ch][2], g, r, boost * b.band);
        double    n = 2.0 * m;

        return (n < 1.0) ? ((boost * a.band) + (n * ((boost * b.band) - (boost * a.band))))
               : ((boost * b.band) + ((n - 1.0) * ((boost * c.band) - (boost * b.band))));
    }
    double    two   = (type == 9) ? a.low : a.high;
    tBankTaps b     = bank_section(e->bankState[ch][1], g, BANK_FLAT, two);
    double    three = bank_morph(b, 5, (type == 9) ? 0.0 : 1.0, 1.0);

    return two + (0.7 * m * m * (three - two));
}

// notes §6: each section's Q at no resonance, the 6 pole a Butterworth
static const double kBankQ[2][3] = {{0.578, 0.81, 0.0}, {0.518, 0.707, 1.93}};

// notes §6: 1, 2, 4 and 6 pole XFade, and the three VariSlopes
static void bank_poles(tTiEffects * e, const uint8_t * c, float * left, float * right, uint32_t frames) {
    int    type     = c[19];
    double hz       = 832.0 * pow(2.0, ((double)c[21] - 64.0) / 12.2);
    double g        = tan(M_PI * fmin(hz, 0.45 * e->rate) / e->rate);
    double res      = c[25];
    double q        = pow(2.0, res / 16.0);
    double r        = 0.5 / (0.487 * q);
    double gain     = fmax(1.0 - (0.0054 * res), 0.36);
    double boost    = gain * q;
    int    sections = (type <= 6) ? 1 : ((type == 7) ? 2 : 3);
    double turn     = 0.5 * M_PI * c[20] / 127.0;
    double wet      = sin(turn);
    double dry      = cos(turn);

    for (int ch = 0; ch < 2; ch++) {
        float * io = (ch == 0) ? left : right;
        double  m  = c[23 + ch] / 127.0;

        for (uint32_t f = 0; f < frames; f++) {
            double x = io[f];
            double y = gain * x;

            if (type >= 9) {
                y = bank_slope(e, ch, type, m, g, r, boost, y);
            } else {
                for (int k = 0; k < sections; k++) {
                    double qk = (type == 7) ? kBankQ[0][k] : ((type == 8) ? kBankQ[1][k] : 0.487);

                    double rk = (type <= 6) ? r : ((k == 0) ? (0.5 / fmax(qk, 0.487 * q)) : (0.5 / qk));   // notes §6

                    y = bank_morph(bank_section(e->bankState[ch][k], g, rk, y), type, m, (k == 0) ? boost : 1.0);
                }
            }
            io[f] = (float)((dry * x) + (wet * y));
        }
    }
}

// notes §6: Comb, tuned as a note, its two sides spread by Stereo Phase
static void bank_comb(tTiEffects * e, const uint8_t * c, float * left, float * right, uint32_t frames) {
    double hz       = 659.255 * pow(2.0, ((double)c[21] - 64.0) / 12.0);
    double delay    = e->rate / hz;
    double spread   = 0.0274 * ((double)c[22] - 64.0) / 63.0;
    double feedback = 0.0063 * c[25];
    double m        = c[20] / 127.0;

    for (int ch = 0; ch < 2; ch++) {
        float * io = (ch == 0) ? left : right;
        double  at = fmin(fmax(delay * ((ch == 0) ? (1.0 - spread) : (1.0 + spread)), 1.0), TI_BANK_LINE - 2.0);

        for (uint32_t f = 0; f < frames; f++) {
            double   from = (double)e->bankAt[ch] + TI_BANK_LINE - at;
            uint32_t i    = (uint32_t)from;
            double   frac = from - i;
            float *  line = e->bankLine[ch];
            double   late = line[i % TI_BANK_LINE] + (frac * (line[(i + 1u) % TI_BANK_LINE] - line[i % TI_BANK_LINE]));
            double   x    = io[f];

            line[e->bankAt[ch]] = (float)(x + (feedback * late));
            e->bankAt[ch]       = (e->bankAt[ch] + 1u) % TI_BANK_LINE;
            io[f]               = (float)(((1.0 - (0.293 * m)) * x) + (0.7 * m * late));
        }
    }
}

// notes §6: Vowel, two formants side by side, their places measured every 16 steps
static void bank_vowel(tTiEffects * e, const uint8_t * c, float * left, float * right, uint32_t frames) {
    static const double kFormant[9][2] = {
        {296.0, 633.0}, {585.0, 884.0}, {988.0, 1385.0}, {585.0, 2013.0}, {316.0, 3167.0}, {316.0, 1927.0}, {494.0, 1483.0}, {542.0, 1046.0}, {311.0, 646.0}
    };
    double              p              = fmin(c[21] / 16.0, 7.9375);
    int                 i              = (int)p;
    double              frac           = p - i;
    double              q              = 0.5 * pow(2.0, c[25] / 24.2);
    double              r              = 0.5 / q;
    double              g1             = tan(M_PI * kFormant[i][0] * pow(kFormant[i + 1][0] / kFormant[i][0], frac) / e->rate);
    double              g2             = tan(M_PI * kFormant[i][1] * pow(kFormant[i + 1][1] / kFormant[i][1], frac) / e->rate);
    double              level          = (0.77 - (0.0023 * c[25])) / (2.0 * r);
    double              turn           = 0.5 * M_PI * c[20] / 127.0;
    double              wet            = sin(turn);
    double              dry            = cos(turn);

    for (int ch = 0; ch < 2; ch++) {
        float * io = (ch == 0) ? left : right;

        for (uint32_t f = 0; f < frames; f++) {
            double x = io[f];
            double a = bank_section(e->bankState[ch][0], g1, r, x).band;
            double b = bank_section(e->bankState[ch][1], g2, r, x).band;

            io[f] = (float)((dry * x) + (wet * level * (a + b)));
        }
    }
}

static void bank(tTiEffects * e, const uint8_t * c, float * left, float * right, uint32_t frames) {
    if ((c[20] == 0) || (c[19] == 0)) {
        return;
    }

    if (c[19] <= 2) {
        bank_shift(e, c, left, right, frames);
    } else if (c[19] >= 5) {
        bank_poles(e, c, left, right, frames);
    } else if (c[19] == 4) {
        bank_comb(e, c, left, right, frames);
    } else {
        bank_vowel(e, c, left, right, frames);
    }
}

// notes §8: wet by Send, every 16 steps
static double delay_wet(double send) {
    static const double kWet[7] = {0.0, 0.0561, 0.1456, 0.2583, 0.4166, 0.6764, 1.002};
    double              p       = fmin(send / 16.0, 5.999);
    int                 i       = (int)p;

    return kWet[i] + ((p - i) * (kWet[i + 1] - kWet[i]));
}

// notes §8: the two sides' delays, in samples
#define DELAY_STEP       (256.0 / 46875.0)     // notes §8: seconds a Delay Time step, classic or tape
#define DELAY_LONGEST    (32704.0)             // notes §11: samples, at the instrument's own rates

// notes §11: a whole note, in samples at the current tempo
static double delay_whole_note(const tTiEffects * e) {
    return 240.0 * e->rate / ((e->bpm > 1.0) ? e->bpm : 120.0);
}

// notes §11: Delay Clock's and Reverb Clock's note values, in whole notes
static const double kClockDivision[17] = {
    0.0,        1.0 / 64.0, 1.0 / 32.0, 1.0 / 16.0, 1.0 / 8.0, 1.0 / 4.0, 1.0 / 2.0, 3.0 / 64.0, 3.0 / 32.0,
    3.0 / 16.0,  3.0 / 8.0, 1.0 / 24.0, 1.0 / 12.0, 1.0 / 6.0, 1.0 / 3.0, 2.0 / 3.0, 3.0 / 4.0
};

// notes §11: a time too long for the line, halved until it fits
static double delay_fold(const tTiEffects * e, double at) {
    double longest = DELAY_LONGEST * e->rate / fmin(e->rate, 48000.0);

    while (at > longest) {
        at *= 0.5;
    }
    return at;
}

// notes §11: a clock division replaces the Time dial
static double delay_clocked(const tTiEffects * e, uint8_t clock) {
    return delay_fold(e, kClockDivision[(clock <= 16) ? clock : 0] * delay_whole_note(e));
}

double ti_delay_seconds(double time, bool tape) {
    (void)tape;
    return fmax(time, 1.0) * DELAY_STEP;
}

// tiVoices notes §22c: the dial as the matrix moves it, unrounded
static double delay_time_dial(const tTiEffects * e, const uint8_t * a) {
    return (e->delayTime >= 0.0) ? e->delayTime : (double)a[114];
}

static void delay_times(const tTiEffects * e, const uint8_t * a, const uint8_t * b, double * left, double * right, double * whole) {
    static const double kRatio[4]       = {0.5, 0.75, 0.25, 0.875};
    // notes §8: Pattern x+y, x sixteenths on the left and y on the right, modes 6-22 in the instrument's order
    static const int    kPattern[17][2] = {{1, 1}, {2, 1}, {3, 1}, {4, 1}, {5, 1}, {2, 3}, {2, 5}, {3, 2}, {3, 3},
                                           {3, 4}, {3, 5}, {4, 3}, {4, 5}, {5, 2}, {5, 3}, {5, 4}, {5, 5}};
    double              base            = (b[20] != 0) ? delay_clocked(e, b[20]) : (ti_delay_seconds(delay_time_dial(e, a), false) * e->rate);
    uint8_t             mode            = a[112];

    *whole = base;

    *left  = base;
    *right = base;

    if ((mode >= 2) && (mode <= 5)) {
        *right = base * kRatio[mode - 2];
    } else if (mode >= 6) {
        const int * p    = kPattern[(mode <= 22) ? (mode - 6) : 0];
        double      most = fmax(p[0], p[1]);

        *whole = delay_fold(e, most * delay_whole_note(e) / 16.0);   // notes §8: both sides fold together
        *left  = *whole * p[0] / most;
        *right = *whole * p[1] / most;
    }
}

#define DELAY_MOD_DEPTH    (0.2)     // notes §8a: of the delay time, between the extremes, at Depth 128

// notes §8a: the voices' LFO at half their rate
static double delay_lfo(tTiEffects * e, const uint8_t * a, uint32_t frames) {
    tTiLfoShape shape = {ti_lfo_rate_hz(a[116]) / 2.0, (a[118] <= 5) ? a[118] : 5, 0.0, false};

    return ti_lfo_tick(&e->delayLfo, &shape, frames / e->rate);
}

// notes §25: a line read a fractional number of samples back, between the two samples either side
static double line_read(const float * line, uint32_t size, uint32_t at, double back) {
    double   from = (double)at + size - back;
    uint32_t i    = (uint32_t)from;
    double   frac = from - i;

    return line[i % size] + (frac * (line[(i + 1u) % size] - line[i % size]));
}

// notes §25a: Colour's corner, on the third-octave points the filters use: low pass below 64, high pass above
static double color_q(double color, double rate) {
    double x = 2.0 * ((0.75 * color / 128.0) - 0.375);
    double p = (31.0 * ((color < 64) ? (x + 1.0) : x)) + DELAY_COLOR_OFFSET;
    double t = tan(M_PI * fmin(19.7 * pow(2.0, p / 3.0), 0.49 * rate) / rate);

    return t / (1.0 + t);
}

static double delay_color_q(const tTiEffects * e, double color) {
    return color_q(color, e->rate);
}

// notes §25a: Colour on what goes into the line, so each repeat is coloured again - a bilinear one-pole
static double delay_tone(tTiEffects * e, int line, double x) {
    double q    = e->delayNow[5];
    double last = e->delayTone[line][0];
    double c    = e->delayColourNow;
    double y    = (c < 64.0) ? ((q * (x + last)) + ((1.0 - (2.0 * q)) * e->delayTone[line][1]))
                             : ((c > 64.0) ? (((1.0 - q) * (x - last)) + ((1.0 - (2.0 * q)) * e->delayTone[line][1])) : x);

    e->delayTone[line][0] = x;
    e->delayTone[line][1] = y;
    return y;
}

#define TAPE_LONGEST       (0.7344)            // seconds: a clocked side stops there
#define TAPE_KNEE          (0.06)              // the loop's limit: straight up to here,
#define TAPE_CEILING       (0.10)              // then rounding off towards here
#define TAPE_TIME_GLIDE    (0.2)               // seconds: a tape's change of speed
#define TAPE_LOOP_BAND     (0.75)              // the share of Bandwidth again on each trip round the loop

// notes §8b: Tape's two sides in samples - Clocked from Left and Right, Free and Doppler from Time and Ratio
static void tape_times(const tTiEffects * e, const uint8_t * a, const uint8_t * c, double * left, double * right) {
    static const double kSixteenths[9] = {0.5, 1, 2, 3, 4, 5, 6, 7, 8};

    if (c[10] == 1) {
        double sixteenth = 15.0 / ((e->bpm > 1.0) ? e->bpm : 120.0);

        *left  = fmin(kSixteenths[(c[13] <= 8) ? c[13] : 8] * sixteenth, TAPE_LONGEST) * e->rate;
        *right = fmin(kSixteenths[(c[14] <= 8) ? c[14] : 8] * sixteenth, TAPE_LONGEST) * e->rate;
        return;
    }
    double              t              = ti_delay_seconds(delay_time_dial(e, a), true) * e->rate;
    int                 ratio          = (c[12] <= 6) ? c[12] : 3;

    *left  = (ratio < 3) ? (t * (ratio + 1) / 4.0) : t;   // 1/4, 2/4, 3/4 shorten the left
    *right = (ratio > 3) ? (t * (7 - ratio) / 4.0) : t;   // 4/3, 4/2, 4/1 the right
}

// notes §8b: Bandwidth, a band closing on 1 kHz from both sides - two poles each way, 1.2 octaves in every 32 steps
static double tape_band(tTiEffects * e, int line, double hp, double lp, double x) {
    double * s = e->tapeBand[line];

    s[0] += hp * (x - s[0]);
    x    -= s[0];
    s[1] += hp * (x - s[1]);
    x    -= s[1];
    s[2] += lp * (x - s[2]);
    s[3] += lp * (s[2] - s[3]);
    return s[3];
}

// notes §8b: what the loop sends round again - straight up to the knee, then rounding off below the ceiling
static double tape_limit(double x) {
    double m = fabs(x);

    return (m <= TAPE_KNEE) ? x : copysign(TAPE_KNEE + ((TAPE_CEILING - TAPE_KNEE) * tanh((m - TAPE_KNEE) / (TAPE_CEILING - TAPE_KNEE))), x);
}

static void delay(tTiEffects * e, const uint8_t * a, const uint8_t * b, const uint8_t * c, float * left, float * right, uint32_t frames) {
    if (!e->delayAllowed || (a[112] == 0) || (a[113] == 0)) {
        return;
    }
    double  send      = a[113];
    double  wet       = delay_wet(send);
    double  dial      = (e->delaySendDial >= 0.0) ? e->delaySendDial : send;                       // notes §8: the matrix moves what goes in, not the dry
    double  dry       = (dial <= 95.0) ? 1.0 : (((dial >= 127.0) ? -1.0 : (127.0 - dial)) / 32.0); // 127 counts as 128
    bool    tape      = (c[10] >= 1) && (c[10] <= 3);                                              // notes §8b
    double  feedback  = tape ? (a[115] / 64.0) : (a[115] / 128.0);
    double  at[2], whole;

    delay_times(e, a, b, &at[0], &at[1], &whole);

    if (tape) {   // notes §8b: no delay modulation on a tape
        tape_times(e, a, c, &at[0], &at[1]);
        whole = 0.0;
    }
    double  lfo       = delay_lfo(e, a, frames);
    double  half      = 0.5 * DELAY_MOD_DEPTH * (a[117] / 128.0) * whole;

    at[0]            -= half * (1.0 - lfo);         // notes §8a: both taps shortened, in antiphase
    at[1]            -= half * (1.0 + lfo);

    e->delayColourNow = (e->delayColour >= 0.0) ? e->delayColour : a[119]; // notes §25a
    bool    apart     = tape;                                              // notes §8: every classic mode is one line
    double  bw        = c[17];
    double  hp        = 1.0 - exp(-2.0 * M_PI * 31.0 * exp2(bw / 26.0) / e->rate);
    double  lp        = 1.0 - exp(-2.0 * M_PI * fmin(29000.0 * exp2(-bw / 26.5), 0.45 * e->rate) / e->rate);
    double  hpLoop    = 1.0 - exp(-2.0 * M_PI * 31.0 * exp2(TAPE_LOOP_BAND * bw / 26.0) / e->rate);   // notes §8b: the loop at a share of the Bandwidth
    double  lpLoop    = 1.0 - exp(-2.0 * M_PI * fmin(29000.0 * exp2(-TAPE_LOOP_BAND * bw / 26.5), 0.45 * e->rate) / e->rate);
    double  timeGlide = tape ? (1.0 - exp(-1.0 / (TAPE_TIME_GLIDE * e->rate))) : 0.0;
    float * lineL     = e->delayLine[0];
    float * lineR     = e->delayLine[apart ? 1 : 0];
    double  target[6] = {wet, dry, feedback, fmin(fmax(at[0], 1.0), TI_DELAY_LINE - 2.0), fmin(fmax(at[1], 1.0), TI_DELAY_LINE - 2.0), delay_color_q(e, e->delayColourNow)};

    for (uint32_t f = 0; f < frames; f++) {
        glide_all(e->delayNow, target, 6, &e->delayGliding, e->rate);   // notes §25: a moving time slides
        e->delayNow[5] = target[5];                                     // notes §25a: Colour does not
        wet            = e->delayNow[0];
        dry            = e->delayNow[1];
        feedback       = e->delayNow[2];
        double xl    = left[f];
        double xr    = right[f];

        if (tape) {   // notes §8b: a tape changes speed slowly, not in 10 ms
            e->tapeAt[0] += (e->tapeSet ? timeGlide : 1.0) * (target[3] - e->tapeAt[0]);
            e->tapeAt[1] += (e->tapeSet ? timeGlide : 1.0) * (target[4] - e->tapeAt[1]);
            e->tapeSet    = true;
        }
        double lateL = line_read(lineL, TI_DELAY_LINE, e->delayAt, tape ? e->tapeAt[0] : e->delayNow[3]);
        double lateR = line_read(lineR, TI_DELAY_LINE, e->delayAt, tape ? e->tapeAt[1] : e->delayNow[4]);

        if (tape) {
            // notes §8b: the whole Bandwidth once on the way in, a share of it again on each trip round
            lineL[e->delayAt] = (float)(tape_band(e, 2, hp, lp, xl) + tape_band(e, 0, hpLoop, lpLoop, tape_limit(feedback * lateL)));
            lineR[e->delayAt] = (float)(tape_band(e, 3, hp, lp, xr) + tape_band(e, 1, hpLoop, lpLoop, tape_limit(feedback * lateR)));
        } else {                                      // notes §8: one line, Send on its way in, the left tap fed back inverted
            lineL[e->delayAt] = (float)delay_tone(e, 0, (wet * 0.5 * (xl + xr)) - (feedback * lateL));
        }
        double out   = tape ? wet : 1.0;

        left[f]    = (float)((dry * xl) + (out * lateL));
        right[f]   = (float)((dry * xr) + (out * lateR));
        e->delayAt = (e->delayAt + 1u) % TI_DELAY_LINE;
    }
}

// notes §9: each room's stepped read offsets; the last entries place the four read points and the input
static const int32_t kRoom[4][44] = {
    { 514,  522,  750,  547,  636,  392,  541,  512,  552,  653, 2742,  -3740, -1971,  -663,  -806, -179, -2347, -1419,  -3725,  85,  51, 134,  85, 230, 151, 2312, 2241, 1018,  689, 1036,  690, 1559, 1716, -3222,  -567, 0, 25, -1750, 2608, 338,  723, 2915, 11796,   781},
    { 781,  853, 1142,  833,  967,  595,  823,  779,  839,  994, 4170,  -5689, -2997, -1008, -1226, -273, -3571, -2159,  -5667, 130,  78, 204, 130, 351, 229, 3516, 3409, 1547, 1049, 1576, 1050, 2373, 2552, -4900,  -864, 0, 38, -2660, 3909, 514, 1100, 4435,  9423,  1048},
    {1048, 1180, 1530, 1117, 1297,  799, 1103, 1044, 1126, 1333, 5593,  -7628, -4020, -1352, -1644, -366, -4787, -2896,  -7599, 173, 103, 274, 173, 471, 308, 4715, 4572, 2075, 1406, 2114, 1407, 3182, 3386, -6571, -1157, 0, 52, -3567, 5205, 690, 1475, 5947,  7061,  1448},
    {1448, 1672, 2113, 1543, 1791, 1103, 1523, 1441, 1554, 1840, 7722, -10533, -5551, -1867, -2269, -505, -6610, -3998, -10493, 239, 143, 378, 239, 650, 425, 6511, 6313, 2866, 1942, 2918, 1943, 4393, 4633, -9073, -1597, 0, 73, -4926, 7145, 953, 2036, 8211,  3525, 65536},
};

static int verb_next(tTiEffects * e) {
    int v = e->verbTable[e->verbIndex];

    e->verbIndex = (e->verbIndex + 1) % 38;
    return v;
}

static int32_t verb_step(int32_t r, int n) {
    r += n;

    while (r < 0) {
        r += TI_REVERB_LINE;
    }

    while (r >= TI_REVERB_LINE) {
        r -= TI_REVERB_LINE;
    }
    return r;
}

// notes §9: one sample of the tank at half rate, statement for statement
static void verb_tank(tTiEffects * e, const double * c, double in, double * outL, double * outR) {
    float * X = e->verbX;
    float * Y = e->verbX;    // notes §9: one ring, both sides of the tank
    int32_t r2 = e->verbR[0], r3 = e->verbR[1], r4 = e->verbR[2], r5 = e->verbR[3];
    int     n2 = e->verbN[0], n3 = e->verbN[1], n4 = e->verbN[2], n5 = e->verbN[3];
    double  a, b, x0, x1, y0, y1, t;

    Y[e->verbIn] = (float)in;
    e->verbIn    = verb_step(e->verbIn, -1);

    x0           = X[r3];
    y1           = c[0];
    a            = x0 * y1;
    y0           = Y[r4];
    b            = y1 * y0;
    x1           = c[1];
    t            = a;
    a            = x1 * x0;
    X[r3]        = (float)t;
    r3           = verb_step(r3, n3);
    t            = b;
    b            = x1 * y0;
    Y[r4]        = (float)t;
    r4           = verb_step(r4, n4);
    n3           = verb_next(e);
    n4           = verb_next(e);
    x0           = X[r2];
    r2           = verb_step(r2, n2);
    y0           = Y[r5];
    r5           = verb_step(r5, n5);
    a           -= x1 * y0;
    n5           = verb_next(e);
    b           -= x1 * x0;
    n2           = verb_next(e);
    x0           = X[r3];
    r3           = verb_step(r3, n3);
    y0           = Y[r4];
    r4           = verb_step(r4, n4);
    a           += x1 * x0;
    n3           = verb_next(e);
    b           += x1 * y0;
    n4           = verb_next(e);
    x0           = X[r2];
    r2           = verb_step(r2, n2);
    y0           = Y[r5];
    r5           = verb_step(r5, n5);
    a           += x1 * y0;
    n5           = verb_next(e);
    b           += x1 * x0;
    n2           = verb_next(e);
    x0           = X[r3];
    r3           = verb_step(r3, n3);
    y0           = Y[r4];
    r4           = verb_step(r4, n4);
    a           -= x1 * x0;
    n3           = verb_next(e);
    b           -= x1 * y0;
    n4           = verb_next(e);
    x0           = X[r2];
    r2           = verb_step(r2, n2);
    y0           = Y[r5];
    r5           = verb_step(r5, n5);
    a           -= x1 * y0;
    n5           = verb_next(e);
    b           -= x1 * x0;
    n2           = verb_next(e);
    x0           = X[r3];
    r3           = verb_step(r3, n3);
    y0           = Y[r4];
    r4           = verb_step(r4, n4);
    a           += x1 * x0;
    n3           = verb_next(e);
    b           += x1 * y0;
    n4           = verb_next(e);
    *outL        = a;
    x1           = X[r2];
    y0           = Y[r5];
    r5           = verb_step(r5, n5);
    a            = x1;
    n5           = verb_next(e);
    a           += y1 * y0;
    x0           = X[r3];
    *outR        = b;
    b            = x1;
    b           += x0 * y1;
    X[r2]        = (float)a;
    r2           = verb_step(r2, n2);
    y0           = c[2];
    n2           = verb_next(e);
    X[r3]        = (float)b;
    r3           = verb_step(r3, n3);
    y1           = c[3];
    x1           = Y[r4];
    r4           = verb_step(r4, 1);
    a            = x1 * y0;
    x1           = Y[r4];
    r4           = verb_step(r4, -1);
    a           += y1 * x1;
    n3           = verb_next(e);
    x1           = Y[r5];
    r5           = verb_step(r5, 1);
    b            = X[r2];
    r2           = verb_step(r2, n2);
    Y[r4]        = (float)a;
    r4           = verb_step(r4, n4);
    a            = x1 * y0;
    x1           = Y[r5];
    r5           = verb_step(r5, -1);
    a           += y1 * x1;
    n4           = verb_next(e);
    x1           = X[r3];
    y0           = c[4];
    b           -= x1 * y0;
    Y[r5]        = (float)a;
    r5           = verb_step(r5, n5);
    n5           = verb_next(e);
    t            = b;
    b            = x1;
    x1           = t;
    a            = Y[r4];
    r4           = verb_step(r4, n4);
    b           += x1 * y0;
    n2           = verb_next(e);
    a           += x1 * y0;
    X[r3]        = (float)b;
    r3           = verb_step(r3, n3);
    n3           = verb_next(e);
    y1           = a;
    a            = x1;
    b            = X[r2];
    r2           = verb_step(r2, n2);
    a           -= y1 * y0;
    n4           = verb_next(e);
    b           -= y1 * y0;
    Y[r5]        = (float)a;
    r5           = verb_step(r5, n5);
    n5           = verb_next(e);
    t            = b;
    b            = y1;
    x1           = t;
    a            = Y[r4];
    b           += x1 * y0;
    n2           = verb_next(e);
    y0           = c[5];
    a           += x1 * y0;
    X[r3]        = (float)b;
    r3           = verb_step(r3, n3);
    n3           = verb_next(e);
    t            = a;
    a            = x1;
    x1           = t;
    Y[r4]        = (float)t;
    r4           = verb_step(r4, n4);
    a           -= x1 * y0;
    n4           = verb_next(e);
    b            = X[r2];
    x1           = X[r3];
    Y[r5]        = (float)a;
    r5           = verb_step(r5, n5);
    b           -= x1 * y0;
    n5           = verb_next(e);
    a            = Y[r4];
    t            = b;
    X[r2]        = (float)t;
    r2           = verb_step(r2, n2);
    y1           = t;
    b            = x1;
    b           += y1 * y0;
    n2           = verb_next(e);
    x1           = Y[r5];
    a           -= x1 * y0;
    X[r3]        = (float)b;
    r3           = verb_step(r3, n3);
    n3           = verb_next(e);
    t            = a;
    a            = x1;
    x1           = t;
    Y[r4]        = (float)t;
    r4           = verb_step(r4, n4);
    a           += x1 * y0;
    n4           = verb_next(e);
    b            = X[r2];
    y0           = c[6];
    x1           = X[r3];
    Y[r5]        = (float)a;
    r5           = verb_step(r5, n5);
    b           += x1 * y0;
    n5           = verb_next(e);
    (void)verb_next(e);                     // the slot that holds the modulation's phase
    t            = b;
    X[r2]        = (float)t;
    r2           = verb_step(r2, n2);
    y1           = t;
    b            = x1;
    b           -= y1 * y0;
    x1           = Y[r5];
    a            = Y[r4];
    a           += x1 * y0;
    X[r3]        = (float)b;
    r3           = verb_step(r3, n3);
    t            = a;
    a            = x1;
    x1           = t;
    Y[r4]        = (float)t;
    r4           = verb_step(r4, n4);
    a           -= x1 * y0;
    Y[r5]        = (float)a;
    r5           = verb_step(r5, n5);
    a            = Y[r4];
    r4           = verb_step(r4, 1);
    y0           = Y[r4];
    b            = Y[r5];
    r5           = verb_step(r5, 1);
    y1           = Y[r5];
    n4           = verb_next(e);
    n5           = verb_next(e);
    n2           = verb_next(e);
    n3           = verb_next(e);
    Y[r4]        = (float)y0;
    r4           = verb_step(r4, n4);
    n4           = verb_next(e);
    Y[r5]        = (float)y1;
    r5           = verb_step(r5, n5);
    n5           = verb_next(e);
    (void)a;
    (void)b;
    e->verbR[0]  = r2;
    e->verbR[1]  = r3;
    e->verbR[2]  = r4;
    e->verbR[3]  = r5;
    e->verbN[0]  = n2;
    e->verbN[1]  = n3;
    e->verbN[2]  = n4;
    e->verbN[3]  = n5;
}

static void verb_room(tTiEffects * e, int room) {
    const int32_t * t = kRoom[room];

    memset(e->verbX, 0, sizeof(e->verbX));

    for (int i = 0; i < 38; i++) {
        e->verbTable[i] = t[i];
    }

    e->verbRoom  = (uint8_t)(room + 1);
    e->verbIndex = 4;
    e->verbN[0]  = t[0];
    e->verbN[1]  = t[1];
    e->verbN[2]  = t[2];
    e->verbN[3]  = t[3];
    e->verbR[1]  = t[38] % TI_REVERB_LINE;
    e->verbR[2]  = t[39] % TI_REVERB_LINE;
    e->verbR[3]  = t[40] % TI_REVERB_LINE;
    e->verbR[0]  = t[41] % TI_REVERB_LINE;
    e->verbIn    = 0;    // notes §9: the read points sit relative to the input
}

// notes §9: from Time and Damping, breakpoints; the rest of the set follows them
static void verb_coefficients(const uint8_t * c, double * k) {
    static const double kAt[14]    = {0, 8, 16, 24, 32, 48, 64, 80, 96, 108, 116, 122, 126, 127};
    static const double kTime[14]  = {0, 0.03896, 0.15582, 0.25551, 0.37972, 0.57467, 0.66617, 0.75464, 0.84105, 0.90392, 0.94567, 0.97652, 0.99737, 1.0};
    static const double kDampAt[9] = {0, 16, 32, 48, 64, 80, 96, 112, 127};
    static const double kDamp[9]   = {0, 0.06239, 0.1621, 0.21955, 0.35975, 0.5239, 0.77369, 0.87122, 0.96265};
    static const double kRoomy[4]  = {0.39, 0.58, 0.76, 1.0};
    double              time = c[4], damp = c[5], g = 1.0, d = kDamp[8];

    for (int i = 1; i < 14; i++) {
        if (time <= kAt[i]) {
            g = kTime[i - 1] + (((time - kAt[i - 1]) / (kAt[i] - kAt[i - 1])) * (kTime[i] - kTime[i - 1]));
            break;
        }
    }

    for (int i = 1; i < 9; i++) {
        if (damp <= kDampAt[i]) {
            d = kDamp[i - 1] + (((damp - kDampAt[i - 1]) / (kDampAt[i] - kDampAt[i - 1])) * (kDamp[i] - kDamp[i - 1]));
            break;
        }
    }

    g    = 1.0 - ((1.0 - g) * kRoomy[(c[3] > 3) ? 3 : c[3]]);
    k[0] = g;
    k[1] = 0.7;
    k[2] = g * (1.0 - d);
    k[3] = d;
    k[4] = 0.66;
    k[5] = fmin(fmax(0.4 + (0.75 * g), 0.45), 0.62);
    k[6] = fmin(fmax(0.25 + (0.55 * g), 0.3), 0.48);
}

#define VERB_PRE_STEP    (256.0 / 46875.0)        // notes §9a: seconds a Predelay step

double ti_reverb_predelay_seconds(double dial) {
    return dial * VERB_PRE_STEP;
}

#define VERB_CLOCK_FOLD    (25600.0 / 48000.0)    // a clocked pre-delay is halved while longer than this

// notes §9a: the pre-delay in seconds - Reverb Clock's note value at the host's tempo, or the Predelay dial
static double verb_predelay(const tTiEffects * e, const uint8_t * c) {
    if ((c[8] == 0) || (c[8] > 16)) {
        return ti_reverb_predelay_seconds(c[7]);
    }
    double t = kClockDivision[c[8]] * 240.0 / ((e->bpm > 1.0) ? e->bpm : 120.0);   // the tempo as it is, as Delay Clock

    while (t > VERB_CLOCK_FOLD) {
        t *= 0.5;
    }
    return t;
}

// notes §9b: Color, a bilinear one-pole as the delay's (§25a): a low pass below 64, a high pass above
static double verb_color(tTiEffects * e, uint8_t color, double q, double x) {
    double last = e->verbTone[0];
    double y    = (color < 64) ? ((q * (x + last)) + ((1.0 - (2.0 * q)) * e->verbTone[1]))
                               : ((color > 64) ? (((1.0 - q) * (x - last)) + ((1.0 - (2.0 * q)) * e->verbTone[1])) : x);

    e->verbTone[0] = x;
    e->verbTone[1] = y;
    return y;
}

// notes §9: half rate in the tank, the pre-delay and Color looped ahead of it (§9b)
static void reverb(tTiEffects * e, const uint8_t * c, float * left, float * right, uint32_t frames) {
    if (!e->reverbAllowed || (c[1] == 0) || (c[2] == 0)) {
        return;
    }
    int      room   = (c[3] > 3) ? 3 : c[3];
    double   send   = c[2];
    double   preS   = verb_predelay(e, c);
    double   wet    = VERB_LEVEL * delay_wet(send);
    double   dry    = (send <= 96.0) ? 1.0 : ((127.0 - send) / 31.0);
    uint32_t stride = (e->rate > 50000.0) ? 4u : 2u;      // notes §10
    double   pre    = fmin(fmax(preS * e->rate / stride, 1.0), TI_REVERB_PRE - 2.0);
    double   loop   = (c[1] >= 2) ? (c[9] / 128.0) : 0.0; // notes §9b
    double   target[12];

    if (e->verbRoom != room + 1) {
        verb_room(e, room);
    }
    verb_coefficients(c, target + 5);

    target[0] = wet;
    target[1] = dry;
    target[2] = pre;
    target[3] = color_q(c[6], e->rate / stride);   // notes §9b: Delay Colour's law, in the loop at the tank's rate
    target[4] = 0.0;

    for (uint32_t f = 0; f < frames; f++) {
        glide_all(e->verbNow, target, 12, &e->verbGliding, e->rate);   // notes §25
        wet         = e->verbNow[0];
        dry         = e->verbNow[1];
        double         q = e->verbNow[3];
        const double * k = e->verbNow + 5;
        double         x = 0.5 * ((double)left[f] + (double)right[f]);

        e->verbSum += x;
        e->verbHalf++;

        if (e->verbHalf >= stride) {
            double in      = e->verbSum / stride;

            e->verbHalf   = 0u;
            e->verbSum    = 0.0;
            double delayed = line_read(e->verbPre, TI_REVERB_PRE, e->verbPreAt, e->verbNow[2]);

            // notes §9b: the Feedback modes recirculate the pre-delay, negatively, through Color
            if (c[1] == 3) {
                in                       = verb_color(e, c[6], q, in - (loop * delayed));
                e->verbPre[e->verbPreAt] = (float)in;
            } else {
                double colored = verb_color(e, c[6], q, delayed);

                e->verbPre[e->verbPreAt] = (float)(in - (loop * colored));
                in                       = colored;
            }
            e->verbPreAt  = (e->verbPreAt + 1u) % TI_REVERB_PRE;
            e->verbMid[0] = e->verbLast[0];
            e->verbMid[1] = e->verbLast[1];
            verb_tank(e, k, in, &e->verbLast[0], &e->verbLast[1]);
        }
        double along = (double)(e->verbHalf + 1u) / stride;
        double l     = e->verbMid[0] + (along * (e->verbLast[0] - e->verbMid[0]));
        double r     = e->verbMid[1] + (along * (e->verbLast[1] - e->verbMid[1]));

        left[f]  = (float)((dry * left[f]) + (wet * l));
        right[f] = (float)((dry * right[f]) + (wet * r));
    }
}

// notes §7: an effect switched off keeps nothing, so switching it on again plays no stale sound
static void forget_when_off(tTiEffects * e, const uint8_t * a, const uint8_t * b, const uint8_t * c) {
    bool distort_on = (b[100] != 0);
    bool bank_on    = (c[19] != 0) && (c[20] != 0);
    bool phaser_on  = (b[85] != 0);
    bool chorus_on  = chorus_active(a);
    bool reverb_on  = e->reverbAllowed && (c[1] != 0) && (c[2] != 0);
    bool delay_on   = e->delayAllowed && (a[112] != 0) && (a[113] != 0);

    if (!distort_on && e->wasOn[0]) {
        memset(e->distState, 0, sizeof(e->distState));
        memset(e->distLast, 0, sizeof(e->distLast));
        memset(e->distHigh, 0, sizeof(e->distHigh));
        memset(e->distHeld, 0, sizeof(e->distHeld));
        memset(e->distFrom, 0, sizeof(e->distFrom));
        memset(e->distRamp, 0, sizeof(e->distRamp));
        memset(e->odState, 0, sizeof(e->odState));
        memset(e->treble, 0, sizeof(e->treble));
        memset(e->highCut, 0, sizeof(e->highCut));
        memset(e->distLine, 0, sizeof(e->distLine));
    }

    if (!bank_on && e->wasOn[1]) {
        memset(e->hilbert, 0, sizeof(e->hilbert));
        memset(e->hilbertDelay, 0, sizeof(e->hilbertDelay));
        memset(e->bankState, 0, sizeof(e->bankState));
        memset(e->bankLine, 0, sizeof(e->bankLine));
    }

    if (!phaser_on && e->wasOn[2]) {
        e->phaserGliding = false;
        memset(e->apState, 0, sizeof(e->apState));
        memset(e->phaserLast, 0, sizeof(e->phaserLast));
    }

    if (!chorus_on && e->wasOn[3]) {
        memset(e->chorusLine, 0, sizeof(e->chorusLine));
        e->chorusGliding = false;
    }
    uint8_t chorus_type = ti_chorus_runs(a) ? a[103] : 0u;

    if (chorus_type != e->chorusWas) {
        ti_chorus_reset(&e->chorusType);
        e->chorusWas = chorus_type;
    }

    if (!delay_on && e->wasOn[4]) {
        e->delayGliding = false;
        memset(e->delayLine, 0, sizeof(e->delayLine));
        memset(e->tapeBand, 0, sizeof(e->tapeBand));
        e->tapeSet      = false;
        ti_lfo_trigger(&e->delayLfo, 0.0, 0u);
    }

    if (!reverb_on && e->wasOn[5]) {
        e->verbGliding = false;
        memset(e->verbX, 0, sizeof(e->verbX));
        memset(e->verbPre, 0, sizeof(e->verbPre));
        memset(e->verbTone, 0, sizeof(e->verbTone));
        memset(e->verbLast, 0, sizeof(e->verbLast));
        memset(e->verbMid, 0, sizeof(e->verbMid));
        e->verbRoom    = 0u;
    }
    e->wasOn[5] = reverb_on;
    e->wasOn[4] = delay_on;
    e->wasOn[0] = distort_on;
    e->wasOn[1] = bank_on;
    e->wasOn[2] = phaser_on;
    e->wasOn[3] = chorus_on;
}

static void render(tTiEffects * e, const uint8_t * a, const uint8_t * b, const uint8_t * c, double volume, float * left, float * right, uint32_t frames) {
    forget_when_off(e, a, b, c);

    if (!e->fromVolume) {
        bank(e, c, left, right, frames);
        distort(e, 0, b, c, left, frames);
        distort(e, 1, b, c, right, frames);
    }
    // notes §2: Patch Volume comes after distortion, sliding across the block
    double from = e->volumeSet ? e->volume : volume;

    for (uint32_t f = 0; f < frames; f++) {
        double g = from + ((volume - from) * (double)(f + 1) / (double)frames);

        left[f]  *= (float)g;
        right[f] *= (float)g;
    }

    e->volume    = volume;
    e->volumeSet = true;

    if (e->past) {
        memcpy(e->aside[0], left, frames * sizeof(float));
        memcpy(e->aside[1], right, frames * sizeof(float));
        memset(left, 0, frames * sizeof(float));
        memset(right, 0, frames * sizeof(float));
    }
    character(e, b, c, left, right, frames);
    phaser(e, b, left, right, frames);
    chorus(e, a, left, right, frames);
    equalise(e, b, left, right, frames);
    delay(e, a, b, c, left, right, frames);
    reverb(e, c, left, right, frames);

    for (uint32_t f = 0; e->past && (f < frames); f++) {
        left[f]  += e->aside[0][f];
        right[f] += e->aside[1][f];
    }
}

void ti_effects_render(tTiEffects * e, const uint8_t * a, const uint8_t * b, const uint8_t * c, double volume, float * left, float * right, uint32_t frames) {
    uint32_t done = 0;

    // voices notes §45: passing by, in pieces the side buffers hold
    while (e->past && ((frames - done) > TI_EFFECTS_BLOCK)) {
        render(e, a, b, c, volume, left + done, right + done, TI_EFFECTS_BLOCK);
        done += TI_EFFECTS_BLOCK;
    }
    render(e, a, b, c, volume, left + done, right + done, frames - done);
}
