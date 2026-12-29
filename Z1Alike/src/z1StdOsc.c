/*
 * Z1Alike - the Standard oscillator (saw and pulse).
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
// Notes: Docs/code-notes/z1StdOsc.md - "// notes §k" refers there.

#include "../../Shared/pzParts.h"
#include "z1StdOsc.h"

#define RAMP_CENTRE      (0.3)
#define HAND_FROM        (78.97)      // notes §10: above this key a sine grows against the triangle
#define HAND_SPAN        (21.0)       // semitones
#define HAND_SINE        (1.63)       // the sine across them, of the triangle's scale
#define HAND_TRIANGLE    (0.7)        // and what the triangle gives up
#define SINE_GAIN        (0.536)
#define TRIANGLE_GAIN    (0.535)
#define LIFT             (0.0328)     // notes §8: the saws' level against pitch
#define LIFT_BEND        (0.65)       // how it eases off near the top
#define LIFT_FLOOR       (0.5)
#define MIDDLE_C_HZ      (261.663)
#define MIDDLE_C_STEP    (2.0 * MIDDLE_C_HZ / 48000.0)
#define EDGE_LOW         (9.97)       // notes §13: an edge's steepness per Edge step in the lowest keys
#define EDGE_LOW_HZ      (605.6)      // above them it falls as the pitch, in hertz
#define EDGE_LOW_TOP     (48.5)       // to this note
#define EDGE_CURVE       (0.514)      // then its logarithm bends down with the octaves above middle C
#define EDGE_CURVE_1     (-0.9494)
#define EDGE_CURVE_2     (-0.0443)
#define EDGE_HIGH_HZ     (62.0)       // and falls as the pitch again at the very top
#define EDGE_OFFSET      (2.0)        // Edge 0 is two steps
#define SLOPE_MOST       (1024.0)

static double edge_slope(double edge, double octave) {   // notes §13
    double hertz = MIDDLE_C_HZ * exp2(octave);
    double low   = fmin(EDGE_LOW, EDGE_LOW_HZ / hertz);
    double high  = fmax(exp(EDGE_CURVE + (octave * (EDGE_CURVE_1 + (EDGE_CURVE_2 * octave)))), EDGE_HIGH_HZ / hertz);

    return fmin(SLOPE_MOST, (pz_limit(edge, 0.0, 99.0) + EDGE_OFFSET) * (((60.0 + (12.0 * octave)) < EDGE_LOW_TOP) ? low : high));
}

static double lift(double ratio) {   // notes §8
    double rise = LIFT * ratio;

    return (1.0 - LIFT) / fmax(LIFT_FLOOR, 1.0 - (rise / (1.0 + (LIFT_BEND * rise * rise))));
}

tZ1StdOscSet z1_std_osc_set(const tZ1StdOscSound * s, double increment) {
    double       step   = pz_limit(increment, 1e-9, 1.0);
    double       octave = log2(step / MIDDLE_C_STEP);
    double       hand   = fmax(0.0, (60.0 + (12.0 * octave) - HAND_FROM) / HAND_SPAN);
    double       ramp   = TRIANGLE_GAIN * pz_share_up(s->rampLevel);
    double       form   = pz_limit(s->waveForm, -99.0, 99.0);
    tZ1StdOscSet set    = {
        .step   = step,
        .slope  = edge_slope(s->edge,                                                         octave),
        .second = s->pulse ? -0.5 : 0.5,
        .saws   = (s->pulse ? 1.0 : 0.5) * lift(step / MIDDLE_C_STEP) * pz_limit(s->waveLevel,                           0.0,99.0) / 99.0,
        .ramp   =                                                       2.0 * ramp * fmax(0.0, 1.0 - (HAND_TRIANGLE * hand)),
        .sine   = (SINE_GAIN * pz_share_up(s->sineLevel)) + (0.5 * HAND_SINE * ramp * hand),
        .form   = (fabs(form) >= 99.0) ? copysign(1.0,                                        form) : (form / 100.0),
        .shift  = pz_share(s->phaseShift)
    };

    return set;
}

void z1_std_osc_glide(tZ1StdOsc * o, const tZ1StdOscSet * s) {
    pz_glide(&o->form, s->form, PZ_GLIDE);
}

static double soft_saw(double phase, double slope) {   // notes §1
    return phase * pz_ease(slope * (1.0 - fabs(phase)));
}

double z1_std_osc_next(tZ1StdOsc * o, const tZ1StdOscSet * s) {
    pz_step(&o->phase, s->step);

    double other = pz_wrap(o->phase + o->form + s->second - 0.5);
    double out   = s->saws * ((0.5 * soft_saw(o->phase, s->slope)) + (s->second * soft_saw(other, s->slope)));

    if ((s->ramp > 0.0) || (s->sine > 0.0)) {   // notes §1, §7: they enter upside down
        double at   = pz_wrap(o->phase + s->shift);
        double hill = 0.5 - fabs(pz_wrap(other + s->shift));

        out -= (s->ramp * (RAMP_CENTRE - (at * at) + (hill * hill))) + (s->sine * pz_round_sine(pz_wrap(at - 0.5)));
    }
    return pz_clip(out);
}

void z1_std_osc_reset(tZ1StdOsc * o) {
    *o = (tZ1StdOsc){
        0
    };
}

void z1_std_osc_restart(tZ1StdOsc * o) {
    o->phase = 0.0;
}
