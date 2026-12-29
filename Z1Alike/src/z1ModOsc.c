/*
 * Z1Alike - the MOD oscillator (Ring, Cross, Sync).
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
// Notes: Docs/code-notes/z1ModOsc.md - "// notes §k" refers there.

#include "../../Shared/pzParts.h"
#include "z1ModOsc.h"

#define SOFTEN_TOP         (128.1)   // notes §12: the note at which Sync's softeners close
#define SOFTEN_SPAN        (8.0)
#define RING_CARRIER       (2.0)     // notes §7: the carrier at no depth, Type 1, against the Cross carrier
#define RING_CARRIER_2     (0.5)     // Type 2's, of Type 1's
#define RING_PRODUCT       (0.928)   // the product with the input, both types
#define SAW_SLOPE          (0.125)   // notes §13: Wave Edge 0, and what 99 adds
#define SAW_SLOPE_SWING    (64.0)
#define MOD_LEVEL          (0.55)    // notes §9: against the Standard oscillator
#define CROSS_SWING        (0.9317)  // notes §8: Cross's push at full depth, 22.4 kHz
#define CROSS_START        (0.25)    // and where its carrier starts
#define CROSS_CURVE        (3.0)     // and the power of the depth it grows by
#define SQUARE_STEEP       (16.0)

enum {
    TYPE_RING,
    TYPE_CROSS,
    TYPE_SYNC
};
enum {
    INPUT_OSC,
    INPUT_FEEDBACK,
    INPUT_NOISE,
    INPUT_SUB
};
enum {
    CARRIER_SINE,
    CARRIER_SAW,
    CARRIER_SQUARE,
    CARRIER_TRIANGLE
};
enum {
    SLAVE_SAW,
    SLAVE_TRIANGLE,
    SLAVE_SQUARE,
    SLAVE_SINE
};

static double softener(double shape, double note) {   // notes §12
    double dial = pz_limit(round(shape), 0.0, 99.0);
    double size = fmax(dial, floor(7.0 + (0.6 * dial))) * fmax(0.0, SOFTEN_TOP - note) / (99.0 * SOFTEN_SPAN);

    return size * size;
}

tZ1ModOscSet z1_mod_osc_set(const tZ1ModOscSound * s, double increment, double note, double masterNote, double eg, double source) {
    double       edge = pz_limit(round(s->sawEdge), 0.0, 99.0) / 99.0;
    tZ1ModOscSet set  = {
        .step         = pz_limit(increment,                                                                                              1e-9, 1.0),
        .depth        = pz_limit(pz_share_up(s->depth) + (pz_share(s->depthEgAmount) * eg) + (pz_share(s->depthAmount) * source),         0.0, 1.0),
        .onset        = softener(s->syncShape,                                                                                    note),
        .ending       = softener(s->syncShape,                                                                                    masterNote),
        .sawSlope     = SAW_SLOPE + (SAW_SLOPE_SWING * edge * edge),
        .push         = CROSS_SWING,
        .type         = s->type,
        .input        = s->input,
        .ringCarrier  = s->ringCarrier,
        .crossCarrier = s->crossCarrier,
        .slaveWave    = s->slaveWave,
        .ringType     = s->ringType
    };

    return set;
}

static double input_of(const tZ1ModOscSet * s, const tZ1ModOscInputs * in) {
    switch (s->input) {
        case INPUT_FEEDBACK:
            return in->feedback;

        case INPUT_NOISE:
            return in->noise;

        case INPUT_SUB:
            return in->sub;

        default:
            return in->osc1;
    }
}

static double master_of(const tZ1ModOscSet * s, const tZ1ModOscInputs * in) {   // notes §12: an oscillator's phase, else the signal
    return (s->input == INPUT_OSC) ? in->osc1Phase : ((s->input == INPUT_SUB) ? in->subPhase : input_of(s, in));
}

static double carrier(const tZ1ModOscSet * s, int wave, double phase) {
    switch (wave) {
        case CARRIER_SAW:
            return phase * pz_ease_twice(s->sawSlope * (1.0 - fabs(phase)));   // notes §13

        case CARRIER_SQUARE:
            return pz_square(pz_round_sine(phase), SQUARE_STEEP);

        case CARRIER_TRIANGLE:
            return 1.0 - (2.0 * fabs(phase));

        default:
            return pz_round_sine(phase);
    }
}

static double ring(tZ1ModOsc * o, const tZ1ModOscSet * s, double x) {   // notes §7: the carrier fades into its product with the input
    pz_step(&o->ring, s->step);

    double wave    = carrier(s, s->ringCarrier, o->ring);
    double product = pz_clip(RING_PRODUCT * wave * x);
    double plain   = (1.0 - s->depth) * wave;
    double mixed   = (s->ringType == 0) ? (plain + (s->depth * product))
                                        : ((RING_CARRIER_2 * plain) + (s->depth * 2.0 * product * (1.0 - fabs(product))));

    return pz_clip(RING_CARRIER * mixed / Z1_MOD_RING_HEADROOM);
}

static double cross(tZ1ModOsc * o, const tZ1ModOscSet * s, double x) {   // notes §8: so many hertz either way, whatever the pitch
    pz_step(&o->cross, s->step + (s->push * pow(o->depth, CROSS_CURVE) * x));
    return carrier(s, s->crossCarrier, o->cross);
}

static double sync(tZ1ModOsc * o, const tZ1ModOscSet * s, double master) {   // notes §12
    double before = o->master;

    o->master = master;

    if ((before <= 0.0) && (master >= 0.0)) {
        o->sync = 0.0;
    } else {
        pz_step(&o->sync, s->step);
    }
    double start  = pz_limit(s->onset * fabs(before), 0.0, 1.0);
    double onset  = pz_ease_twice(start * start);
    double ending = pz_ease_twice(s->ending * (1.0 - fabs(o->sync)));

    switch (s->slaveWave) {
        case SLAVE_TRIANGLE:
            return 1.0 - (2.0 * fabs(onset * o->sync));

        case SLAVE_SQUARE:   // low first
            return ((o->sync >= 0.0) ? -1.0 : 1.0) * onset * ending * pz_ease_twice(s->ending * fabs(o->sync));

        case SLAVE_SINE:
            return onset * pz_round_sine(o->sync);

        default:
            return onset * ending * o->sync;
    }
}

double z1_mod_osc_next(tZ1ModOsc * o, const tZ1ModOscSet * s, const tZ1ModOscInputs * in) {
    double x = pz_clip(input_of(s, in));
    double out;

    if (!o->started) {
        o->started = true;
        o->depth   = s->depth;
        o->cross   = CROSS_START;
    }

    if (s->type == TYPE_RING) {
        out = ring(o, s, x);
    } else if (s->type == TYPE_CROSS) {
        out = cross(o, s, x);
    } else {
        out = sync(o, s, pz_clip(master_of(s, in)));
    }
    pz_glide(&o->depth, s->depth, PZ_GLIDE);
    return MOD_LEVEL * out;
}

void z1_mod_osc_reset(tZ1ModOsc * o) {
    *o = (tZ1ModOsc){
        0
    };
}

void z1_mod_osc_restart(tZ1ModOsc * o) {
    o->master = 0.0;
    o->sync   = 0.0;
    o->cross  = CROSS_START;
    o->ring   = 0.0;
}
