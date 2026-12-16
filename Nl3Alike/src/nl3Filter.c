/*
 * Nl3Alike - the filter.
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
// Notes: Docs/code-notes/nl3Filter.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "nl3Filter.h"

#define CUTOFF_WORD_AT_0    (969.0 / SYNTHLIB_Q23) // notes §4
#define CUTOFF_WORD_OPEN    (0.8125)               // notes §4: the dial's top
#define WARP_TOP            (1.4137)               // notes §4: tan(1.4137) = 6.3, about the open word's g of 6.5
#define G_PER_WORD          (8.0)
#define NORM_STEPS          (8.0)                  // notes §5
#define NORM_LAST           (640)
#define Q_FLOOR_24          (1.0 / 64.0)           // notes §6
#define GAIN_TAKE_12        (0.75)
#define GAIN_TAKE_24        (0.9)
#define GAIN_TAKE_BP        (0.875)                         // notes §9
#define BP_WARP_SCALE       (1.00022)                       // notes §9
#define Q_FLOOR_BR          ((21.0 / 64.0) * (21.0 / 64.0)) // notes §14
#define WORD_TOP            ((double)SYNTHLIB_WORD_MAX / SYNTHLIB_Q23)

// The panel's type (LP HP BP BR Classic Dist) and slope (6 12 24 dB); the modes not yet built play as the nearest
tNl3FilterMode nl3_filter_mode(uint32_t type, uint32_t slope) {
    switch (type) {
        case 1:
            return (slope == 0) ? eNl3FilterHp6 : ((slope == 2) ? eNl3FilterHp24 : eNl3FilterHp12);

        case 2:
            return (slope == 2) ? eNl3FilterBp24 : ((slope == 0) ? eNl3FilterBp6 : eNl3FilterBp12);   // notes §19

        case 3:
            return eNl3FilterBr;   // one form at either slope (notes §14)

        case 4:
            return eNl3FilterClassic;   // notes §13: one form at either slope

        case 5:
            return eNl3FilterDistLp;    // notes §17: one form at every slope

        default:
            return (slope == 0) ? eNl3FilterLp6 : ((slope == 2) ? eNl3FilterLp24 : eNl3FilterLp12);
    }
}

// notes §5: 1 / root s, read from a table of 1/8 steps with straight lines between
static double norm_table(int i) {
    return round(SYNTHLIB_Q23 / sqrt(1.0 + (i / NORM_STEPS))) / SYNTHLIB_Q23;
}

static double norm(double s) {
    double pos = fmax(0.0, (s - 1.0) * NORM_STEPS);
    int    i   = (int)pos;

    if (i >= NORM_LAST) {
        return norm_table(NORM_LAST);
    }
    double lo  = norm_table(i);

    return lo + ((norm_table(i + 1) - lo) * (pos - i));
}

// notes §4, §18: the cutoff word, with Osc Mod FILT's offset added every sample and the sum folded at zero
static double cutoff_word(double cutoff, double offset) {
    double w = fmin(CUTOFF_WORD_OPEN, CUTOFF_WORD_AT_0 * pow(2.0, cutoff / 12.0));   // notes §4: modulation goes on past the dial's top

    return (offset != 0.0) ? fabs(w + offset) : w;
}

#define CLASSIC_Q1           (0.8949)        // notes §13: the first stage's damping - the ladder's other pole pair at full resonance
#define CLASSIC_Q_FLOOR      (1.0 / 256.0)   // notes §13: the pole pairs stop moving apart from here
#define CLASSIC_G_TOP        (0.76038)       // notes §13: neither stage's frequency goes higher
#define CLASSIC_GAIN_TAKE    (0.75)

// notes §13: a four-pole ladder as two stages - its two pole pairs, apart by the feedback that makes the resonant
// pair's damping d^4
static void classic_coeffs(double cutoff, double resonance, double offset, tNl3FilterCoeffs * c) {
    double w  = cutoff_word(cutoff, offset);
    double gw = BP_WARP_SCALE * G_PER_WORD * w;
    double g0 = (gw < (M_PI / 2.0) - 1e-6) ? (tan(gw) / 2.0) : 1e9;   // notes §13: the stages are held to their top after the pairs part
    double d  = (resonance >= 127.0) ? 0.0 : (1.0 - (fmax(0.0, resonance) / 128.0));
    double q2 = d * d * d * d;
    double q  = fmax(q2, CLASSIC_Q_FLOOR);
    double s  = sqrt(1.0 - (q * q));
    double u  = s / (q + s);
    double g1 = fmin(CLASSIC_G_TOP, g0 * sqrt(1.0 + (2.0 * u) + (2.0 * u * u)));
    double g2 = fmin(CLASSIC_G_TOP, g0 * sqrt(1.0 - (2.0 * u) + (2.0 * u * u)));
    double n1 = norm(1.0 + (2.0 * CLASSIC_Q1 * g1) + (g1 * g1));
    double n2 = norm(1.0 + (2.0 * q2 * g2) + (g2 * g2));

    c->mode  = eNl3FilterClassic;
    c->f     = fmin(WORD_TOP, g1 * n1);
    c->k     = fmin(WORD_TOP, CLASSIC_Q1 * n1);
    c->f2    = fmin(WORD_TOP, g2 * n2);
    c->k2    = fmin(WORD_TOP, q2 * n2);
    c->gain  = 1.0 - (CLASSIC_GAIN_TAKE * (1.0 - (d * d)));
    c->fw    = synthlib_word(c->f);
    c->kw    = synthlib_word(c->k);
    c->fw2   = synthlib_word(c->f2);
    c->kw2   = synthlib_word(c->k2);
    c->gainw = synthlib_word(c->gain);
}

void nl3_filter_coeffs(tNl3FilterMode mode, double cutoff, double resonance, double offset, tNl3FilterCoeffs * c) {
    if (mode == eNl3FilterClassic) {
        classic_coeffs(cutoff, resonance, offset, c);
        return;
    }
    bool   steep  = (mode == eNl3FilterLp24) || (mode == eNl3FilterHp24) || (mode == eNl3FilterBp24);
    double w      = cutoff_word(cutoff, offset);
    double d      = (resonance >= 127.0) ? 0.0 : (1.0 - (fmax(0.0, resonance) / 128.0));
    double d2     = d * d;
    double q      = steep ? fmax(d2, Q_FLOOR_24) : (d2 * d2);                   // notes §6
    bool   band   = (mode == eNl3FilterBp12) || (mode == eNl3FilterBp24) || (mode == eNl3FilterBp6);
    bool   reject = (mode == eNl3FilterBr);
    bool   warp   = band || reject || (mode == eNl3FilterLp6) || (mode == eNl3FilterHp6); // notes §9, §11, §12, §14

    q        = reject ? fmax(d2, Q_FLOOR_BR) : q;                                         // notes §14
    q        = (mode == eNl3FilterBp6) ? d2 : q;                                          // notes §19: d^2, no floor
    double g      = G_PER_WORD * w;

    g        = warp ? tan(fmin(BP_WARP_SCALE * g, WARP_TOP)) : g;                // notes §4: held short of tan's pole, near the open word    // notes §9, §11: prewarped
    double n      = norm(1.0 + (2.0 * q * g) + (g * g));
    double take   = steep ? GAIN_TAKE_24 : (band ? GAIN_TAKE_BP : GAIN_TAKE_12); // notes §8-10

    c->mode  = mode;
    c->f     = fmin(WORD_TOP, g * n);
    c->k     = fmin(WORD_TOP, q * n);
    c->n2    = fmin(WORD_TOP, (warp && !reject) ? n : (n * n));                            // notes §9, §11, §14: N, or N² (band-reject's high leg)
    c->gain  = fmin(WORD_TOP, 1.0 - (take * (1.0 - (steep ? fmax(d2, Q_FLOOR_24) : d2)))); // notes §8
    c->fw    = synthlib_word(c->f);
    c->kw    = synthlib_word(c->k);
    c->n2w   = synthlib_word(c->n2);
    c->gainw = synthlib_word(c->gain);
}

// notes §15: one filter of a multi mode - prewarped, q = d², N or N² as the leg takes it
static void multi_one(double cutoff, double offset, double d2, double * f, double * k, double * n, double * n2) {
    double w = cutoff_word(cutoff, offset);
    double g = G_PER_WORD * w;

    g   = tan(fmin(BP_WARP_SCALE * g, WARP_TOP));   // notes §4: held short of tan's pole
    *n  = norm(1.0 + (2.0 * d2 * g) + (g * g));
    *f  = fmin(WORD_TOP, g * *n);
    *k  = fmin(WORD_TOP, d2 * *n);
    *n2 = fmin(WORD_TOP, *n * *n);
}

void nl3_filter_coeffs_multi(tNl3FilterMode mode, double cutoff, double cutoff2, double resonance, double offset, tNl3FilterCoeffs * c) {
    double d  = (resonance >= 127.0) ? 0.0 : (1.0 - (fmax(0.0, resonance) / 128.0));
    double d2 = d * d;
    double n, n2;

    c->mode  = mode;

    if ((mode == eNl3FilterPeak) || (mode == eNl3FilterNotch)) {                                             // notes §16: Freq 2 sets the width, resonance the feedback
        double q = (cutoff2 >= 127.0) ? 1.0 : ((fmax(0.0, cutoff2) / 128.0) * (fmax(0.0, cutoff2) / 128.0)); // 127 counts as 128

        multi_one(cutoff, offset, q, &c->f, &c->k, &n, &n2);
        c->fb    = ((resonance >= 127.0) ? 127.0 : fmax(0.0, resonance)) / 128.0;
        c->fw    = synthlib_word(c->f);
        c->kw    = synthlib_word(c->k);
        c->fbw   = synthlib_word(c->fb);
        c->gainw = SYNTHLIB_WORD_MAX;
        c->gain  = 1.0;
        return;
    }
    multi_one(cutoff, offset, d2, &c->f, &c->k, &n, &n2);
    c->n2    = n2;
    c->n1    = n;   // notes §20
    multi_one(cutoff2, offset, d2, &c->f2, &c->k2, &n, &c->n22);
    c->n21   = n;
    c->gain  = fmin(WORD_TOP, 1.0 - (GAIN_TAKE_BP * (1.0 - d2)));
    c->fw    = synthlib_word(c->f);
    c->kw    = synthlib_word(c->k);
    c->n2w   = synthlib_word(c->n2);
    c->fw2   = synthlib_word(c->f2);
    c->kw2   = synthlib_word(c->k2);
    c->n2w2  = synthlib_word(c->n22);
    c->gainw = synthlib_word(c->gain);
}

void nl3_filter_reset(tNl3Filter * f) {
    memset(f, 0, sizeof(*f));
}

// ------------------------------------------------------------------------------------------------ float

// notes §4: the float path takes the same steps, limiting where the chip moves a value out
static double limit(double x) {
    return fmin(WORD_TOP, fmax(-1.0, x));
}

// notes §2: one stage; b holds u on entry and leaves u - low - damping; returns the high leg
static double stage(double * low, double * band, double f, double k, double * b) {
    double x0   = *band;
    double a    = *low + (f * x0);

    *b   -= a;
    *low  = limit(a);
    double b3   = limit(limit(x0 * x0) * x0);

    a     = b3 - (k * b3);
    double y1   = limit(a);

    a    += k * x0;
    a    -= y1 * f;
    *b   -= a;
    double high = limit(*b);

    *band = limit((x0 / 4.0 + (f * high)) * 4.0);
    return high;
}

// notes §1: the input averaged over the two stored samples
static double smooth(double * in, double * mean, double b) {
    double prev = *in;

    *in   = limit(b);
    b     = (b + prev) / 2.0;
    double m    = *mean;

    *mean = limit(b);
    return (b + m) / 4.0;
}

static double out_float(double b, double gain) {
    return limit((limit(b) * gain * 32.0) / 4.0);
}

// notes §11: the 6 dB lowpass in floating point, the same steps
static double lp6(tNl3Filter * f, const tNl3FilterCoeffs * c, double x) {
    double b      = x / 16.0;
    double prev   = f->in[0];
    double band   = f->band[0];
    double lowWas = f->low[0];

    f->in[0]   = limit(b);
    b          = (b + prev) / 2.0;
    double a      = (2.0 * f->low[0]) + (2.0 * c->f * band);

    b         -= a;
    f->low[0]  = limit(a / 2.0);
    double cube   = limit(limit(band * band) * band);
    double damp   = cube - (c->k * cube);

    a          = damp - (limit(damp) * c->f) + (c->k * band);
    b         -= 2.0 * a;
    a          = f->low[0] + lowWas;
    double t      = limit(b);

    f->band[0] = limit(band + (2.0 * c->f * t));
    a         -= f->band[0] * c->n2;
    return limit(4.0 * limit(a) * c->gain);
}

static tSynthLibWord stage_fixed(tSynthLibWord * low, tSynthLibWord * band, tSynthLibWord f, tSynthLibWord k, tSynthLibAcc * b, tSynthLibAcc * bandAcc);
static tSynthLibAcc smooth_fixed(tSynthLibWord * in, tSynthLibWord * mean, tSynthLibAcc b);

// notes §13: a stage without the cubic term; b holds its input and leaves its high leg
static void linear_stage_fixed(tSynthLibWord * low, tSynthLibWord * band, tSynthLibWord f, tSynthLibWord k, tSynthLibAcc * b) {
    tSynthLibAcc a = synthlib_acc(*low) + synthlib_mul(f, *band);

    *b   -= a;
    *b   -= synthlib_mul(k, *band);
    *low  = synthlib_move(a);
    a     = synthlib_acc(*band) >> 2;
    a    += synthlib_mul(synthlib_move(*b), f);
    *band = synthlib_move(synthlib_asl(a, 2));
}

// notes §13: Classic, two passes a sample over the held input, each a plain stage into a cubic one
static tSynthLibWord classic_fixed(tNl3Filter * f, const tNl3FilterCoeffs * c, tSynthLibWord x) {
    tSynthLibAcc  b    = synthlib_acc(x) >> 1;
    tSynthLibWord held = synthlib_move(b);

    for (int pass = 0; pass < 2; pass++) {
        b = (pass == 0) ? (b >> 1) : (synthlib_acc(held) >> 1);
        linear_stage_fixed(&f->lowW[0], &f->bandW[0], c->fw, c->kw, &b);
        b = synthlib_acc(f->lowW[0]) >> 1;
        (void)stage_fixed(&f->lowW[1], &f->bandW[1], c->fw2, c->kw2, &b, NULL);   // the resonant pair
    }

    b = synthlib_asl(synthlib_mul(f->lowW[1], c->gainw), 2);
    return synthlib_move(b >> 1);
}

// notes §14: band-reject, the plain stage at 1/16; out the last N x high plus the mean of two low sums
static tSynthLibWord br_fixed(tNl3Filter * f, const tNl3FilterCoeffs * c, tSynthLibWord x) {
    tSynthLibAcc  b      = synthlib_acc(x) >> 4;
    tSynthLibWord x0     = f->bandW[0];
    tSynthLibWord lowWas = f->lowW[0];
    tSynthLibAcc  a      = synthlib_asl(synthlib_acc(f->lowW[0]), 1) + synthlib_mul(c->fw, x0) + synthlib_mul(c->fw, x0);

    b          -= a;
    a         >>= 1;
    f->lowW[0]  = synthlib_move(a);
    b          -= synthlib_mul(c->kw, x0) + synthlib_mul(c->kw, x0);
    a          += synthlib_acc(lowWas);
    tSynthLibWord t      = synthlib_move(b);

    b           = synthlib_acc(x0) + synthlib_mul(c->fw, t) + synthlib_mul(c->fw, t);
    f->bandW[0] = synthlib_move(b);
    b           = synthlib_mul(c->n2w, t);
    tSynthLibWord last   = f->inW[0];

    f->inW[0]   = synthlib_move(b);
    b           = synthlib_acc(last);
    tSynthLibWord sumWas = f->meanW[0];

    f->meanW[0] = synthlib_move(a);
    a           = (a + synthlib_acc(sumWas)) >> 1;
    b          += a;
    b           = synthlib_asl(b, 4);
    return synthlib_move(b >> 2);
}

// notes §15: lowpass 12 on the first filter's words beside highpass 12 on the second's, the input scaled first
static tSynthLibWord lphp_par_fixed(tNl3Filter * f, const tNl3FilterCoeffs * c, tSynthLibWord x) {
    tSynthLibWord in  = synthlib_move(synthlib_round(synthlib_mul(x, c->gainw)));
    tSynthLibAcc  b   = smooth_fixed(&f->inW[0], &f->meanW[0], synthlib_acc(in) >> 2);

    (void)stage_fixed(&f->lowW[0], &f->bandW[0], c->fw, c->kw, &b, NULL);
    tSynthLibWord low = synthlib_move(synthlib_asl(synthlib_acc(f->lowW[0]), 3));

    b = synthlib_mul(c->n2w2, synthlib_move(synthlib_acc(in) >> 2)) >> 1;
    (void)stage_fixed(&f->lowW[1], &f->bandW[1], c->fw2, c->kw2, &b, NULL);
    b = synthlib_asl(b, 3) + synthlib_acc(low);
    return synthlib_move(b >> 2);
}

// notes §16: three all-pass stages on one F and k, their output fed back to the input; peak or notch
static tSynthLibWord allpass3_fixed(tNl3Filter * f, const tNl3FilterCoeffs * c, tSynthLibWord x, bool notch) {
    tSynthLibAcc  a    = synthlib_mul(notch ? (tSynthLibWord)0xA00000 - 0x1000000 : (tSynthLibWord)0x933333 - 0x1000000, c->fbw) + synthlib_acc(SYNTHLIB_WORD_MAX);
    tSynthLibAcc  b    = synthlib_mul(x, synthlib_move(a)) >> 4;
    tSynthLibWord dry  = synthlib_move(b);

    b        += notch ? synthlib_mul(f->backW, c->fbw) : -synthlib_mul(f->backW, c->fbw);
    tSynthLibWord prev = f->inW[0];

    f->inW[0] = synthlib_move(b);
    b        += synthlib_acc(prev);
    b       >>= 1;

    for (int s = 0; s < 3; s++) {
        tSynthLibWord band = f->bandW[s];

        a           = synthlib_acc(f->lowW[s]) + synthlib_mul(c->fw, band) + synthlib_mul(c->fw, band);
        b          -= a;
        f->lowW[s]  = synthlib_move(a);
        b          -= synthlib_mul(c->kw, band) + synthlib_mul(c->kw, band);
        tSynthLibWord t    = synthlib_move(b);

        b           = synthlib_acc(band) + synthlib_mul(c->fw, t) + synthlib_mul(c->fw, t);
        a          += synthlib_acc(t);
        f->bandW[s] = synthlib_move(b);
        tSynthLibWord y1   = synthlib_move(b);

        a          -= synthlib_mul(y1, c->kw) + synthlib_mul(y1, c->kw);
        b           = a;
    }

    f->backW  = synthlib_move(b);

    if (notch) {
        b = synthlib_asl(b + synthlib_acc(dry), 3);
    } else {
        b = synthlib_asl(b, 4);
    }
    return synthlib_move(b >> 2);
}

// notes §12: the 6 dB highpass, step by step as the instrument computes it
static tSynthLibWord hp6_fixed(tNl3Filter * f, const tNl3FilterCoeffs * c, tSynthLibWord x) {
    tSynthLibAcc  b       = synthlib_round(synthlib_mul(synthlib_move(synthlib_acc(x) >> 4), c->n2w));
    tSynthLibWord x0      = f->bandW[0];
    tSynthLibWord y0      = c->fw;
    tSynthLibWord x1      = c->kw;
    tSynthLibAcc  a       = synthlib_acc(f->lowW[0]) + synthlib_mul(y0, x0) + synthlib_mul(y0, x0);

    b          -= a;
    f->lowW[0]  = synthlib_move(a);
    a           = synthlib_mul(x0, x0);
    tSynthLibWord y1      = synthlib_move(a);

    a           = synthlib_mul(x0, y1);
    x0          = synthlib_move(a);
    a          -= synthlib_mul(x1, x0);
    y1          = synthlib_move(a);
    a          -= synthlib_mul(y1, y0);
    x0          = f->bandW[0];
    a          += synthlib_mul(x1, x0);
    b          -= a;
    b          -= a;
    tSynthLibWord t       = synthlib_move(b);
    tSynthLibWord bandWas = f->bandW[0];

    b           = synthlib_acc(bandWas) + synthlib_mul(y0, t) + synthlib_mul(y0, t);
    f->bandW[0] = synthlib_move(b);
    b          += synthlib_acc(bandWas);
    b         >>= 1;
    b          -= synthlib_mul(c->n2w, t);
    tSynthLibAcc  o       = synthlib_round(synthlib_mul(synthlib_move(b), c->gainw));

    o           = synthlib_asl(o, 4);
    return synthlib_move(o >> 2);
}

// notes §15: the parallel lowpass and highpass in floating point
static double lphp_par(tNl3Filter * f, const tNl3FilterCoeffs * c, double x) {
    double in  = limit(x * c->gain);
    double b   = smooth(&f->in[0], &f->mean[0], in / 4.0);

    (void)stage(&f->low[0], &f->band[0], c->f, c->k, &b);
    double low = limit(8.0 * f->low[0]);

    b = (c->n22 * limit(in / 4.0)) / 2.0;
    (void)stage(&f->low[1], &f->band[1], c->f2, c->k2, &b);
    return limit(((8.0 * b) + low) / 4.0);
}

// notes §20: the other three multi modes, in floating point
static double multi_par_series(tNl3Filter * f, const tNl3FilterCoeffs * c, double x) {
    double b, cur, prev, out1;

    if (c->mode == eNl3FilterHpLpSer) {   // highpass into lowpass; the gain at the end
        b = (c->n2 * limit(x / 8.0)) / 2.0;
        (void)stage(&f->low[0], &f->band[0], c->f, c->k, &b);
        b = smooth(&f->in[1], &f->mean[1], b / 4.0);
        (void)stage(&f->low[1], &f->band[1], c->f2, c->k2, &b);
        return limit((limit(2.0 * f->low[1]) * c->gain * 16.0) / 4.0);
    }
    double in = limit(x * c->gain);

    if (c->mode == eNl3FilterLpBpPar) {   // lowpass beside band pass
        b    = smooth(&f->in[0], &f->mean[0], in / 4.0);
        (void)stage(&f->low[0], &f->band[0], c->f, c->k, &b);
        out1 = limit(8.0 * f->low[0]);
    } else {                              // band pass beside band pass
        cur      = c->n1 * limit(in / 4.0);
        prev     = f->in[0];
        f->in[0] = limit(cur);
        b        = (cur + prev) / 2.0;
        (void)stage(&f->low[0], &f->band[0], c->f, c->k, &b);
        out1     = limit(4.0 * f->band[0]);
    }
    cur      = c->n21 * limit(in / 4.0);
    prev     = f->in[1];
    f->in[1] = limit(cur);
    b        = (cur + prev) / 2.0;
    (void)stage(&f->low[1], &f->band[1], c->f2, c->k2, &b);
    return limit(((4.0 * f->band[1]) + out1) / 4.0);
}

// notes §16: the peak and notch modes in floating point
static double allpass3(tNl3Filter * f, const tNl3FilterCoeffs * c, double x, bool notch) {
    double pre  = limit(1.0 + ((notch ? -0.75 : -0.85) * c->fb));
    double b    = x * pre / 16.0;
    double dry  = limit(b);

    b       += (notch ? 1.0 : -1.0) * f->back * c->fb;
    double prev = f->in[0];

    f->in[0] = limit(b);
    b        = (b + prev) / 2.0;
    double a    = 0.0;

    for (int s = 0; s < 3; s++) {
        double band = f->band[s];

        a          = f->low[s] + (2.0 * c->f * band);
        b         -= a;
        f->low[s]  = limit(a);
        b         -= 2.0 * c->k * band;
        double t    = limit(b);

        f->band[s] = limit(band + (2.0 * c->f * t));
        a         += t;
        a         -= 2.0 * c->k * f->band[s];
        b          = a;
    }

    f->back  = limit(b);
    return limit(notch ? (2.0 * (b + dry)) : (4.0 * b));
}

// notes §13: the plain stage, in floating point
static void linear_stage(double * low, double * band, double f, double k, double * b) {
    double a = *low + (f * *band);

    *b   -= a;
    *b   -= k * *band;
    *low  = limit(a);
    *band = limit(*band + (4.0 * f * limit(*b)));
}

// notes §13: Classic in floating point
static double classic(tNl3Filter * f, const tNl3FilterCoeffs * c, double x) {
    double b    = x / 2.0;
    double held = limit(b);

    for (int pass = 0; pass < 2; pass++) {
        b = (pass == 0) ? (b / 2.0) : (held / 2.0);
        linear_stage(&f->low[0], &f->band[0], c->f, c->k, &b);
        b = f->low[0] / 2.0;
        (void)stage(&f->low[1], &f->band[1], c->f2, c->k2, &b);
    }

    return limit(2.0 * f->low[1] * c->gain);
}

// notes §14: band-reject in floating point
static double br(tNl3Filter * f, const tNl3FilterCoeffs * c, double x) {
    double b      = x / 16.0;
    double band   = f->band[0];
    double lowWas = f->low[0];
    double a      = (2.0 * f->low[0]) + (2.0 * c->f * band);

    b         -= a;
    a         /= 2.0;
    f->low[0]  = limit(a);
    b         -= 2.0 * c->k * band;
    a         += lowWas;
    double t      = limit(b);

    f->band[0] = limit(band + (2.0 * c->f * t));
    double last   = f->in[0];

    f->in[0]   = limit(c->n2 * t);
    double sumWas = f->mean[0];

    f->mean[0] = limit(a);
    return limit(4.0 * (last + ((a + sumWas) / 2.0)));
}

// notes §12: the 6 dB highpass in floating point
static double hp6(tNl3Filter * f, const tNl3FilterCoeffs * c, double x) {
    double b    = c->n2 * limit(x / 16.0);
    double band = f->band[0];
    double a    = f->low[0] + (2.0 * c->f * band);

    b         -= a;
    f->low[0]  = limit(a);
    double cube = limit(limit(band * band) * band);
    double damp = cube - (c->k * cube);

    a          = damp - (limit(damp) * c->f) + (c->k * band);
    b         -= 2.0 * a;
    double t    = limit(b);

    double sum  = band + (2.0 * c->f * t);      // averaged before it is limited, as the fixed path

    f->band[0] = limit(sum);
    b          = ((sum + band) / 2.0) - (c->n2 * t);
    return limit(4.0 * limit(b) * c->gain);
}

// notes §17: Dist LP's distortion on the stage's output s (a word): a hard clip of s driven by d^3, then y - c y^3,
// then a gain that keeps the level, and the output's quarter
static double dist_lp(double s, double d) {
    double drive = fmax(d * d * d, 1.0 / 64.0);
    double cubic = (64.0 * fmin(d * d * d, 1.0 / 64.0)) / 3.0;
    double y     = limit(64.0 * drive * s);
    double gain  = ((1.0 - d) * (1.0 - d)) + ((45.0 / 128.0) * ((2.0 * d) - (d * d)));

    return (gain * (y - (cubic * y * y * y))) / 4.0;
}

double nl3_filter_process(tNl3Filter * f, const tNl3FilterCoeffs * c, double x) {
    double b;

    switch (c->mode) {
        case eNl3FilterLp24:
            b = smooth(&f->in[0], &f->mean[0], x / 4.0);
            (void)stage(&f->low[0], &f->band[0], c->f, c->k, &b);
            b = smooth(&f->in[1], &f->mean[1], (2.0 * f->low[0]) / 8.0);
            (void)stage(&f->low[1], &f->band[1], c->f, c->k, &b);
            return out_float(2.0 * f->low[1], c->gain);

        case eNl3FilterHp12:
            b = (c->n2 * limit(x / 32.0)) / 2.0;
            (void)stage(&f->low[0], &f->band[0], c->f, c->k, &b);
            return out_float(2.0 * b, c->gain);

        case eNl3FilterHp24:
            b = (c->n2 * limit(x / 4.0)) / 2.0;
            (void)stage(&f->low[0], &f->band[0], c->f, c->k, &b);
            b = (c->n2 * limit((2.0 * b) / 8.0)) / 2.0;
            (void)stage(&f->low[1], &f->band[1], c->f, c->k, &b);
            return out_float(2.0 * b, c->gain);

        case eNl3FilterLp6:
            return lp6(f, c, x);

        case eNl3FilterHp6:
            return hp6(f, c, x);

        case eNl3FilterBr:
            return br(f, c, x);

        case eNl3FilterLpHpPar:
            return lphp_par(f, c, x);

        case eNl3FilterLpBpPar:
        case eNl3FilterHpLpSer:
        case eNl3FilterBpBpPar:
            return multi_par_series(f, c, x);   // notes §20

        case eNl3FilterClassic:
            return classic(f, c, x);

        case eNl3FilterPeak:
            return allpass3(f, c, x, false);

        case eNl3FilterNotch:
            return allpass3(f, c, x, true);

        case eNl3FilterBp24:   // notes §10
        {
            double cur  = c->n2 * limit(x / 4.0);
            double prev = f->in[0];

            f->in[0] = limit(cur);
            b        = (cur + prev) / 2.0;
            (void)stage(&f->low[0], &f->band[0], c->f, c->k, &b);
            cur      = c->n2 * limit(f->band[0] / 8.0);
            prev     = f->in[1];
            f->in[1] = limit(cur);
            b        = (cur + prev) / 2.0;
            (void)stage(&f->low[1], &f->band[1], c->f, c->k, &b);
            return out_float(f->band[1], c->gain);
        }

        case eNl3FilterBp12:   // notes §9: the input at N, averaged once; the band state out
        {
            double cur  = c->n2 * limit(x / 32.0);
            double prev = f->in[0];

            f->in[0] = limit(cur);
            b        = (cur + prev) / 2.0;
            (void)stage(&f->low[0], &f->band[0], c->f, c->k, &b);
            return out_float(f->band[0], c->gain);
        }

        case eNl3FilterBp6:     // notes §19: N x high a sample late, less the last two lows
        {
            double u    = (x + f->in[0]) / 16.0;
            double b0   = f->band[0];
            double low  = limit(f->low[0] + (c->f * b0));
            double damp = (c->k * b0) + ((1.0 - c->k) * (1.0 - c->f) * b0 * b0 * b0);
            double high = u - (2.0 * low) - (2.0 * damp);
            double out  = limit((f->held - low - f->low[0]) / 2.0);

            f->in[0]   = x;
            f->band[0] = limit(b0 + (2.0 * c->f * high));
            f->held    = limit(c->n2 * high);
            f->low[0]  = low;
            return limit((16.0 * out * c->gain) / 4.0);
        }

        case eNl3FilterDistLp:   // notes §17: the input at 1/8, the stage's output up 3 before the distortion
            b = smooth(&f->in[0], &f->mean[0], x / 8.0);
            (void)stage(&f->low[0], &f->band[0], c->f, c->k, &b);
            return dist_lp(limit(8.0 * limit(2.0 * f->low[0]) * c->gain), c->dist);

        case eNl3FilterLp12:
        default:
            b = smooth(&f->in[0], &f->mean[0], x / 32.0);
            (void)stage(&f->low[0], &f->band[0], c->f, c->k, &b);
            return out_float(2.0 * f->low[0], c->gain);
    }
}

// ------------------------------------------------------------------------------------------------ fixed

// notes §3: the stage as the chip runs it; b holds u on entry and leaves u - low - damping
static tSynthLibWord stage_fixed(tSynthLibWord * low, tSynthLibWord * band, tSynthLibWord f, tSynthLibWord k, tSynthLibAcc * b, tSynthLibAcc * bandAcc) {
    tSynthLibWord x0   = *band;
    tSynthLibAcc  a    = synthlib_acc(*low) + synthlib_mul(f, x0);

    *b   -= a;
    *low  = synthlib_move(a);
    a     = synthlib_mul(x0, x0);
    tSynthLibWord y1   = synthlib_move(a);

    a     = synthlib_mul(x0, y1);
    tSynthLibWord b3   = synthlib_move(a);

    a    -= synthlib_mul(k, b3);
    y1    = synthlib_move(a);
    a    += synthlib_mul(k, x0);
    a    -= synthlib_mul(y1, f);
    *b   -= a;
    a     = synthlib_acc(x0) >> 2;
    tSynthLibWord high = synthlib_move(*b);

    a    += synthlib_mul(f, high);
    a     = synthlib_asl(a, 2);
    *band = synthlib_move(a);

    if (bandAcc != NULL) {
        *bandAcc = a;   // notes §10: the next stage takes it before it is limited
    }
    return high;
}

// notes §1: the input averaged over the two stored words, from a pre-shifted accumulator
static tSynthLibAcc smooth_fixed(tSynthLibWord * in, tSynthLibWord * mean, tSynthLibAcc b) {
    tSynthLibWord prev = *in;

    *in   = synthlib_move(b);
    b    += synthlib_acc(prev);
    b   >>= 1;
    tSynthLibWord m    = *mean;

    *mean = synthlib_move(b);
    b    += synthlib_acc(m);
    return b >> 2;
}

// notes §3: the output word: x1 = limit(b), times the gain rounded, up 32, down 4
static tSynthLibWord out_fixed(tSynthLibAcc b, tSynthLibWord gain) {
    tSynthLibAcc o = synthlib_round(synthlib_mul(synthlib_move(b), gain));

    o = synthlib_asl(o, 5);
    return synthlib_move(o >> 2);
}

// notes §11: the 6 dB lowpass, step by step as the instrument computes it
static tSynthLibWord lp6_fixed(tNl3Filter * f, const tNl3FilterCoeffs * c, tSynthLibWord x) {
    tSynthLibAcc  b  = synthlib_acc(x) >> 4;
    tSynthLibWord x1 = f->inW[0];

    f->inW[0]   = synthlib_move(b);
    b          += synthlib_acc(x1);
    b         >>= 1;
    tSynthLibWord x0 = f->bandW[0];
    tSynthLibWord y0 = c->fw;
    tSynthLibWord n1 = f->lowW[0];
    tSynthLibAcc  a  = synthlib_asl(synthlib_acc(f->lowW[0]), 1);

    x1          = c->kw;
    a          += synthlib_mul(y0, x0);
    a          += synthlib_mul(y0, x0);
    b          -= a;
    a         >>= 1;
    f->lowW[0]  = synthlib_move(a);
    a           = synthlib_mul(x0, x0);
    tSynthLibWord y1 = synthlib_move(a);

    a           = synthlib_mul(x0, y1);
    x0          = synthlib_move(a);
    a          -= synthlib_mul(x1, x0);
    y1          = synthlib_move(a);
    a          -= synthlib_mul(y1, y0);
    x0          = f->bandW[0];
    a          += synthlib_mul(x1, x0);
    b          -= a;
    y1          = n1;
    b          -= a;
    a           = synthlib_acc(f->lowW[0]) + synthlib_acc(y1);
    tSynthLibWord t  = synthlib_move(b);

    b           = synthlib_acc(x0);
    x0          = t;
    b          += synthlib_mul(y0, x0);
    b          += synthlib_mul(y0, x0);
    f->bandW[0] = synthlib_move(b);
    x0          = synthlib_move(b);
    a          -= synthlib_mul(x0, c->n2w);
    tSynthLibAcc  o  = synthlib_round(synthlib_mul(synthlib_move(a), c->gainw));

    o           = synthlib_asl(o, 4);
    return synthlib_move(o >> 2);
}

tSynthLibWord nl3_filter_process_fixed(tNl3Filter * f, const tNl3FilterCoeffs * c, tSynthLibWord x) {
    tSynthLibAcc b;

    switch (c->mode) {
        case eNl3FilterLp24:
            b = smooth_fixed(&f->inW[0], &f->meanW[0], synthlib_acc(x) >> 2);
            (void)stage_fixed(&f->lowW[0], &f->bandW[0], c->fw, c->kw, &b, NULL);
            b = smooth_fixed(&f->inW[1], &f->meanW[1], synthlib_asl(synthlib_acc(f->lowW[0]), 1) >> 3);
            (void)stage_fixed(&f->lowW[1], &f->bandW[1], c->fw, c->kw, &b, NULL);
            return out_fixed(synthlib_asl(synthlib_acc(f->lowW[1]), 1), c->gainw);

        case eNl3FilterHp12:
            b = synthlib_mul(c->n2w, synthlib_move(synthlib_acc(x) >> 5)) >> 1;
            (void)stage_fixed(&f->lowW[0], &f->bandW[0], c->fw, c->kw, &b, NULL);
            return out_fixed(synthlib_asl(b, 1), c->gainw);

        case eNl3FilterHp24:
            b = synthlib_mul(c->n2w, synthlib_move(synthlib_acc(x) >> 2)) >> 1;
            (void)stage_fixed(&f->lowW[0], &f->bandW[0], c->fw, c->kw, &b, NULL);
            b = synthlib_mul(c->n2w, synthlib_move(synthlib_asl(b, 1) >> 3)) >> 1;
            (void)stage_fixed(&f->lowW[1], &f->bandW[1], c->fw, c->kw, &b, NULL);
            return out_fixed(synthlib_asl(b, 1), c->gainw);

        case eNl3FilterLp6:
            return lp6_fixed(f, c, x);

        case eNl3FilterClassic:
            return classic_fixed(f, c, x);

        case eNl3FilterLpHpPar:
            return lphp_par_fixed(f, c, x);

        case eNl3FilterPeak:
            return allpass3_fixed(f, c, x, false);

        case eNl3FilterNotch:
            return allpass3_fixed(f, c, x, true);

        case eNl3FilterBr:
            return br_fixed(f, c, x);

        case eNl3FilterHp6:
            return hp6_fixed(f, c, x);

        case eNl3FilterBp24:   // notes §10: two band-pass stages, the first's band into the second
        {
            tSynthLibAcc  bandAcc = 0;
            tSynthLibAcc  cur     = synthlib_mul(synthlib_move(synthlib_acc(x) >> 2), c->n2w);
            tSynthLibWord prev    = f->inW[0];

            f->inW[0] = synthlib_move(cur);
            b         = (cur + synthlib_acc(prev)) >> 1;
            (void)stage_fixed(&f->lowW[0], &f->bandW[0], c->fw, c->kw, &b, &bandAcc);
            cur       = synthlib_mul(synthlib_move(bandAcc >> 3), c->n2w);
            prev      = f->inW[1];
            f->inW[1] = synthlib_move(cur);
            b         = (cur + synthlib_acc(prev)) >> 1;
            (void)stage_fixed(&f->lowW[1], &f->bandW[1], c->fw, c->kw, &b, NULL);
            return out_fixed(synthlib_acc(f->bandW[1]), c->gainw);
        }

        case eNl3FilterBp12:   // notes §9
        {
            tSynthLibAcc  cur  = synthlib_mul(synthlib_move(synthlib_acc(x) >> 5), c->n2w);
            tSynthLibWord prev = f->inW[0];

            f->inW[0] = synthlib_move(cur);
            b         = (cur + synthlib_acc(prev)) >> 1;
            (void)stage_fixed(&f->lowW[0], &f->bandW[0], c->fw, c->kw, &b, NULL);
            return out_fixed(synthlib_acc(f->bandW[0]), c->gainw);
        }

        case eNl3FilterLpBpPar:   // notes §20: in floating point for now
        case eNl3FilterHpLpSer:
        case eNl3FilterBpBpPar:
        case eNl3FilterBp6:       // notes §19: in floating point for now
            return synthlib_word(nl3_filter_process(f, c, synthlib_word_value(x)));

        case eNl3FilterDistLp:     // notes §17: the stage in the instrument's arithmetic, the distortion as in floating point
        {
            tSynthLibAcc o;

            b = smooth_fixed(&f->inW[0], &f->meanW[0], synthlib_acc(x) >> 3);
            (void)stage_fixed(&f->lowW[0], &f->bandW[0], c->fw, c->kw, &b, NULL);
            o = synthlib_asl(synthlib_round(synthlib_mul(synthlib_move(synthlib_asl(synthlib_acc(f->lowW[0]), 1)), c->gainw)), 3);
            return synthlib_word(dist_lp(synthlib_word_value(synthlib_move(o)), c->dist));
        }

        case eNl3FilterLp12:
        default:
            b = smooth_fixed(&f->inW[0], &f->meanW[0], synthlib_acc(x) >> 5);
            (void)stage_fixed(&f->lowW[0], &f->bandW[0], c->fw, c->kw, &b, NULL);
            return out_fixed(synthlib_asl(synthlib_acc(f->lowW[0]), 1), c->gainw);
    }
}

// osc notes §15: the Noise waveform's colour filter - the two-pole lowpass at q 1, its word from Shape by the cutoff's
// law, the normalisation read straight from the table (no straight line between entries)
void nl3_noise_coeffs(double shape, double * f, double * k) {
    double w = (shape >= 127.0) ? CUTOFF_WORD_OPEN : fmin(CUTOFF_WORD_OPEN, CUTOFF_WORD_AT_0 * pow(2.0, fmax(0.0, shape) / 12.0));
    int    i = (int)fmin((double)NORM_LAST, floor(((4.0 * w * w) + w) * 128.0));
    double n = norm_table(i);

    *f = G_PER_WORD * w * n;
    *k = n;
}

// osc notes §20: Osc 2 Noise's filter - the cutoff word pi/16 of the oscillator's increment, the damping from Shape
// (resonance), the normalisation read straight from the table
void nl3_noise2_coeffs(double increment, double shape, double * f, double * k, double * n) {
    double w = (M_PI / 16.0) * fmin(synthlib_word_value(SYNTHLIB_WORD_MAX), fmax(0.0, increment));
    double d = 1.0234375 - fmin(synthlib_word_value(SYNTHLIB_WORD_MAX), fmax(0.0, shape));
    double q = d * d;
    int    i = (int)fmin((double)NORM_LAST, floor(((4.0 * w * w) + (q * w)) * 128.0));

    *n = norm_table(i);
    *f = G_PER_WORD * w * *n;
    *k = q * *n;
}

double nl3_filter_hz(double cutoff) {
    return 440.0 * pow(2.0, (cutoff - 61.0) / 12.0);   // notes §4
}

// notes §4: the knob's value as the cutoff the modulation adds to - its top is a fixed word, the one the law reaches at
// about 153.4 (so a morph or envelope past 127 goes on rising, as on the instrument, rather than jumping open)
double nl3_filter_knob(double knob) {
    return (knob >= 127.0) ? (12.0 * log2(CUTOFF_WORD_OPEN / CUTOFF_WORD_AT_0)) : knob;
}

