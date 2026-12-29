/*
 * ProphAlike - the Brass oscillator: the brass instruments.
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

// Notes: Docs/code-notes/prophBrassOsc.md - "// notes §k" refers there.

#include <string.h>

#include "prophBrassOsc.h"

#define PERIOD_AT_60    (183.469)   // notes §3: samples
#define LONG_KEY        (13.0)      // and the key below which the bore grows no longer
#define ZONES           (14)
#define ZONE_JUMP       (0.08)      // notes §3: a length this much off the last note's is another partial
#define NOISE_MOST      (0.02)      // notes §5
#define OPEN_MOST       (0.1)
#define MUTE_LEAST      (0.02)
#define MUTE_MOST       (0.1)
#define RESONANCE       (0.97)
#define REST_FRAMES     (8192)      // notes §6: long enough for the bore to settle
#define REST_BREATH     (0.408)
#define PER_MS(ms)    (1.0 / ((ms) * 48.0))

// notes §4: what makes each instrument type
static const struct {
    double glide;                          // of the bore's length
    double lipPush, lipDamping, lipGain;
    double lipCycles, boreCycles;          // notes §3: the two filters' pitch against the note's
    double joint[PZ_BRASS_JOINTS];
    double boreDamping, boreReturn;
    double breath, breathKeys, breathFrom; // notes §4a: at the pressure's top, what it loses over the keyboard, and from which key
}                   kTypes[PROPH_BRASS_TYPES] = {
    {PER_MS(7.1), 0.606, 0.0355, 1.000, 0.929, 1.111, {0.606, 0.202, 0.152}, 0.394, 0.505, 0.556, 0.000, 12.0},
    {PER_MS(7.1), 0.808, 0.0086, 1.000, 0.944, 1.048, {0.556, 0.303, 0.101}, 0.394, 0.455, 0.758, 0.808, 12.0},
    {PER_MS(5.3), 1.000, 0.0037, 0.808, 0.990, 1.150, {0.505, 0.202, 0.404}, 0.596, 0.606, 0.455, 0.404, 25.0},
    {PER_MS(7.1), 1.000, 0.0037, 0.606, 0.970, 1.000, {0.505, 0.404, 0.354}, 0.293, 0.606, 0.242, 0.152, 12.0},
};

// notes §3: how many of the note's periods the bore holds, by zones: up to a key, the periods less an end of so many samples
static const struct {
    double to, periods, end;
} kBore[PROPH_BRASS_TYPES][ZONES] = {
    { { 18, 0.958,   0.00}, { 19, 1.015,   0.00}, { 39, 0.974, -28.09}, { 46, 1.958, -19.29}, { 51, 2.958, -19.92}, {58, 1.938, -13.95},
       {77, 2.906, -8.18}, {87, 1.903, -8.24}, {88, 0.666, 0.00}, {97, 1.867, -7.00}, {101, 2.044, -10.31}, {111, 1.468, -0.48},
       {124, 1.579, -1.47}, {127, 1.784, -1.98}},
    { { 40, 0.966, -35.39}, { 47, 1.950, -27.48}, { 52, 2.921, -16.13}, { 59, 1.909, -13.49}, { 66, 2.894, -11.26}, {72, 3.863,  -8.12},
       {78, 2.871, -8.81}, {94, 1.866, -8.47}, {95, 1.498, 0.00}, {100, 1.742, -7.11}, {106, 1.357, -0.31}, {127, 1.260, 0.00}},
    { { 51, 2.038, -16.09}, { 66, 1.969,  11.37}, { 91, 2.078,  -2.88}, { 93, 1.903,   0.00}, {127, 1.834,   0.00}},
    { { 41, 1.881, -19.81}, { 48, 2.868, -16.73}, { 53, 3.873, -16.14}, { 72, 4.864, -16.10}, { 81, 5.804, -10.34}, {95, 6.763,  -8.59},
       {106, 6.551, -3.72}, {107, 6.019, 0.00}, {127, 6.336, -1.18}}
};

// notes §3a: cents, at every octave from key 24
static const double kPushedCents[2][7] = {
    { -90.0, -90.0, -70.0, -28.0, -10.0,  0.0, 0.0},
    {-100.0, -52.0, -31.0, -12.0, -10.0, -1.0, 0.0}
};
static const double kSoftCents[7]      = {-75.0, -16.0, 32.0, 29.0, 17.0, 16.0, 17.0};     // type 2: unblown,
static const double kHalfCents[7]      = {-31.0, -30.0, -30.0, -15.0, -5.0, 0.0, 6.0};     // half way to the pressure it speaks at,
static const double kHardCents[7]      = {-23.0, -11.0, -7.0, 40.0, 30.0, 16.0, 9.0};      // at full pressure,
static const double kLipCents[7]       = {40.0, 56.0, 50.0, 48.0, 42.0, -36.0, -36.0};     // and what the lip adds
#define SPEAKS    (0.6)

static double key_of(double step) {
    return (step > 0.0) ? (60.0 + (12.0 * log2(PERIOD_AT_60 * step / 2.0))) : 60.0;
}

static double by_octave(const double * cents, double key) {
    double x = pz_limit((key - 24.0) / 12.0, 0.0, 6.0);
    int    i = (int)fmin(x, 5.0);

    return cents[i] + ((x - i) * (cents[i + 1] - cents[i]));
}

static double pressure_bend(int type, double key, double pressure, double lip) {   // notes §3a: in semitones
    if (type < 2) {
        return (pressure - 0.7) * by_octave(kPushedCents[type], key) / 100.0;
    }

    if (type > 2) {
        return 0.0;
    }
    double bend = (lip - 0.8) * by_octave(kLipCents, key);

    if (pressure >= SPEAKS) {
        bend += by_octave(kHardCents, key) * (pressure - SPEAKS) / (1.0 - SPEAKS);
    } else {   // a parabola through the three
        double x = pressure / SPEAKS, soft = by_octave(kSoftCents, key), half = by_octave(kHalfCents, key);

        bend += (1.0 - x) * ((soft * (1.0 - (2.0 * x))) + (4.0 * half * x));
    }
    return bend / 100.0;
}

static int type_of(const tProphBrassOscSound * s) {
    return (int)pz_limit(s->instrumentType, 0, PROPH_BRASS_TYPES - 1);
}

static double periods_held(int type, double step) {   // notes §3
    double key  = pz_limit(round(key_of(step)), 0.0, 127.0);
    double low  = fmax(key, LONG_KEY);
    int    zone = 0;

    while (key > kBore[type][zone].to) {
        zone++;
    }
    return (kBore[type][zone].periods + (kBore[type][zone].end / (PERIOD_AT_60 * exp2((60.0 - low) / 12.0)))) * exp2((key - low) / 12.0);
}

tProphBrassOscSet proph_brass_osc_set(const tProphBrassOsc * o, const tProphBrassOscSound * s, double increment, double held, const tProphBrassOscMods * m, double noiseShare) {
    int               t        = type_of(s);
    double            key      = key_of(held);
    double            egAmount = pz_limit(s->pressureEgAmount + (s->pressureEgModAmount * m->pressureEgMod), 0.0, 99.0);
    double            blown    = ((egAmount * m->pressureEg) + (s->pressureLfoAmount * m->pressureLfo) + (s->pressureAmount * m->pressureSource)) / 99.0;
    double            pressure = pz_limit(blown, 0.0, 1.0);
    double            lip      = pz_limit(pz_share_up(s->lip) + (s->lipAmount / 99.0 * m->lipSource), 0.0, 1.0);
    double            bend     = exp2((m->smooth + pressure_bend(t, key, pressure, lip)) / 12.0);    // notes §7, §3a
    double            cycles   = (increment > 0.0) ? (increment * bend / 2.0) : (1.0 / PERIOD_AT_60);
    double            period   = (held > 0.0) ? (2.0 / (held * bend)) : PERIOD_AT_60;
    double            breath   = kTypes[t].breath - (kTypes[t].breathKeys * fmax(0.0, key - kTypes[t].breathFrom) / 127.0);
    double            tone     = pz_share_up(s->bellTone);
    tProphBrassOscSet set      = {
        .length      = pz_limit(period * o->periods,                                     1.0, PZ_BRASS_LONGEST),
        .lengthGlide = kTypes[t].glide,
        .pressure    = pressure,
        .breath      = pressure * fmax(0.0,                               breath) / 4.0,
        .noise       = NOISE_MOST * pz_share_up(s->noiseLevel),
        .noiseShare  = noiseShare,
        .lipPush     = kTypes[t].lipPush,
        .lipTuning   = pz_two_pole_at(kTypes[t].lipCycles * cycles),
        .lipDamping  = kTypes[t].lipDamping,
        .lipGain     = pressure * kTypes[t].lipGain,
        .lip         = lip,
        .joint       = {kTypes[t].joint[0],                               kTypes[t].joint[1], kTypes[t].joint[2]},
        .boreTuning  = pz_two_pole_at(kTypes[t].boreCycles * cycles),
        .boreDamping = kTypes[t].boreDamping,
        .boreReturn  = kTypes[t].boreReturn,
        .bellTuning  = s->bellType ? (MUTE_LEAST + ((MUTE_MOST - MUTE_LEAST) * tone)) : (OPEN_MOST * tone),   // notes §5
        .bellDamping = 1.0 - (RESONANCE * pz_share_up(s->bellResonance)),
        .mute        = s->bellType != 0
    };

    return set;
}

void proph_brass_osc_start(tProphBrassOsc * o, const tProphBrassOscSound * s, double increment) {
    double periods = periods_held(type_of(s), increment);

    if ((o->periods <= 0.0) || (fabs((periods / o->periods) - 1.0) > ZONE_JUMP)) {
        pz_brass_other_line(&o->model);
    }
    o->periods = periods;
}

void proph_brass_osc_reset(tProphBrassOsc * o, uint32_t seed) {
    pz_brass_reset(&o->model, seed);
    o->periods = 0.0;
    o->primed  = false;
}

// ---- at rest - notes §6 --------------------------------------------------------------------------------------------

void proph_brass_rest_set(tProphBrassRest * r, const tProphBrassOscSound * s, double increment, double restEg) {
    tProphBrassOscMods none = {0};
    tProphBrassOsc *   o    = &r->osc;
    double             was  = o->periods;

    o->periods  = periods_held(type_of(s), increment);
    tProphBrassOscSet  set  = proph_brass_osc_set(o, s, increment, increment, &none, 1.0);

    set.lipGain = kTypes[type_of(s)].lipGain * pz_limit(restEg, 0.0, 1.0);
    set.breath  = REST_BREATH;

    if (r->ready && (memcmp(&set, &r->set, sizeof(set)) == 0)) {
        o->periods = was;
        return;
    }
    proph_brass_osc_reset(o, 1);
    r->set      = set;
    r->left     = REST_FRAMES;
    r->ready    = true;
}

void proph_brass_rest_run(tProphBrassRest * r, uint32_t frames) {
    for ( ; (frames > 0) && (r->left > 0); frames--, r->left--) {
        (void)pz_brass_next(&r->osc.model, &r->set);
    }
}

void proph_brass_osc_prime(tProphBrassOsc * o, const tProphBrassRest * r) {
    tPzNoise noise = o->model.noise;

    *o             = r->osc;
    o->model.noise = noise;   // every voice keeps its own
    o->periods     = 0.0;
    o->primed      = true;
}
