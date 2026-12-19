/*
 * Z1Alike - the Pluck oscillator, in the instrument's fixed point and in floating point.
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

#define ONE              ((int32_t)0x7FFFFFFF)
#define HALF             ((int32_t)0x3FFFFFFF)
#define MINUS_ONE        ((int32_t)-0x7FFFFFFF)
#define Q31              (2147483648.0)
#define Q23              (8388608.0)
#define M52              ((int64_t)0xFFFFFFFFFFFFF)
#define ACC_TOP          ((int64_t)0x7FFFFFFFFFFF)
#define LINE_MASK        (Z1_PLUCK_LINE - 1)
#define LINE_B           (0x4000)   // notes §1: line B's offset in the delay memory
#define PERIOD_TOP       (5869.757) // notes §10: the longest period the host sets
#define PERIOD_KEY       (60.0)
#define PERIOD_AT_KEY    (733.877)  // the period at that note
#define FIXED_DELAY      (3.0)      // notes §10: the loop's own samples besides its lines and filters
#define SPREAD_TOP       (0.95)
#define LOSS_KEY         (88)       // notes §10: where the Loss and Inharmonicity Keyboard Tracks cross
#define GAIN_KEY         (64)       // and the Decay's and Release's
#define UP_FLOOR         (1.0 / 2048.0)
#define DOWN_FLOOR       (1.0 / 4096.0)
#define DOWN_RANGE       (0.125237)
#define EDGE_FLOOR       (1.0 / 128.0)
#define PLACE_END        (0.045)    // notes §14: where Position 0 strikes, as a share of the string
#define PLACE_SPAN       (0.91)     // and how far Position 99 moves it
#define TOUCH_EXTRA      (1.0)      // notes §19: the Harmonics' place is a share of the lines' length and a sample more
#define DAMP_PERIOD      (183.4)    // notes §12: middle C's period, where the damping table is set
#define DAMP_POWER       (1.6)
#define GAIN_RATE        (28.5)     // notes §12: the gain word acts this many times a second, whatever the pitch

// notes §1: the program's fixed words
static const struct {
    uint8_t at;
    int32_t word;
}                   kFixed[]           = {
    {0x02, ONE       }, {0x03, MINUS_ONE          }, {0x04, HALF      }, {0x07,          1},
    {0xC2, 0x01000000}, {0xC3,          0x7EFFFFFF}, {0xC6, 0x01000000}, {0xC7, 0x7EFFFFFF},
    {0xC9, 0x00CC0000}, {0xCA,          0x7F33FFFF}, {0xCC, 0x00FF0000}, {0xCD, 0x7F00FFFF},
    {0xCF,          0}, {0xD3, LINE_B             }, {0xE4,          0},
    {0xEE, ONE       }, {0xEF, MINUS_ONE          }, {0xF0, 0x7D000000},
    {0xF1, 0x196C59BB}, {0xF2, (int32_t)0xE799ABE4}, {0xF3, 0x1FEACE70}, {0xF4, 0x39999999},
};

// notes §10: the delay the host takes off the lengths for each filter, read off its words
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

// one dispersion allpass, by 99 x CB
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
    21.294, 24.251, 28.816, 31.285, 36.162, 36.885, 36.885, 36.885, 36.885, 36.885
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

static double table(const double * t, double at) {
    double   x = clampd(at, 0.0, 99.0);
    unsigned i = (unsigned)x;

    return (i >= 99) ? t[99] : (t[i] + ((x - i) * (t[i + 1] - t[i])));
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

    return (q > 1e-9) ? (((2.0 * q) + 1.0 - sqrt((4.0 * q) + 1.0)) / (2.0 * q)) : 0.0;
}

static int32_t word(double x) {
    return (int32_t)clampd(round(x * Q31), -2147483647.0, 2147483647.0);
}

tZ1PluckOscWords z1_pluck_osc_words(const tZ1PluckOscSound * s, double increment, int note, double velocity, bool held,
                                    int32_t positionMod, int32_t lossMod, int32_t inharmonicityMod, int32_t harmonicsMod, int32_t noiseLpf) {
    static const int32_t kPick[3]  = {(int32_t)0xDD000000, (int32_t)0xDB000000, (int32_t)0xDC000000};
    tZ1PluckOscWords     w         = {0};
    double               period    = fmin((increment > 0.0) ? (2.0 / increment) : PERIOD_TOP, PERIOD_TOP);
    double               pitch     = (increment > 0.0) ? (PERIOD_KEY + (12.0 * log2(PERIOD_AT_KEY * increment / 2.0))) : note;  // notes §10: the tracks follow the sounding pitch
    double               h         = velocity * velocity * velocity;
    double               attack    = level(s->attackLevel) * level(s->attackLevel) * by_velocity(s->attackLevelVelocity, h);
    double               position  = clampd((level(s->position) * by_velocity(s->positionVelocity, h * h)) + (signed_level(s->positionAmount) * positionMod / 32767.0), 0.0, 1.0);
    double               loss      = damping_by_time(clampd(level(s->loss) + (signed_level(s->lossTrack) * (pitch - LOSS_KEY) / 128.0) + (signed_level(s->lossAmount) * lossMod / 32767.0), 0.0, 1.0), period);
    double               spreadMod = signed_level(s->inharmonicityAmount) * inharmonicityMod / 32767.0;   // notes §18
    double               spread    = clampd(level(s->inharmonicity) + (signed_level(s->inharmonicityTrack) * (pitch - LOSS_KEY) / 128.0) + spreadMod, 0.0, SPREAD_TOP);
    double               length    = fmax(2.0, period - FIXED_DELAY - table(kLossDelay, loss * 99.0) - (4.0 * table(kAllpassDelay, spread * 99.0)));
    double               lengthA   = fmax(1.0, length * (PLACE_END + (PLACE_SPAN * position)));                                     // notes §14: line A is the struck side
    double               up        = level(s->curveUp) * by_velocity(s->curveUpVelocity, h);
    double               down      = level(s->curveDown) * by_velocity(s->curveDownVelocity, h);
    double               decay     = 1.0 - ((1.0 - level(s->decay)) * (1.0 - level(s->decay)));
    double               release   = level(s->release) * level(s->release) * level(s->release);
    double               track     = (GAIN_KEY - note) * 2.0 / 127.0;                   // notes §10: the key played, not the pitch

    double               lengthB   = fmin(ceil(length - lengthA), floor(length - 1.0)); // notes §12, §19: line B whole, line A the rest

    w.lengthA    = (int32_t)round((length - lengthB) * 65536.0);
    w.lengthB    = (int32_t)round(lengthB * 65536.0);
    w.gain       = word(-pow(held ? clampd(decay + (signed_level(s->decayTrack) * track), 0.0, 1.0) : clampd(release + (signed_level(s->releaseTrack) * track), 0.0, 1.0),
                             GAIN_RATE * period / 48000.0));   // notes §12
    w.dispersion = word(spread);
    w.loss       = word(1.0 - loss);
    w.noiseLevel = word(attack * level(s->noiseLevel) * by_velocity(s->noiseLevelVelocity, h));
    w.level      = word(0.5 * attack * (1.0 - level(s->noiseLevel)));
    w.noiseIn    = ONE;
    w.pick       = kPick[(s->noiseFilterType < 0) ? 0 : ((s->noiseFilterType > 2) ? 2 : s->noiseFilterType)];
    w.fc         = word(level(s->noiseFc) * level(s->noiseFc) * by_velocity(s->noiseFcVelocity, h));
    w.damping    = word((clampd(s->noiseResonance, 0.0, 99.0) / 99.0) - 1.0);
    w.up         = word(UP_FLOOR + ((0.25 - UP_FLOOR) * up * up * up));   // notes §13
    w.down       = word(-(DOWN_FLOOR + (DOWN_RANGE * down * down)));
    w.edge       = word(EDGE_FLOOR + ((0.75 - EDGE_FLOOR) * level(s->edge) * level(s->edge) * level(s->edge)));
    w.gate       = held ? ONE : 0;
    w.noiseLpf   = noiseLpf;

    double               harm      = (s->harmonicsPosition < 99.0) ? fmin(1.0, fabs(level(fabs(s->harmonicsAmount)) * harmonicsMod / 32767.0)) : 0.0;

    w.touchMix   = harm * harm;   // notes §15: the read at the touch, short of the struck end by its place, never past the strike
    w.touchAge   = fmax(0.0, (length - lengthB) - ((length + TOUCH_EXTRA) * (99.0 - s->harmonicsPosition) / 99.0));
    return w;
}

// ---- the instrument's arithmetic - notes §1 ------------------------------------------------------------------------

static int64_t wrap52(int64_t m) {
    return (int64_t)((uint64_t)m << 12) >> 12;
}

static int32_t wrap(int64_t v) {
    return (int32_t)(uint32_t)(uint64_t)v;
}

static int32_t sign24(int32_t v) {
    return (int32_t)((uint32_t)v << 8) >> 8;
}

static int64_t times(int32_t c, int32_t a) {   // a word through the multiplier's A port
    return wrap52(((int64_t)c * (int32_t)((uint32_t)a & 0xFFFFFF00u)) >> 15);
}

static int64_t times2(int32_t c, int32_t a) {   // the same, doubled (macs)
    return wrap52(((int64_t)c * (int32_t)((uint32_t)a & 0xFFFFFF00u)) >> 14);
}

static int64_t times24(int32_t c, int32_t d) {   // a word times a 24-bit sample
    return wrap52(((int64_t)c * d) >> 7);
}

static int64_t read_out(int64_t m, int shift) {   // the accumulator shifted up and saturated
    int64_t before = (shift == 0) ? 0xF800000000000 : ((shift == 2) ? 0xFE00000000000 : 0xFF80000000000);
    int64_t u      = wrap52(m) & M52;
    int64_t r      = wrap52(m) * ((int64_t)1 << shift);
    bool    over   = ((u & before) != 0) && ((u & before) != before);

    over |= ((r & 0xF800000000000) != 0) && ((r & 0xF800000000000) != 0xF800000000000);
    return over ? ((wrap52(m) < 0) ? (-ACC_TOP - 1) : ACC_TOP) : r;
}

static int32_t high(int64_t m, int shift) {
    return wrap(read_out(m, shift) >> 16);
}

static int32_t sample24(int64_t m, int shift) {
    return sign24((int32_t)(uint32_t)(uint64_t)(read_out(m, shift) >> 24));
}

static int32_t top8(int64_t m) {   // the accumulator shifted down 8, its high word
    return wrap(wrap52(m) >> 24);
}

static int64_t loaded(int32_t c) {   // a word loaded into the accumulator's high half
    return wrap52((int64_t)c * 65536);
}

static int64_t loaded24(int32_t d) {
    return wrap52((int64_t)d * ((int64_t)1 << 24));
}

static int32_t word24(int32_t d) {   // a 24-bit sample as a word
    return wrap((int64_t)d * 256);
}

static void start(tZ1PluckOsc * o, const tZ1PluckOscWords * w) {
    int32_t * c = o->c;

    if (!o->started) {
        for (size_t i = 0; i < sizeof(kFixed) / sizeof(kFixed[0]); i++) {
            c[kFixed[i].at]    = kFixed[i].word;
            o->f[kFixed[i].at] = kFixed[i].word / Q31;
        }

        c[0xC1]    = w->lengthA;   // notes §3: a voice's first note starts on its lengths
        c[0xC5]    = w->lengthB;
        o->f[0xC1] = w->lengthA / 65536.0;
        o->f[0xC5] = w->lengthB / 65536.0;
        o->started = true;
    }
    c[0xC0] = w->lengthA;
    c[0xC4] = w->lengthB;
    c[0xC8] = w->gain;
    c[0xCB] = w->dispersion;
    c[0xD7] = w->noiseLevel;
    c[0xD8] = w->level;
    c[0xD9] = w->noiseIn;
    c[0xDA] = w->pick;
    c[0xDE] = w->fc;
    c[0xDF] = w->damping;
    c[0xE0] = w->gate;
    c[0xE1] = w->up;
    c[0xE5] = w->down;
    c[0xE6] = w->edge;
    c[0xE9] = w->loss;
}

double z1_pluck_osc_fixed(tZ1PluckOsc * o, const tZ1PluckOscWords * w) {
    int32_t * c  = o->c;
    int32_t * d  = o->d;
    uint32_t  b  = o->base;

#define D(a)    d[((a) + b) & 0xFF]

    start(o, w);
    o->lcg    = wrap((int64_t)o->lcg * 5 + 1);      // reedOsc notes §6: the mixer's noise, the same program
    o->noise  = sample24(loaded24(o->noise) + times(w->noiseLpf, high(((int64_t)o->lcg * 65536) + times(MINUS_ONE, word24(o->noise)), 0)), 0);
    D(0x05)   = o->noise;

    // line A's length, smoothed, and its allpass coefficient; line B's the same way (notes §4)
    int64_t   m  = times(c[0xC0], c[0xC2]) + times(c[0xC1], c[0xC3]);

    c[0xC1]   = high(m, 0);
    c[0xD0]   = top8(loaded(top8(m)));
    int32_t   fa = (int32_t)(((uint32_t)c[0xC1] & 0xFFFFu) << 15);
    int32_t   k  = high(loaded(MINUS_ONE) + times(HALF, fa), 0);

    c[0xD1]   = high(times(k, wrap((int64_t)fa - ONE)), 0);
    m         = times(c[0xC4], c[0xC6]) + times(c[0xC5], c[0xC7]);
    c[0xC5]   = high(m, 0);
    c[0xD4]   = wrap((int64_t)c[0xD3] + top8(loaded(top8(m))));
    c[0xD5]   = (int32_t)(((uint32_t)c[0xC5] & 0xFFFFu) << 15);

    // the loop's gain and the dispersion, smoothed as 24-bit words
    m         = times24(c[0xC9], c[0xC8] >> 8) + times24(c[0xCA], D(0xC1));
    D(0xC0)   = sample24(m, 0);
    c[0xCE]   = high(m, 0);
    m         = times24(c[0xCC], c[0xCB] >> 8) + times24(c[0xCD], D(0xC3));
    D(0xC2)   = sample24(m, 0);
    c[0xED]   = high(m, 0);

    // notes §5: the attack noise through a state-variable filter
    int32_t   x  = high(times24(c[0xD9], D(0x05)), 0);

    c[0xDD]   = high(loaded(c[0xDD]) + times(c[0xDE], c[0xDC]), 0);
    c[0xDB]   = high(loaded(x) + times(MINUS_ONE, c[0xDD]) + times(c[0xDF], c[0xDC]), 0);
    c[0xDC]   = high(loaded(c[0xDC]) + times(c[0xDE], c[0xDB]), 0);
    int32_t   nz = high(times(c[0xD7], c[((uint32_t)c[0xDA] >> 24) & 0xFF]), 0);

    // notes §6: the attack pulse, up by E1 until its ramp tops out, then down by E5
    bool      re = wrap((int64_t)c[0xE3] - c[0xE0]) < 0;

    c[0xE3]   = c[0xE0];
    int32_t   a  = wrap((int64_t)(re ? c[0xE4] : c[0xE2]) + c[0xE1]);

    c[0xE2]   = (a >= 0) ? a : ONE;
    a         = wrap((int64_t)c[0xE7] + ((wrap((int64_t)c[0xE2] + MINUS_ONE) >= 0) ? c[0xE5] : c[0xE1]));
    c[0xE7]   = high(times(c[0xE0], (a >= 0) ? a : c[0xE4]), 0);
    m         = loaded24(D(0xC5)) + times2(c[0xE6], wrap((int64_t)word24(c[0xE7] >> 8) - (word24(D(0xC5)) >> 1)));
    D(0xC4)   = sample24(m, 0);
    c[0xE8]   = high(m, 0);
    int32_t   ex = high(times(nz, c[0xE8]) + times(c[0xD8], c[0xE8]), 0);

    D(0xC8)   = sample24(loaded24(D(0xDD)) + times(ex, ONE), 0);      // into line A
    D(0xC6)   = sample24(loaded24(D(0xCA)) + times(ex, ONE), 0);      // into the dispersion

    // notes §4: line A, the allpass between its two reads, the loss low-pass and the gain
    int32_t * la = o->line[0];
    int32_t   x1 = la[(o->at + (uint32_t)c[0xD0]) & LINE_MASK];
    int32_t   x2 = la[(o->at + (uint32_t)c[0xD0] + 1) & LINE_MASK];

    c[0xD2]   = wrap(-(int64_t)c[0xD1]);
    D(0xCB)   = x1;
    D(0xCC)   = x2;
    D(0xCD)   = sample24(loaded24(x2) + times24(c[0xD1], x1) + times24(c[0xD2], D(0xCE)), 0);

    if (w->touchMix > 0.0) {                 // notes §15
        uint32_t ta = (uint32_t)w->touchAge; // age 0 is the word not yet written
        double   t0 = (ta == 0) ? (double)D(0xC8) : (double)la[(o->at + ta) & LINE_MASK];
        double   t  = t0 + ((w->touchAge - ta) * (la[(o->at + ta + 1) & LINE_MASK] - t0));

        D(0xCD) = (int32_t)lrint(((1.0 - w->touchMix) * D(0xCD)) + (w->touchMix * t));
    }
    D(0xCF)   = sample24(times(c[0xE9], word24(D(0xCD))) + wrap52(((int64_t)wrap((int64_t)ONE - c[0xE9]) * D(0xD0)) >> 7), 0);
    la[o->at] = D(0xC8);
    D(0xC9)   = sample24(times(c[0xCE], word24(D(0xCF))), 0);

    // notes §7: four first-order allpasses, the inharmonicity
    int32_t   ap = wrap(-(int64_t)c[0xED]);
    int       in = 0xC6, was = 0xC7;

    for (int out = 0xD1; out <= 0xD7; out += 2) {
        D(out) = sample24(times24(ap, D(in)) + times24(ONE, D(was)) + times24(c[0xED], D(out + 1)), 0);
        in     = out;
        was    = out + 1;
    }

    D(0xD9)   = sample24(times24(MINUS_ONE, D(0xD7)), 0);

    // line B, linear between its two reads
    int32_t * lb = o->line[1];
    uint32_t  nb = (uint32_t)(c[0xD4] - LINE_B) + 1;
    int32_t   x3 = lb[(o->at + nb) & LINE_MASK];
    int32_t   x4 = lb[(o->at + nb + 1) & LINE_MASK];

    c[0xD6]   = wrap((int64_t)ONE - c[0xD5]);
    D(0xDA)   = x3;
    D(0xDE)   = sample24(times24(HALF, D(0xC6)) + times24(HALF, D(0xC8)), 0);
    D(0x00)   = x4;
    D(0xDC)   = sample24(times24(c[0xD5], x4) + times24(c[0xD6], x3), 0);
    lb[o->at] = D(0xD9);

    // notes §8: the output, a DC block, a shelf and a gain
    D(0xE0)   = sample24(times24(c[0xEE], D(0xDE)) + times24(c[0xEF], D(0xDF)) + times24(c[0xF0], D(0xE1)), 0);
    D(0xE2)   = sample24(times24(c[0xF1], D(0xE0)) + times24(c[0xF2], D(0xE1)) + times24(c[0xF3], D(0xE3)), 2);
    D(0xE4)   = sample24(times24(c[0xF4], D(0xE2)), 2);
    int32_t   y  = D(0xE4);

#undef D
    o->at     = (o->at - 1) & LINE_MASK;
    o->base   = (o->base - 1) & 0xFF;
    return y / Q23;
}

// ---- floating point - notes §9 -------------------------------------------------------------------------------------

static double clip1(double x) {
    return fmin(1.0, fmax(-1.0, x));
}

double z1_pluck_osc_float(tZ1PluckOsc * o, const tZ1PluckOscWords * w) {
    double * f    = o->f;
    double * d    = o->fd;
    uint32_t b    = o->base;

#define D(a)    d[((a) + b) & 0xFF]

    start(o, w);
    o->lcg    = wrap((int64_t)o->lcg * 5 + 1);
    o->fnoise = clip1(o->fnoise + ((w->noiseLpf / Q31) * ((o->lcg / Q31) - o->fnoise)));
    D(0x05)   = o->fnoise;

    f[0xC1]   = (w->lengthA / 65536.0 * (1.0 / 128.0)) + (f[0xC1] * (127.0 / 128.0));
    f[0xC5]   = (w->lengthB / 65536.0 * (1.0 / 128.0)) + (f[0xC5] * (127.0 / 128.0));
    double   la = fmax(1.0, f[0xC1]), lb = fmax(0.0, f[0xC5]);
    int      ia = (int)la, ib = (int)lb;
    double   fa = la - ia, fb = lb - ib;
    double   eta  = (1.0 - (fa / 2.0)) * (1.0 - fa);

    D(0xC0)   = ((w->gain / Q31) * (0x00CC0000 / Q31)) + (D(0xC1) * (0x7F33FFFF / Q31));
    D(0xC2)   = ((w->dispersion / Q31) * (0x00FF0000 / Q31)) + (D(0xC3) * (0x7F00FFFF / Q31));
    double   disp = D(0xC2);

    double   fc = w->fc / Q31, damp = w->damping / Q31;

    f[0xDD]   = clip1(f[0xDD] + (fc * f[0xDC]));
    f[0xDB]   = clip1(((w->noiseIn / Q31) * D(0x05)) - f[0xDD] + (damp * f[0xDC]));
    f[0xDC]   = clip1(f[0xDC] + (fc * f[0xDB]));
    int      pick = ((uint32_t)w->pick >> 24) & 0xFF;
    double   nz   = (w->noiseLevel / Q31) * ((pick == 0xDB) ? f[0xDB] : ((pick == 0xDC) ? f[0xDC] : f[0xDD]));

    bool     re   = f[0xE3] < (w->gate / Q31);

    f[0xE3]   = w->gate / Q31;
    double   up   = w->up / Q31;

    f[0xE2]   = (re ? 0.0 : f[0xE2]) + up;
    f[0xE2]   = (f[0xE2] >= 1.0) ? 1.0 : f[0xE2];
    double   p    = f[0xE7] + ((f[0xE2] >= 1.0) ? (w->down / Q31) : up);

    f[0xE7]   = (w->gate / Q31) * fmax(0.0, fmin(1.0, p));
    D(0xC4)   = clip1((D(0xC5) * (1.0 - (w->edge / Q31))) + (2.0 * (w->edge / Q31) * f[0xE7]));     // notes §6: a gain of two
    double   ex   = (nz + (w->level / Q31)) * D(0xC4);

    D(0xC8)   = clip1(D(0xDD) + ex);
    D(0xC6)   = clip1(D(0xCA) + ex);

    float *  ra   = o->fline[0];
    double   x1   = ra[(o->at + (uint32_t)ia) & LINE_MASK];
    double   x2   = ra[(o->at + (uint32_t)ia + 1) & LINE_MASK];

    D(0xCD)   = clip1(x2 + (eta * (x1 - D(0xCE))));

    if (w->touchMix > 0.0) {                 // notes §15
        uint32_t ta = (uint32_t)w->touchAge; // age 0 is the word not yet written
        double   t0 = (ta == 0) ? (double)D(0xC8) : (double)ra[(o->at + ta) & LINE_MASK];
        double   t  = t0 + ((w->touchAge - ta) * (ra[(o->at + ta + 1) & LINE_MASK] - t0));

        D(0xCD) = ((1.0 - w->touchMix) * D(0xCD)) + (w->touchMix * t);
    }
    D(0xCF)   = ((w->loss / Q31) * D(0xCD)) + ((1.0 - (w->loss / Q31)) * D(0xD0));
    ra[o->at] = (float)D(0xC8);
    D(0xC9)   = clip1(D(0xC0) * D(0xCF));

    int      in = 0xC6, was = 0xC7;

    for (int out = 0xD1; out <= 0xD7; out += 2) {
        D(out) = clip1((-disp * D(in)) + D(was) + (disp * D(out + 1)));
        in     = out;
        was    = out + 1;
    }

    float *  rb = o->fline[1];
    double   x3 = rb[(o->at + (uint32_t)ib + 1) & LINE_MASK];
    double   x4 = rb[(o->at + (uint32_t)ib + 2) & LINE_MASK];

    D(0xDE)   = 0.5 * (D(0xC6) + D(0xC8));
    D(0xDC)   = (fb * x4) + ((1.0 - fb) * x3);
    rb[o->at] = (float)-D(0xD7);

    D(0xE0)   = clip1(D(0xDE) - D(0xDF) + ((0x7D000000 / Q31) * D(0xE1)));
    D(0xE2)   = clip1(4.0 * (((0x196C59BB / Q31) * D(0xE0)) + ((((int32_t)0xE799ABE4) / Q31) * D(0xE1)) + ((0x1FEACE70 / Q31) * D(0xE3))));
    D(0xE4)   = clip1(4.0 * (0x39999999 / Q31) * D(0xE2));
    double   y  = D(0xE4);

#undef D
    o->at     = (o->at - 1) & LINE_MASK;
    o->base   = (o->base - 1) & 0xFF;
    return y;
}

void z1_pluck_osc_strike(tZ1PluckOsc * o) {
    o->c[0xE3] = 0;
    o->f[0xE3] = 0.0;
}

void z1_pluck_osc_reset(tZ1PluckOsc * o) {
    memset(o, 0, sizeof(*o));
    o->lcg = 1;
}
