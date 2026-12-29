/*
 * Z1Alike - the Brass oscillator: the shared brass model (Shared/pzBrass), set from the panel's controls and the pitch.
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

// Notes: Docs/code-notes/z1BrassOsc.md - "// notes §k" refers there.

#include <stddef.h>

#include "z1BrassOsc.h"

#define PERIOD_KEY       (60.0)
#define PERIOD_AT        (183.469)    // notes §3: the period at that key, in samples
#define FIRST_KEY        (24.0)       // notes §3: the keys the bore's curves were taken over
#define LAST_KEY         (96.0)
#define ZONE_JUMP        (0.08)       // notes §3: a length this much off the last note's is another partial
#define NOISE_MOST       (0.5)        // notes §5: the noise at 99, against the pressure
#define TONE_TOP         (1.07)       // notes §5: the open bell's pitch at Tone 99, the dial cubed
#define TONE_LEAST       (0.001)      // notes §5: and its least, which keeps the bore's offset out
#define DAMPING_TOP      (0.885)      // notes §5: the bell's damping at Resonance 0
#define MUTE_LEAST       (0.02)
#define MUTE_MOST        (0.1)
#define DAMPING_SPAN     (0.969)
#define PRESSURE_KEYS    (63.5)        // notes §4a: keys over which the pressure's key slope runs in full
#define LENGTH_GLIDE     (1.0 / 341.0) // notes §3
#define PRESSURE_TRIM    (0.74)        // notes §3a: semitones from full pressure to none

// notes §8: what an instrument type sets
typedef struct {
    double lipGain, lipDamping, lipTune, lipTuneKey;   // §8a
    double pressure, pressureKey, pressureFrom;        // §4a
    double lipDrive, joint[3];                         // the pressure into the lip filter, and the three joints of the bore
    double boreOctaves, boreDamping, boreReturn;       // §3, §1: its low-pass and what it returns
    double fraction[6];                                // §3
    double level;                                      // §8b
} tBrassType;

static const tBrassType kTypes[Z1_BRASS_TYPES] = {
    {32, 98, -47, 34, 17, -18, 28, 99, {68, -17, 25},   0,  0, 70, {-0.1547, -0.1849, -0.1602,  0.0198,  0.0574, -0.0094}, 1.0},
    {45, 98, -13, 12, 10,  -8,  3, 60, {80,   0,  0}, -11, 42, 70, {-0.1547, -0.1404, -0.0224,  0.0442,  0.0011, -0.0915}, 1.0},
    {31, 97, -17, 11, 32, -24,  0, 99, {53, -32, 11}, -30, 19, 74, {-0.1209, -0.0906, -0.0459,  0.0165, -0.0036, -0.0213}, 1.0},
    {46, 98, -26, 33, 18, -13,  2, 85, { 0, -30, 70},  17, 30, 57, {-0.2633, -0.1219, -0.1549, -0.1898,  0.1297,  0.2115}, 1.0},
    {25, 98, -11,  7, 25, -13, 14, 81, {34, -10,  2},   0, 20, 60, {-0.1740, -0.0413, -0.0416, -0.0224, -0.0147, -0.0105}, 3.0},
    {72, 98,   1,  0, 50, -74, 50, 70, { 0,   0,  0},   0,  0, 50, {-0.1731, -0.0426, -0.0356, -0.0099, -0.0122, -0.0143}, 3.0},
};

// notes §3: the whole periods the bore holds, up to and including each key
static const struct {
    int to, first, others;   // Brass1's, and the other types'
}                       kPeriods[]             = {
    {35, 1, 1}, {41, 2, 2}, {53, 3, 3}, {58, 4, 4}, {65, 3, 3}, {70, 4, 4}, {71, 5, 5}, {72, 5, 6}, {73, 5, 5}, {77, 5, 6}, {82, 6, 8}, {83, 7, 10}, {84, 7, 12}, {85, 7, 10}, {89, 8, 12}, {127, 8, 16},
};

static double key_of(double increment) {
    return (increment > 0.0) ? (PERIOD_KEY + (12.0 * log2(PERIOD_AT * increment / 2.0))) : PERIOD_KEY;
}

static const tBrassType * type_of(const tZ1BrassOscSound * s) {
    return &kTypes[(s->instrumentType < 0) ? 0 : ((s->instrumentType >= Z1_BRASS_TYPES) ? (Z1_BRASS_TYPES - 1) : s->instrumentType)];
}

static double periods_held(const tBrassType * t, double increment) {   // notes §3
    double key = round(key_of(increment)), x = (pz_limit(key, FIRST_KEY, LAST_KEY) - PERIOD_KEY) / 36.0, fraction = 0.0;
    size_t zone = 0;

    while (((double)kPeriods[zone].to < key) && (zone < (sizeof(kPeriods) / sizeof(kPeriods[0])) - 1)) {
        zone++;
    }

    for (int i = 5; i >= 0; i--) {
        fraction = (fraction * x) + t->fraction[i];
    }

    return ((t == kTypes) ? kPeriods[zone].first : kPeriods[zone].others) + fraction;
}

static double full_pressure(const tBrassType * t, double key) {   // notes §4a: 0..1
    return pz_limit((t->pressure + (t->pressureKey * fmax(0.0, key - 28.0 - t->pressureFrom) / PRESSURE_KEYS)) / 99.0, 0.0, 1.0);
}

tZ1BrassOscSet z1_brass_osc_set(const tZ1BrassOsc * o, const tZ1BrassOscSound * s, double increment, double held, const tZ1BrassOscMods * m, double noiseShare) {
    const tBrassType * t        = type_of(s);
    double             key      = key_of(held);
    double             octaves  = (key - PERIOD_KEY) / 12.0;
    double             egAmount = pz_limit(s->pressureEgAmount + (s->pressureEgModAmount * m->pressureEgMod), 0.0, 99.0);
    double             pressure = pz_limit(((egAmount * m->pressureEg) + (s->pressureLfoAmount * m->pressureLfo) + (s->pressureAmount * m->pressureSource) + (s->pressureAmount2 * m->pressureSource2)) / 99.0, 0.0, 1.0);
    double             bend     = exp2((m->smooth + (PRESSURE_TRIM * (1.0 - pressure))) / 12.0);   // notes §7, §3a
    double             cycles   = (increment > 0.0) ? (increment * bend / 2.0) : (1.0 / PERIOD_AT);
    double             period   = (held > 0.0) ? (2.0 / (held * bend)) : PERIOD_AT;
    double             blown    = pressure * full_pressure(t, key);                                                     // notes §4a
    double             lipGain  = 0.14 + (0.667 * t->lipGain / 99.0) + (0.65 * blown) - (0.2 * 12.0 * octaves / 127.0); // notes §8a
    double             lipTune  = -0.17 + (4.0 * t->lipTune / 99.0) + (0.5 * t->lipTuneKey / 99.0 * exp2(octaves));
    double             tone     = pz_share_up(s->bellTone);
    tZ1BrassOscSet     set      = {
        .model = {
            .length      = pz_limit(period * o->periods,                                                             1.0, PZ_BRASS_LONGEST),// notes §3
            .lengthGlide = LENGTH_GLIDE,
            .pressure    = blown,
            .breath      = blown,
            .noise       = NOISE_MOST * pz_share_up(s->noiseLevel),
            .noiseShare  = noiseShare,
            .lipPush     = t->lipDrive / 99.0,
            .lipTuning   = pz_two_pole_at(cycles * exp2(lipTune / 12.0)),
            .lipDamping  =                                      0.1 * (1.0 - (t->lipDamping / 99.0)),
            .lipGain     = pz_limit(lipGain,                                                                         0.0, 1.0),
            .lip         = pz_limit(pz_share_up(s->lip) + (s->lipAmount / 99.0 * m->lipSource),                      0.0, 1.0),
            .joint       = {t->joint[0] / 99.0,                                                       t->joint[1] / 99.0, t->joint[2] / 99.0},
            .boreTuning  = pz_two_pole_at(cycles * exp2(-t->boreOctaves / 99.0)),
            .boreDamping =                                             1.0 - (t->boreDamping / 99.0),
            .boreReturn  = t->boreReturn / 99.0,
            .bellTuning  = s->bellType ? (MUTE_LEAST + ((MUTE_MOST - MUTE_LEAST) * tone)) : fmin(1.0, fmax(TONE_LEAST,    TONE_TOP * tone * tone * tone)),// notes §5
            .bellDamping = DAMPING_TOP * (1.0 - (DAMPING_SPAN * pz_share_up(s->bellResonance))),
            .mute        = (s->bellType != 0)
        },
        .gain  = t->level
    };

    return set;
}

double z1_brass_osc_next(tZ1BrassOsc * o, const tZ1BrassOscSet * s) {
    return pz_brass_next(&o->model, &s->model) * s->gain;
}

void z1_brass_osc_start(tZ1BrassOsc * o, const tZ1BrassOscSound * s, double increment) {
    double periods = periods_held(type_of(s), increment);

    if ((o->periods <= 0.0) || (fabs((periods / o->periods) - 1.0) > ZONE_JUMP)) {   // notes §3: another partial, the other line
        pz_brass_other_line(&o->model);
    }
    o->periods = periods;
}

void z1_brass_osc_reset(tZ1BrassOsc * o, uint32_t seed) {
    pz_brass_reset(&o->model, seed);
    o->periods = 0.0;
    o->primed  = true;
}
