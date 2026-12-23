/*
 * TiAlike - the LFOs.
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
// Notes: Docs/code-notes/tiLfo.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>

#include "tiEnvelope.h"
#include "tiLfo.h"
#include "tiOsc.h"

#define RATE_HZ_PER_POINT    (0.00087478)     // notes §1: Hz for each unit of the fall curve
#define LFO_ENV_SCALE        (0.8)            // notes §2
#define LFO_LEAD_SECONDS     (64.0 / 44100.0) // notes §5: one of the instrument's 64-sample updates

// notes §1: the envelope's fall curve, read at (127 - dial) x 15/16 + 8 and taken at 9/32 of that (no 128/127 stretch)
double ti_lfo_rate_hz(double dial) {
    double  a = ((127.0 - fmin(fmax(dial, 0.0), 127.0)) * 0.9375) + 8.0;
    int64_t v = llround(a * 65536.0);

    return RATE_HZ_PER_POINT * (double)ti_env_fall_curve(((v >> 2) + (v >> 5)) << 2);
}

// notes §2: in Env Mode the curve is read at (127 - dial) itself, without the 15/16 and the 8, at 0.8 of the scale
double ti_lfo_env_rate_hz(double dial) {
    double  a = 127.0 - fmin(fmax(dial, 0.0), 127.0);
    int64_t v = llround(a * 65536.0);

    return LFO_ENV_SCALE * RATE_HZ_PER_POINT * (double)ti_env_fall_curve(((v >> 2) + (v >> 5)) << 2);
}

// notes §6: LFO 3's Keyfollow scales its rate by 2^x about note 60, 2^x read between half-octave points
double ti_lfo_key_scale(double note, double keyfollow) {
    double x    = 2.0 * ((note - 60.0) / 12.0) * (fmin(fmax(keyfollow, 0.0), 127.0) / 128.0);
    double step = floor(x);

    return exp2(0.5 * step) * (1.0 + ((x - step) * (M_SQRT2 - 1.0)));
}

static double random_bipolar(uint32_t * s) {
#ifdef TI_STATE_DUMP
    if (getenv("TI_STILL")) {   // every draw the same, 0 or the value given
        return getenv("TI_STILL_VALUE") ? atof(getenv("TI_STILL_VALUE")) : 0.0;
    }
#endif
    *s = (*s * 1664525u) + 1013904223u;
    return ((double)(int32_t)*s) / 2147483648.0;
}

void ti_lfo_trigger(tTiLfo * l, double phase, uint32_t seed) {
    l->phase = phase;
    l->lead  = 0.0;
    l->spent = false;
    l->seen  = 0.0;
    l->start = phase;
    l->run   = 0.0;

    if (seed != 0u) {
        l->noise = seed;
    }
    l->held  = l->target = random_bipolar(&l->noise);
}

// notes §3: how far below the middle Contour is, -1..0, read through five points
static double contour_low(double contour) {
    static const double kPoint[5] = {0.0, 1.0 / 16.0, 1.0 / 4.0, 1.0 / 2.0, 1.0};
    double              x         = fmin(fmax(-contour, 0.0), 1.0) * 4.0;
    int                 i         = (int)fmin(x, 3.0);

    return kPoint[i] + ((x - i) * (kPoint[i + 1] - kPoint[i]));
}

static double limit(double v) {
    return fmax(-1.0, fmin(1.0, v));
}

static double shape_value(const tTiLfo * l, const tTiLfoShape * s, double phase) {
    double turn  = fmax(0.5 + (0.5 * s->contour), 1.0 / 128.0);                             // notes §3: where a triangle peaks and a square drops
    double low   = fmin(fmax(-s->contour, 0.0), 1.0);
    double drive = 1.0 / (1.0 - fmin(fmax(s->contour, 0.0), 127.0 / 128.0));                // notes §3: above the middle Contour drives the shape into its limits
    double tri   = (phase < 0.5) ? ((4.0 * phase) - 1.0) : (3.0 - (4.0 * phase));
    double v;

    switch (s->shape) {
        case 0:
            v      = limit(-drive * cos(2.0 * M_PI * phase)); // notes §4: from the minimum
            v     += low * (tri - v);                         // notes §3: below the middle it turns into a triangle
            break;
        case 1:
            v      = (phase < turn) ? (((2.0 * phase) / turn) - 1.0) : (1.0 - ((2.0 * (phase - turn)) / (1.0 - turn)));
            break;
        case 2:  v = limit(drive * (1.0 - (2.0 * phase)));
            v      = (low > 0.0) ? ((2.0 * (1.0 - phase) * exp2(-4.0 * contour_low(s->contour) * phase)) - 1.0) : v;
            break;
        case 3:  v = (phase < (0.5 + (0.5 * s->contour))) ? 1.0 : -1.0;
            break;
        case 4:  v = l->held;
            break;
        case 5:  v = l->last + ((l->target - l->last) * phase);
            break;
        default: v = -ti_osc_wave(s->shape - 4, phase * (1.0 - low), 0.001);   // notes §3a: the waves the other way up from the oscillators'
            break;
    }
    return v;
}

double ti_lfo_tick(tTiLfo * l, const tTiLfoShape * s, double seconds) {
    double inc = s->rateHz * seconds * (s->envMode ? 2.0 : 1.0);   // notes §2

    if (l->lead > 0.0) {   // notes §5: the instrument's first update after a trigger comes early
        double ahead = s->rateHz * LFO_LEAD_SECONDS * l->lead * (s->envMode ? 2.0 : 1.0);

        l->lead   = 0.0;
        l->phase += ahead;
        l->run   += ahead;
        l->phase -= floor(l->phase);
    }

    if (l->wraps) {
        l->wraps = false;
        l->seen += 1.0;
    }
    l->spent   = !l->loops && (l->run >= 1.0);  // notes §2: one whole cycle from where it started
    double v   = shape_value(l, s, l->phase);

    l->run    += inc;
    l->phase  += inc;
    l->lastInc = inc;

    if (l->phase >= 1.0) {
        l->phase -= floor(l->phase);
        l->wraps  = true;
        l->held   = random_bipolar(&l->noise);
        l->last   = l->target;
        l->target = l->held;
    }

    // notes §2: Env Mode is one cycle, lifted to sit on zero, and then nothing
    if (s->envMode) {
        if ((s->shape == 4) || (s->shape == 5)) {
            v = l->spent ? l->value : v;
        } else {
            // notes §2: spent, it rests where its cycle ended - the value just before its start
            v = (l->spent ? shape_value(l, s, (l->start > 0.0) ? (l->start - 1e-9) : (1.0 - 1e-9)) : v) + 1.0;
        }
    }
    l->value   = v;
    return v;
}

double ti_lfo_ahead(const tTiLfo * l, const tTiLfoShape * s) {
    if (s->envMode || (s->shape == 4) || (s->shape == 5)) {
        return l->value;   // one-shot and random shapes: as they stand
    }
    double p = l->phase - l->lastInc + (s->rateHz * LFO_LEAD_SECONDS);

    return shape_value(l, s, p - floor(p));
}
