/*
 * Z1Alike - the VPM oscillator.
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
// Notes: Docs/code-notes/z1VpmOsc.md - "// notes §k" refers there.

#include "../../Shared/pzParts.h"
#include "z1VpmOsc.h"

#define TRACK_KEY       (67.0)       // notes §2: Key Track's and Int.KTrk's centre
#define TRACK_MOST      (12.0)
#define PITCH_RANGE     (128.0)      // semitones a full Pitch Mod moves
#define TOP_NOTE        (134.03)     // the modulator's highest pitch
#define FM_TOP          (0.4)        // notes §7: the step Mod Level 99 adds at a wave's peak, 9.6 kHz
#define FOLDS_MOST      (16.0)       // notes §8: Table Shape 99, and each type's 0
#define FOLDS_TYPE1     (1.0)
#define FOLDS_TYPE2     (1.125)
#define SQUARE_STEEP    (256.0)

enum {
    WAVE_SINE,
    WAVE_SAW,
    WAVE_TRIANGLE,
    WAVE_SQUARE,
    WAVE_OTHER
};

typedef struct {
    double dial, value;
} tMove;

static double moved_level(double dial, tMove a, tMove b, tMove c) {   // notes §4, §4b
    return pz_limit(pz_share_up(dial) + (pz_share(a.dial) * a.value) + (pz_share(b.dial) * b.value) + (pz_share(c.dial) * c.value), 0.0, 1.0);
}

tZ1VpmOscSet z1_vpm_osc_set(const tZ1VpmOscSound * s, double increment, double note, const tZ1VpmOscMods * m) {
    double       above  = note - TRACK_KEY;
    double       step   = pz_limit(increment, 1e-9, 1.0);
    double       semis  = pz_limit(round(s->semitone), -12.0, 96.0) + (pz_limit(round(s->fine), -50.0, 50.0) / 100.0)
                          + pz_limit(pz_limit(round(s->keyTrack), -99.0, 99.0) * above / 99.0, -TRACK_MOST, TRACK_MOST)
                          + (PITCH_RANGE * ((pz_share(s->pitchAmount) * m->pitchSource) + (pz_share(s->pitchAmount2) * m->pitchSource2)));
    double       egDial = pz_limit(s->modulatorEgAmount + (s->modulatorEgKeyTrack * above / 12.0), -99.0, 99.0);   // notes §4a
    double       shape  = moved_level(s->tableShape, (tMove){s->shapeLfoAmount, m->shapeLfo}, (tMove){s->shapeAmount, m->shapeSource}, (tMove){s->shapeAmount2, m->shapeSource2});
    double       least  = (s->shapeType != 0) ? FOLDS_TYPE2 : FOLDS_TYPE1;
    tZ1VpmOscSet set    = {
        .carrierStep    = step,
        .modulatorStep  = pz_limit(step * exp2(fmin(semis,       TOP_NOTE - note) / 12.0),          1e-9,              1.0),
        .carrierLevel   = moved_level(s->carrierLevel,           (tMove){s->carrierEgAmount,m->carrierEg},(tMove){s->carrierAmount,m->carrierSource                 }, (tMove){s->carrierAmount2,   m->carrierSource2  }),
        .modulatorLevel = moved_level(s->modulatorLevel,         (tMove){egDial,            m->modulatorEg},(tMove){s->modulatorAmount, m->modulatorSource     }, (tMove){s->modulatorAmount2, m->modulatorSource2}),
        .feedback       =      0.5 * pz_limit(round(s->feedback),                      0.0, 99.0) / 99.0,
        .folds          = least + ((FOLDS_MOST - least) * shape),
        .carrierWave    = s->carrierWave,
        .modulatorWave  = s->modulatorWave,
        .windowed       = (s->shapeType != 0)
    };

    return set;
}

static double sine(double phase) {
    return sin(M_PI * phase);
}

static double modulator_wave(int wave, double phase, double other) {
    switch (wave) {
        case WAVE_SINE:
            return sine(phase);

        case WAVE_SAW:
            return phase;

        case WAVE_TRIANGLE:
            return pz_triangle(phase);

        case WAVE_SQUARE:
            return (phase >= 0.0) ? 1.0 : -1.0;

        default:
            return pz_clip(other);
    }
}

static double carrier_wave(int wave, double phase) {
    switch (wave) {
        case WAVE_SAW:
            return phase;

        case WAVE_TRIANGLE:
            return pz_triangle(phase);

        case WAVE_SQUARE:
            return pz_square(sine(phase), SQUARE_STEEP);

        default:
            return sine(phase);
    }
}

static double window(double phase) {   // notes §1: full over the middle of the cycle, down to nothing at its ends
    return fmin(1.0, 0.5 * (1.0 + pz_round_sine(pz_wrap(phase + 0.5))));
}

double z1_vpm_osc_next(tZ1VpmOsc * o, const tZ1VpmOscSet * s, double other) {
    if (!o->started) {
        o->started        = true;
        o->carrierLevel   = s->carrierLevel;
        o->modulatorLevel = s->modulatorLevel;
        o->folds          = s->folds;
    }
    pz_glide(&o->carrierLevel, s->carrierLevel, PZ_GLIDE);
    pz_glide(&o->modulatorLevel, s->modulatorLevel, PZ_GLIDE);
    pz_glide(&o->folds, s->folds, PZ_GLIDE);
    pz_step(&o->modulator, s->modulatorStep);

    double push  = FM_TOP * o->modulatorLevel * o->modulatorLevel * modulator_wave(s->modulatorWave, o->modulator, other);   // notes §7

    pz_step(&o->carrier, s->carrierStep + push);

    double phase = pz_wrap(o->carrier + (s->feedback * o->out));

    o->out = o->carrierLevel * (s->windowed ? window(phase) : 1.0) * carrier_wave(s->carrierWave, pz_wrap(o->folds * phase));
    return o->out;
}

void z1_vpm_osc_reset(tZ1VpmOsc * o) {
    *o = (tZ1VpmOsc){
        0
    };
}

void z1_vpm_osc_start(tZ1VpmOsc * o, double phase) {
    z1_vpm_osc_reset(o);
    o->modulator = phase;
}

void z1_vpm_osc_restart(tZ1VpmOsc * o, double phase) {
    o->carrier   = 0.0;
    o->modulator = phase;
    o->out       = 0.0;
}
