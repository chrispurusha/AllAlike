/*
 * ProphAlike - the Reed oscillator: the wind instruments.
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

// Notes: Docs/code-notes/prophReedOsc.md - "// notes §k" refers there.

#include <string.h>

#include "prophReedOsc.h"

#define NOISE_MOST       (0.02)     // notes §2: the breath noise at 99, against the pressure
#define KEYS_EITHER      (36.0)     // notes §3b: of middle C
#define REST_KEY         (69.0)     // notes §11
#define REST_PRESSURE    (0.5)
#define REST_FRAMES      (8192)

// notes §4: what makes each instrument type; the two taps are at periods x [0] + [1] samples
static const struct {
    tPzReedBody body;
    double      pressure;      // notes §3: at full pressure
    double      reedMod;       // notes §3a: the Reed modulation at full intensity
    double      tune;          // the reed's pitch against the note's
    double      hole[2], bell[2];
    double      sharpen;       // and how the reed's pitch bends as it rises
} kTypes[PROPH_REED_TYPES] = {
    // damping, open, widest, strength, hole, bell share, bell return
    {{0.152, 0.505, 0.905, 0.606,  0.354, 0.707, -0.960}, 0.424, 0.394, 0.991, {0.0715, -0.02}, {0.6368, -0.15}, -0.015},           // 0
    {{0.202, 0.354, 0.872, 0.556,  0.404, 0.808, -0.808}, 0.674, 0.354, 0.993, {0.0528, -0.10}, {0.6946, -1.28}, -0.139},           // 1
    {{0.101, 0.505, 0.905, 0.500,  0.556, 0.707, -0.606}, 0.404, 0.359, 1.030, {0.1671, -0.21}, {1.6716, -2.08},  0.000},           // 2
    {{0.202, 0.374, 0.905, 0.606, -0.556, 0.303, -0.606}, 0.721, 0.202, 0.974, {1.7099, -3.05}, {0.5472, -0.98},  0.000},           // 3
    {{0.040, 0.424, 0.905, 0.500,  0.455, 0.303, -0.657}, 0.350, 0.500, 0.982, {0.1710, -0.41}, {1.5220, -3.62},  0.000},           // 4
    {{0.040, 0.404, 0.905, 0.500,  0.556, 0.444, -0.657}, 0.445, 0.500, 0.999, {0.1858, -0.54}, {1.6542, -4.82},  0.000},           // 5
    {{0.505, 0.051, 0.905, 0.606, -0.020, 0.500, -0.990}, 0.788, 0.253, 0.858, {0.4197, -0.39}, {1.6581, -1.56},  0.000},           // 6
    {{0.101, 0.000, 0.512, 0.364,  0.202, 0.808, -0.808}, 0.606, 0.636, 0.865, {2.0390, -2.39}, {0.5826, -0.68},  0.000},           // 7
    {{0.455, 0.000, 0.624, 0.778,  0.101, 0.500, -0.980}, 0.859, 0.131, 0.979, {0.0793, -0.19}, {0.7060, -1.69},  0.000},           // 8
    {{0.455, 0.000, 0.781, 0.606,  0.000, 0.500, -0.980}, 0.859, 0.202, 0.850, {0.1645, -0.37}, {0.6497, -1.46},  0.126},           // 9
    {{0.384, 0.051, 0.803, 0.808, -0.303, 0.808, -0.404}, 0.960, 0.192, 1.012, {2.6244, -0.54}, {0.7499, -0.15},  0.000},           // 10
    {{0.384, 0.404, 0.803, 0.859, -0.303, 0.707, -0.404}, 1.000, 0.141, 0.841, {2.4004, -0.58}, {0.6859, -0.17},  0.000},           // 11
    {{0.051, 0.505, 0.624, 0.202,  0.202, 0.500, -0.808}, 0.794, 0.798, 1.000, {0.1501,  0.00}, {0.4003,  0.00},  0.000},           // 12
};

// ---- the settings - notes §2, §3 ----------------------------------------------------------------------------------

// notes §3b: the full pressure follows the key on six of the types; k is semitones above middle C
static double pressure_by_key(int type, double k) {
    static const double kSlope[PROPH_REED_TYPES][2] = {
        {0.0, 0.0}, {-0.00236, 0.0}, {0.0, 0.0}, { 0.00220,        0.0}, {-0.00455, 0.0}, { 0.00537,        0.0}, {0.0, 0.0},
        {0.0, 0.0}, {     0.0, 0.0}, {0.0, 0.0}, {-0.00406, -0.0000490}, {     0.0, 0.0}, {-0.00175, -0.0000208}
    };

    return 1.0 + (kSlope[type][0] * k) + (kSlope[type][1] * k * k);
}

// notes §10: how far the breath p (0..1) and the reed's modulation r bend the bore, in 256ths of a semitone
static double breath_bend(int type, double p, double r, double k) {
    switch (type) {
        case 0:
            return fmin(18.0, -105.0 + (140.84 * p) + (35.12 * r));

        case 1:
            return (73.06 - (631.9 * p) + (714.4 * p * p)) * (1.0 - (0.0141 * k));

        case 2:
            return fmax(-96.07 - (51.04 * p), -191.6 + (256.5 * p) - (245.8 * r));

        case 3:
            return fmax(-8.73 + (0.713 * k), -132.4 + (177.3 * p));

        case 4:
        {
            double from = p - 0.1248 - (1.3877 * r);
            double to   = p - 0.2371 - (2.1708 * r);

            return ((from > 0.0) && (to < 0.0)) ? (680.2 * from * to) : 0.0;
        }

        case 5:
            return -26.81 + (35.85 * p);

        case 6:
            return fmin(0.0, 23.05 - (77.04 * r));

        case 7:
            return fmin(16.95, 85.91 - (115.09 * p)) + (89.77 * r);

        case 8:
            return -10.06 - (0.25 * k) - (0.00678 * k * k) + (fmax(0.0, p - 0.64966) * (107.6 + (2.1095 * k) + (101.5 * r)));

        case 9:
        {
            double over = fmax(0.0, r - 0.3496);

            return ((-27.22 * over) - (248.7 * over * over)) * (1.0 - (0.0037 * fmax(0.0, k)));
        }

        case 10:
            return -26.03 + (26.68 * p) + (10.42 * p * p) + (25.76 * r);

        default:
            return 0.0;   // types 11 and 12 hold their pitch
    }
}

tProphReedOscSet proph_reed_osc_set(const tProphReedOscSound * s, double increment, double moving, const tProphReedOscMods * m, double noiseShare) {
    tProphReedOscSet set;
    int              type     = (int)pz_limit(s->instrumentType, 0, PROPH_REED_TYPES - 1);
    double           step     = fmax(increment, 1e-6);
    double           egAmount = pz_limit(s->pressureEgAmount + (s->pressureEgModAmount * m->pressureEgMod), 0.0, 99.0);
    double           blown    = ((egAmount * m->pressureEg) + (s->pressureLfoAmount * m->pressureLfo) + (s->pressureAmount * m->pressureSource)) / 99.0;
    double           pressure = pz_limit(blown, 0.0, 1.0);
    double           reed     = pz_share(s->reedAmount) * m->reedSource;
    double           above    = pz_limit(m->note - 60.0, -KEYS_EITHER, KEYS_EITHER);
    double           bend     = exp2((m->smooth + (breath_bend(type, pressure, reed, above) / 256.0)) / 12.0);  // notes §8, §10
    double           period   = 2.0 / (step * bend);                                                            // notes §5
    double           tuning   = pz_two_pole_at(fmin(moving * kTypes[type].tune * bend, 0.5) / 2.0);

    set.model.body       = kTypes[type].body;
    set.model.pressure   = pressure * pressure_by_key(type, above) * kTypes[type].pressure;
    set.model.noise      = NOISE_MOST * pz_share_up(s->noiseLevel);
    set.model.strength   = pz_limit(kTypes[type].body.strength + (kTypes[type].reedMod * reed), -1.0, 1.0);
    set.model.tuning     = tuning * (1.0 + (kTypes[type].sharpen * tuning));
    set.model.noiseShare = noiseShare;   // notes §6
    set.hole             = pz_limit((kTypes[type].hole[0] * period) + kTypes[type].hole[1], 1.0, PROPH_REED_LINE - 2);
    set.bell             = pz_limit((kTypes[type].bell[0] * period) + kTypes[type].bell[1], 1.0, PROPH_REED_LINE - 2);
    return set;
}

// ---- a sample - notes §1 ------------------------------------------------------------------------------------------

double proph_reed_osc_next(tProphReedOsc * o, const tProphReedOscSet * s) {
    double out = pz_reed_blow(&o->model, &s->model, pz_clip(o->fromBell + pz_reed_crossing(&s->model, o->fromHole, o->fromBell)));

    o->line[o->at] = (float)out;
    o->fromHole    = pz_line_read(o->line, PROPH_REED_LINE - 1, o->at, s->hole);
    o->fromBell    = pz_reed_bell(&o->model, &s->model, pz_line_read(o->line, PROPH_REED_LINE - 1, o->at, s->bell));
    o->at          = (o->at - 1) & (PROPH_REED_LINE - 1);
    return out;
}

void proph_reed_osc_reset(tProphReedOsc * o, uint32_t seed) {
    memset(o, 0, sizeof(*o));
    pz_reed_reset(&o->model, seed);
}

// ---- at rest - notes §11 -------------------------------------------------------------------------------------------

void proph_reed_rest_set(tProphReedRest * r, const tProphReedOscSound * s, double increment) {
    tProphReedOscMods none = {.note = REST_KEY};
    tProphReedOscSet  set  = proph_reed_osc_set(s, increment, increment, &none, 1.0);

    set.model.pressure = REST_PRESSURE;

    if (r->ready && (memcmp(&set, &r->set, sizeof(set)) == 0)) {
        return;
    }
    proph_reed_osc_reset(&r->osc, 1);
    r->set             = set;
    r->left            = REST_FRAMES;
    r->ready           = true;
}

void proph_reed_rest_run(tProphReedRest * r, uint32_t frames) {
    for ( ; (frames > 0) && (r->left > 0); frames--, r->left--) {
        (void)proph_reed_osc_next(&r->osc, &r->set);
    }
}

void proph_reed_osc_prime(tProphReedOsc * o, const tProphReedRest * r) {
    tPzNoise noise = o->model.noise;

    *o             = r->osc;
    o->model.noise = noise;   // every voice keeps its own
    o->primed      = true;
}
