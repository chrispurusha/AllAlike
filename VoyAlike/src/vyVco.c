/*
 * VoyAlike - the oscillator: the Voyager's Wave as a shape that follows the dial.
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
// Notes: Docs/code-notes/vyVco.md - "// notes §k" refers there.

#include <math.h>
#include <stdbool.h>

#include "vyVco.h"

// notes §2: each law a polynomial in x = Wave / 16383, highest power first
static const double kTrough[] = {1.07617822, -1.59882088, 0.476298246};
static const double kFall[]   = {-242.836253, 208.115582, -42.5860229, -6.16122809, 2.12771199};
static const double kRiseA[]  = {-0.889502311, -7.02069818, 2.13171832, 2.18983405};
static const double kRiseB[]  = {107.985305, -419.158192, 624.265335, -436.363803, 136.722383, -13.4711474};
static const double kTop[]    = {-41.3638846, 119.257502, -124.441653, 53.5028937, -5.46325065};
static const double kRound[]  = {-3.74811385, 1.4319126, 0.192142857};   // notes §3

#define TOP_PER_X        (1.405035)       // notes §2: the flat top's length, linear from x = 0.338
#define TOP_AT_ZERO      (-0.474969)
#define CHANGE_FROM      (0.328145028)    // notes §2: Wave 5376-6144, the triangle's laws handing over to the saw's
#define CHANGE_TO        (0.37502289)
#define TROUGH_LAST_X    (0.42)

static double poly(const double * c, int n, double x) {
    double y = 0.0;

    for (int i = 0; i < n; i++) {
        y = (y * x) + c[i];
    }

    return y;
}

#define POLY(c, x)    poly((c), (int)(sizeof(c) / sizeof((c)[0])), (x))

// the mean of u^n along a straight line from u0 to u1
static double mean_power(double u0, double u1, int n) {
    if (fabs(u1 - u0) < 1e-9) {
        return pow(u0, n);
    }
    return (pow(u1, n + 1) - pow(u0, n + 1)) / ((n + 1) * (u1 - u0));
}

static double smooth_step(double a) {
    a = fmin(1.0, fmax(0.0, a));
    return a * a * (3.0 - (2.0 * a));
}

// the cycle before the rounding, the trough at 0
static double raw_at(const tVyVcoShape * s, double t) {
    if (t < s->trough) {
        return s->fall * (1.0 - (t / s->trough));
    }

    if (t < s->topStart) {
        return s->rise * (t - s->trough) / (s->topStart - s->trough);
    }
    return s->top;
}

// notes §3: u - k u^3 on the cycle scaled to +-1 about its mean, then its own mean off and its rms put back
static double shaped(const tVyVcoShape * s, double raw) {
    double u = (raw - s->mean) / s->span;

    return s->gain * ((u - (s->round * u * u * u)) - s->gMean);
}

static double shaped_slope(const tVyVcoShape * s, double raw, double rawSlope) {
    double u = (raw - s->mean) / s->span;

    return s->gain * (1.0 - (3.0 * s->round * u * u)) * rawSlope / s->span;
}

// notes §6
#define BELOW_LAST     (4900.0)     // the shape stays as it is from here down
#define BELOW_STEPS    (256)

static tVyVcoShape gBelow[BELOW_STEPS + 1];

static double log_cosh(double x) {
    return fabs(x) + log1p(exp(-2.0 * fabs(x))) - log(2.0);
}

// the rise of Wave 0's cycle, tau of a cycle after the trough
static double below_rise(const tVyVcoShape * s, double tau) {
    return shaped(s, s->rise * tau / (1.0 - gBelow[0].trough));
}

static void below_shape(tVyVcoShape * s, double wave) {
    double z    = fmin(BELOW_LAST, -wave) / 1000.0;

    vy_vco_shape(s, 0.0);
    double low = shaped(s, 0.0), left, rest = 0.0;
    double mean0 = s->mean, trough0 = s->trough;

    s->wave     = wave;
    s->below    = true;
    s->drop     = 1.985 + (0.3 * z) - (0.0257 * z * z);
    s->trough   = fmin(0.987, trough0 + (0.105 * z) + (0.0035 * z * z));
    s->steep    = fmin(4.85, 1.6 + (0.65 * z) + (0.02 * z * z));
    s->centre   = 0.575 - (0.0037 * z * z);
    s->gFrom    = tanh(-s->steep * s->centre);
    s->gOver    = 1.0 / (tanh(s->steep * (1.0 - s->centre)) - s->gFrom);

    // the cycle's mean over its trough, both parts worked out exactly
    left        = 1.0 - s->trough;

    double u0 = -mean0 / s->span, u1 = ((s->rise * left / (1.0 - trough0)) - mean0) / s->span;
    double fell = (((log_cosh(s->steep * (1.0 - s->centre)) - log_cosh(s->steep * s->centre)) / s->steep) - s->gFrom) * s->gOver;

    rest        = (s->gain * (mean_power(u0, u1, 1) - (s->round * mean_power(u0, u1, 3)) - s->gMean)) - low;

    double mean = low + (s->drop * (1.0 - fell) * s->trough) + (rest * left);

    s->gMean   += mean / s->gain;
    s->over     = mean0 + mean;
    s->topStart = 1.0;
}

void vy_vco_shape(tVyVcoShape * s, double wave) {
    if ((s->span > 0.0) && (wave == s->wave)) {
        return;
    }

    if (wave < 0.0) {
        vy_vco_shape_fast(s, wave);
        return;
    }
    s->below    = false;
    double x         = fmin(1.0, fmax(0.0, wave / 16383.0));
    double blend     = smooth_step((x - CHANGE_FROM) / (CHANGE_TO - CHANGE_FROM));

    s->wave     = wave;
    s->trough   = (x < TROUGH_LAST_X) ? fmax(0.0, POLY(kTrough, x)) : 0.0;
    s->topStart = 1.0 - fmin(1.0, fmax(0.0, (TOP_PER_X * fmax(0.0, wave / 16383.0)) + TOP_AT_ZERO));   // notes §5: it closes above 16383
    s->fall     = fmax(0.0, POLY(kFall, fmin(x, CHANGE_TO)));
    s->rise     = ((1.0 - blend) * POLY(kRiseA, x)) + (blend * POLY(kRiseB, x));
    s->top      = POLY(kTop, fmax(x, CHANGE_FROM));
    s->round    = POLY(kRound, x) * (1.0 - blend);

    if (s->topStart <= s->trough) {
        s->topStart = s->trough + 1e-6;
    }
    double q         = 1.0 - s->topStart;
    double hi        = fmax(fmax(0.0, s->rise), (s->trough > 0.0) ? s->fall : 0.0);
    double lo        = fmin(0.0, s->rise);

    hi          = (q > 0.0) ? fmax(hi, s->top) : hi;
    lo          = (q > 0.0) ? fmin(lo, s->top) : lo;

    s->mean     = (0.5 * s->fall * s->trough) + (0.5 * s->rise * (s->topStart - s->trough)) + (s->top * q);
    s->span     = fmax(fmax(hi - s->mean, s->mean - lo), 1e-6);
    s->over     = s->mean;
    s->gMean    = 0.0;
    s->gain     = 1.0;

    // notes §3: the rounding's mean and rms worked out exactly over the three straight pieces, in units of span
    double seg[3][3] = {
        {s->trough,               s->fall,     0.0},
        {s->topStart - s->trough,     0.0, s->rise},
        {q,                       s->top,  s->top },
    };
    double g1 = 0.0, g2 = 0.0, r2 = 0.0, k = s->round;

    for (int i = 0; i < 3; i++) {
        double len = seg[i][0];

        if (len <= 0.0) {
            continue;
        }
        double u0 = (seg[i][1] - s->mean) / s->span, u1 = (seg[i][2] - s->mean) / s->span;

        g1 += len * (mean_power(u0, u1, 1) - (k * mean_power(u0, u1, 3)));
        g2 += len * (mean_power(u0, u1, 2) - (2.0 * k * mean_power(u0, u1, 4)) + (k * k * mean_power(u0, u1, 6)));
        r2 += len * mean_power(u0, u1, 2);
    }

    double var       = g2 - (g1 * g1);

    s->gMean = g1;
    s->gain  = (var > 1e-12) ? (s->span * sqrt(r2 / var)) : 1.0;   // the plain cycle's rms
}

// notes §5
#define WAVE_LAST      (17200.0)    // the table's end, with the pulse closed
#define TABLE_STEPS    (1024)

static tVyVcoShape gTable[TABLE_STEPS + 1];

void vy_vco_table_init(void) {
    if (gTable[TABLE_STEPS].span > 0.0) {
        return;
    }
    vy_vco_shape(&gBelow[0], 0.0);

    for (int i = 0; i <= BELOW_STEPS; i++) {
        below_shape(&gBelow[i], -BELOW_LAST * i / BELOW_STEPS);
    }

    for (int i = 0; i <= TABLE_STEPS; i++) {
        vy_vco_shape(&gTable[i], WAVE_LAST * i / TABLE_STEPS);
    }
}

void vy_vco_shape_fast(tVyVcoShape * s, double wave) {
    bool                below = wave < 0.0;
    int                 steps = below ? BELOW_STEPS : TABLE_STEPS;
    double              at    = fmin(1.0, wave / (below ? -BELOW_LAST : WAVE_LAST)) * steps;
    int                 i     = (at >= steps) ? (steps - 1) : (int)at;
    double              a     = at - i;
    const tVyVcoShape * l     = below ? &gBelow[i] : &gTable[i];
    const tVyVcoShape * h     = l + 1;

    s->wave     = wave;
    s->trough   = l->trough + (a * (h->trough - l->trough));
    s->topStart = l->topStart + (a * (h->topStart - l->topStart));
    s->fall     = l->fall + (a * (h->fall - l->fall));
    s->rise     = l->rise + (a * (h->rise - l->rise));
    s->top      = l->top + (a * (h->top - l->top));
    s->round    = l->round + (a * (h->round - l->round));
    s->mean     = l->mean + (a * (h->mean - l->mean));
    s->span     = l->span + (a * (h->span - l->span));
    s->gMean    = l->gMean + (a * (h->gMean - l->gMean));
    s->gain     = l->gain + (a * (h->gain - l->gain));
    s->over     = l->over + (a * (h->over - l->over));
    s->below    = below;

    if (below) {
        s->drop   = l->drop + (a * (h->drop - l->drop));
        s->steep  = l->steep + (a * (h->steep - l->steep));
        s->centre = l->centre + (a * (h->centre - l->centre));
        s->gFrom  = l->gFrom + (a * (h->gFrom - l->gFrom));
        s->gOver  = l->gOver + (a * (h->gOver - l->gOver));
    }
}

// notes §4: two-point polyBLEP for a step, and its integral for a change of slope; x in samples from the break
static double blep(double x) {
    if ((x <= -1.0) || (x >= 1.0)) {
        return 0.0;
    }
    return (x < 0.0) ? (0.5 * (x + 1.0) * (x + 1.0)) : (0.5 * ((2.0 * x) - (x * x) - 1.0));
}

static double blamp(double x) {
    if ((x <= -1.0) || (x >= 1.0)) {
        return 0.0;
    }
    return (x < 0.0) ? ((x + 1.0) * (x + 1.0) * (x + 1.0) / 6.0) : ((1.0 / 6.0) + (0.5 * ((x * x) - (x * x * x / 3.0) - x)));
}

static double from_break(double t, double at, double dt) {
    double d = t - at;

    d -= (d > 0.5) ? 1.0 : 0.0;
    d += (d <= -0.5) ? 1.0 : 0.0;
    return d / dt;
}

// notes §7: only the breaks between `from` and `to` samples before now; negative, still to come
typedef struct {
    double from, to;
} tWindow;

static const tWindow kWholeWindow = {-1.0, 1.0};

static double corner(double t, double at, double dt, tWindow w, double step, double slopeStep) {
    double x = from_break(t, at, dt);

    if ((x < w.from) || (x >= w.to)) {
        return 0.0;
    }
    return (step * blep(x)) + (slopeStep * dt * blamp(x));
}

// notes §6: an S-curve fall to the trough, Wave 0's rise from it, and a jump where the cycle starts again
static double below_plain(const tVyVcoShape * s, double t, double * slope) {
    double rise = s->rise / (1.0 - gBelow[0].trough);

    if (t < s->trough) {
        double e = tanh(s->steep * ((t / s->trough) - s->centre));

        *slope = -(s->drop * s->gOver * s->steep / s->trough) * (1.0 - (e * e));
        return shaped(s, 0.0) + (s->drop * (1.0 - ((e - s->gFrom) * s->gOver)));
    }
    *slope = shaped_slope(s, rise * (t - s->trough), rise);
    return below_rise(s, t - s->trough);
}

static double below_corners(const tVyVcoShape * s, double t, double dt, tWindow w) {
    double low = shaped(s, 0.0), lean = s->drop * s->gOver * s->steep / s->trough;
    double e0 = s->gFrom, e1 = e0 + (1.0 / s->gOver);
    double slope = s->rise / (1.0 - gBelow[0].trough), end = slope * (1.0 - s->trough);

    return corner(t, 0.0, dt, w, (low + s->drop) - shaped(s, end), -(lean * (1.0 - (e0 * e0))) - shaped_slope(s, end, slope))
           + corner(t, s->trough, dt, w, 0.0, shaped_slope(s, 0.0, slope) + (lean * (1.0 - (e1 * e1))));
}

// the cycle uncorrected, with its slope a cycle
static double plain_at(const tVyVcoShape * s, double t, double * slope) {
    if (s->below) {
        return below_plain(s, t, slope);
    }
    double raw      = raw_at(s, t);
    double rawSlope = (t < s->trough) ? (-s->fall / s->trough) : ((t < s->topStart) ? (s->rise / (s->topStart - s->trough)) : 0.0);

    *slope = shaped_slope(s, raw, rawSlope);
    return shaped(s, raw);
}

static double corners(const tVyVcoShape * s, double t, double dt, tWindow w) {
    if (s->below) {
        return below_corners(s, t, dt, w);
    }
    bool   hasTop     = s->topStart < 1.0;
    bool   hasFall    = s->trough > 0.0;
    double riseSlope  = s->rise / (s->topStart - s->trough);
    double fallSlope  = hasFall ? (-s->fall / s->trough) : 0.0;

    // the drop at the cycle's start: from the top (or the rise's end) to the fall (or the trough)
    double endRaw     = hasTop ? s->top : s->rise;
    double endSlope   = hasTop ? 0.0 : riseSlope;
    double startRaw   = hasFall ? s->fall : 0.0;
    double startSlope = hasFall ? fallSlope : riseSlope;

    double y          = corner(t, 0.0, dt, w, shaped(s, startRaw) - shaped(s, endRaw),
                               shaped_slope(s, startRaw, startSlope) - shaped_slope(s, endRaw, endSlope));

    if (hasFall) {
        y += corner(t, s->trough, dt, w, 0.0, shaped_slope(s, 0.0, riseSlope) - shaped_slope(s, 0.0, fallSlope));
    }

    if (hasTop) {
        y += corner(t, s->topStart, dt, w, shaped(s, s->top) - shaped(s, s->rise), 0.0 - shaped_slope(s, s->rise, riseSlope));
    }
    return y;
}

static double fraction_of(double phase) {
    return phase - floor(phase);
}

static double step_size(double increment) {
    return fmin(0.5, fmax(1e-9, increment));
}

float vy_vco_sample(const tVyVcoShape * s, double phase, double increment) {
    double t = fraction_of(phase), slope;

    return (float)(plain_at(s, t, &slope) + corners(s, t, step_size(increment), kWholeWindow));
}

// notes §7
float vy_vco_before_sync(const tVyVcoShape * s, double phase, double increment, double since, double * tail) {
    double  t = fraction_of(phase), dt = step_size(increment), until = 1.0 - since;
    double  slope, slopeOld, slopeNew;
    double  old      = plain_at(s, fraction_of(phase + (until * dt)), &slopeOld);
    double  step     = plain_at(s, 0.0, &slopeNew) - old;
    double  bend     = (slopeNew - slopeOld) * dt;
    tWindow upToEdge = {-until, 1.0};
    tWindow lost     = {since, 1.0};

    *tail = (step * blep(since)) + (bend * blamp(since)) + corners(s, fraction_of(phase + dt), dt, lost);
    return (float)(plain_at(s, t, &slope) + corners(s, t, dt, upToEdge) + (step * blep(-until)) + (bend * blamp(-until)));
}

float vy_vco_after_sync(const tVyVcoShape * s, double phase, double increment, double since) {
    double  t = fraction_of(phase), slope;
    tWindow sinceEdge = {-1.0, since - 1e-9};

    return (float)(plain_at(s, t, &slope) + corners(s, t, step_size(increment), sinceEdge));
}
