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
#define LFO_SMOOTH      (1.0 / 128.0) // notes §3: the DSP's smoothing of a streamed value
#define Z1_FX_HZ        (48000.0)
#define WAH_DAMP        (0.977094)    // notes §5: the resonator's radius squared, at rest
#define WAH_RES         (0.125)       // notes §5: what Resonance 0 takes from it at the sweep's top
#define WAH_G_TOP       (0.96875)     // notes §5: the lowpass word at the sweep's top
#define DSP_FULL        (8388608.0)   // a 24-bit word's full scale
#define INPUT_SCALE     (1.0794)      // notes §11: the voices, their level taken out, as the DSP's input word
#define REVERB_LINES    (4)

#include "z1FxProgram.inc"

// notes §12: the words the host writes for the controls
enum {
    kWordDistGain      = 0xDC,
    kWordDistLevel     = 0x18,
    kWordToneA         = 0x1A,
    kWordToneB         = 0x1B,
    kWordToneC         = 0x1C,
    kWordDistBalance   = 0xDF,
    kWordDistMix       = 0x23,   // the balance as the program has smoothed it
    kWordPreDelay      = 0x60,
    kWordReverbBalance = 0xEA,
    kWordPanLeft       = 0xED,
    kWordPanRight      = 0xF1,
};
static const int      kWordTime[REVERB_LINES]   = {0x6F, 0x74, 0x79, 0x7E};
static const int      kWordDamp[REVERB_LINES]   = {0x70, 0x75, 0x7A, 0x7F};         // and the next word, its complement
static const double   kCombLength[REVERB_LINES] = {5453.0, 5281.0, 4849.0, 4801.0}; // notes §13: each comb's loop, in samples
static const uint32_t kDampScale[REVERB_LINES]  = {32768u, 31735u, 29138u, 28850u}; // notes §13: its length over the first's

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

// notes §12: a 16-bit value as the host spreads it over a coefficient word
static int32_t spread(int h) {
    return (int32_t)((((uint32_t)h & 0xFFFFu) << 16) | (((uint32_t)h << 1) & 0xFFFFu));
}

// notes §12: the same, its full scale written as the largest word
static int32_t spread_full(int h) {
    return (h >= 32767) ? INT32_MAX : spread(h);
}

// notes §12: a 0..99 setting as a 16-bit step - 32767 over 99, 50 exactly a half
static int step16(double v) {
    int n = (int)fmin(99.0, fmax(0.0, floor(v)));

    return (n == 50) ? 16384 : ((n * 32767) / 99);
}

static int32_t balance_word(double b) {   // notes §1; a modulated balance between the steps too (z1Plugin notes §24a)
    double c = fmin(100.0, fmax(0.0, b));

    return (c >= 100.0) ? INT32_MAX : spread((int)floor((c * 32767.0) / 100.0));
}

static void dsp_reset(tZ1Dsp * d) {
    memset(d, 0, sizeof(*d));

    for (int i = 0; i < 256; i++) {
        d->c[i] = (int32_t)kFxImage[i];
    }
}

void z1_fx_reset(tZ1Fx * fx) {
    memset(fx, 0, sizeof(*fx));
    fx->chorusM  = 0.5;
    fx->panAngle = M_PI / 4.0;
    dsp_reset(&fx->dist);
    dsp_reset(&fx->reverb);
}

// notes §9: Gain, Tone, Level and Balance as the distortion's words
static void distortion_words(tZ1Dsp * d, const tZ1FxSound * s) {
    int    tone = (int)fmin(99.0, fmax(0.0, floor(s->distTone)));
    double kp   = tan((M_PI * 100.0 * pow(2.0, tone / 14.0)) / Z1_FX_HZ);   // notes §9: the shelf's corner
    double c    = (1.0 - kp) / (1.0 + kp);
    double kz   = pow(10.0, 24.0 / 20.0) * kp;
    double b    = -(1.0 - kz) / (1.0 + kz);

    d->c[kWordDistGain]    = 0x800000 + (3838 * step16(s->distGain));
    d->c[kWordDistLevel]   = (int32_t)(((int64_t)fmin(99.0, fmax(0.0, floor(s->distLevel))) * INT32_MAX) / 198);
    d->c[kWordToneA]       = spread((int)floor(0.25 * ((1.0 - c) / (1.0 + b)) * 32768.0));
    d->c[kWordToneB]       = (int32_t)floor(b * 2147483648.0);
    d->c[kWordToneC]       = (int32_t)floor(c * 2147483648.0);
    d->c[kWordDistBalance] = balance_word(s->distBalance);
}

// notes §13: Pre Delay, Time, High Damp and Balance as the reverb's words; §11: the pan and level
static void reverb_words(tZ1Dsp * d, const tZ1FxSound * s, double angle) {
    int    time = (int)fmin(99.0, fmax(0.0, floor(s->reverbTime)));
    int    damp = step16(s->reverbDamp);
    double g    = fmin(127.0, fmax(0.0, s->level)) / 254.0;

    d->c[kWordPreDelay]      = 96 * ((int)fmin(99.0, fmax(0.0, floor(s->reverbPreDelay))) + 1);

    for (int k = 0; k < REVERB_LINES; k++) {
        int h = (int)(((uint32_t)damp * kDampScale[k]) >> 15);

        d->c[kWordTime[k]]     = spread((int)floor(32768.0 * pow(10.0, (-3.0 * kCombLength[k]) / (4800.0 * (time + 1)))));
        d->c[kWordDamp[k]]     = spread_full(h);
        d->c[kWordDamp[k] + 1] = (int32_t)(0u - (uint32_t)spread_full(32767 - h));
    }

    d->c[kWordReverbBalance] = balance_word(s->reverbBalance);
    d->c[kWordPanLeft]       = (int32_t)(0u - (uint32_t)spread((int)floor(g * sin(angle) * 32768.0)));
    d->c[kWordPanRight]      = (int32_t)(0u - (uint32_t)spread((int)floor(g * cos(angle) * 32768.0)));
}

void z1_fx_hall_reset(tZ1FxHall * h) {
    dsp_reset(&h->dsp);
    memset(h->memory, 0, sizeof(h->memory));
}

static int32_t to_word(double x);

// notes §14: the program's words for Time, Pre Delay and High Damp, its balance all wet, its pan centred at full level
void z1_fx_hall_process(tZ1FxHall * h, double time, double preDelayMs, double damp, const float * inL, const float * inR, float * outL, float * outR, uint32_t frames) {
    tZ1FxSound s = {.reverbTime = fmin(99.0, fmax(0.0, floor(time) - 1.0)), .reverbDamp = damp, .reverbBalance = 100.0, .level = 127.0};

    h->dsp.mem     = h->memory;
    h->dsp.memMask = Z1_FX_REVERB_MEMORY - 1;
    reverb_words(&h->dsp, &s, M_PI / 4.0);
    h->dsp.c[kWordPreDelay] = (int32_t)fmax(48.0, 48.0 * floor(fmin(200.0, fmax(0.0, preDelayMs))));

    for (uint32_t i = 0; i < frames; i++) {
        int32_t right = 0;
        int32_t left  = reverb_frame(&h->dsp, 0, to_word(0.5 * (inL[i] + inR[i])), &right);

        outL[i] = (float)(M_SQRT1_2 * left / DSP_FULL);   // notes §14: the pan words' 4 x 0.5 x sin 45 taken out
        outR[i] = (float)(M_SQRT1_2 * right / DSP_FULL);
    }
}

static int32_t to_word(double x) {
    return (int32_t)fmin(DSP_FULL - 1.0, fmax(-DSP_FULL, round(x * DSP_FULL)));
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
    bool     distort   = (s->distBalance > 0.0) || (fx->dist.c[kWordDistMix] != 0);  // notes §9: at rest, the program passes its input
    double   toDsp     = (s->voiceGain > 1e-9) ? (INPUT_SCALE / s->voiceGain) : 0.0; // notes §11
    double   fromDsp   = s->voiceGain / (INPUT_SCALE * DSP_FULL);

    distortion_words(&fx->dist, s);

    if (reverb) {
        if (!fx->reverbOn) {   // notes §10: selecting REVERB loads its program afresh
            dsp_reset(&fx->reverb);
            memset(fx->reverbMemory, 0, sizeof(fx->reverbMemory));
        }
        fx->reverb.mem     = fx->reverbMemory;   // this state may have been moved
        fx->reverb.memMask = Z1_FX_REVERB_MEMORY - 1;
        reverb_words(&fx->reverb, s, angle);
    }
    fx->reverbOn = reverb;

    for (uint32_t i = 0; i < frames; i++) {
        double x = in[i];

        if (distort) {
            x = distortion_frame(&fx->dist, to_word(x * toDsp)) * fromDsp;   // notes §9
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

        if (reverb) {   // notes §10: the rest of the REVERB program, its own dry path and pan included
            int32_t right = 0;
            int32_t left  = reverb_frame(&fx->reverb, 0, to_word(x * toDsp), &right);

            outL[i] = (float)(left / DSP_FULL);
            outR[i] = (float)(right / DSP_FULL);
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
