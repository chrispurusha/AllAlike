/*
 * ProphAlike - the VPM oscillator (variable phase modulation).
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
// Notes: Docs/code-notes/prophVpmOsc.md - "// notes §k" refers there.

#include "../../Shared/pzParts.h"
#include "prophVpmOsc.h"

#define TRACK_KEY       (67.0)       // notes §2: Key Track's and Int.KTrk's centre
#define TRACK_MOST      (12.0)
#define PITCH_RANGE     (128.0)      // semitones a full Pitch Mod moves
#define TOP_NOTE        (134.03)     // the modulator's highest pitch
#define FOLDS_LEAST     (1.125)      // notes §2: Table Shape 0
#define FOLDS_MOST      (16.0)
#define SQUARE_STEEP    (256.0)

enum {
    WAVE_SINE,
    WAVE_SAW,
    WAVE_TRIANGLE,
    WAVE_SQUARE,
    WAVE_OTHER
};

static double moved_level(double dial, double egDial, double eg, double sourceDial, double source) {   // notes §4
    return pz_limit(pz_share_up(dial) + (pz_share(egDial) * eg) + (pz_share(sourceDial) * source), 0.0, 1.0);
}

tProphVpmOscSet proph_vpm_osc_set(const tProphVpmOscSound * sound, double increment, double note, const tProphVpmOscMods * m) {
    double          above  = note - TRACK_KEY;
    double          semis  = pz_limit(round(sound->semitone), -12.0, 96.0) + (pz_limit(round(sound->fine), -50.0, 50.0) / 100.0)
                             + pz_limit(pz_limit(round(sound->keyTrack), -99.0, 99.0) * above / 99.0, -TRACK_MOST, TRACK_MOST)
                             + (PITCH_RANGE * pz_share(sound->pitchAmount) * m->pitchSource);
    double          egDial = pz_limit(sound->modulatorEgAmount + (sound->modulatorEgKeyTrack * above / 12.0), -99.0, 99.0);   // notes §4a
    double          shape  = moved_level(sound->tableShape, sound->shapeLfoAmount, m->shapeLfo, sound->shapeAmount, m->shapeSource);
    double          step   = pz_limit(increment, 1e-9, 1.0);
    tProphVpmOscSet s      = {
        .carrierStep    = step,
        .modulatorStep  = pz_limit(step * exp2(fmin(semis,                   TOP_NOTE - note) / 12.0),            1e-9,                   1.0),
        .carrierLevel   = moved_level(sound->carrierLevel,                   sound->carrierEgAmount,    m->carrierEg,   sound->carrierAmount,  m->carrierSource),
        .modulatorLevel = moved_level(sound->modulatorLevel,                 egDial,                    m->modulatorEg, sound->modulatorAmount,m->modulatorSource),
        .feedback       = pz_limit(round(sound->feedback),                                         0.0,   99.0) / 99.0,
        .folds          = FOLDS_LEAST + ((FOLDS_MOST - FOLDS_LEAST) * shape),
        .carrierWave    = sound->carrierWave,
        .modulatorWave  = sound->modulatorWave
    };

    return s;
}

static double sine(double phase) {
    return sin(M_PI * phase);
}

static double modulator_wave(int wave, double phase, double other) {
    switch (wave) {
        case WAVE_SAW:
            return phase;

        case WAVE_TRIANGLE:
            return pz_triangle(phase);

        case WAVE_SQUARE:
            return (phase >= 0.0) ? 1.0 : -1.0;

        case WAVE_OTHER:
            return pz_clip(other);

        default:
            return sine(phase);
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

double proph_vpm_osc_next(tProphVpmOsc * o, const tProphVpmOscSet * s, double other) {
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
    pz_step(&o->carrier, s->carrierStep);

    double pushed = (o->modulatorLevel * modulator_wave(s->modulatorWave, o->modulator, other)) + (s->feedback * o->out);
    double phase  = pz_wrap(o->carrier + pushed);

    o->out = o->carrierLevel * window(phase) * carrier_wave(s->carrierWave, pz_wrap(o->folds * phase));
    return o->out;
}

void proph_vpm_osc_reset(tProphVpmOsc * o) {
    *o = (tProphVpmOsc){
        0
    };
}

void proph_vpm_osc_restart(tProphVpmOsc * o) {
    o->carrier   = 0.0;
    o->modulator = 0.0;
    o->out       = 0.0;
}
