/*
 * AllAlike - a layer's filter and saturation, as OneShot and UltraAlike have them.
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
// Notes: Docs/code-notes/layerFx.md - "// notes §k" refers there.

#include <math.h>
#include <pthread.h>
#include <string.h>

#include "layerFx.h"

#define SUB             (32)        // notes §2: frames between coefficient updates
#define SMOOTH_S        (0.010)     // how fast a cutoff or a gain follows its dial
#define QUICK_SUBS      (4)         // notes §8
#define QUICK_K         (0.75)
#define TAPE_BIAS       (0.15)      // notes §3: Tape's lean, for its even harmonics
#define WARMTH_HZ       (150.0)
#define DC_HZ           (8.0)
#define ADAA_EPSILON    (1e-5)

// notes §1: Butterworth Qs - one stage for 12 dB/octave, two for 24
static const double   kQ2[1]    = {0.70710678};
static const double   kQ4[2]    = {0.54119610, 1.30656296};

void layer_fx_reset(tLayerFxState * s) {
    memset(s, 0, sizeof(*s));
}

static inline double adaa(tLayerSatMode mode, double x, double * last);

// ---- 2x oversampling - notes §6 -----------------------------------------------------------------------------

static double         gHalf[LAYER_FX_HALF];     // the even taps; every odd one is 0 but the centre, which is 1/2
static pthread_once_t gHalfOnce = PTHREAD_ONCE_INIT;

static void build_half(void) {
    kaiser_half_band(gHalf);
}

static inline double ring(const double * r, int newest, int back) {
    return r[(newest - back + LAYER_FX_HALF) % LAYER_FX_HALF];
}

// One base-rate sample through the curve at twice the rate: up, the curve twice, down. LAYER_FX_LATENCY late.
static double oversampled(tLayerFxState * s, int c, tLayerSatMode mode, double x) {
    int    n = s->at;
    double e = 0.0, y = 0.0;

    s->up[c][n]   = x;

    for (int j = 0; j < LAYER_FX_HALF; j++) {
        e += gHalf[j] * ring(s->up[c], n, j);
    }

    // the even phase is the filter's even taps; the odd phase is only its centre - the input, 11 frames back
    s->even[c][n] = adaa(mode, 2.0 * e, &s->last[c]);
    s->odd[c][n]  = adaa(mode, ring(s->up[c], n, 11), &s->last[c]);

    for (int j = 0; j < LAYER_FX_HALF; j++) {
        y += gHalf[j] * ring(s->even[c], n, j);
    }

    return y + (0.5 * ring(s->odd[c], n, 12));
}

// notes §6: Saturate has just gone on - the sound of the last few frames, which the plain delay has, goes through first
static void oversampled_start(tLayerFxState * s, int c, tLayerSatMode mode, double gain) {
    int    at    = s->at;
    double first = s->delay[c][(s->delayAt + 1) % LAYER_FX_LATENCY] * gain;

    s->last[c] = first;

    for (int j = 0; j < LAYER_FX_HALF; j++) {
        s->up[c][j]   = first;
        s->even[c][j] = s->odd[c][j] = adaa(mode, first, &s->last[c]);
    }

    for (int j = 1; j < LAYER_FX_LATENCY; j++) {
        s->at = (at + (2 * LAYER_FX_HALF) - LAYER_FX_LATENCY + j) % LAYER_FX_HALF;
        oversampled(s, c, mode, s->delay[c][(s->delayAt + j) % LAYER_FX_LATENCY] * gain);
    }

    s->at      = at;
}

// ---- minimum-phase 2x oversampling - notes §7 ---------------------------------------------------------------

#define MINIMUM_SETTLES    (256)
#define AP_TBW             (0.04) // the transition band, in cycles per sample at the doubled rate: flat to 20 kHz at 48 kHz

static double         gAllpass[LAYER_FX_ALLPASS];
static pthread_once_t gAllpassOnce = PTHREAD_ONCE_INIT;

// notes §7: an elliptic half-band as two all-pass branches, its coefficients in closed form
static double theta_sum(double q, double c, double order, bool numerator) {
    double acc = 0.0, term, sign = numerator ? 1.0 : -1.0;

    for (int i = numerator ? 0 : 1; i < 64; i++, sign = -sign) {
        term = numerator ? pow(q, i * (i + 1)) * sin((2 * i + 1) * c * M_PI / order) : pow(q, i * i) * cos(2 * i * c * M_PI / order);
        acc += sign * term;

        if (fabs(term) < 1e-100) {
            break;
        }
    }

    return acc;
}

static void build_allpass(void) {
    double order = (2 * LAYER_FX_ALLPASS) + 1;
    double k     = pow(tan((1.0 - (2.0 * AP_TBW)) * M_PI / 4.0), 2.0);
    double kk    = pow(1.0 - (k * k), 0.25);
    double e = 0.5 * (1.0 - kk) / (1.0 + kk), e4 = pow(e, 4.0);
    double q     = e * (1.0 + (e4 * (2.0 + (e4 * (15.0 + (150.0 * e4))))));

    for (int i = 0; i < LAYER_FX_ALLPASS; i++) {
        double ww = theta_sum(q, i + 1, order, true) * pow(q, 0.25) / (theta_sum(q, i + 1, order, false) + 0.5);
        double w2 = ww * ww;
        double x  = sqrt((1.0 - (w2 * k)) * (1.0 - (w2 / k))) / (1.0 + w2);

        gAllpass[i] = (1.0 - x) / (1.0 + x);
    }
}

// one branch: every other section, each y = a (x - y1) + x1 at the base rate
static double branch(double(*ap)[2], int first, double x) {
    for (int i = first; i < LAYER_FX_ALLPASS; i += 2) {
        double y = (gAllpass[i] * (x - ap[i][1])) + ap[i][0];

        ap[i][0] = x;
        ap[i][1] = y;
        x        = y;
    }

    return x;
}

// One base-rate sample through the curve at twice the rate, minimum phase: a few frames late in the bass, none reported
static double oversampled_minimum(tLayerFxState * s, int c, tLayerSatMode mode, double x) {
    for (int i = s->ranMinimum ? MINIMUM_SETTLES : 0; i < MINIMUM_SETTLES; i++) {    // notes §7: as if the sound had always been there
        s->last[c] = x;
        branch(s->apDown[c], 0, adaa(mode, branch(s->apUp[c], 1, x), &s->last[c]));
        branch(s->apDown[c], 1, adaa(mode, branch(s->apUp[c], 0, x), &s->last[c]));
    }

    double early = adaa(mode, branch(s->apUp[c], 0, x), &s->last[c]);
    double late  = adaa(mode, branch(s->apUp[c], 1, x), &s->last[c]);

    return 0.5 * (branch(s->apDown[c], 0, late) + branch(s->apDown[c], 1, early));
}

// The same lateness, for a layer not saturating while oversampling is on
static double delayed(tLayerFxState * s, int c, double x) {
    double y = s->delay[c][s->delayAt];

    s->delay[c][s->delayAt] = x;
    return y;
}

// ---- the filter - notes §1, §2 ------------------------------------------------------------------------------

typedef struct {
    double a1, a2, a3, k;
} tCoef;

static tCoef coef(double hz, double q, double rate) {
    double g  = tan(M_PI * fmin(hz, 0.49 * rate) / rate);
    double k  = 1.0 / q;
    double a1 = 1.0 / (1.0 + (g * (g + k)));

    return (tCoef){
        a1, g * a1, g * g * a1, k
    };
}

// One sample through a stage: its low-pass and high-pass outputs
static inline void svf(tLayerSvf * f, const tCoef * c, double x, double * lp, double * hp) {
    double v3 = x - f->ic2;
    double v1 = (c->a1 * f->ic1) + (c->a2 * v3);
    double v2 = f->ic2 + (c->a2 * f->ic1) + (c->a3 * v3);

    f->ic1 = (2.0 * v1) - f->ic1;
    f->ic2 = (2.0 * v2) - f->ic2;
    *lp    = v2;
    *hp    = x - (c->k * v1) - v2;
}

// notes §5: a trapezoidal one-pole stage - its low-pass, or its high-pass
static inline double one_pole(double * state, double g, double x, bool lowPass) {
    double v  = (x - *state) * (g / (1.0 + g));
    double lp = v + *state;

    *state = lp + v;
    return lowPass ? lp : x - lp;
}

// notes §9: a stage that has just come on starts where the sound goes on as it was: a high-pass empty, a low-pass full
static void filter_start(tLayerFxState * s, int c, int kind, double x) {
    for (int st = ((kind > 1) && (s->filterKind > 1)) ? 1 : 0; st < 2; st++) {
        s->low[c][st]  = (tLayerSvf){
            0.0, 0.0
        };
        s->high[c][st] = (tLayerSvf){
            (kind == 1) ? x : 0.0, x
        };
    }
}

// ---- the shapers and their antiderivatives - notes §4 -------------------------------------------------------

static inline double shape(tLayerSatMode mode, double x) {
    switch (mode) {
        case eLayerSatDrums:   return fmax(-1.0, fmin(1.0, x));

        case eLayerSatTape:    return tanh(x + TAPE_BIAS) - tanh(TAPE_BIAS);

        default:            return tanh(x);
    }
}

static inline double log_cosh(double x) {
    double a = fabs(x);

    return a + log1p(exp(-2.0 * a)) - M_LN2;
}

static inline double antiderivative(tLayerSatMode mode, double x) {
    switch (mode) {
        case eLayerSatDrums:
        {
            double a = fabs(x);

            return (a <= 1.0) ? 0.5 * x * x : a - 0.5;
        }

        case eLayerSatTape:    return log_cosh(x + TAPE_BIAS) - (x * tanh(TAPE_BIAS));

        default:            return log_cosh(x);
    }
}

// First-order antiderivative anti-aliasing: the mean of the curve between this input and the last
static inline double adaa(tLayerSatMode mode, double x, double * last) {
    double x0 = *last;
    double d  = x - x0;
    double y  = (fabs(d) < ADAA_EPSILON) ? shape(mode, 0.5 * (x + x0))
                                         : (antiderivative(mode, x) - antiderivative(mode, x0)) / d;

    *last = x;
    return y;
}

// ---- the whole chain ----------------------------------------------------------------------------------------

static double db(double decibels) {
    return pow(10.0, decibels / 20.0);
}

void layer_fx_strike(tLayerFxState * s) {
    s->quick = QUICK_SUBS;
}

void layer_fx_process(tLayerFxState * s, const tLayerFx * fx, double rate, float * left, float * right, uint32_t frames) {
    int    channels = (right != NULL) ? 2 : 1;
    double k        = 1.0 - exp(-1.0 / (SMOOTH_S * rate));
    double kSub     = 1.0 - exp(-(double)SUB / (SMOOTH_S * rate));
    double gain = db(fx->gainDb), output = db(fx->outputDb), warmth = db(fx->warmthDb);
    double shelfK   = 1.0 - exp(-2.0 * M_PI * WARMTH_HZ / rate);
    double dcR      = 1.0 - (2.0 * M_PI * DC_HZ / rate);
    bool   tape     = fx->saturate && (fx->mode == eLayerSatTape);
    int    kind     = !fx->filter ? 0 : ((fx->slope == eLayerSlopeSoft) ? 1 : ((fx->slope == eLayerSlope24) ? 3 : 2));

    pthread_once(&gHalfOnce, build_half);
    pthread_once(&gAllpassOnce, build_allpass);

    if (!s->started) {
        s->lowHz      = fx->lowHz;
        s->highHz     = fx->highHz;
        s->hfHz       = fx->hfHz;
        s->gain       = gain;
        s->output     = output;
        s->warmth     = warmth;
        s->started    = true;
        s->filterKind = kind;
        s->tape       = tape;
    }

    for (uint32_t at = 0; at < frames; at += SUB) {
        uint32_t n      = ((frames - at) < SUB) ? (frames - at) : SUB;
        bool     soft   = (fx->slope == eLayerSlopeSoft);
        int      stages = (fx->slope == eLayerSlope24) ? 2 : 1;
        double   gLow   = tan(M_PI * fmin(s->lowHz, 0.49 * rate) / rate);    // Soft's one-pole stages
        double   gHigh  = tan(M_PI * fmin(s->highHz, 0.49 * rate) / rate);
        tCoef    low[2], high[2], hf;

        double   kCut   = (s->quick > 0) ? QUICK_K : kSub;

        s->quick  = (s->quick > 0) ? s->quick - 1 : 0;
        // notes §2: cutoffs glide in octaves, the coefficients worked out once a sub-block
        s->lowHz  = exp(log(s->lowHz) + ((log(fx->lowHz) - log(s->lowHz)) * kCut));
        s->highHz = exp(log(s->highHz) + ((log(fx->highHz) - log(s->highHz)) * kCut));
        s->hfHz   = exp(log(s->hfHz) + ((log(fx->hfHz) - log(s->hfHz)) * kSub));

        for (int st = 0; st < stages; st++) {
            double q = (fx->slope == eLayerSlope24) ? kQ4[st] : kQ2[0];

            low[st]  = coef(s->lowHz, q, rate);
            high[st] = coef(s->highHz, q, rate);
        }

        hf        = coef(s->hfHz, kQ2[0], rate);

        for (uint32_t i = 0; i < n; i++) {
            s->gain   += (gain - s->gain) * k;
            s->output += (output - s->output) * k;
            s->warmth += (warmth - s->warmth) * k;

            for (int c = 0; c < channels; c++) {
                float * io = (c == 0) ? left : right;
                double  x = io[at + i], lp, hp;

                if (kind != s->filterKind) {
                    filter_start(s, c, kind, x);
                }

                if (fx->filter && soft) {
                    x = one_pole(&s->low[c][0].ic1, gLow, x, false);   // notes §5: two for Low Cut, one for High Cut
                    x = one_pole(&s->low[c][1].ic1, gLow, x, false);
                    x = one_pole(&s->high[c][0].ic1, gHigh, x, true);
                } else if (fx->filter) {
                    for (int st = 0; st < stages; st++) {
                        svf(&s->low[c][st], &low[st], x, &lp, &hp);
                        x = hp;   // Low Cut: the high-pass
                    }

                    for (int st = 0; st < stages; st++) {
                        svf(&s->high[c][st], &high[st], x, &lp, &hp);
                        x = lp;   // High Cut: the low-pass
                    }
                }
                double plain = (fx->oversample && !fx->minimumPhase) ? delayed(s, c, x) : x;      // kept running, for when Saturate goes off

                if (tape && !s->tape) {   // notes §9
                    s->shelf[c]  = 0.0;
                    s->dc[c][0]  = s->dc[c][1] = 0.0;
                    s->tapeHf[c] = (tLayerSvf){
                        0.0, shape(eLayerSatTape, x * s->gain)
                    };
                }

                if (fx->saturate) {
                    if (fx->mode == eLayerSatTape) {
                        s->shelf[c] += (x - s->shelf[c]) * shelfK;   // notes §3: Warmth - the lows up or down
                        x           += (s->warmth - 1.0) * s->shelf[c];
                    }

                    if (!fx->oversample) {
                        x = adaa(fx->mode, x * s->gain, &s->last[c]);
                    } else if (fx->minimumPhase) {
                        x = oversampled_minimum(s, c, fx->mode, x * s->gain);
                    } else {
                        if (!s->ran) {
                            oversampled_start(s, c, fx->mode, s->gain);
                        }
                        x = oversampled(s, c, fx->mode, x * s->gain);
                    }

                    if (fx->mode == eLayerSatTape) {
                        double y = x - s->dc[c][0] + (dcR * s->dc[c][1]);   // the lean's offset taken out

                        s->dc[c][0] = x;
                        s->dc[c][1] = y;
                        svf(&s->tapeHf[c], &hf, y, &lp, &hp);
                        x           = lp;
                    }
                    x *= s->output;
                } else {
                    x = plain;
                }
                io[at + i] = (float)x;
            }

            s->filterKind = kind;
            s->tape       = tape;
            s->ran        = fx->saturate && fx->oversample && !fx->minimumPhase;
            s->ranMinimum = fx->saturate && fx->oversample && fx->minimumPhase;

            if (fx->oversample) {
                s->at      = (s->at + 1) % LAYER_FX_HALF;
                s->delayAt = (s->delayAt + 1) % LAYER_FX_LATENCY;
            }
        }
    }
}
