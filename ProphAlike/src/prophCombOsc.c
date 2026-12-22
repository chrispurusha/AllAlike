/*
 * ProphAlike - the Comb Filter oscillator, in the instrument's fixed point and in floating point.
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

// Notes: Docs/code-notes/prophCombOsc.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "prophCombOsc.h"

#define ONE               ((int32_t)0x7FFFFFFF)
#define HALF              ((int32_t)0x3FFFFFFF)
#define MINUS_ONE         ((int32_t)-0x7FFFFFFF)
#define Q31               (2147483648.0)
#define NOTE_60_INC       (16530145.0)             // the step that is note 60, as the Standard oscillator's
#define REST_DEPTH        (-6.9078)                // notes §7: ln of 1/1000
#define REST_LEAST        (512)                    // notes §7: what a note gets when the budget is spent
#define REST_FRAMES       (4800)                   // notes §7: a tenth of a second, long enough for the lines to fill
#define FEEDBACK_RATE     ((int32_t)0x00880000)    // notes §3: the glides toward a new feedback and length
#define LENGTH_RATE       ((int32_t)0x00500000)
#define NOISE_LPF_60      (0x7ACC0A66)             // notes §4: the noise's one-pole at note 60, and a semitone's step
#define NOISE_LPF_STEP    (0x01BB0C8A)
#define NOISE_LPF_TOP     (0x7FFE0002)
#define LINE_MASK         (PROPH_COMB_LINE - 1)
#define M52               ((int64_t)0xFFFFFFFFFFFFF)
#define ACC_TOP           ((int64_t)0x7FFFFFFFFFFF)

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

static int32_t word15(int32_t h) {   // a 15-bit fraction as a word
    return (h >= 0x7FFF) ? ONE : (h * 0x10002);
}

static int32_t part(int32_t full, int32_t v) {
    return (int32_t)(((int64_t)full * v) / 99);
}

tProphCombOscWords proph_comb_osc_words(const tProphCombOscSound * s, double increment, int32_t egValue, int32_t sourceValue) {
    double             inc      = fmin(fmax(increment * Q31, 1.0), 2147483647.0);
    double             note     = round(100.0 * (60.0 + (12.0 * log2(inc / NOTE_60_INC)))) / 100.0;
    double             length   = floor(281474976710656.0 / inc) - 65536.0;   // notes §2: a period less one sample
    double             noiseLpf = round(NOISE_LPF_60 + ((note - 60.0) * NOISE_LPF_STEP));
    int32_t            dialed   = fraction15(dial(s->feedback)) + moved(signed15(s->feedbackEgAmount), egValue) + moved(signed15(s->feedbackAmount), sourceValue);
    int32_t            open     = 32767 - ((dialed < 0) ? 0 : ((dialed > 32767) ? 32767 : dialed));
    int32_t            feedback = 32767 - ((open * open) >> 15);
    int32_t            gain     = 1638 + ((fraction15(dial(s->inputGain)) * 11469) >> 15);
    int32_t            lpf      = dial(s->loopLpf);
    tProphCombOscWords w;

    w.inc        = (int32_t)lround(inc);
    w.length     = (int32_t)fmin(fmax(length, 65536.0), (double)(PROPH_COMB_LINE - 2) * 65536.0);
    w.feedback   = word15(feedback);
    w.gain       = word15((gain < (32767 - feedback)) ? gain : (32767 - feedback));   // notes §2: never past 1 with the feedback
    w.inputLevel = part(HALF, dial(s->inputLevel));
    w.noiseLevel = part(HALF, dial(s->noiseLevel));
    w.lpfOuter   = part(HALF, 99 - lpf);
    w.lpfCentre  = part(ONE, lpf);
    w.noiseLpf   = (int32_t)fmin(fmax(noiseLpf, 0.0), NOISE_LPF_TOP);
    w.inputForm  = (s->inputForm < 0) ? 0 : ((s->inputForm > 2) ? 2 : s->inputForm);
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

static int32_t magnitude(int32_t a) {
    return ((a < 0) && (a != INT32_MIN)) ? -a : a;
}

static int64_t doubled(int64_t m) {   // the accumulator shifted up a bit, its sign kept
    uint64_t u = (uint64_t)m & (uint64_t)M52;

    return wrap52((int64_t)((u & 0x8000000000000ull) | ((u << 1) & 0x7FFFFFFFFFFFFull)));
}

static int32_t next_noise(tProphCombOsc * o, const tProphCombOscWords * w) {   // notes §4
    o->lcg   = wrap((int64_t)o->lcg * 5 + 1);
    o->noise = sample24(from24(o->noise) + times(w->noiseLpf, high(((int64_t)o->lcg * 65536) + times(MINUS_ONE, o->noise * 256), 0)));
    return o->noise;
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

static void start(tProphCombOsc * o, const tProphCombOscWords * w) {
    if (!o->started) {
        o->started   = true;
        o->feedback  = w->feedback;
        o->length    = w->length;
        o->ffeedback = w->feedback / Q31;
        o->flength   = w->length / 65536.0;
    }
}

double proph_comb_osc_fixed(tProphCombOsc * o, const tProphCombOscWords * w) {
    start(o, w);

    int32_t  noise  = next_noise(o, w);
    int64_t  m      = times(w->length, LENGTH_RATE) + times(o->length, ONE - LENGTH_RATE);

    o->feedback     = high(times(w->feedback, FEEDBACK_RATE) + times(o->feedback, ONE - FEEDBACK_RATE), 0);
    o->length       = high(m, 0);

    int32_t  whole  = wrap(wrap52(m) >> 24) >> 8;
    uint32_t near   = (o->at + (uint32_t)whole) & LINE_MASK;
    uint32_t far    = (near + 1) & LINE_MASK;
    int32_t  frac   = (o->length & 0xFFFF) << 15;
    int32_t  k      = high(times(high(((int64_t)MINUS_ONE * 65536) + times(HALF, frac), 0), frac - ONE), 0);
    int32_t  fb2    = high(times(o->feedback, o->feedback), 0);
    int32_t  fb4    = high(times(fb2, fb2), 0);
    int32_t  fb6    = high(times(high(times(fb4, fb2), 0), HALF), 0);   // notes §5: half the feedback's sixth power
    tStage   stage  = {k, wrap(-(int64_t)k), w->lpfOuter, w->lpfCentre};

    o->phase        = wrap((int64_t)o->phase + w->inc);

    int32_t  tri    = wrap((int64_t)HALF - magnitude(o->phase));
    int32_t  wave   = (w->inputForm == 0) ? o->phase : ((w->inputForm == 1) ? high((int64_t)tri * 65536, 4) : high(doubled((int64_t)tri * 65536), 0));
    int32_t  input  = sample24(times(wrap((int64_t)ONE - fb6), wave));
    int32_t  excite = sample24(times24(w->inputLevel, input) + times24(w->noiseLevel, noise));
    int32_t  lowA, lowB;

    comb_stage(&stage, o->lineA[near], o->lineA[far], o->allpassA, &lowA);
    m               = times24(w->gain, excite) + times24(o->feedback, lowA);
    o->lineA[o->at] = sample24(m);
    m              += times24(fb6, lowA);

    int32_t  intoB  = sample24(m);

    comb_stage(&stage, o->lineB[near], o->lineB[far], o->allpassB, &lowB);
    m               = times24(w->gain, intoB) + times24(o->feedback, lowB);
    o->lineB[o->at] = sample24(m);
    m              += times24(fb6, lowB);
    o->at           = (o->at - 1) & LINE_MASK;

    return sample24(times(high(m, 4), wrap((int64_t)HALF + fb6))) / 8388608.0;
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

double proph_comb_osc_float(tProphCombOsc * o, const tProphCombOscWords * w) {
    start(o, w);

    double   feedbackRate = FEEDBACK_RATE / Q31;
    double   lengthRate   = LENGTH_RATE / Q31;

    o->lcg           = wrap((int64_t)o->lcg * 5 + 1);
    o->fnoise       += (w->noiseLpf / Q31) * ((o->lcg / Q31) - o->fnoise);
    o->ffeedback    += feedbackRate * ((w->feedback / Q31) - o->ffeedback);
    o->flength      += lengthRate * ((w->length / 65536.0) - o->flength);

    double   whole        = floor(o->flength);
    double   frac         = o->flength - whole;
    uint32_t near         = (o->at + (uint32_t)whole) & LINE_MASK;
    uint32_t far          = (near + 1) & LINE_MASK;
    double   k            = (1.0 - (0.5 * frac)) * (1.0 - frac);
    double   fb           = o->ffeedback;
    double   fb6          = 0.5 * fb * fb * fb * fb * fb * fb;
    double   outer        = w->lpfOuter / Q31;
    double   centre       = w->lpfCentre / Q31;

    o->fphase       += w->inc / Q31;
    o->fphase       -= (o->fphase >= 1.0) ? 2.0 : 0.0;

    double   tri          = 0.5 - fabs(o->fphase);
    double   wave         = (w->inputForm == 0) ? o->fphase : ((w->inputForm == 1) ? clip1(16.0 * tri) : (2.0 * tri));
    double   excite       = clip1(((w->inputLevel / Q31) * (1.0 - fb6) * wave) + ((w->noiseLevel / Q31) * o->fnoise));
    double   gain         = w->gain / Q31;
    double   lowA, lowB;

    float_stage(k, outer, centre, o->flineA[near], o->flineA[far], o->fallpassA, &lowA);

    double   y            = (gain * excite) + (fb * lowA);

    o->flineA[o->at] = (float)clip1(y);
    y                = clip1(y + (fb6 * lowA));
    float_stage(k, outer, centre, o->flineB[near], o->flineB[far], o->fallpassB, &lowB);
    y                = (gain * y) + (fb * lowB);
    o->flineB[o->at] = (float)clip1(y);
    o->at            = (o->at - 1) & LINE_MASK;
    return clip1(16.0 * (y + (fb6 * lowB))) * (0.5 + fb6);
}

void proph_comb_osc_reset(tProphCombOsc * o) {
    memset(o, 0, sizeof(*o));
    o->lcg = 1;
}

// notes §7: the comb as the instrument's stands when a note comes - run on the program's words with its modulation at rest
void proph_comb_osc_prime(tProphCombOsc * o, const tProphCombOscSound * sound, double increment, bool fixedPoint, uint32_t * budget) {
    tProphCombOscWords w      = proph_comb_osc_words(sound, increment, 0, 0);
    double             passes = 1.0 + (REST_DEPTH / log(fmin(fmax(w.feedback / Q31, 1e-3), 0.9999)));   // notes §7: until the lines are within 60 dB of full
    uint32_t           want   = (uint32_t)fmin(REST_FRAMES, ceil(passes * w.length / 65536.0));
    uint32_t           least  = (want < REST_LEAST) ? want : REST_LEAST;
    uint32_t           frames = (want <= *budget) ? want : ((*budget > least) ? *budget : least);

    *budget  -= (frames < *budget) ? frames : *budget;
    o->phase  = (int32_t)((uint32_t)w.inc * (REST_FRAMES - frames));   // the phase a whole prime would leave
    o->fphase = o->phase / Q31;

    for (uint32_t i = 0; i < frames; i++) {
        (void)(fixedPoint ? proph_comb_osc_fixed(o, &w) : proph_comb_osc_float(o, &w));
    }
}

void proph_comb_osc_restart(tProphCombOsc * o, const tProphCombOscSound * sound, double increment) {
    tProphCombOscWords w = proph_comb_osc_words(sound, increment, 0, 0);

    o->phase  = 0;
    o->fphase = 0.0;

    for (int i = 0; i < REST_FRAMES; i++) {   // the same steps as prime's, so the same rounding
        o->phase   = wrap((int64_t)o->phase + w.inc);
        o->fphase += w.inc / Q31;
        o->fphase -= (o->fphase >= 1.0) ? 2.0 : 0.0;
    }
}
