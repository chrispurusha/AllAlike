/*
 * Z1Alike - the Pluck oscillator, in fixed point and in floating point.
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

// Notes: Docs/code-notes/z1PluckOsc.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "z1PluckOsc.h"

#define Q31                 (2147483648.0)
#define LINE_MASK           (PZ_PLUCK_LINE - 1)
#define PERIOD_TOP          (5869.757)                                  // notes §10: the longest period
#define PERIOD_KEY          (60.0)
#define PERIOD_AT_KEY       (733.877)                                   // the period at that note
#define FIXED_DELAY         (3.0)                                       // notes §10: the loop's own samples besides its lines and filters
#define SPREAD_TOP          (0.95)
#define SPREAD_SLOPE        (1.0)                                       // notes §18a: the allpasses' coefficient falls with the pitch
#define LOW_LOSS_LIFT       (0.09)                                      // notes §12d: a Damping below the top of the fade loses as if this much higher
#define LOW_LOSS_FULL       (0.30)                                      // all of it up to here
#define LOW_LOSS_TOP        (0.45)                                      // none of it from here
#define LOSS_KEY            (84)                                        // notes §10a: where the Loss and Inharmonicity Keyboard Tracks cross, on the pitch's scale (key 60)
#define GAIN_KEY            (60)                                        // notes §10a: the Decay and Release Keyboard Tracks turn about this key
#define TRACK_SPAN          (0.912)                                     // and scale the decay rate by 2^(octaves x span (1 - e^(-bend x track)))
#define TRACK_BEND          (1.525)
#define TRACK_TOP           (9.0)                                       // up to this many times
#define DOWN_FLOOR          (1.0 / 4096.0)
#define EDGE_RATE           (0.00327)                                   // notes §17a: an edge's rate at Curve 20, per sample
#define EDGE_POWER          (1.73)                                      // and its growth with the Curve past 10
#define EDGE_LOW_STEP       (4.6)                                       // notes §17i: below Curve 20 it halves every this many steps
#define REFLECT_GAIN        (6.5)                                       // notes §17b, §17e, §17h: the push less its near-end reflection, into the string
#define REFLECT_PERIOD      (183.4)                                     // as the string's length to this
#define REFLECT_BACK        (46.0)                                      // and as the near-end round trip to this, to a power
#define REFLECT_POWER       (0.3)
#define REFLECT_LENGTH      (-0.15)                                     // notes §17f, §17h: the power of the string's length
#define SLOW_EDGE           (30.0)                                      // notes §17f: edges at this Curve and below run at
#define SLOW_RATE           (0.75)                                      // this share of their rate, up to a full one by
#define SLOW_EDGE_TOP       (50.0)
#define STRIKE_TAU          (0.72e-3)                                   // notes §17e: the strike's high-pass, seconds
#define FAR_FROM            (0.52)                                      // notes §17k, §17l: one side past the other (the allpasses on B's) by this share of the string
#define FAR_SPAN            (0.11)                                      // eases the strike's high-pass over this share more
#define FAR_ALLPASS         (4.0)                                       // the allpasses counted this many times
#define FAR_TAU             (3.0e-3)                                    // to this time constant, seconds
#define NOISE_GAIN          (1.3)                                       // notes §17h: the noise beside it
#define GENERATOR_GAIN      (4.0)                                       // notes §5a: past the noise filter, as Thru reaches the mixer at a quarter
#define STRING_DOWN         (16)                                        // the string this far below the program's word
#define OUT_GAIN            (4.2)                                       // and its output raised again
#define EDGE_FLOOR          (1.0 / 128.0)
#define PLACE_END           (0.045)                                     // notes §14: where Position 0 strikes, as a share of the string
#define PLACE_SPAN          (0.91)                                      // and how far Position 99 moves it
#define PLACE_NEAR          (1.6)                                       // notes §14a: samples more at Position 0, none at 99
#define TOUCH_EXTRA         (1.0)                                       // notes §19: the Harmonics' place is a share of the lines' length and a sample more
#define DAMP_PERIOD         (183.4)                                     // notes §12: middle C's period, where the damping table is set
#define DAMP_POWER          (1.6)
#define DAMP_HIGH_KEY       (66.0)                                      // notes §12a: above this key the loss grows by
#define DAMP_CLIFF          (32.28)                                     // notes §12a: the key below which the note dies, at Damping 80
#define DAMP_CLIFF_STEP     (1.569)                                     // keys a Damping step
#define DAMP_CLIFF_WIDTH    (2.3)                                       // keys a doubling
#define DAMP_CLIFF_RATE     (94.24)                                     // dB a second at the cliff
#define GAIN_RATE           (31.9)                                      // notes §12, §12b: the gain word acts this many times a second, whatever the pitch
#define LOSS_STEP           (1.0 / 1024.0)                              // notes §12b: its loss a pass, in whole steps of this

// notes §10: the delay taken off the lengths for each filter
// the loss low-pass, by 99 x (1 - E9)
static const double kLossDelay[100]    = {
    0.018,  0.022,  0.029,  0.040,  0.048,  0.060,  0.069,  0.077,  0.091, 0.101,
    0.115,  0.126,  0.136,  0.152,  0.164,  0.180,  0.192,  0.211,  0.223, 0.236,
    0.256,  0.269,  0.288,  0.302,  0.317,  0.339,  0.354,  0.378,  0.394, 0.419,
    0.437,  0.453,  0.479,  0.497,  0.525,  0.545,  0.565,  0.597,  0.620, 0.654,
    0.678,  0.702,  0.740,  0.766,  0.806,  0.835,  0.878,  0.909,  0.940, 0.988,
    1.000,  1.058,  1.088,  1.119,  1.171,  1.209,  1.270,  1.314,  1.383, 1.434,
    1.485,  1.561,  1.619,  1.711,  1.780,  1.854,  1.975,  2.061,  2.192, 2.285,
    2.374,  2.504,  2.601,  2.763,  2.884,  3.060,  3.188,  3.332,  3.582, 3.772,
    4.031,  4.219,  4.447,  4.887,  5.247,  5.601,  5.866,  6.570,  7.252, 8.076,
    9.635, 10.875, 13.013, 14.670, 16.467, 19.461, 21.675, 25.249, 27.879, 32.033
};

// one dispersion allpass, by 99 x CB; its top is the host's, not the allpass's (notes §17d)
static const double kAllpassDelay[100] = {
    1.000,   1.025,  1.043,  1.069,  1.087,  1.114,  1.133,  1.152,  1.181,  1.201,
    1.231,   1.252,  1.274,  1.306,  1.329,  1.363,  1.387,  1.423,  1.448,  1.473,
    1.511,   1.537,  1.576,  1.604,  1.632,  1.674,  1.705,  1.751,  1.784,  1.834,
    1.868,   1.903,  1.954,  1.990,  2.044,  2.083,  2.123,  2.185,  2.228,  2.293,
    2.341,   2.390,  2.464,  2.517,  2.597,  2.653,  2.736,  2.795,  2.854,  2.943,
    2.961,   3.117,  3.194,  3.274,  3.396,  3.483,  3.613,  3.706,  3.847,  3.947,
    4.055,   4.220,  4.340,  4.515,  4.638,  4.771,  4.979,  5.133,  5.380,  5.567,
    5.759,   6.055,  6.270,  6.607,  6.857,  7.261,  7.573,  7.902,  8.420,  8.805,
    9.437,   9.874, 10.342, 11.178, 12.030, 13.191, 14.210, 15.797, 17.078, 18.653,
    21.294, 24.251, 28.816, 31.285, 39.200, 39.200, 39.200, 39.200, 39.200, 39.200
};

// ---- the words - notes §10 ---------------------------------------------------------------------------------------

static double clampd(double x, double lo, double hi) {
    return fmin(hi, fmax(lo, x));
}

static double level(double v) {   // a 0..99 dial as a fraction, its centre exactly a half
    return (fabs(v - 50.0) < 1e-9) ? 0.5 : (clampd(v, 0.0, 99.0) / 99.0);
}

static double signed_level(double v) {
    return copysign(level(fabs(v)), v);
}

static double by_velocity(double control, double curve) {   // notes §10: what a Velocity Control leaves of its dial
    return (control >= 0.0) ? (1.0 - (level(control) * (1.0 - curve))) : (1.0 - (level(-control) * curve));
}

static double curve_velocity(double control, double v) {   // notes §17c: what a Curve's velocity leaves of its edge's rate
    return (control >= 0.0) ? (1.0 - (level(control) * (1.0 - pow(v, 3)))) : (1.0 - (level(-control) * (1.0 - pow(1.0 - v, 3))));
}

static double slow_edge(double curve) {   // notes §17f
    return SLOW_RATE + ((1.0 - SLOW_RATE) * clampd((curve - SLOW_EDGE) / (SLOW_EDGE_TOP - SLOW_EDGE), 0.0, 1.0));
}

static double edge_rate(double curve) {   // notes §17a, §17i: an edge's rate a sample
    double shape = (curve >= 20.0) ? pow((curve - 10.0) / 10.0, EDGE_POWER) : pow(2.0, (curve - 20.0) / EDGE_LOW_STEP);

    return EDGE_RATE * shape * slow_edge(curve);
}

static double table(const double * t, double at) {
    double   x = clampd(at, 0.0, 99.0);
    unsigned i = (unsigned)x;

    return (i >= 99) ? t[99] : (t[i] + ((x - i) * (t[i + 1] - t[i])));
}

static double by_points(const double * at, const double * v, int n, double x) {   // linear between points, flat past the ends
    int i = 0;

    if (x <= at[0]) {
        return v[0];
    }

    if (x >= at[n - 1]) {
        return v[n - 1];
    }

    while (x > at[i + 1]) {
        i++;
    }
    return v[i] + ((v[i + 1] - v[i]) * (x - at[i]) / (at[i + 1] - at[i]));
}

// notes §12a, §12c: doublings of the loss over the two octaves above DAMP_HIGH_KEY, by L
static double high_slope(double loss) {
    static const double kAt[10]    = {0.0, 0.4, 0.6, 0.7, 0.76, 0.81, 0.85, 0.89, 0.93, 0.97};
    static const double kSlope[10] = {0.8, 0.8, 1.43, 1.35, 1.17, 0.88, 0.54, 0.311, -0.117, -0.945};

    return by_points(kAt, kSlope, 10, loss);
}

// notes §12c: doublings taken off the loss at the top of the dial
static double top_cut(double loss) {
    static const double kAt[4]  = {0.85, 0.89, 0.93, 0.97};
    static const double kCut[4] = {0.0, -0.424, -0.974, -2.403};

    return by_points(kAt, kCut, 4, loss);
}

// notes §12d: the Z1's string never loses as little as the low end of the dial says
static double low_loss_lifted(double loss) {
    return loss + (LOW_LOSS_LIFT * clampd((LOW_LOSS_TOP - loss) / (LOW_LOSS_TOP - LOW_LOSS_FULL), 0.0, 1.0));
}

// notes §12: the Z1's Damping, a loss set per second; the program's low-pass loses per pass
static double damping_by_time(double loss, double period) {
    static const double kAt[5]       = {0.0, 0.2, 0.4, 0.7, 1.0};
    static const double kStrength[5] = {0.0, 0.023, 0.065, 0.10, 0.13};

    if ((loss <= 0.0) || (loss >= 1.0)) {
        return loss;
    }
    int                 i            = 0;

    while ((i < 3) && (loss > kAt[i + 1])) {
        i++;
    }
    double              strength     = kStrength[i] + ((kStrength[i + 1] - kStrength[i]) * (loss - kAt[i]) / (kAt[i + 1] - kAt[i]));
    double              q            = (loss / ((1.0 - loss) * (1.0 - loss))) * strength * pow(period / DAMP_PERIOD, DAMP_POWER);
    double              key          = 60.0 + (12.0 * log2(DAMP_PERIOD / period));   // notes §12a
    double              cliff        = DAMP_CLIFF + (DAMP_CLIFF_STEP * (loss - (80.0 / 99.0)) * 99.0);
    double              perPass      = DAMP_CLIFF_RATE * pow(2.0, (cliff - key) / DAMP_CLIFF_WIDTH) * period / 48000.0;
    double              w0           = 2.0 * M_PI / period;

    q = (q * pow(2.0, top_cut(loss) + (high_slope(loss) * fmax(0.0, key - DAMP_HIGH_KEY) / 24.0))) + ((pow(10.0, perPass / 10.0) - 1.0) / (w0 * w0));

    return (q > 1e-9) ? (((2.0 * q) + 1.0 - sqrt((4.0 * q) + 1.0)) / (2.0 * q)) : 0.0;
}

static int32_t word(double x) {
    return (int32_t)clampd(round(x * Q31), -2147483647.0, 2147483647.0);
}

tZ1PluckOscWords z1_pluck_osc_words(const tZ1PluckOscSound * s, double increment, int note, double velocity, bool held,
                                    int32_t positionMod, int32_t lossMod, int32_t inharmonicityMod, int32_t harmonicsMod, int32_t noiseLpf) {
    tZ1PluckOscWords w         = {0};
    double           period    = fmin((increment > 0.0) ? (2.0 / increment) : PERIOD_TOP, PERIOD_TOP);
    double           pitch     = (increment > 0.0) ? (PERIOD_KEY + (12.0 * log2(PERIOD_AT_KEY * increment / 2.0))) : note;     // notes §10: the tracks follow the sounding pitch
    double           h         = velocity;                                                                                     // notes §10, §17j: a Velocity Control's curve
    double           attack    = level(s->attackLevel) * level(s->attackLevel) * by_velocity(s->attackLevelVelocity, h);
    double           position  = clampd((level(s->position) * by_velocity(s->positionVelocity, h * h)) + (signed_level(s->positionAmount) * positionMod / 32767.0), 0.0, 1.0);
    double           loss      = damping_by_time(low_loss_lifted(clampd(level(s->loss) + (signed_level(s->lossTrack) * (pitch - LOSS_KEY) / 128.0) + (signed_level(s->lossAmount) * lossMod / 32767.0), 0.0, 1.0)), period);
    double           spreadMod = signed_level(s->inharmonicityAmount) * inharmonicityMod / 32767.0;                                                                                      // notes §18
    double           spread    = clampd(level(s->inharmonicity) + ((signed_level(s->inharmonicityTrack) - SPREAD_SLOPE) * (pitch - LOSS_KEY) / 128.0) + spreadMod, 0.0, SPREAD_TOP);     // notes §18a
    double           length    = fmax(2.0, period - FIXED_DELAY - table(kLossDelay, loss * 99.0) - (4.0 * table(kAllpassDelay, spread * 99.0)));
    double           lengthA   = fmax(1.0, (length * (PLACE_END + (PLACE_SPAN * position))) + (PLACE_NEAR * (1.0 - position)));                                                          // notes §14, §14a: line A is the struck side
    double           up        = level(s->curveUp);
    double           down      = level(s->curveDown);
    double           upRate    = curve_velocity(s->curveUpVelocity, velocity) * edge_rate(up * 99.0);
    double           downRate  = curve_velocity(s->curveDownVelocity, velocity) * edge_rate(down * 99.0);
    double           decay     = 1.0 - ((1.0 - level(s->decay)) * (1.0 - level(s->decay)));
    double           release   = level(s->release) * level(s->release) * level(s->release);
    double           octaves   = (note - GAIN_KEY) / 12.0;                                                                 // notes §10: the key played, not the pitch
    double           trackOf   = signed_level(held ? s->decayTrack : s->releaseTrack);
    double           rate      = fmin(TRACK_TOP, pow(2.0, octaves * TRACK_SPAN * (1.0 - exp(-TRACK_BEND * trackOf))));     // notes §10a

    double           lengthB   = fmin(ceil(length - lengthA), floor(length - 1.0));                                        // notes §12, §19: line B whole, line A the rest

    w.string.lengthA      = (int32_t)round((length - lengthB) * 65536.0);
    w.string.lengthB      = (int32_t)round(lengthB * 65536.0);
    w.back                = fmin(length - lengthB, lengthB + (1 * 4.0 * table(kAllpassDelay, spread * 99.0)));                            // notes §17d
    double           past      = fabs(length - (2.0 * lengthB) - (FAR_ALLPASS * 4.0 * table(kAllpassDelay, spread * 99.0))) / length;     // notes §17k, §17l
    double           far       = clampd((past - FAR_FROM) / FAR_SPAN, 0.0, 1.0);
    double           tau       = STRIKE_TAU * pow(FAR_TAU / STRIKE_TAU, far);

    w.pole                = tau / (tau + (1.0 / 48000.0));
    w.reflect             = REFLECT_GAIN * pow(REFLECT_PERIOD * 65536.0 / fmin((double)(w.string.lengthA + w.string.lengthB), REFLECT_PERIOD * 65536.0), REFLECT_LENGTH) // notes §17b, §17e, §17f
                            * pow(REFLECT_BACK / fmax(1.0, w.back), REFLECT_POWER);
    w.string.gain         = word(-(1.0 - (LOSS_STEP * floor((1.0 - pow(held ? decay : release, rate * GAIN_RATE * period / 48000.0)) / LOSS_STEP))));                    // notes §12, §12b, §10a
    w.string.dispersion   = word(spread);
    w.string.loss         = word(1.0 - loss);
    w.string.noiseLevel   = word(attack * level(s->noiseLevel) * by_velocity(s->noiseLevelVelocity, h));
    w.string.level        = word(0.5 * attack * (1.0 - level(s->noiseLevel)));
    w.string.noiseType    = (tPzPluckNoiseType)((s->noiseFilterType < 0) ? 0 : ((s->noiseFilterType > 2) ? 2 : s->noiseFilterType));
    w.string.noiseFc      = word(level(s->noiseFc) * level(s->noiseFc) * by_velocity(s->noiseFcVelocity, h));
    w.string.noiseDamping = word((clampd(s->noiseResonance, 0.0, 99.0) / 99.0) - 1.0);
    w.string.up           = (up * 99.0 > 10.0) ? (int32_t)fmax(1.0, (double)word(upRate)) : 0;       // notes §17a: 0, the push starts at its top; §17c: never 0 by velocity
    w.string.down         = word(-((down * 99.0 > 10.0) ? fmax(downRate, DOWN_FLOOR) : DOWN_FLOOR)); // notes §17g: velocity never slows it past the slowest
    w.string.edge         = word(EDGE_FLOOR + ((0.75 - EDGE_FLOOR) * level(s->edge) * level(s->edge) * level(s->edge)));
    w.string.gate         = held ? PZ_ALMOST_ONE : 0;
    w.string.noiseFilter  = noiseLpf;

    double           harm      = (s->harmonicsPosition < 99.0) ? fmin(1.0, fabs(level(fabs(s->harmonicsAmount)) * harmonicsMod / 32767.0)) : 0.0;

    w.touchMix            = harm * harm; // notes §15: the read at the touch, short of the struck end by its place, never past the strike
    w.touchAge            = fmax(0.0, (length - lengthB) - ((length + TOUCH_EXTRA) * (99.0 - s->harmonicsPosition) / 99.0));
    return w;
}

// ---- a sample - notes §1 ------------------------------------------------------------------------------------------

static void start(tPzPluck * p, const tPzPluckWords * w) {
    pz_pluck_start(p, w);
    p->fixed.gain          = w->gain >> 8;   // notes §3a: and on its gain and dispersion
    p->fixed.dispersion    = w->dispersion >> 8;
    p->floating.gain       = pz_unit(w->gain);
    p->floating.dispersion = pz_unit(w->dispersion);
}

// notes §17a, §17b: the push less itself one near-end round trip ago, through a high-pass (notes §17e)
static int64_t strike(tZ1PluckOsc * o, const tZ1PluckOscWords * w, bool struck, int32_t from) {
    const tPzPluckState * s    = &o->string.fixed;
    uint32_t              at   = o->string.at;
    uint32_t              back = (uint32_t)lround(w->back);

    o->since       = struck ? 0 : (o->since + 1);
    o->strikeBase  = struck ? from : o->strikeBase;
    int32_t               bent = (int32_t)(((int64_t)s->push + (((int64_t)s->push * s->push) >> 31)) / 2);   // notes §17f: the push, half bent
    int32_t               ago  = (o->since >= back) ? o->pushAgo[(at + back) & LINE_MASK] : o->strikeBase;
    int64_t               push = llround(2.0 * w->reflect * (double)pz_fine(pz_mul(w->string.level, (int32_t)(((int64_t)bent - ago) / 2) >> 8)));
    int64_t               out  = ((int64_t)lround(w->pole * 32768.0) * ((struck ? 0 : o->strikeOut) + push - (struck ? 0 : o->strikeIn))) >> 15;

    o->strikeIn    = push;
    o->strikeOut   = out;
    o->pushAgo[at] = bent;
    return out;
}

static double strike_float(tZ1PluckOsc * o, const tZ1PluckOscWords * w, bool struck, double from) {
    const tPzPluckFloat * s    = &o->string.floating;
    uint32_t              at   = o->string.at;
    uint32_t              back = (uint32_t)lround(w->back);

    o->sinceFloat       = struck ? 0 : (o->sinceFloat + 1);
    o->strikeBaseFloat  = struck ? from : o->strikeBaseFloat;
    double                bent = (s->push + (s->push * s->push)) / 2.0;
    double                ago  = (o->sinceFloat >= back) ? o->pushAgoFloat[(at + back) & LINE_MASK] : o->strikeBaseFloat;
    double                push = w->reflect * pz_unit(w->string.level) * (bent - ago);
    double                out  = w->pole * ((struck ? 0.0 : o->strikeOutFloat) + push - (struck ? 0.0 : o->strikeInFloat));

    o->strikeInFloat    = push;
    o->strikeOutFloat   = out;
    o->pushAgoFloat[at] = (float)bent;
    return out;
}

// notes §15: the Harmonics' second read of line A, between two samples; at age 0 the newest is not written yet
static void touch(tPzPluck * p, const tZ1PluckOscWords * w) {
    const int32_t * line = p->line[0];
    uint32_t        age  = (uint32_t)w->touchAge;
    double          t0   = (age == 0) ? (double)p->fixed.intoA : (double)line[(p->at + age) & LINE_MASK];
    double          t    = t0 + ((w->touchAge - age) * (line[(p->at + age + 1) & LINE_MASK] - t0));

    p->fixed.tuned = (int32_t)lrint(((1.0 - w->touchMix) * p->fixed.tuned) + (w->touchMix * t));
}

static void touch_float(tPzPluck * p, const tZ1PluckOscWords * w) {
    const float * line = p->lineFloat[0];
    uint32_t      age  = (uint32_t)w->touchAge;
    double        t0   = (age == 0) ? p->floating.intoA : (double)line[(p->at + age) & LINE_MASK];
    double        t    = t0 + ((w->touchAge - age) * (line[(p->at + age + 1) & LINE_MASK] - t0));

    p->floating.tuned = ((1.0 - w->touchMix) * p->floating.tuned) + (w->touchMix * t);
}

double z1_pluck_osc_fixed(tZ1PluckOsc * o, const tZ1PluckOscWords * w) {
    tPzPluck *            p      = &o->string;
    tPzPluckState *       s      = &p->fixed;
    const tPzPluckWords * pw     = &w->string;

    if (!p->started) {
        start(p, pw);
    }
    int32_t               white  = pz_noise(&p->noise, pw->noiseFilter);

    pz_pluck_follow(p, pw);

    int32_t               noise  = pz_pluck_attack_noise(p, pw, o->generatorFiltered ? (int32_t)fmax(-8388608.0, fmin(8388607.0, round(o->generator * 8388608.0))) : white); // notes §5a
    bool                  struck = s->gate < pw->gate;                                                                                                                       // notes §6
    int32_t               from   = struck ? ((pw->up == 0) ? PZ_ALMOST_ONE : 0) : s->push;                                                                                   // notes §17a: an Up of 0 starts the push at its top
    int64_t               ramp   = (int64_t)(struck ? from : s->ramp) + pw->up;

    s->gate = pw->gate;
    s->ramp = (ramp > PZ_ALMOST_ONE) ? PZ_ALMOST_ONE : (int32_t)ramp;

    int64_t               push   = (int64_t)from + ((s->ramp == PZ_ALMOST_ONE) ? pw->down : pw->up);

    if (pw->gate != 0) {   // notes §17a: it holds when the key is let go
        s->push = ((push < 0) || (push > PZ_ALMOST_ONE)) ? 0 : (int32_t)push;
    }
    int32_t               edge   = pz_pluck_round_edge(p, pw);
    double                louder = NOISE_GAIN * (o->generatorFiltered ? GENERATOR_GAIN : 1.0);
    int64_t               own    = (pw->gate != 0) ? pz_fine((int64_t)llround(louder * (double)pz_mul(noise, edge >> 8)) + pz_mul(pw->level, edge >> 8)) : 0;
    int64_t               sum    = (own + strike(o, w, struck, from)) / STRING_DOWN;

    pz_pluck_excite(p, (int32_t)((sum > INT32_MAX) ? INT32_MAX : ((sum < -INT32_MAX) ? -INT32_MAX : sum)));

    // notes §12: line B is read at a whole sample and line A takes the rest
    int32_t               whole  = (s->lengthB + 0x8000) & ~0xFFFF;
    int32_t               rest   = s->lengthA + (s->lengthB - whole);

    pz_pluck_read_a(p, (rest < 65536) ? 65536 : rest);

    if (w->touchMix > 0.0) {
        touch(p, w);
    }
    return OUT_GAIN * pz_pluck_loop(p, pw, whole) / 8388608.0;
}

double z1_pluck_osc_float(tZ1PluckOsc * o, const tZ1PluckOscWords * w) {   // notes §9
    tPzPluck *            p      = &o->string;
    tPzPluckFloat *       s      = &p->floating;
    const tPzPluckWords * pw     = &w->string;

    if (!p->started) {
        start(p, pw);
    }
    double                white  = pz_noise_float(&p->noise, pw->noiseFilter);

    pz_pluck_follow_float(p, pw);

    double                noise  = pz_pluck_attack_noise_float(p, pw, o->generatorFiltered ? pz_clip1(o->generator) : white); // notes §5a
    double                gate = pz_unit(pw->gate), up = pz_unit(pw->up);
    bool                  struck = s->gate < gate;
    double                from   = struck ? ((pw->up == 0) ? 1.0 : 0.0) : s->push;                                           // notes §17a
    double                ramp   = (struck ? from : s->ramp) + up;

    s->gate = gate;
    s->ramp = (ramp >= 1.0) ? 1.0 : ramp;

    if (pw->gate != 0) {
        s->push = fmax(0.0, fmin(1.0, from + ((s->ramp >= 1.0) ? pz_unit(pw->down) : up)));
    }
    double                edge   = pz_pluck_round_edge_float(p, pw);
    double                louder = NOISE_GAIN * (o->generatorFiltered ? GENERATOR_GAIN : 1.0);
    double                own    = (pw->gate != 0) ? pz_clip1(((louder * noise) + pz_unit(pw->level)) * edge) : 0.0; // clipped as the fixed path's

    pz_pluck_excite_float(p, pz_clip1((own + strike_float(o, w, struck, from)) / STRING_DOWN));

    double                whole  = fmax(0.0, floor(s->lengthB + 0.5));   // notes §12

    pz_pluck_read_a_float(p, fmax(1.0, s->lengthA + s->lengthB - whole));

    if (w->touchMix > 0.0) {
        touch_float(p, w);
    }
    return OUT_GAIN * pz_pluck_loop_float(p, pw, whole);
}

void z1_pluck_osc_strike(tZ1PluckOsc * o) {
    pz_pluck_strike(&o->string);
}

void z1_pluck_osc_init(tZ1PluckOsc * o) {
    pz_pluck_init(&o->string);
}

void z1_pluck_osc_reset(tZ1PluckOsc * o) {
    memset(o, 0, sizeof(*o));
    pz_pluck_reset(&o->string);
}
