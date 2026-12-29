/*
 * ProphAlike - the Pluck oscillator: a string.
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

// Notes: Docs/code-notes/prophPluckOsc.md - "// notes §k" refers there.

#include <string.h>

#include "prophPluckOsc.h"

#define PERIOD_MOST     (5870.0)         // notes §3: samples
#define PERIOD_AT_60    (733.877)        // on the scale the Keyboard Tracks turn on
#define TRACK_KEY       (88.0)           // notes §5: where the Loss and Inharmonicity Keyboard Tracks cross
#define DECAY_KEY       (64.0)           // and the Decay's and Release's
#define STIFFEST        (0.95)
#define PLACE_MOST      (0.996)
#define LOOP_OWN        (3.00)           // notes §3: the samples the loop takes besides its sides and its filters
#define UP_LEAST        (1.0 / 2048.0)   // notes §4: the push's slopes
#define UP_MOST         (0.25)
#define DOWN_LEAST      (1.0 / 4096.0)
#define DOWN_MOST       (0.1255)
#define EDGE_LEAST      (1.0 / 128.0)
#define EDGE_MOST       (0.75)

// ---- the settings --------------------------------------------------------------------------------------------------

static double by_velocity(double control, double curve) {   // notes §4: what a Velocity Control leaves of its dial
    double size = fabs(pz_share(control));

    return 1.0 - (size * ((control >= 0.0) ? (1.0 - curve) : curve));
}

static double cubed(double v) {
    return v * v * v;
}

static double between(double least, double most, double share) {
    return least + ((most - least) * share);
}

// notes §3: what else the stiffness does to the length, in samples: a little everywhere, and more once it is nearly full
static double stiff_trim(double stiffness) {
    static const double kAt[5]   = {0.900, 0.910, 0.927, 0.940, 0.950};
    static const double kTrim[5] = {0.1, 0.6, -4.1, 1.0, 1.7};
    double              bow      = 0.5 * stiffness * stiffness;
    int                 i        = 0;

    if (stiffness <= kAt[0]) {
        return bow;
    }

    while ((i < 3) && (stiffness > kAt[i + 1])) {
        i++;
    }
    return bow + kTrim[i] + ((kTrim[i + 1] - kTrim[i]) * pz_limit((stiffness - kAt[i]) / (kAt[i + 1] - kAt[i]), 0.0, 1.0));
}

tProphPluckOscSet proph_pluck_osc_set(const tProphPluckOscSound * s, double increment, int note, double velocity, bool held,
                                      double positionMod, double lossMod, double noiseShare) {
    double            period    = (increment > 0.0) ? fmin(2.0 / increment, PERIOD_MOST) : PERIOD_MOST;
    double            pitch     = (increment > 0.0) ? (60.0 + (12.0 * log2(PERIOD_AT_60 * increment / 2.0))) : note;   // notes §5: the sounding pitch
    double            track     = (pitch - TRACK_KEY) / 128.0;
    double            keys      = (DECAY_KEY - note) * 2.0 / 127.0;                                                    // the key played
    double            hard      = cubed(velocity);
    double            attack    = pz_share_up(s->attackLevel) * pz_share_up(s->attackLevel) * by_velocity(s->attackLevelVelocity, hard);
    double            noise     = pz_share_up(s->noiseLevel);
    double            place     = pz_limit((pz_share_up(s->position) * by_velocity(s->positionVelocity, hard * hard)) + (pz_share(s->positionAmount) * positionMod), 0.0, PLACE_MOST);
    double            loss      = pz_limit(pz_share_up(s->loss) + (pz_share(s->lossTrack) * track) + (pz_share(s->lossAmount) * lossMod), 0.0, 1.0);
    double            stiffness = pz_limit(pz_share_up(s->inharmonicity) + (pz_share(s->inharmonicityTrack) * track), 0.0, STIFFEST);
    double            length    = fmax(1.0, period - pz_pluck_dull_delay(1.0 - loss) - (PZ_PLUCK_STIFF * pz_pluck_stiff_delay(stiffness)) - LOOP_OWN + stiff_trim(stiffness));
    double            down      = pz_share_up(s->curveDown) * by_velocity(s->curveDownVelocity, hard);
    double            left      = held ? (pz_ease(pz_share_up(s->decay)) + (pz_share(s->decayTrack) * keys))
                                       : (cubed(pz_share_up(s->release)) + (pz_share(s->releaseTrack) * keys));
    tProphPluckOscSet set       = {
        .string = {
            .near         = fmax(1.0,                                                                           length * 0.5 * (1.0 - place)),// notes §3: the string is struck at its middle at Position 0
            .far          = fmax(1.0,                                                                           length * 0.5 * (1.0 + place)),
            .loop         = pz_limit(left,                                                                                                0.0,                         1.0),
            .stiffness    = stiffness,
            .brightness   =                                                                         1.0 - loss,
            .noiseLevel   = attack * noise * by_velocity(s->noiseLevelVelocity,                                 hard),
            .level        =                                                       0.5 * attack * (1.0 - noise),
            .noiseType    = (tPzPluckNoiseType)pz_limit(s->noiseFilterType,                                                                 0,                           2),
            .noiseTuning  = pz_share_up(s->noiseFc) * pz_share_up(s->noiseFc) * by_velocity(s->noiseFcVelocity, hard),
            .noiseDamping =                                                  1.0 - (pz_limit(s->noiseResonance,                           0.0,                99.0) / 99.0),
            .edge         = between(EDGE_LEAST,                                                                 EDGE_MOST,                    cubed(pz_share_up(s->edge))),
            .noiseShare   = noiseShare
        },
        .up     = between(UP_LEAST, UP_MOST, pz_share_up(s->curveUp) * by_velocity(s->curveUpVelocity, hard)),
        .down   = between(DOWN_LEAST, DOWN_MOST, down * down),
        .held   = held
    };

    return set;
}

// ---- a sample ------------------------------------------------------------------------------------------------------

static double push(tProphPluckOsc * o, const tProphPluckOscSet * s) {   // notes §4: up while it climbs, then down to nothing
    if (!s->held) {
        o->held = false;
        o->push = 0.0;
        return 0.0;
    }

    if (!o->held) {
        o->held  = true;
        o->climb = 0.0;
    }
    o->climb = fmin(1.0, o->climb + s->up);

    double next = o->push + ((o->climb < 1.0) ? s->up : -s->down);

    o->push  = ((next < 0.0) || (next > 1.0)) ? 0.0 : next;
    return o->push;
}

double proph_pluck_osc_next(tProphPluckOsc * o, const tProphPluckOscSet * s) {
    tPzPluck * string = &o->string;

    pz_pluck_follow(string, &s->string);

    double     noise  = pz_pluck_attack(string, &s->string, pz_pluck_white(string, &s->string));
    double     edge   = pz_pluck_rounded(string, &s->string, push(o, s));

    pz_pluck_strike(string, (noise + s->string.level) * edge);
    return pz_pluck_round(string, &s->string, pz_pluck_read(string, fmax(1.0, string->near)), string->far);
}

void proph_pluck_osc_strike(tProphPluckOsc * o) {
    o->held = false;
}

void proph_pluck_osc_reset(tProphPluckOsc * o, uint32_t seed) {
    memset(o, 0, sizeof(*o));
    pz_pluck_reset(&o->string, seed);
}
