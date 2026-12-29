/*
 * ProphAlike - the Standard oscillator (saw and pulse).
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
// Notes: Docs/code-notes/prophStdOsc.md - "// notes §k" refers there.

#include "../../Shared/pzParts.h"
#include "prophStdOsc.h"

#define SLOPE_REACH    (0.5875)    // notes §2: the step at which a corner would take the whole cycle
#define SLOPE_SCALE    (0.5286)    // and a corner's growth with every octave below it
#define SLOPE_MOST     (1000.0)
#define SINE_FROM      (0.0309)    // notes §2: the step above which a sine takes over from the ramp
#define SINE_OCTAVE    (0.1868)    // its share of it an octave
#define RAMP_CENTRE    (0.3)

tProphStdOscSet proph_std_osc_set(const tProphStdOscSound * sound, double increment) {
    double          step  = pz_limit(increment, 1e-9, 1.0);
    double          reach = SLOPE_SCALE * fmax(0.0, log2(SLOPE_REACH / step));
    double          ramp  = pz_share_up(sound->rampLevel);
    double          round = pz_limit(SINE_OCTAVE * log2(step / SINE_FROM), 0.0, 1.0);
    tProphStdOscSet s     = {
        .step   = step,
        .slope  = fmin(SLOPE_MOST,                                       reach * reach * reach * reach) * pz_limit(sound->edge,           1.0, 99.0) / 99.0,
        .second = sound->pulse ? -0.5 : 0.5,
        .saws   = (sound->pulse ? 1.0 : 0.5) * pz_limit(sound->waveLevel,                                                   0.0, 99.0) / 99.0,
        .ramp   = ramp * (1.0 - round),
        .sine   = ramp * round,
        .form   = pz_share(sound->waveForm)
    };

    return s;
}

void proph_std_osc_glide(tProphStdOsc * o, const tProphStdOscSet * s) {
    pz_glide(&o->form, s->form, PZ_GLIDE);
}

static double soft_saw(double phase, double slope) {   // notes §1
    return phase * pz_ease_twice(slope * (1.0 - fabs(phase)));
}

double proph_std_osc_next(tProphStdOsc * o, const tProphStdOscSet * s) {
    pz_step(&o->phase, s->step);

    double other = pz_wrap(o->phase + o->form + s->second - 0.5);
    double out   = s->saws * ((0.5 * soft_saw(o->phase, s->slope)) + (s->second * soft_saw(other, s->slope)));

    if (s->ramp > 0.0) {   // notes §1: the hills of two parabolas
        double hill = 0.5 - fabs(other);

        out += s->ramp * (RAMP_CENTRE - (o->phase * o->phase) + (hill * hill));
    }

    if (s->sine > 0.0) {
        out += 0.25 * s->sine * pz_round_sine(pz_wrap(o->phase - 0.5));
    }
    return pz_clip(out);
}

void proph_std_osc_reset(tProphStdOsc * o) {
    *o = (tProphStdOsc){
        0
    };
}

void proph_std_osc_restart(tProphStdOsc * o) {
    o->phase = 0.0;
}
