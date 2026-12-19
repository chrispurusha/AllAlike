/*
 * Z1Alike - the Comb Filter oscillator, in fixed point and in floating point.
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

// Notes: Docs/code-notes/z1CombOsc.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "z1CombOsc.h"

#define ONE                   ((int32_t)0x7FFFFFFF)
#define HALF                  ((int32_t)0x3FFFFFFF)
#define MINUS_ONE             ((int32_t)-0x7FFFFFFF)
#define Q31                   (2147483648.0)
#define FEEDBACK_RATE         ((int32_t)0x00880000) // notes §3: the glides toward a new feedback and length
#define LENGTH_RATE           ((int32_t)0x00500000)
#define FEEDBACK_CAP          (28836)               // notes §11: the OSC, Sub and Filter inputs' feedback goes no higher (0.88)
#define GAIN_SCALE            (0.31)                // notes §11: the input's gain, GAIN_SCALE x cube root of (1 - feedback)
#define HIGH_DAMP_TOP         (0.94)                // notes §14: 1 - the loop low-pass's centre tap, at High Damp 99, and its curve
#define HIGH_DAMP_CURVE       (2.25)
#define NOISE_SEED            (0x2545F491)          // notes §13: where the Pulse Noise starts, away from its quiet run up from 0
#define COMB_SCALE            (4.0)                 // notes §15: the loop runs this far under its word
#define WAVE_HEIGHT           (0.0526 / COMB_SCALE) // notes §11: the input wave at Wave Level 99, against the noise
#define NOISE_LEVEL           (0.25 / COMB_SCALE)   // notes §12
#define OUTPUT_GAIN           (37.5 * COMB_SCALE)   // notes §11: against the other oscillators
#define KICK_LOSS             (0.219)               // notes §13: a Pulse Noise's or an Impulse's loop, its loss a period in dB
#define KICK_LOSS_POWER       (1.467)
#define IMPULSE_SPAN          (1.3)                 // notes §13: the Impulse's span in samples at Width 0, and the octaves Width adds along w^0.75
#define IMPULSE_OCTAVES       (5.3)
#define IMPULSE_LIFT          (0.13)                // its shape, IMPULSE_LIFT - u^IMPULSE_SHAPE over the span
#define IMPULSE_SHAPE         (2.8)
#define IMPULSE_RISE          (2.8)                 // its height, 1 + IMPULSE_RISE w^4
#define IMPULSE_HEIGHT        (0.18 / COMB_SCALE)
#define PULSE_LENGTH          (2.6)                 // notes §13: the Pulse Noise's span in octaves of samples, at Width 0
#define PULSE_OCTAVES         (8.5)                 // and the octaves Width adds, along w^PULSE_LENGTH_CURVE
#define PULSE_LENGTH_CURVE    (1.0)
#define PULSE_SHAPE           (1.75)                // its envelope, 1 - u^PULSE_SHAPE over the span
#define PULSE_RISE            (21.0)                // notes §13: its height from Width 0 to PULSE_RISE_END, dB, along (w / PULSE_RISE_END)^PULSE_RISE_CURVE
#define PULSE_RISE_CURVE      (1.6)
#define PULSE_RISE_END        (0.75)
#define PULSE_HEIGHT          (0.15 / COMB_SCALE)  // from Width 75 up
#define LINE_MASK             (Z1_COMB_LINE - 1)
#define M52                   ((int64_t)0xFFFFFFFFFFFFF)
#define ACC_TOP               ((int64_t)0x7FFFFFFFFFFF)

// ---- the words - notes §2 ------------------------------------------------------------------------------------------

static int32_t dial(double v) {
    long d = lround(v);

    return (int32_t)((d < 0) ? 0 : ((d > 99) ? 99 : d));
}

static int32_t fraction15(int32_t v) {   // a dial as a 15-bit fraction, its centre exactly a half
    return (v == 50) ? 0x4000 : ((v * 32767) / 99);
}

static int32_t signed15(double v) {   // a bipolar dial, -99..99, the same way each side
    int32_t d = (int32_t)lround(fmin(99.0, fmax(-99.0, v)));

    return (d < 0) ? -fraction15(-d) : fraction15(d);
}

static int32_t moved(int32_t amount, int32_t value) {   // notes §9: an intensity times a modulator, rounded down
    return (int32_t)floor(((double)amount * value) / 32768.0);
}

static int32_t clamp15(int32_t v) {
    return (v < 0) ? 0 : ((v > 32767) ? 32767 : v);
}

static int32_t word(double x) {   // a fraction 0..1 as a word
    return (int32_t)lround(fmin(fmax(x, 0.0), 1.0) * 2147483647.0);
}

tZ1CombOscWords z1_comb_osc_words(const tZ1CombOscSound * s, double increment, double rate, const tZ1CombOscMods * m) {
    double          inc     = fmin(fmax(increment * Q31, 1.0), 2147483647.0);
    double          length  = floor(281474976710656.0 / inc) - 65536.0;       // notes §2: a period less one sample
    bool            kicked  = (s->input >= 4);
    int32_t         dialed  = clamp15(fraction15(dial(s->feedback)) + moved(signed15(s->feedbackAmount[0]), m->feedback[0]) + moved(signed15(s->feedbackAmount[1]), m->feedback[1]));
    int32_t         open    = 32767 - dialed;
    int32_t         law     = 32767 - ((open * open) >> 15);
    double          t       = dialed / 32767.0;
    double          loss    = (t > 0.0) ? (KICK_LOSS * pow((1.0 - t) / t, KICK_LOSS_POWER)) : 1000.0;
    double          g       = kicked ? pow(10.0, -loss / 20.0) : (fmin(law, FEEDBACK_CAP) / 32768.0);    // notes §11, §13
    double          width   = dial(s->width) / 99.0;
    double          scale   = rate / 48000.0;
    double          impulse = IMPULSE_SPAN * exp2(IMPULSE_OCTAVES * pow(width, 0.75));
    double          pulse   = exp2(PULSE_LENGTH + (PULSE_OCTAVES * pow(width, PULSE_LENGTH_CURVE)));
    double          opened  = fmin(1.0, width / PULSE_RISE_END);
    double          c       = signed15(s->levelAmount) / 32767.0;                        // notes §11: scales both levels and the kicks
    double          to      = m->level / 32767.0;
    double          level   = (s->levelSource == 0) ? 1.0 : fmin(1.0, fmax(0.0, (c >= 0.0) ? (1.0 - (c * (1.0 - to))) : (1.0 + (c * to))));
    double          damp    = clamp15(fraction15(dial(s->highDamp)) + moved(signed15(s->highDampAmount), m->highDamp)) / 32767.0;
    double          outer   = 0.5 * HIGH_DAMP_TOP * pow(damp, HIGH_DAMP_CURVE);            // notes §14
    tZ1CombOscWords w;

    w.inc        = (int32_t)lround(inc);
    w.length     = (int32_t)fmin(fmax(length, 65536.0), (double)(Z1_COMB_LINE - 2) * 65536.0);
    w.feedback   = word(g);
    w.gain       = word(kicked ? GAIN_SCALE : fmin(GAIN_SCALE * cbrt(1.0 - g), 1.0 - g));  // notes §11, §13
    w.waveLevel  = word(WAVE_HEIGHT * level * (dial(s->waveLevel) / 99.0));
    w.noiseLevel = word(NOISE_LEVEL * level * (dial(s->noiseLevel) / 99.0));
    w.lpfOuter   = word(outer);
    w.lpfCentre  = word(1.0 - (2.0 * outer));
    w.kick       = (s->input == 5)                                                       // notes §13
                   ? word(IMPULSE_HEIGHT * level * (dial(s->waveLevel) / 99.0) * (1.0 + (IMPULSE_RISE * pow(width, 4.0))))
                   : word(PULSE_HEIGHT * 0.5 * level * ((dial(s->waveLevel) + dial(s->noiseLevel)) / 99.0) * pow(10.0, -PULSE_RISE * (1.0 - pow(opened, PULSE_RISE_CURVE)) / 20.0));
    w.kickSpan   = fmax(1.0, scale * ((s->input == 5) ? impulse : pulse));
    w.kickLength = (int32_t)ceil(w.kickSpan);
    w.input      = (s->input < 0) ? 0 : ((s->input > 5) ? 5 : s->input);
    return w;
}

// ---- the instrument's arithmetic - notes §1 ------------------------------------------------------------------------

static int64_t wrap52(int64_t m) {
    return (int64_t)((uint64_t)m << 12) >> 12;
}

static int32_t wrap(int64_t v) {
    return (int32_t)(uint32_t)(uint64_t)v;
}

static int64_t times(int32_t c, int32_t a) {   // a word through the multiplier's A port
    return wrap52(((int64_t)c * (int32_t)((uint32_t)a & 0xFFFFFF00u)) >> 15);
}

static int64_t times24(int32_t c, int32_t d) {   // a coefficient times a 24-bit sample
    return wrap52(((int64_t)c * d) >> 7);
}

static int64_t read_out(int64_t m, int shift) {   // the accumulator shifted up and saturated
    int64_t before = (shift == 0) ? 0xF800000000000 : 0xFF80000000000;
    int64_t u      = wrap52(m) & M52;
    int64_t r      = wrap52(m) * ((int64_t)1 << shift);
    bool    over   = ((u & before) != 0) && ((u & before) != before);

    over |= ((r & 0xF800000000000) != 0) && ((r & 0xF800000000000) != 0xF800000000000);
    return over ? ((wrap52(m) < 0) ? (-ACC_TOP - 1) : ACC_TOP) : r;
}

static int32_t high(int64_t m, int shift) {   // a store of the accumulator's high word
    return wrap(read_out(m, shift) >> 16);
}

static int32_t sample24(int64_t m) {   // a store as a 24-bit sample
    return (int32_t)((uint32_t)(uint64_t)(read_out(m, 0) >> 24) << 8) >> 8;
}

static int64_t from24(int32_t d) {   // a 24-bit sample loaded into the accumulator
    return (int64_t)d * ((int64_t)1 << 24);
}

static void next_noise(tZ1CombOsc * o) {   // notes §13: the Pulse Noise's own white noise
    o->lcg = wrap((int64_t)o->lcg * 5 + 1);
}

typedef struct {
    int32_t k, minusK, outer, centre;
} tStage;

static int32_t comb_stage(const tStage * s, int32_t near, int32_t far, int32_t allpass[2], int32_t * lowpass) {   // notes §1
    int32_t a = sample24(from24(far) + times24(s->k, near) + times24(s->minusK, allpass[0]));

    *lowpass   = sample24(times24(s->outer, allpass[1]) + times24(s->outer, a) + times24(s->centre, allpass[0]));
    allpass[1] = allpass[0];
    allpass[0] = a;
    return a;
}

static void start(tZ1CombOsc * o, const tZ1CombOscWords * w) {
    if (!o->started) {
        o->started   = true;
        o->feedback  = w->feedback;
        o->length    = w->length;
        o->ffeedback = w->feedback / Q31;
        o->flength   = w->length / 65536.0;
    }
}

static double kick_shape(const tZ1CombOsc * o, const tZ1CombOscWords * w) {   // notes §13: where the kick is in its shape
    double u = (w->kickLength - o->kickLeft) / w->kickSpan;

    return (w->input == 5) ? (IMPULSE_LIFT - pow(u, IMPULSE_SHAPE)) : (1.0 - pow(u, PULSE_SHAPE));
}

static int32_t to24(double x) {
    return (int32_t)lround(fmin(fmax(x, -1.0), 8388607.0 / 8388608.0) * 8388608.0);
}

static double source(const tZ1CombOscWords * w, const tZ1CombOscInputs * in) {   // notes §11
    return (w->input == 0) ? in->other : ((w->input == 1) ? in->sub : ((w->input <= 3) ? in->filtered : 0.0));
}

double z1_comb_osc_fixed(tZ1CombOsc * o, const tZ1CombOscWords * w, const tZ1CombOscInputs * in) {
    start(o, w);

    next_noise(o);
    int64_t  m     = times(w->length, LENGTH_RATE) + times(o->length, ONE - LENGTH_RATE);

    o->feedback     = high(times(w->feedback, FEEDBACK_RATE) + times(o->feedback, ONE - FEEDBACK_RATE), 0);
    o->length       = high(m, 0);

    int32_t  whole = wrap(wrap52(m) >> 24) >> 8;
    uint32_t near  = (o->at + (uint32_t)whole) & LINE_MASK;
    uint32_t far   = (near + 1) & LINE_MASK;
    int32_t  frac  = (o->length & 0xFFFF) << 15;
    int32_t  k     = high(times(high(((int64_t)MINUS_ONE * 65536) + times(HALF, frac), 0), frac - ONE), 0);
    tStage   stage = {k, wrap(-(int64_t)k), w->lpfOuter, w->lpfCentre};
    int32_t  excite;

    o->phase        = wrap((int64_t)o->phase + w->inc);

    o->kickLeft     = o->armed ? w->kickLength : o->kickLeft;
    o->armed        = false;

    if (w->input >= 4) {                                                                                                                                                  // notes §13: a Pulse Noise or an Impulse when the note starts, then nothing
        excite       = (o->kickLeft > 0) ? sample24(times24(w->kick, to24(kick_shape(o, w) * ((w->input == 4) ? (o->lcg / Q31) : 1.0))) * ((w->input == 4) ? 2 : 1)) : 0; // notes §13: the noise before its colour
        o->kickLeft -= (o->kickLeft > 0) ? 1 : 0;
    } else {
        excite = sample24(times24(w->waveLevel, to24(source(w, in))) + times24(w->noiseLevel, to24(in->noise)));   // notes §12
    }
    int32_t  lowA, lowB;

    comb_stage(&stage, o->lineA[near], o->lineA[far], o->allpassA, &lowA);
    int32_t  intoB = sample24(times24(w->gain, excite) + times24(o->feedback, lowA));

    o->lineA[o->at] = intoB;
    comb_stage(&stage, o->lineB[near], o->lineB[far], o->allpassB, &lowB);
    bool     one   = (w->input >= 4);    // notes §13: one comb rings a kick
    int32_t  out   = one ? intoB : sample24(times24(w->gain, intoB) + times24(o->feedback, lowB));

    o->lineB[o->at] = out;
    o->at           = (o->at - 1) & LINE_MASK;
    return OUTPUT_GAIN * (out / 8388608.0);
}

// ---- floating point - notes §6 -------------------------------------------------------------------------------------

static double clip1(double x) {
    return fmin(1.0, fmax(-1.0, x));
}

static double float_stage(double k, double outer, double centre, double near, double far, double allpass[2], double * lowpass) {
    double a = clip1(far + (k * near) - (k * allpass[0]));

    *lowpass   = clip1((outer * (allpass[1] + a)) + (centre * allpass[0]));
    allpass[1] = allpass[0];
    allpass[0] = a;
    return a;
}

double z1_comb_osc_float(tZ1CombOsc * o, const tZ1CombOscWords * w, const tZ1CombOscInputs * in) {
    start(o, w);

    double   feedbackRate = FEEDBACK_RATE / Q31;
    double   lengthRate   = LENGTH_RATE / Q31;

    next_noise(o);
    o->ffeedback    += feedbackRate * ((w->feedback / Q31) - o->ffeedback);
    o->flength      += lengthRate * ((w->length / 65536.0) - o->flength);

    double   whole        = floor(o->flength);
    double   frac         = o->flength - whole;
    uint32_t near         = (o->at + (uint32_t)whole) & LINE_MASK;
    uint32_t far          = (near + 1) & LINE_MASK;
    double   k            = (1.0 - (0.5 * frac)) * (1.0 - frac);
    double   fb           = o->ffeedback;
    double   outer        = w->lpfOuter / Q31;
    double   centre       = w->lpfCentre / Q31;
    double   gain         = w->gain / Q31;
    double   excite;

    o->fphase       += w->inc / Q31;
    o->fphase       -= (o->fphase >= 1.0) ? 2.0 : 0.0;

    o->kickLeft      = o->armed ? w->kickLength : o->kickLeft;
    o->armed         = false;

    if (w->input >= 4) {   // notes §13
        excite       = (o->kickLeft > 0) ? clip1(((w->input == 4) ? 2.0 * (o->lcg / Q31) : 1.0) * (w->kick / Q31) * kick_shape(o, w)) : 0.0;
        o->kickLeft -= (o->kickLeft > 0) ? 1 : 0;
    } else {
        excite = clip1(((w->waveLevel / Q31) * clip1(source(w, in))) + ((w->noiseLevel / Q31) * clip1(in->noise)));
    }
    double   lowA, lowB;

    float_stage(k, outer, centre, o->flineA[near], o->flineA[far], o->fallpassA, &lowA);
    double   y            = clip1((gain * excite) + (fb * lowA));

    o->flineA[o->at] = (float)y;
    float_stage(k, outer, centre, o->flineB[near], o->flineB[far], o->fallpassB, &lowB);
    y                = (w->input >= 4) ? y : clip1((gain * y) + (fb * lowB));   // notes §13
    o->flineB[o->at] = (float)y;
    o->at            = (o->at - 1) & LINE_MASK;
    return OUTPUT_GAIN * y;
}

void z1_comb_osc_reset(tZ1CombOsc * o) {
    memset(o, 0, sizeof(*o));
    o->lcg = NOISE_SEED;
}

void z1_comb_osc_trigger(tZ1CombOsc * o) {
    o->armed = true;
}
