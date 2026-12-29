/*
 * ProphAlike - the MOD oscillator (ring, cross and sync modulation).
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
// Notes: Docs/code-notes/prophModOsc.md - "// notes §k" refers there.

#include "../../Shared/pzParts.h"
#include "prophModOsc.h"

#define ONSET_SLOPE     (30.2)      // notes §2: Sync, Shape 99
#define ENDING_NOTE     (128.0)     // the pitch at which a cycle's ending would take all of it
#define ENDING_SCALE    (32.0)      // semitones
#define SQUARE_STEEP    (16.0)

enum {
    TYPE_RING,
    TYPE_CROSS,
    TYPE_SYNC
};
enum {
    INPUT_OSC1,
    INPUT_FEEDBACK,
    INPUT_NOISE
};
enum {
    CARRIER_SINE,
    CARRIER_SAW,
    CARRIER_SQUARE
};

tProphModOscSet proph_mod_osc_set(const tProphModOscSound * sound, double increment, double note, double eg, double source) {
    double          shape = pz_share(fmax(1.0, sound->syncShape));
    double          below = fmax(0.0, (ENDING_NOTE - note) / ENDING_SCALE);
    tProphModOscSet s     = {
        .step         = pz_limit(increment,                                                                                                           1e-9, 1.0),
        .depth        = pz_limit(pz_share_up(sound->depth) + (pz_share(sound->depthEgAmount) * eg) + (pz_share(sound->depthAmount) * source),          0.0, 1.0),
        .onset        = ONSET_SLOPE * shape,
        .ending       = pow(below,                                                                                                            4.0) * shape,
        .type         = sound->type,
        .input        = sound->input,
        .ringCarrier  = sound->ringCarrier,
        .crossCarrier = sound->crossCarrier,
        .slaveWave    = sound->slaveWave
    };

    return s;
}

static double carrier(int wave, double phase) {
    if (wave == CARRIER_SAW) {
        return phase;
    }
    return (wave == CARRIER_SQUARE) ? pz_square(pz_round_sine(phase), SQUARE_STEEP) : pz_round_sine(phase);
}

static double sync(tProphModOsc * o, const tProphModOscSet * s, double master) {   // notes §1
    double before = o->master;

    o->master = master;

    if ((before <= 0.0) && (master >= 0.0)) {
        o->phase = 0.0;
    } else {
        pz_step(&o->phase, s->step);
    }
    double slave  = o->phase * pz_ease_twice(s->onset * fabs(before));

    return (s->slaveWave == 1) ? (0.5 - fabs(slave)) : (0.5 * slave * pz_ease_twice(s->ending * (1.0 - fabs(o->phase))));
}

double proph_mod_osc_next(tProphModOsc * o, const tProphModOscSet * s, const tProphModOscInputs * in) {
    double heard  = pz_clip((s->input == INPUT_FEEDBACK) ? in->feedback : ((s->input == INPUT_NOISE) ? in->noise : in->osc1));

    if (!o->started) {
        o->started = true;
        o->depth   = s->depth;
    }
    double pushed = o->depth * heard;

    pz_glide(&o->depth, s->depth, PZ_GLIDE);

    if (s->type == TYPE_SYNC) {   // notes §4: against OSC 1, its phase
        return sync(o, s, (s->input == INPUT_OSC1) ? pz_clip(in->osc1Phase) : heard);
    }

    if (s->type == TYPE_CROSS) {
        pz_step(&o->phase, s->step + pushed);
        return carrier(s->crossCarrier, o->phase);
    }
    pz_step(&o->phase, s->step);
    return pz_round_sine(heard * carrier(s->ringCarrier, o->phase));
}

void proph_mod_osc_reset(tProphModOsc * o) {
    *o = (tProphModOsc){
        0
    };
}

void proph_mod_osc_restart(tProphModOsc * o) {
    o->phase  = 0.0;
    o->master = 0.0;
}
