/*
 * Z1Alike - the Z1's effects: Effect 1, Effect 2, the Master Effect and the 2-band EQ.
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
// Notes: Docs/code-notes/z1Effect.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>
#include "z1Effect.h"

#define FX_HZ             (48000.0)
#define SMOOTH            (1.0 / 128.0) // notes §3: a streamed setting's smoothing, as the program's other effects
#define SWITCH_SECONDS    (0.005)       // notes §18: an effect switch's fade
#define BLOCK             (64u)
#define MOD_SWING_MS      (7.1)         // notes §5: how far Depth 99 moves a chorus or flanger tap
#define PRE_LOW_HZ        (600.0)       // notes §4: the pre-EQ's shelves
#define HALL_GAIN         (1.92)        // notes §9: the Hall's level against the Z1's
#define HALL_DAMP         (0.85)        // what High Damp reaches in its loop, and the roll-off at its output
#define HALL_TOP          (0.42)
#define HALL_TOP_DAMP     (0.26)        // and what High Damp adds to that
#define OD_GAIN           (0.14)        // notes §10: Over Drive's gain a step of Drive
#define OD_CLIP           (0.297)       // and where it clips, against the voices' level
#define DECI_FULL         (1.96)        // notes §12: the Decimator's full scale, against the voices' level
#define DC_POLE           (1.0 - (1.0 / 2048.0))
#define COMP_ONSET_DB     (3.0)         // notes §11: the most a note's onset rises over the compressed level
#define ER_TAP            (1.33)        // notes §9: each cluster one tap
#define PHASER_LOW        (-0.998)      // notes §6: Manual 99, its pole kept off DC
#define WAH_GAIN          (2.0)         // notes §15: the envelope follower's gain, release at Response 0 and attack over release
#define WAH_RELEASE       (0.7)
#define WAH_ATTACK        (0.4)
#define ROOM_OUT          (0.265)      // notes §9: the Room's level
#define ROOM_DAMP         (0.22)       // and High Damp 99's low-pass coefficients, in the loop and on the way in
#define ROOM_LOSS         (0.055)      // what it takes from every band
#define ROOM_IN_DAMP      (0.48)
#define PRE_HIGH_HZ       (4000.0)
#define ENS_FLOOR         (958.0)       // notes §7: the Ensemble's shortest delay, 19.96 ms on a whole sample
#define ENS_HZ_STEP       (0.005)       // its triangle's rate a step of Speed + 1
#define ENS_SHIM_RATE     (23.3)        // Shimmer's sine against the triangle's rate
#define ENS_SHIM_SHARE    (0.0287)      // and its swing against Depth's, at Shimmer 99
#define ENS_TAP_LEVEL     (0.70)

typedef struct {
    double b0, b1, b2, a1, a2;
} tBq;

static const int kBalanceAt[kZ1FxTypes]        = {16, 6, 17, 9, 9, 7, 13, 11, 11, 6, 8, 8, 14, 7, 11}; // notes §2
static const int kMasterBalanceAt[kZ1MfxTypes] = {11, 7, 9};

// notes §1: the types played so far
bool z1_effect_played(int slot, int type) {
    if (slot >= 5) {
        return (type >= 0) && (type < kZ1MfxTypes);
    }
    return (type >= 0) && (type < kZ1FxTypes);
}

// notes §4: a 0..99 setting as the instrument's fraction - 50 exactly a half
static double fraction(double v) {
    double a = fmin(99.0, fabs(v));

    return copysign((fabs(a - 50.0) < 1e-9) ? 0.5 : (a / 99.0), v);
}

// notes §4: the panel's tables, piece by piece
static double chorus_ms(double n) {
    return (n <= 100.0) ? (0.1 * n) : (10.0 + (n - 100.0));
}

static double lfo_hz(double n) {
    double a = fabs(n), hz;

    if (a <= 50.0) {
        hz = 0.04 * a;
    } else if (a <= 80.0) {
        hz = 2.0 + (0.1 * (a - 50.0));
    } else if (a <= 105.0) {
        hz = 5.0 + (0.2 * (a - 80.0));
    } else {
        hz = 10.0 + (a - 105.0);
    }
    return copysign(hz, n);
}

static double delay_ms(double n) {
    n = fmin(251.0, fmax(0.0, n));
    return (n <= 50.0) ? n : ((n <= 175.0) ? (50.0 + (2.0 * (n - 50.0))) : (300.0 + (5.0 * (n - 175.0))));
}

// notes §8: Low Damp, a one-pole high-pass in the loop, its corner 42 x 2^(n / 16.8) Hz; 0 is off
static double low_damp(double n) {
    return (n <= 0.0) ? 0.0 : (1.0 - exp(-2.0 * M_PI * fmin(0.45 * FX_HZ, 42.0 * pow(2.0, fmin(99.0, n) / 16.8)) / FX_HZ));
}

static double q_of(double n) {   // notes §4: the panel's Q, half of it a biquad's
    return (0.5 + (0.1 * fmin(95.0, fmax(0.0, n)))) / 2.08;
}

// notes §4: the bands' frequency tables: Low, Mid Low, Mid High, High
static double band_hz(int band, double n) {
    static const double kBase[4] = {20.0, 50.0, 200.0, 500.0};
    static const double kStep[4] = {8.0, 6.0, 8.0, 9.0};

    return kBase[band] * pow(2.0, fmin(49.0, fmax(0.0, n)) / kStep[band]);
}

// notes §3: a setting moved by its Mod Source: Intensity as a fraction of the setting's whole range
static double moved(double setting, double intensity, double source, double lo, double hi) {
    return fmin(hi, fmax(lo, setting + (fraction(intensity) * (hi - lo) * source)));
}

static tBq peaking(double hz, double q, double db) {
    double a = pow(10.0, db / 40.0), w = 2.0 * M_PI * fmin(hz, 0.45 * FX_HZ) / FX_HZ, al = sin(w) / (2.0 * q);
    double a0 = 1.0 + (al / a);

    return (tBq){
        (1.0 + (al * a)) / a0, (-2.0 * cos(w)) / a0, (1.0 - (al * a)) / a0, (-2.0 * cos(w)) / a0, (1.0 - (al / a)) / a0
    };
}

// notes §6: a first-order shelf, (s + zero) / (s + pole), by the bilinear transform
static tBq shelf1(double hz, double db, bool high) {
    double g = pow(10.0, fabs(db) / 20.0), k = 2.0 * FX_HZ, c = 2.0 * M_PI * fmin(hz, 0.45 * FX_HZ);
    double z, p, gain = 1.0;

    if (high) {
        z    = c;
        p    = c * g;
        gain = g;
    } else {
        z = c;
        p = c / g;
    }

    if (db < 0.0) {   // a cut is the boost turned upside down
        double t = z;

        z    = p;
        p    = t;
        gain = 1.0 / gain;
    }
    double a0 = k + p;

    return (tBq){
        gain * (k + z) / a0, gain * (z - k) / a0, 0.0, (p - k) / a0, 0.0
    };
}

static double run(const tBq * f, double * m, double x) {   // m: x1 x2 y1 y2
    double y = (f->b0 * x) + (f->b1 * m[0]) + (f->b2 * m[1]) - (f->a1 * m[2]) - (f->a2 * m[3]);

    m[1] = m[0];
    m[0] = x;
    m[3] = m[2];
    m[2] = y;
    return y;
}

// notes §5: Triangle or Sine, its Shape bending it towards the top or the bottom
static double lfo_wave(double phase, int sine, double shape) {
    double v = sine ? sin(2.0 * M_PI * phase) : ((phase < 0.25) ? (4.0 * phase) : ((phase < 0.75) ? (2.0 - (4.0 * phase)) : ((4.0 * phase) - 4.0)));
    double k = fraction(shape);

    if (k != 0.0) {
        double u = 0.5 * (v + 1.0);

        u = (k > 0.0) ? pow(u, 1.0 / (1.0 + (4.0 * k))) : pow(u, 1.0 - (4.0 * k));
        v = (2.0 * u) - 1.0;
    }
    return v;
}

// notes §5: Frequency and its Mod Source, or MIDI Sync's note length times Time at the host's tempo
static double lfo_rate(const double * set, const double * src, int freqAt, double tempo) {
    static const double kBeats[8] = {0.25, 1.0 / 3.0, 0.5, 2.0 / 3.0, 1.0, 4.0 / 3.0, 2.0, 4.0};

    if ((set[25] >= 0.5) && (tempo > 0.0)) {
        return (tempo / 60.0) / (kBeats[(int)set[26] & 7] * (set[27] + 1.0));
    }
    return fmax(0.0, lfo_hz(set[freqAt]) + (lfo_hz(set[freqAt + 2]) * src[freqAt + 1]));
}

static double tap(const float * line, uint32_t write, uint32_t mask, double delay) {
    double   d = fmin((double)mask - 2.0, fmax(1.0, delay));
    uint32_t i = (uint32_t)d;
    double   f = d - i;
    double   a = line[(write - i) & mask], b = line[(write - i - 1) & mask];

    return a + ((b - a) * f);
}

static void phase_out(int phase, double w, double * l, double * r) {   // notes §5: Output Phase +, - or +-
    *l = (phase == 1) ? -w : w;
    *r = (phase >= 1) ? -w : w;
}

// notes §5: the Chorus's Depth, the LFO's whole swing in ms: 0.564 x 2^(depth / 20.7), 0 is none
static double chorus_swing_ms(double depth) {
    return (depth <= 0.0) ? 0.0 : 0.564 * pow(2.0, depth / 20.7);
}

// notes §5: Chorus, Flanger: one line each side, read at the base delay plus the LFO's swing
static void modulated(tZ1EffectState * st, int type, const double * set, const double * src, double tempo, const tBq * f, double * l, double * r) {
    bool   flanger = type == kZ1FxFlanger;
    double hz      = lfo_rate(set, src, flanger ? 3 : 2, tempo);
    double depth   = flanger ? 99.0 * fraction(set[7]) : moved(set[6], set[8], src[7], 0.0, 99.0);
    double base    = (chorus_ms(set[0]) * FX_HZ / 1000.0) + (flanger ? 2.0 : 1.0);   // notes §5: the Z1's own latency
    double swing   = (flanger ? MOD_SWING_MS * depth / 99.0 : chorus_swing_ms(depth)) * FX_HZ / 1000.0;
    double fb      = flanger ? fraction(set[8]) : 0.0;
    double damp    = flanger ? fraction(set[9]) : 0.0;
    double trim    = flanger ? 1.0 : fraction(set[9]);
    int    phase   = (int)set[flanger ? 10 : 12];
    double v       = lfo_wave(st->phase, (int)set[1], flanger ? set[2] : 0.0);
    double d       = base + (swing * 0.5 * (1.0 + v));
    double mono    = 0.5 * (*l + *r);   // notes §21: the Chorus hears both sides as one
    double in[2] = {flanger ? *l : mono, flanger ? *r : mono}, out[2];

    st->phase = fmod(st->phase + (hz / FX_HZ), 1.0);

    for (int c = 0; c < 2; c++) {
        double x = in[c] * trim;

        if (!flanger) {
            x = run(&f[1], st->eq[c][1], run(&f[0], st->eq[c][0], x));
        }
        double y = tap(st->modLine[c], st->modWrite, Z1_EFFECT_MOD_LINE - 1, d);

        st->mod[c][0]                                           = ((1.0 - damp) * y) + (damp * st->mod[c][0]);
        st->modLine[c][st->modWrite & (Z1_EFFECT_MOD_LINE - 1)] = (float)(x + (fb * st->mod[c][0]));
        out[c]                                                  = y;
    }

    st->modWrite++;

    double a, b;

    phase_out(phase, out[0], &a, &b);
    *l        = a;
    phase_out(phase, out[1], &a, &b);
    *r        = b;
}

// notes §6: Phaser: allpass stages swept about Manual, Resonance feeding the last back to the first
#define PHASER_STAGES    (4)

static void phaser(tZ1EffectState * st, const double * set, const double * src, double tempo, double * l, double * r) {
    double hz    = lfo_rate(set, src, 2, tempo);
    double v     = lfo_wave(st->phase, (int)set[0], set[1]);
    double swing = 0.28 * (pow(2.0, fmax(0.0, set[7]) / 40.0) - 1.0);                          // notes §6: the LFO's reach, faster than Depth
    double a     = fmin(0.95, fmax(PHASER_LOW, (-set[6] / 99.0) + (0.5 * swing * (v + 1.0)))); // -Manual / 99, the LFO only upwards
    double fb    = fmin(0.998, fmax(-0.998, 1.04 * fraction(set[8])));                         // notes §6: the loop just short of ringing at 99
    double damp  = fraction(set[9]);
    double in[2] = {*l, *r}, out[2];

    st->phase = fmod(st->phase + (hz / FX_HZ), 1.0);

    for (int c = 0; c < 2; c++) {
        double x = in[c] + (fb * st->mod[c][1]);

        for (int k = 0; k < PHASER_STAGES; k++) {   // first-order allpasses, one memory each in eq[c]
            double * m = &st->eq[c][k / 4][k % 4];
            double   y = (a * x) + *m;

            *m = x - (a * y);
            x  = y;
        }

        st->mod[c][1] = ((1.0 - damp) * x) + (damp * st->mod[c][1]);
        out[c]        = x;
    }

    double p, q;

    phase_out((int)set[10], out[0], &p, &q);
    *l        = p;
    phase_out((int)set[10], out[1], &p, &q);
    *r        = q;
}

// notes §7: Ensemble: three taps a side, their LFOs a third of a cycle apart, Shimmer a faster wobble on top
// notes §7: Depth's swing in ms, three straight runs
static double ensemble_swing_ms(double depth) {
    return (0.0442 * fmin(depth, 40.0)) + (0.0895 * fmin(fmax(depth - 40.0, 0.0), 40.0)) + (0.363 * fmax(depth - 80.0, 0.0));
}

static double triangle(double phase) {
    double p = 2.0 * (phase - floor(phase));

    return (p < 1.0) ? p : (2.0 - p);
}

// notes §7: three taps a quarter of a triangle apart, the middle one on both sides
static void ensemble(tZ1EffectState * st, const double * set, const double * src, double * l, double * r) {
    double speed = moved(set[0], set[2], src[1], 0.0, 99.0);
    double depth = moved(set[4], set[6], src[5], 0.0, 99.0);
    double hz    = ENS_HZ_STEP * (speed + 1.0);
    double swing = ensemble_swing_ms(depth) * FX_HZ / 1000.0;
    double sh    = ENS_SHIM_SHARE * swing * fraction(set[3]);
    double base  = ENS_FLOOR;
    double x = 0.5 * (*l + *r), y[3];

    st->phase                                               = fmod(st->phase + (hz / FX_HZ), 1.0);
    st->phase2                                              = fmod(st->phase2 + ((hz * ENS_SHIM_RATE) / FX_HZ), 1.0);
    st->modLine[0][st->modWrite & (Z1_EFFECT_MOD_LINE - 1)] = (float)x;

    for (int k = 0; k < 3; k++) {
        double d = base + (swing * triangle(st->phase + (0.25 * k))) + (sh * (1.0 + sin(2.0 * M_PI * (st->phase2 + (0.25 * k)))));

        y[k] = ENS_TAP_LEVEL * tap(st->modLine[0], st->modWrite, Z1_EFFECT_MOD_LINE - 1, d);
    }

    st->modWrite++;
    *l                                                      = y[0] + y[1];
    *r                                                      = y[1] + y[2];
}

// notes §8: Delay: one line a side, Low and High Damp inside the loop
static void delay1(tZ1EffectState * st, const double * set, const double * src, double * l, double * r) {
    double d     = fmax(1.0, delay_ms(set[2]) * FX_HZ / 1000.0);
    double fb    = moved(set[3], set[5], src[4], -99.0, 99.0);
    double input = moved(99.0, set[1], src[0], 0.0, 99.0) / 99.0;
    double lo = low_damp(set[6]), hi = fraction(set[7]);
    double in[2] = {*l, *r};

    for (int c = 0; c < 2; c++) {
        double y = tap(st->line[c], st->write, Z1_EFFECT_LINE - 1, d);

        st->high[c]                                   = ((1.0 - hi) * y) + (hi * st->high[c]);
        st->low[c]                                    = ((1.0 - lo) * st->low[c]) + (lo * st->high[c]);
        y                                             = st->high[c] - st->low[c];
        st->line[c][st->write & (Z1_EFFECT_LINE - 1)] = (float)((in[c] * input) + (fraction(fb) * y));
        in[c]                                         = y;
    }

    st->write++;
    *l = in[0];
    *r = in[1];
}

// notes §8: Multitap: Tap 1 and Tap 2, Tap 2 feeding back; Spread places them across the sides
static void multitap(tZ1EffectState * st, const double * set, const double * src, double * l, double * r) {
    double   d1 = fmax(1.0, delay_ms(set[3]) * FX_HZ / 1000.0), d2 = fmax(1.0, delay_ms(set[5]) * FX_HZ / 1000.0);
    double   lvl1     = fraction(set[4]);
    double   fb       = fraction(moved(set[6], set[8], src[7], -99.0, 99.0));
    double   input    = moved(99.0, set[2], src[1], 0.0, 99.0) / 99.0;
    double   spread   = fraction(moved(set[11], set[13], src[12], -99.0, 99.0));
    double   hi = fraction(set[10]), lo = low_damp(set[9]);
    double   x        = 0.5 * (*l + *r) * input;
    int      type     = (int)set[0];
    uint32_t mask     = Z1_EFFECT_LINE - 1;
    double   t1[2], t2[2];

    for (int c = 0; c < 2; c++) {   // notes §8: line 1 only feeds line 0 again in Pan1, the ping-pong
        t1[c]       = tap(st->line[c], st->write, mask, d1);
        t2[c]       = tap(st->line[c], st->write, mask, d2);
        st->high[c] = ((1.0 - hi) * t2[c]) + (hi * st->high[c]);
        st->low[c]  = ((1.0 - lo) * st->low[c]) + (lo * st->high[c]);
        t2[c]       = st->high[c] - st->low[c];
    }

    bool     pingPong = type == 3;
    double   norm     = sqrt(2.0 * (1.0 + (spread * spread))); // notes §8: Spread pans each tap linearly, at constant power
    double   near = (1.0 + spread) / norm, far = (1.0 - spread) / norm;

    st->line[0][st->write & mask] = (float)(x + (fb * t2[pingPong ? 1 : 0]));
    st->line[1][st->write & mask] = (float)(pingPong ? (fb * t2[0]) : 0.0);
    st->write++;

    if (pingPong) {   // notes §8: each pass of both taps on the other side, the first on the right
        double a = (lvl1 * t1[0]) + t2[0], b = (lvl1 * t1[1]) + t2[1];

        *r = (near * a) + (far * b);
        *l = (near * b) + (far * a);
    } else if (type == 4) {   // Pan2: Tap 1 right, Tap 2 left at Spread +99
        *r = (near * lvl1 * t1[0]) + (far * t2[0]);
        *l = (near * t2[0]) + (far * lvl1 * t1[0]);
    } else {   // Normal, Cross1, Cross2: both taps on both sides
        *l = (lvl1 * t1[0]) + t2[0];
        *r = *l;
    }
}

// notes §22: y = x - x[n-1] + (1 - 2^-11) y[n-1], a corner of 3.7 Hz at 48 kHz
static double dc_block(tZ1Effect * e, int c, double x) {
    e->dcOut[c] = (x - e->dcIn[c]) + (DC_POLE * e->dcOut[c]);
    e->dcIn[c]  = x;
    return e->dcOut[c];
}

// notes §9: Stereo Delay: a line each side, Cross feeding each into the other
static void stereo_delay(tZ1EffectState * st, const double * set, const double * src, double * l, double * r) {
    double d[2]  = {fmax(1.0, delay_ms(set[3]) * FX_HZ / 1000.0), fmax(1.0, delay_ms(set[4]) * FX_HZ / 1000.0)};
    double fb[2] = {fraction(moved(set[5], set[8], src[7], -99.0, 99.0)), fraction(moved(set[6], set[8], src[7], -99.0, 99.0))};
    double input = moved(99.0, set[2], src[1], 0.0, 99.0) / 99.0;
    double hi = fraction(set[10]), lo = low_damp(set[9]);
    double in[2] = {*l * input, *r * input}, y[2];

    for (int c = 0; c < 2; c++) {
        y[c]        = tap(st->line[c], st->write, Z1_EFFECT_LINE - 1, d[c]);
        st->high[c] = ((1.0 - hi) * y[c]) + (hi * st->high[c]);
        st->low[c]  = ((1.0 - lo) * st->low[c]) + (lo * st->high[c]);
        y[c]        = st->high[c] - st->low[c];
    }

    for (int c = 0; c < 2; c++) {
        double back = (set[0] >= 0.5) ? y[1 - c] : y[c];

        st->line[c][st->write & (Z1_EFFECT_LINE - 1)] = (float)(in[c] + (fb[c] * back));
    }

    st->write++;
    *l = y[0];
    *r = y[1];
}

// notes §10: Over Drive: low cut, drive, a soft (Over Drive) or hard (Distortion) clip, four bands of EQ, level
static double overdrive(tZ1EffectState * st, int c, const double * set, const tBq * f, double x) {
    double hp    = 20.0 * pow(2.0, fraction(set[3]) * 3.0);   // notes §10: Low Cut 99 at 160 Hz
    double k     = exp(-2.0 * M_PI * hp / FX_HZ);
    bool   dist  = set[0] >= 0.5;
    double drive = OD_GAIN * set[1] * (dist ? 5.0 : 1.0);   // notes §10: linear in Drive, 0 is silence
    double y;

    st->hold[c] = (set[3] > 0.0) ? ((k * st->hold[c]) + ((1.0 - k) * x)) : 0.0;   // notes §10: Low Cut 0 is none
    x           = (x - st->hold[c]) * drive;
    y           = dist ? fmin(OD_CLIP, fmax(-OD_CLIP, x)) : (OD_CLIP * tanh(x / OD_CLIP));

    for (int b = 0; b < 4; b++) {
        y = run(&f[b], st->eq[c][b], y);
    }

    return y * 2.0 * fraction(set[2]);
}

// notes §11: Sensitivity's gain below the threshold, through the Z1's own points: 1, 30, 60 and 99
static double comp_db(double n) {
    static const double kAt[4] = {1.0, 30.0, 60.0, 99.0}, kDb[4] = {6.3, 10.2, 11.8, 17.4};
    int                 k = (n < kAt[1]) ? 0 : (n < kAt[2]) ? 1 : 2;

    n = fmin(99.0, fmax(1.0, n));
    return kDb[k] + ((kDb[k + 1] - kDb[k]) * (n - kAt[k]) / (kAt[k + 1] - kAt[k]));
}

// notes §11: Compressor: Sensitivity's gain into a follower that holds the level, Attack its speed
static double compressor(tZ1EffectState * st, int c, const double * set, const tBq * f, double x) {
    double sens = pow(10.0, comp_db(set[0]) / 20.0);
    double att  = exp(-1.0 / (FX_HZ * (0.0005 + (0.05 * fraction(set[1])))));
    double rel  = exp(-1.0 / (FX_HZ * 0.2));
    double a, gain;

    double up   = exp(-1.0 / (FX_HZ * 0.0001 * pow(100.0, fraction(set[1]))));   // notes §11: the onset's catch-up, 0.1-10 ms
    double down = exp(-1.0 / (FX_HZ * 0.03)), back = exp(-1.0 / (FX_HZ * 0.6));
    double peak, lag;

    x          = run(&f[1], st->eq[c][1], run(&f[0], st->eq[c][0], x * fraction(set[2])));
    a          = fabs(x * sens);
    st->env[c] = (a > st->env[c]) ? ((att * st->env[c]) + ((1.0 - att) * a)) : ((rel * st->env[c]) + ((1.0 - rel) * a));
    gain       = sens / fmax(1.0, st->env[c]);
    peak       = st->mod[c][0] = fmax(a, st->mod[c][0] * down);                                                // the level, held through a period
    lag        = st->mod[c][1] = (peak > st->mod[c][1]) ? ((up * st->mod[c][1]) + ((1.0 - up) * peak)) : fmax(peak, back * st->mod[c][1]);
    gain      *= pow(10.0, fmax(0.0, fmin(COMP_ONSET_DB, 10.0 * log10((peak + 1e-9) / (lag + 1e-9)))) / 20.0); // notes §11
    return x * gain * fraction(set[5]) * 2.0;
}

// notes §12: Decimator: an optional lowpass, a sample held at the rate, the resolution, High Damp, Level
static double decimator(tZ1EffectState * st, int c, const double * set, const double * src, double x) {
    double rate = fmax(1000.0, 200.0 * moved(set[1], set[3], src[2], 5.0, 120.0));
    double bits = fmin(24.0, fmax(4.0, set[4]));
    double step = DECI_FULL / pow(2.0, bits - 1.0);   // notes §12: a mid-riser on the Z1's own full scale
    double damp = fraction(set[5]);

    if (set[0] >= 0.5) {   // notes §12: Pre LPF, one pole at 0.17 x the held rate
        double k = exp(-2.0 * M_PI * 0.17 * rate / FX_HZ);

        st->mod[c][2] = (k * st->mod[c][2]) + ((1.0 - k) * x);
        x             = st->mod[c][2];
    }
    st->mod[c][3] += rate / FX_HZ;

    if (st->mod[c][3] >= 1.0) {
        st->mod[c][3] -= floor(st->mod[c][3]);
        st->hold[c]    = (floor(x / step) + 0.5) * step;
    }
    st->mod[c][0]  = ((1.0 - damp) * st->hold[c]) + (damp * st->mod[c][0]);
    return st->mod[c][0] * fraction(set[6]);
}

// notes §13: Exciter: the highs, emphasised about the Emphatic Point, blended back in
static double exciter(tZ1EffectState * st, int c, const double * set, const double * src, const tBq * f, double x) {
    double   blend = 2.0 * fraction(moved(set[0], set[2], src[1], -99.0, 99.0));
    double   h     = 1.0 + (14.0 * moved(set[3], set[5], src[4], 0.0, 99.0) / 99.0);   // notes §13: the taps' spacing, in samples
    uint32_t mask  = Z1_EFFECT_MOD_LINE - 1;
    double   y     = run(&f[1], st->eq[c][1], run(&f[0], st->eq[c][0], x * fraction(set[6])));
    double   mid, far;

    st->modLine[c][st->modWrite & mask] = (float)y;
    mid                                 = tap(st->modLine[c], st->modWrite + 1, mask, h + 1.0);
    far                                 = tap(st->modLine[c], st->modWrite + 1, mask, (2.0 * h) + 1.0);

    if (c == 1) {
        st->modWrite++;
    }
    return mid + (blend * (mid - (0.5 * (y + far))));
}

// notes §14: 4 Band PEQ: Trim, then Low, Mid Low, Mid High and High, the outer two peaking or shelving
static double peq(tZ1EffectState * st, int c, const double * set, const tBq * f, double x) {
    double y = x * fraction(set[0]);

    for (int b = 0; b < 4; b++) {
        y = run(&f[b], st->eq[c][b], y);
    }

    return y;
}

// the block's filters, each type's own: designed once a block rather than once a sample
static void design(int type, const double * set, const double * src, tBq f[4]) {
    static const tBq kFlat = {1.0, 0.0, 0.0, 0.0, 0.0};

    for (int b = 0; b < 4; b++) {
        f[b] = kFlat;
    }

    switch (type) {
        case kZ1FxChorus:   // notes §4: the pre-EQ
            f[0] = shelf1(PRE_LOW_HZ, set[10] / 2.0, false);
            f[1] = shelf1(PRE_HIGH_HZ, set[11] / 2.0, true);
            break;
        case kZ1FxCompressor:
            f[0] = shelf1(PRE_LOW_HZ, set[3] / 2.0, false);
            f[1] = shelf1(PRE_HIGH_HZ, set[4] / 2.0, true);
            break;
        case kZ1FxExciter:   // notes §13: the emphasis about the Emphatic Point
            f[0] = shelf1(PRE_LOW_HZ, set[7] / 2.0, false);
            f[1] = shelf1(PRE_HIGH_HZ, set[8] / 2.0, true);
            break;
        case kZ1FxOverDrive:   // notes §10: four peaking bands after the clip

            for (int b = 0; b < 4; b++) {
                static const int kAt[4] = {4, 7, 10, 13};

                f[b] = peaking(band_hz(b, set[kAt[b]]), q_of(set[kAt[b] + 1]), set[kAt[b] + 2] / 2.0);
            }

            break;
        case kZ1FxPeq:   // notes §14: the outer bands peaking or shelving; Mid Low's gain has a Mod Source, Intensity in dB

            for (int b = 0; b < 4; b++) {
                static const int kAt[4] = {2, 5, 10, 14};
                double           g      = set[kAt[b] + 2] / 2.0;

                if (b == 1) {
                    g = fmin(18.0, fmax(-18.0, g + ((set[9] / 2.0) * src[8])));
                }

                if (((b == 0) && (set[1] >= 0.5)) || ((b == 3) && (set[13] >= 0.5))) {
                    double span = pow(10.0, fabs(g) / 20.0);   // notes §14: first order, its slope on the far side of the corner

                    f[b] = shelf1(band_hz(b, set[kAt[b]]) * ((b == 3) ? 1.0 / span : span), g, b == 3);
                } else {
                    f[b] = peaking(band_hz(b, set[kAt[b]]), q_of(set[kAt[b] + 1]), g);
                }
            }

            break;
        default:
            break;
    }
}

// notes §15: Wah: a resonant filter swept between Bottom and Top by its source or the input's envelope
static double wah(tZ1EffectState * st, int c, const double * set, const double * src, double x) {
    double   sweep;

    if (set[2] >= 0.5) {
        sweep = fmin(1.0, fmax(0.0, fabs(src[3])));
    } else {
        double a       = fabs(x) * WAH_GAIN * fraction(set[5]);
        double release = WAH_RELEASE * pow(2.0, -fmin(99.0, fmax(0.0, set[4])) / 30.0);   // notes §15: Response speeds it up
        double k       = exp(-1.0 / (FX_HZ * ((a > st->env[c]) ? (WAH_ATTACK * release) : release)));

        st->env[c] = (k * st->env[c]) + ((1.0 - k) * a);
        sweep      = pow(fmin(1.0, st->env[c]), pow(2.0, (set[6] >= 0.0) ? (-0.45 * set[6] / 99.0) : (-0.91 * set[6] / 99.0)));   // notes §15: Shape bends the curve
    }
    st->smooth[c] += (sweep - st->smooth[c]) * SMOOTH;

    double   fc     = fmax(20.0, 77.7 * (set[0] + ((set[1] - set[0]) * st->smooth[c]))); // notes §15: linear in hertz
    double   q      = 2.2 * pow(2.0, (set[7] - 50.0) / 12.4);
    double   floor_ = 0.9 - (0.004 * set[7]);                                            // the sound under the peak
    double   g = tan(M_PI * fmin(fc, 0.45 * FX_HZ) / FX_HZ), k = 1.0 / q;                // a trapezoidal state-variable filter
    double   a1 = 1.0 / (1.0 + (g * (g + k))), a2 = g * a1, a3 = g * a2;
    double * m      = st->mod[c];
    double   v3 = x - m[1], band = (a1 * m[0]) + (a2 * v3), low = m[1] + (a2 * m[0]) + (a3 * v3);

    m[0]           = (2.0 * band) - m[0];
    m[1]           = (2.0 * low) - m[1];

    if (set[8] >= 0.5) {   // notes §15: LPF keeps some of the sound and of the band too
        return (0.41 * floor_ * x) + (0.39 * low) + (0.59 * band);
    }
    return (floor_ * x) + (0.7 * band);
}

// notes §20: Talking Modulator: five formants a vowel, the control moving between Bottom, Center and Top
static void talking(tZ1EffectState * st, const double * set, const double * src, double * l, double * r) {
    static const double kFormantHz[5][5]   = {
        {711.0, 1184.0, 2690.0, 3888.0, 5054.0}, // A
        {223.0, 2540.0, 3314.0, 4311.0, 4807.0}, // I
        {238.0,  627.0, 2591.0, 4195.0, 4607.0}, // U
        {443.0, 2166.0, 3081.0, 3765.0, 4771.0}, // E
        {471.0,  797.0, 2154.0, 3299.0, 3987.0}, // O
    };
    static const double kFormantGain[5][5] = {   // at Resonance 50
        {2.14, 2.28, 3.90, 4.37, 3.65},
        {0.75, 6.57, 2.69, 5.96, 2.33},
        {0.90, 1.21, 3.72, 4.65, 3.44},
        {1.33, 4.59, 4.54, 3.69, 3.50},
        {1.37, 1.66, 2.92, 3.63, 3.05},
    };
    double              control            = (set[0] >= 0.5) ? 99.0 * fmin(1.0, fabs(src[2])) : set[1];
    int                 from, to;
    double              at;

    st->smooth[0] += (control - st->smooth[0]) * SMOOTH;

    if (st->smooth[0] < 49.5) {
        from = (int)set[5];
        to   = (int)set[4];
        at   = st->smooth[0] / 49.5;
    } else {
        from = (int)set[4];
        to   = (int)set[3];
        at   = (st->smooth[0] - 49.5) / 49.5;
    }
    from           = (from < 0) ? 0 : ((from > 4) ? 4 : from);
    to             = (to < 0) ? 0 : ((to > 4) ? 4 : to);

    double              shift              = pow(2.0, set[6] / 190.0);
    double              band               = 190.0 * pow(2.0, -(set[7] - 50.0) / 8.44); // notes §20: one bandwidth for every formant, in Hz
    double              x = 0.5 * (*l + *r), y = 0.0;

    for (int k = 0; k < 5; k++) {
        double   hz = shift * (kFormantHz[from][k] + (at * (kFormantHz[to][k] - kFormantHz[from][k])));
        double   g  = kFormantGain[from][k] + (at * (kFormantGain[to][k] - kFormantGain[from][k]));
        double   w = 2.0 * M_PI * fmin(hz, 0.45 * FX_HZ) / FX_HZ, al = sin(w) * band / (2.0 * hz), a0 = 1.0 + al;
        tBq      f  = {al / a0, 0.0, -al / a0, -2.0 * cos(w) / a0, (1.0 - al) / a0};
        double * m  = (k < 4) ? st->eq[0][k] : st->eq[1][0];

        y += g * (190.0 / band) * run(&f, m, x);   // a resonator: the narrower, the taller
    }

    *l             = y;
    *r             = y;
}

// notes §16: Rotary Speaker: a horn and a rotor, each moving towards its speed, their pitch and level swung
static void rotary(tZ1EffectState * st, int type, const double * set, const double * src, double * l, double * r) {
    bool   small = type == kZ1FxSmallRotary;
    bool   fast  = (set[0] >= 0.5) != (fabs(src[1]) >= 0.5);
    bool   stop  = !small && ((set[2] >= 0.5) != (fabs(src[3]) >= 0.5));
    double hornT = stop ? 0.0 : (fast ? 6.45 : 0.64) * (0.9 + (0.2 * fraction(set[small ? 3 : 7])));   // notes §16: the Z1's at Rate 50
    double rotT  = small ? 0.0 : (stop ? 0.0 : (fast ? 6.45 : 0.64) * (0.9 + (0.2 * fraction(set[5]))));
    double hAcc  = 1.0 / (FX_HZ * (0.3 + (2.0 * fraction(set[small ? 2 : 6]))));
    double rAcc  = 1.0 / (FX_HZ * (0.6 + (4.0 * fraction(set[4]))));
    double mic   = 0.2 + (0.8 * (1.0 - fraction(set[small ? 4 : 8])));
    double bal   = fraction(set[small ? 5 : 10]);
    double sp    = small ? 1.0 : fraction(set[9]);
    double x     = 0.5 * (*l + *r);
    double k     = exp(-2.0 * M_PI * 800.0 / FX_HZ);

    st->smooth[0]                                          += (hornT - st->smooth[0]) * hAcc * 10.0;
    st->smooth[1]                                          += (rotT - st->smooth[1]) * rAcc * 10.0;
    st->phase                                               = fmod(st->phase + (st->smooth[0] / FX_HZ), 1.0);
    st->phase2                                              = fmod(st->phase2 + (st->smooth[1] / FX_HZ), 1.0);
    st->mod[0][0]                                           = (k * st->mod[0][0]) + ((1.0 - k) * x); // the rotor's lows; the horn has the rest
    st->modLine[0][st->modWrite & (Z1_EFFECT_MOD_LINE - 1)] = (float)(x - st->mod[0][0]);
    st->modLine[1][st->modWrite & (Z1_EFFECT_MOD_LINE - 1)] = (float)st->mod[0][0];

    double out[2];

    for (int c = 0; c < 2; c++) {
        double side = (c == 0) ? -1.0 : 1.0, apart = side * sp * 0.5 * M_PI;   // notes §16: Mic Spread sets the mics' angle apart
        double hp = sin((2.0 * M_PI * st->phase) + apart), rp = sin((2.0 * M_PI * st->phase2) + apart);
        double horn = tap(st->modLine[0], st->modWrite, Z1_EFFECT_MOD_LINE - 1, 48.0 + ((24.0 * mic * hp) + (24.0 * mic)));
        double rot  = tap(st->modLine[1], st->modWrite, Z1_EFFECT_MOD_LINE - 1, 48.0 + ((12.0 * mic * rp) + (12.0 * mic)));

        horn  *= 1.0 + (0.7 * mic * hp);
        rot   *= 1.0 + (0.3 * mic * rp);
        out[c] = (2.0 * bal * horn) + (2.0 * (1.0 - bal) * rot);
    }

    st->modWrite++;
    *l                                                      = out[0];
    *r                                                      = out[1];
}

static void state_for(tZ1EffectState * st, int type) {
    if (st->type != type) {
        memset(st, 0, sizeof(*st));
        st->type = type;
    }
}

// notes §2: one insert, in place, its balance an equal-power crossfade
static void insert(tZ1EffectState * st, int type, const double * set, const double * src, double tempo, float * L, float * R, uint32_t n) {
    double b = moved(set[kBalanceAt[type]], set[kBalanceAt[type] + 2], src[kBalanceAt[type] + 1], 0.0, 100.0) / 100.0;
    tBq    f[4];

    state_for(st, type);
    design(type, set, src, f);

    for (uint32_t i = 0; i < n; i++) {
        st->smooth[3] += (b - st->smooth[3]) * SMOOTH;

        double l = L[i], r = R[i], bal = st->smooth[3];

        switch (type) {
            case kZ1FxChorus:
            case kZ1FxFlanger:
                modulated(st, type, set, src, tempo, f, &l, &r);
                break;
            case kZ1FxPhaser:
                phaser(st, set, src, tempo, &l, &r);
                break;
            case kZ1FxEnsemble:
                ensemble(st, set, src, &l, &r);
                break;
            case kZ1FxDelay:
                delay1(st, set, src, &l, &r);
                break;
            case kZ1FxMultitap:
                multitap(st, set, src, &l, &r);
                break;
            case kZ1FxRotary:
            case kZ1FxSmallRotary:
                rotary(st, type, set, src, &l, &r);
                break;
            case kZ1FxOverDrive:
                l = overdrive(st, 0, set, f, l);
                r = overdrive(st, 1, set, f, r);
                break;
            case kZ1FxCompressor:
                l = compressor(st, 0, set, f, l);
                r = compressor(st, 1, set, f, r);
                break;
            case kZ1FxDecimator:
                l = decimator(st, 0, set, src, l);
                r = decimator(st, 1, set, src, r);
                break;
            case kZ1FxExciter:
                l = exciter(st, 0, set, src, f, l);
                r = exciter(st, 1, set, src, f, r);
                break;
            case kZ1FxPeq:
                l = peq(st, 0, set, f, l);
                r = peq(st, 1, set, f, r);
                break;
            case kZ1FxWah:
                l = wah(st, 0, set, src, l);
                r = wah(st, 1, set, src, r);
                break;
            case kZ1FxTalking:
                talking(st, set, src, &l, &r);
                break;
            default:
                break;
        }
        double dry = cos(0.5 * M_PI * bal), wet = sin(0.5 * M_PI * bal);   // notes §2: an equal-power crossfade

        L[i] = (float)((dry * L[i]) + (wet * l));
        R[i] = (float)((dry * R[i]) + (wet * r));
    }
}

// notes §9: the Room's early reflections, two clusters a side 28 ms apart, the right 3 ms behind
static void early(tZ1EffectState * st, double preMs, const float * inL, const float * inR, float * outL, float * outR, uint32_t n) {
    static const double kAtMs[2][2] = {{0.0, 28.0}, {3.0, 31.0}};
    static const double kGain[2][2] = {{0.61, 0.27}, {0.87, 0.47}};   // one tap a cluster, times ER_TAP

    for (uint32_t i = 0; i < n; i++) {
        double y[2] = {0.0, 0.0};

        st->line[0][st->write & (Z1_EFFECT_LINE - 1)] = inL[i];
        st->line[1][st->write & (Z1_EFFECT_LINE - 1)] = inR[i];

        for (int c = 0; c < 2; c++) {
            for (int k = 0; k < 2; k++) {
                y[c] += ER_TAP * kGain[c][k] * tap(st->line[c], st->write, Z1_EFFECT_LINE - 1, (preMs + kAtMs[c][k]) * FX_HZ / 1000.0);
            }
        }

        st->write++;
        outL[i]                                       = (float)y[0];
        outR[i]                                       = (float)y[1];
    }
}

// notes §9: the Room: eight lines 4.4-17 ms, a Hadamard mix, each line's gain from Reverb Time and a High Damp low-pass
static void room(tZ1Room * r, const double * set, const float * inL, const float * inR, float * outL, float * outR, uint32_t n) {
    static const int kLength[8] = {211, 293, 379, 457, 541, 631, 727, 829};
    static const int kIn[8]     = {1, -1, 1, 1, -1, 1, -1, -1};
    double           time       = fmin(30.0, fmax(1.0, set[0])) / 10.0;
    double           rt         = 1.0 / ((1.0 / (0.98 * time)) + (ROOM_LOSS * sqrt(fraction(set[3]))));   // notes §9
    double           damp       = ROOM_DAMP * pow(fraction(set[3]), 1.4);
    double           inDamp     = ROOM_IN_DAMP * fraction(set[3]);
    double           size       = fmax(0.4, rt);
    double           out        = ROOM_OUT * pow(0.5 / size, 0.25) * (1.0 + (0.1 / (size * size))); // notes §9: the Z1's level hardly moves with Time
    double           g[8];

    for (int k = 0; k < 8; k++) {
        g[k] = pow(10.0, -3.0 * kLength[k] / (rt * FX_HZ));
    }

    for (uint32_t i = 0; i < n; i++) {
        double x, y[8], m[8];

        r->in = ((1.0 - inDamp) * 0.5 * (inL[i] + inR[i])) + (inDamp * r->in);   // notes §9: High Damp on the way in as well
        x     = r->in;

        for (int k = 0; k < 8; k++) {
            r->damp[k] = ((1.0 - damp) * r->line[k][(r->write - (uint32_t)kLength[k]) & 1023u]) + (damp * r->damp[k]);
            y[k]       = g[k] * r->damp[k];
            m[k]       = y[k];
        }

        for (int h = 1; h < 8; h *= 2) {   // the Hadamard mix, its rows orthogonal
            for (int k = 0; k < 8; k += 2 * h) {
                for (int j = k; j < k + h; j++) {
                    double a = m[j], b = m[j + h];

                    m[j]     = a + b;
                    m[j + h] = a - b;
                }
            }
        }

        for (int k = 0; k < 8; k++) {
            r->line[k][r->write & 1023u] = (float)((m[k] / sqrt(8.0)) + (kIn[k] * x));
        }

        r->write++;
        outL[i] = (float)(out * (y[0] - y[1] + y[2] - y[3] + y[4] - y[5] + y[6] - y[7]));
        outR[i] = (float)(out * (y[0] + y[1] - y[2] - y[3] + y[4] + y[5] - y[6] - y[7]));
    }
}

// notes §9: the Master Effect; its balance an equal-power crossfade between the sound and the effect
static void master(tZ1Effect * e, const tZ1EffectSound * s, float * L, float * R, uint32_t n) {
    int              type = s->type[2];
    const double *   set = s->setting[2], * src = s->source[2];
    tZ1EffectState * st   = &e->master;
    double           b    = moved(set[kMasterBalanceAt[type]], set[kMasterBalanceAt[type] + 2], src[kMasterBalanceAt[type] + 1], 0.0, 100.0) / 100.0;
    float            wl[BLOCK], wr[BLOCK];

    if (st->type != type) {
        state_for(st, type);
        z1_fx_hall_reset(&e->hall);
        memset(e->hallTop, 0, sizeof(e->hallTop));
        memset(&e->room, 0, sizeof(e->room));
    }

    for (uint32_t i = 0; i < n; i++) {
        wl[i] = L[i];
        wr[i] = R[i];
    }

    if (type == kZ1MfxStereoDelay) {
        for (uint32_t i = 0; i < n; i++) {
            double l = wl[i], r = wr[i];

            stereo_delay(st, set, src, &l, &r);
            wl[i] = (float)l;
            wr[i] = (float)r;
        }
    } else {   // notes §9: the Hall through the program effects' reverb, the Room through its own network
        int      pre  = (type == kZ1MfxHall) ? 4 : 6;
        tBq      lo = shelf1(PRE_LOW_HZ, set[pre + 1] / 2.0, false), hi = shelf1(PRE_HIGH_HZ, set[pre + 2] / 2.0, true);
        double   trim = fraction(set[pre]);

        for (uint32_t i = 0; i < n; i++) {
            wl[i] = (float)run(&hi, st->eq[0][1], run(&lo, st->eq[0][0], trim * wl[i]));
            wr[i] = (float)run(&hi, st->eq[1][1], run(&lo, st->eq[1][0], trim * wr[i]));
        }

        float    el[BLOCK], er[BLOCK];

        if (type == kZ1MfxRoom) {
            early(st, 0.0, wl, wr, el, er, n);   // notes §9: the Z1's early reflections do not wait for Pre Delay
        }
        uint32_t mask = Z1_EFFECT_MOD_LINE - 1;
        uint32_t lag  = (uint32_t)fmax(0.0, (48.0 * floor(fmin(200.0, fmax(0.0, set[1])))) - 48.0);   // the program adds the last 1 ms
        double   thru = fraction(set[2]);

        for (uint32_t i = 0; i < n; i++) {   // notes §9: Pre Delay here, so Thru can feed the reverb past it
            st->modLine[0][st->modWrite & mask] = wl[i];
            st->modLine[1][st->modWrite & mask] = wr[i];
            wl[i]                               = (float)(st->modLine[0][(st->modWrite - lag) & mask] + (thru * wl[i]));
            wr[i]                               = (float)(st->modLine[1][(st->modWrite - lag) & mask] + (thru * wr[i]));
            st->modWrite++;
        }

        if (type == kZ1MfxRoom) {
            room(&e->room, set, wl, wr, wl, wr, n);
        } else {
            z1_fx_hall_process(&e->hall, set[0], 0.0, HALL_DAMP * set[3], wl, wr, wl, wr, n);

            double keep = HALL_TOP + (HALL_TOP_DAMP * fraction(set[3]) * fraction(set[3]));

            for (uint32_t i = 0; i < n; i++) {
                e->hallTop[0] += (1.0 - keep) * (wl[i] - e->hallTop[0]);
                e->hallTop[1] += (1.0 - keep) * (wr[i] - e->hallTop[1]);
                wl[i]          = (float)(e->hallTop[0] * HALL_GAIN);
                wr[i]          = (float)(e->hallTop[1] * HALL_GAIN);
            }
        }

        if (type == kZ1MfxRoom) {   // notes §9: Reverb Level on the tail, ER Level on the early reflections
            double rv = fraction(set[5]), erl = fraction(set[4]);

            for (uint32_t i = 0; i < n; i++) {
                wl[i] = (float)((wl[i] * rv) + (el[i] * erl));
                wr[i] = (float)((wr[i] * rv) + (er[i] * erl));
            }
        }
    }

    for (uint32_t i = 0; i < n; i++) {
        st->smooth[3] += (b - st->smooth[3]) * SMOOTH;   // notes §9: an equal-power crossfade
        double dry = cos(0.5 * M_PI * st->smooth[3]), wet = sin(0.5 * M_PI * st->smooth[3]);

        L[i]           = (float)((dry * L[i]) + (wet * wl[i]));
        R[i]           = (float)((dry * R[i]) + (wet * wr[i]));
    }
}

void z1_effect_reset(tZ1Effect * e) {
    memset(e, 0, sizeof(*e));
    e->slot[0].type = e->slot[1].type = e->master.type = -1;
    e->panAngle     = M_PI / 4.0;
    e->onGain[0]    = e->onGain[1] = e->onGain[2] = -1.0;
    z1_fx_hall_reset(&e->hall);
}

// fx notes §6: the program's 2-band EQ, a first-order shelf each
static double eq_band(double * x, double * y, const tBq * f, double v) {
    double out = (f->b0 * v) + (f->b1 * x[0]) - (f->a1 * y[0]);

    x[0] = v;
    y[0] = out;
    return out;
}

// notes §18: whether a slot runs this block - switched on, or still fading out
static bool switched(tZ1Effect * e, int k, bool on) {
    if (e->onGain[k] < 0.0) {
        e->onGain[k] = on ? 1.0 : 0.0;
    }

    if (!on && (e->onGain[k] <= 1e-5)) {   // its state is cleared when it next runs
        ((k == 2) ? &e->master : &e->slot[k])->type = -1;
        return false;
    }
    return true;
}

// notes §18: the slot's output over its input by the switch's faded gain
static void fade(tZ1Effect * e, int k, bool on, const float * wl, const float * wr, float * L, float * R, uint32_t n) {
    double step = 1.0 - exp(-1.0 / (FX_HZ * SWITCH_SECONDS)), target = on ? 1.0 : 0.0;

    for (uint32_t i = 0; i < n; i++) {
        e->onGain[k] += (target - e->onGain[k]) * step;
        L[i]         += (float)(e->onGain[k] * (wl[i] - L[i]));
        R[i]         += (float)(e->onGain[k] * (wr[i] - R[i]));
    }
}

void z1_effect_process(tZ1Effect * e, const tZ1EffectSound * s, const float * in, float * outL, float * outR, uint32_t frames) {
    double angle = (M_PI / 2.0) * fmin(127.0, fmax(0.0, s->pan + (64.0 * fmin(1.0, fmax(-1.0, s->panMod))))) / 127.0;
    tBq    high  = shelf1(1000.0 * pow(2.0, floor(fmin(49.0, fmax(0.0, s->eqHighFreq))) / 10.0) / 5.66, fmin(18.0, fmax(-18.0, s->eqHighGain)), true);
    tBq    low   = shelf1(20.0 * pow(2.0, floor(fmin(49.0, fmax(0.0, s->eqLowFreq))) / 8.0) * 5.66, fmin(18.0, fmax(-18.0, s->eqLowGain)), false);

    for (uint32_t at = 0; at < frames; at += BLOCK) {
        uint32_t n    = ((frames - at) < BLOCK) ? (frames - at) : BLOCK;
        float *  L = outL + at, * R = outR + at;

        for (uint32_t i = 0; i < n; i++) {                                   // fx notes §7: the pan, equal power, the centre at the calibrated level
            e->panAngle += (angle - e->panAngle) * SMOOTH;
            L[i]         = (float)(M_SQRT2 * cos(e->panAngle) * in[at + i]); // notes §21: Pan 0 is left on the Z1
            R[i]         = (float)(M_SQRT2 * sin(e->panAngle) * in[at + i]);
        }

        double   send = fmin(1.0, fmax(0.0, s->send / 100.0)); // notes §19: the inserts get the Send's share, the rest goes round them

        if (send > 0.0) {
            float dryL[BLOCK], dryR[BLOCK];

            for (uint32_t i = 0; i < n; i++) {
                dryL[i] = (float)((1.0 - send) * L[i]);
                dryR[i] = (float)((1.0 - send) * R[i]);
                L[i]    = (float)(send * L[i]);
                R[i]    = (float)(send * R[i]);
            }

            for (int k = 0; k < 2; k++) {
                if ((s->type[k] >= 0) && (s->type[k] < kZ1FxTypes) && switched(e, k, s->on[k])) {
                    float l[BLOCK], r[BLOCK];

                    memcpy(l, L, n * sizeof(float));
                    memcpy(r, R, n * sizeof(float));
                    insert(&e->slot[k], s->type[k], s->setting[k], s->source[k], s->tempo, l, r, n);
                    fade(e, k, s->on[k], l, r, L, R, n);
                }
            }

            for (uint32_t i = 0; i < n; i++) {
                L[i] += dryL[i];
                R[i] += dryR[i];
            }
        } else {   // notes §18: the inserts stop too
            e->slot[0].type = e->slot[1].type = -1;
        }
        bool masterOn = s->on[2];   // notes §19: at any Send, 0 too

        if ((s->type[2] >= 0) && (s->type[2] < kZ1MfxTypes) && switched(e, 2, masterOn)) {
            float l[BLOCK], r[BLOCK];

            memcpy(l, L, n * sizeof(float));
            memcpy(r, R, n * sizeof(float));
            master(e, s, l, r, n);
            fade(e, 2, masterOn, l, r, L, R, n);
        }

        for (uint32_t i = 0; i < n; i++) {   // notes §17: the 2-band EQ last
            L[i] = (float)eq_band(e->eqX[0][1], e->eqY[0][1], &low, eq_band(e->eqX[0][0], e->eqY[0][0], &high, L[i]));
            R[i] = (float)eq_band(e->eqX[1][1], e->eqY[1][1], &low, eq_band(e->eqX[1][0], e->eqY[1][0], &high, R[i]));
        }

        for (uint32_t i = 0; i < n; i++) {   // notes §22: the DC blocker after the effects, not before them
            L[i] = (float)dc_block(e, 0, L[i]);
            R[i] = (float)dc_block(e, 1, R[i]);
        }
    }
}
