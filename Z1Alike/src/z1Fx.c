/*
 * Z1Alike - the program's effects, as the instrument runs them.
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
// Notes: Docs/code-notes/z1Fx.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>
#include "z1Fx.h"

#define DELAY_STEP      (576.0)       // notes §2: samples a Delay Time step
#define CHORUS_STEP     (48.0)        // notes §3: samples a Chorus Delay Time step
#define CHORUS_SWING    (341.33)      // notes §3: samples the taps move at Depth 99
#define LFO_SMOOTH      (1.0 / 128.0) // notes §3: the smoothing of a streamed value
#define Z1_FX_HZ        (48000.0)
#define WAH_DAMP        (0.977094)    // notes §5: the resonator's radius squared, at rest
#define WAH_RES         (0.125)       // notes §5: what Resonance 0 takes from it at the sweep's top
#define WAH_G_TOP       (0.96875)     // notes §5: the lowpass word at the sweep's top
#define WORD_FULL       (8388608.0)   // a 24-bit word's full scale
#define INPUT_SCALE     (1.0794)      // notes §11: the voices, their level taken out, as the distortion's and reverb's input

// notes §1: a 0..99 setting as the instrument's fraction - 50 is exactly a half
static double fraction(double v) {
    double a = fmin(99.0, fabs(v));

    return copysign((fabs(a - 50.0) < 1e-9) ? 0.5 : (a / 99.0), v);
}

// notes §1: the instrument's level law for its word tables - 32767 a step over 99, 50 exactly a half
static double level_word(double v) {
    double a = fmin(99.0, fmax(0.0, v));

    return ((fabs(a - 50.0) < 1e-9) ? 16384.0 : floor(a * 32767.0 / 99.0)) / 32768.0;
}

// notes §5: a resonator in lattice form between two one-pole lowpasses, its words from the sweep
static double wah(tZ1Fx * fx, const tZ1FxSound * s, double x, double sweep) {
    double lo = level_word(s->wahLow), hi = level_word(s->wahHigh);
    double cLo = 0.999023 - (lo * (0.999023 - 0.953126)), cHi = 0.953125 - (hi * (0.953125 - 0.8750095));
    double gLo = 0.09946 + (lo * (0.90623 - 0.09946));
    double c   = cLo + ((cHi - cLo) * sweep);
    double k   = WAH_DAMP - (WAH_RES * (1.0 - level_word(s->wahResonance)) * sweep);
    double g   = gLo + ((WAH_G_TOP - gLo) * sweep);
    double r   = (8.0 * (1.0 - k) * g * ((c * fx->wahIn[0]) - fx->wahIn[1])) + (c * (1.0 + k) * fx->wahRes[0]) - (k * fx->wahRes[1]);

    fx->wahIn[1]  = fx->wahIn[0];
    fx->wahIn[0]  = x;
    fx->wahRes[1] = fx->wahRes[0];
    fx->wahRes[0] = r;
    fx->wahLp[0]  = (g * r) + ((1.0 - g) * fx->wahLp[0]);
    fx->wahLp[1]  = (g * fx->wahLp[0]) + ((1.0 - g) * fx->wahLp[1]);
    return fx->wahLp[1];
}

typedef struct {
    double b0, b1, b2, a1, a2;
} tBiquad;

// notes §6: (s + zero) / (s + pole), times gain, by the bilinear transform, so DC and Nyquist keep their gains exactly
static tBiquad first_order(double zeroHz, double poleHz, double gain) {
    double k = 2.0 * Z1_FX_HZ, z = 2.0 * M_PI * zeroHz, p = 2.0 * M_PI * poleHz, a0 = k + p;

    return (tBiquad){
        gain * (k + z) / a0, gain * (z - k) / a0, 0.0, (p - k) / a0, 0.0
    };
}

// notes §6: a first-order shelf, its corner 5.66 x Freq (low) or Freq / 5.66 (high); a cut mirrors the boost
static tBiquad shelf(double hz, double gainDb, bool high) {
    double g      = pow(10.0, fabs(gainDb) / 20.0);
    double corner = high ? (hz / 5.66) : (hz * 5.66);
    bool   boost  = gainDb >= 0.0;

    if (high) {
        return boost ? first_order(corner, corner * g, g) : first_order(corner * g, corner, 1.0 / g);
    }
    return boost ? first_order(corner, corner / g, 1.0) : first_order(corner / g, corner, 1.0);
}

static double band(tZ1Fx * fx, int k, const tBiquad * f, double x) {
    double y = (f->b0 * x) + (f->b1 * fx->eqX[k][0]) + (f->b2 * fx->eqX[k][1]) - (f->a1 * fx->eqY[k][0]) - (f->a2 * fx->eqY[k][1]);

    fx->eqX[k][1] = fx->eqX[k][0];
    fx->eqX[k][0] = x;
    fx->eqY[k][1] = fx->eqY[k][0];
    fx->eqY[k][0] = y;
    return y;
}

// notes §7: 127 steps from one side to the other, as a quarter circle
static double pan_angle(double pan) {
    return (M_PI / 2.0) * (fmin(127.0, fmax(0.0, pan)) / 127.0);
}

void z1_fx_reset(tZ1Fx * fx) {
    memset(fx, 0, sizeof(*fx));
    fx->chorusM  = 0.5;
    fx->panAngle = M_PI / 4.0;
    pz_distortion_reset(&fx->dist);
    pz_reverb_reset(&fx->reverb);
}

void z1_fx_hall_reset(tZ1FxHall * h) {
    pz_reverb_reset(&h->reverb);
}

static int32_t to_sample(double x) {
    return (int32_t)fmin(WORD_FULL - 1.0, fmax(-WORD_FULL, round(x * WORD_FULL)));
}

// notes §14: all wet, centred, at full level
void z1_fx_hall_process(tZ1FxHall * h, double time, double preDelayMs, double damp, const float * inL, const float * inR, float * outL, float * outR, uint32_t frames) {
    tPzReverbSound s = {.preDelay = fmax(48.0, 48.0 * floor(fmin(200.0, fmax(0.0, preDelayMs)))), .time = floor(time) - 1.0, .damp = damp, .balance = 100.0, .level = 127.0, .pan = M_PI / 4.0};

    pz_reverb_set(&h->reverb, &s);

    for (uint32_t i = 0; i < frames; i++) {
        int32_t left, right;

        pz_reverb_frame(&h->reverb, to_sample(0.5 * (inL[i] + inR[i])), &left, &right);
        outL[i] = (float)(M_SQRT1_2 * left / WORD_FULL);   // notes §14: the centred pan's gain taken out
        outR[i] = (float)(M_SQRT1_2 * right / WORD_FULL);
    }
}

static double chorus_tap(const tZ1Fx * fx, double delay) {
    double   d = fmin(Z1_FX_CHORUS_LINE - 2.0, fmax(1.0, delay));
    uint32_t i = (uint32_t)d;
    double   f = d - i;
    float    a = fx->chorusLine[(fx->chorusWrite - i) & (Z1_FX_CHORUS_LINE - 1)];
    float    b = fx->chorusLine[(fx->chorusWrite - i - 1) & (Z1_FX_CHORUS_LINE - 1)];

    return a + ((b - a) * f);   // notes §3: two neighbouring samples, straight between
}

void z1_fx_process(tZ1Fx * fx, const tZ1FxSound * s, const float * in, float * outL, float * outR, uint32_t frames) {
    uint32_t delay     = (uint32_t)lround(DELAY_STEP * (floor(s->delayTime) + 1.0));
    double   feedback  = fraction(s->delayFeedback);
    double   damp      = fraction(s->delayDamp);
    double   delayBal  = s->delayOn ? fmin(1.0, s->delayBalance / 100.0) : 0.0;
    double   base      = CHORUS_STEP * (floor(s->chorusTime) + 1.0);
    double   swing     = CHORUS_SWING * fraction(s->chorusDepth);
    double   chorusFb  = fraction(s->chorusFeedback);
    double   chorusBal = fmin(1.0, s->chorusBalance / 100.0);
    double   m         = 0.5 + (0.5 * fmin(1.0, fmax(-1.0, s->chorusLfo)));
    double   wahBal    = fmin(1.0, s->wahBalance / 100.0);
    double   wahLevel  = fmin(99.0, fmax(0.0, s->wahLevel)) / 99.0;
    double   sweep     = fmin(1.0, fabs(s->wahSweep));
    tBiquad  high      = shelf(1000.0 * pow(2.0, floor(fmin(49.0, fmax(0.0, s->eqHighFreq))) / 10.0), fmin(18.0, fmax(-18.0, s->eqHighGain)), true);
    tBiquad  low       = shelf(20.0 * pow(2.0, floor(fmin(49.0, fmax(0.0, s->eqLowFreq))) / 8.0), fmin(18.0, fmax(-18.0, s->eqLowGain)), false);
    double   angle     = pan_angle(s->pan + (64.0 * fmin(1.0, fmax(-1.0, s->panMod))));
    bool     reverb    = !s->delayOn;
    bool     distort   = (s->distBalance > 0.0) || pz_distortion_sounding(&fx->dist); // notes §9
    double   toDsp     = (s->voiceGain > 1e-9) ? (INPUT_SCALE / s->voiceGain) : 0.0;  // notes §11
    double   fromDsp   = s->voiceGain / (INPUT_SCALE * WORD_FULL);

    pz_distortion_set(&fx->dist, &(tPzDistortionSound){.gain = s->distGain, .tone = s->distTone, .level = s->distLevel, .balance = s->distBalance});

    if (reverb) {
        double preDelay = 96.0 * (fmin(99.0, fmax(0.0, floor(s->reverbPreDelay))) + 1.0);   // notes §13

        if (!fx->reverbOn) {   // notes §10: selecting Reverb starts it afresh
            pz_reverb_reset(&fx->reverb);
        }
        pz_reverb_set(&fx->reverb, &(tPzReverbSound){.preDelay = preDelay, .time = s->reverbTime, .damp = s->reverbDamp, .balance = s->reverbBalance, .level = s->level, .pan = angle});
    }
    fx->reverbOn = reverb;

    for (uint32_t i = 0; i < frames; i++) {
        double x = in[i];

        if (distort) {
            x = pz_distortion_frame(&fx->dist, to_sample(x * toDsp)) * fromDsp;   // notes §9
        }
        // notes §5
        fx->wahS                                                 += ((s->wahDown ? (1.0 - sweep) : sweep) - fx->wahS) * LFO_SMOOTH;
        x                                                         = ((1.0 - wahBal) * x) + (wahBal * wahLevel * wah(fx, s, x, fx->wahS));

        // notes §2: one line, damped inside its loop, its feedback inverted
        double y = fx->delayLine[(fx->delayWrite - delay) & (Z1_FX_DELAY_LINE - 1)];

        fx->delayDamped                                           = ((1.0 - damp) * y) + (damp * fx->delayDamped);
        fx->delayLine[fx->delayWrite & (Z1_FX_DELAY_LINE - 1)]    = (float)(x - (feedback * fx->delayDamped));
        fx->delayWrite++;
        x                                                         = ((1.0 - delayBal) * x) + (delayBal * fx->delayDamped);
        x                                                         = band(fx, 1, &low, band(fx, 0, &high, x));      // notes §6

        if (reverb) {   // notes §10: its own dry path and pan included
            int32_t left, right;

            pz_reverb_frame(&fx->reverb, to_sample(x * toDsp), &left, &right);
            outL[i] = (float)(left / WORD_FULL);
            outR[i] = (float)(right / WORD_FULL);
            continue;
        }
        // notes §3: two taps swung in opposite directions about the base delay
        fx->chorusM                                              += (m - fx->chorusM) * LFO_SMOOTH;
        fx->chorusLine[fx->chorusWrite & (Z1_FX_CHORUS_LINE - 1)] = (float)(x + (chorusFb * fx->chorusLast));
        double l = chorus_tap(fx, base + (swing * fx->chorusM));
        double r = chorus_tap(fx, base + (swing * (1.0 - fx->chorusM)));

        fx->chorusWrite++;
        fx->chorusLast                                            = l;
        fx->panAngle                                             += (angle - fx->panAngle) * LFO_SMOOTH;                                                   // notes §7
        outL[i]                                                   = (float)(M_SQRT2 * sin(fx->panAngle) * (((1.0 - chorusBal) * x) + (chorusBal * r)));    // notes §7: the reference's sides
        outR[i]                                                   = (float)(M_SQRT2 * cos(fx->panAngle) * (((1.0 - chorusBal) * x) + (chorusBal * l)));
    }
}
