/*
 * ProphAlike - the Reed oscillator, in fixed point and in floating point.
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

#include <math.h>
#include <string.h>

#include "prophReedOsc.h"

#define Q31              (2147483648.0)
#define LINE_MASK        (PROPH_REED_LINE - 1)
#define NOISE_STEP       (1312)                         // notes §2: the breath noise, a 15-bit dial times this
#define MIDDLE_C_HZ      (261.663)
#define RATE             (48000.0)
#define REST_KEY         (69.0)                         // notes §11
#define REST_PRESSURE    (0x40000000)
#define REST_FRAMES      (8192)

// notes §4: each instrument type's settings, and its two taps as k x (samples a period) + b
static const struct {
    tPzReedTone tone;
    double      k1, b1, k2, b2;
    double      tune;       // notes §4: the filter's pitch against the note's
    int32_t     pressure;   // notes §3: the pressure at full pressure
}                   kTypes[PROPH_REED_TYPES] = {
    {{.junction =          0x2D40A57E, .damping = (int32_t)0xEC9B26CA, .reed = 0x4D929B24, .open = 0x40A57EB4, .curve = 0x0CCD0000, .slope = (int32_t)0xAC014026, .top = 0x00000000, .knee = 0x73CF0E87, .lowPass = 0x5A80B500, .keep = 0x257F4AFE, .reflection = (int32_t)0x852BF5AA, .filterBend = (int32_t)0xFE0F83E1},
     0.071529, -0.0164, 0.636782, -0.1457, 0.99108, 0x364D4EE4}, // 0
    {{.junction =          0x33B79890, .damping = (int32_t)0xE62433B8, .reed = 0x471B8E36, .open = 0x2D40A57E, .curve = 0x1173A6CC, .slope = (int32_t)0xC152F070, .top = 0x00000000, .knee = 0x6FA979A1, .lowPass = 0x676ECEDC, .keep = 0x18913122, .reflection = (int32_t)0x9890CEE0, .filterBend = (int32_t)0xEE38E38E},
     0.052831, -0.0973, 0.694634, -1.2787, 0.99283, 0x563813BA}, // 1
    {{.junction =          0x471C71C6, .damping = (int32_t)0xF31219DC, .reed = 0x40008000, .open = 0x40A57EB4, .curve = 0x0CCD0000, .slope = (int32_t)0xAC014026, .top = 0x00000000, .knee = 0x73CF0E87, .lowPass = 0x5A80B500, .keep = 0x257F4AFE, .reflection = (int32_t)0xB26C9B28, .filterBend =          0x00000000},
     0.167107, -0.2081, 1.671571, -2.0818, 1.03027, 0x33B73EF1}, // 2
    {{.junction = (int32_t)0xB8E38E3A, .damping = (int32_t)0xE62433B8, .reed = 0x4D929B24, .open = 0x2FD6A052, .curve = 0x0CCD0000, .slope = (int32_t)0xAC014026, .top = 0x00000000, .knee = 0x73CF0E87, .lowPass = 0x26C94D92, .keep = 0x5936B26C, .reflection = (int32_t)0xB26C9B28, .filterBend =          0x00000000},
     1.709935, -3.0493, 0.547223, -0.9759, 0.97354, 0x5C3E38E1}, // 3
    {{.junction =          0x3A2E8BA2, .damping = (int32_t)0xFAD40A58, .reed = 0x40008000, .open = 0x364D9364, .curve = 0x0CCD0000, .slope = (int32_t)0xAC014026, .top = 0x00000000, .knee = 0x73CF0E87, .lowPass = 0x26C94D92, .keep = 0x5936B26C, .reflection = (int32_t)0xABF5A816, .filterBend =          0x00000000},
     0.170968, -0.4065, 1.522024, -3.6187, 0.98165, 0x2CCB1440}, // 4
    {{.junction =          0x471C71C6, .damping = (int32_t)0xFAD40A58, .reed = 0x40008000, .open = 0x33B79890, .curve = 0x0CCD0000, .slope = (int32_t)0xAC014026, .top = 0x00000000, .knee = 0x73CF0E87, .lowPass = 0x38E371C6, .keep = 0x471C8E38, .reflection = (int32_t)0xABF5A816, .filterBend =          0x00000000},
     0.185815, -0.5412, 1.654194, -4.8181, 0.99897, 0x38EB5F08}, // 5
    {{.junction = (int32_t)0xFD6A052C, .damping = (int32_t)0xBF5A814C, .reed = 0x4D929B24, .open = 0x0676F312, .curve = 0x0CCD0000, .slope = (int32_t)0xAC014026, .top = 0x00000000, .knee = 0x73CF0E87, .lowPass = 0x40008000, .keep = 0x3FFF7FFE, .reflection = (int32_t)0x814AFD6C, .filterBend =          0x00000000},
     0.419730, -0.3945, 1.658121, -1.5586, 0.85816, 0x64D86DEF}, // 6
    {{.junction =          0x19DBCC48, .damping = (int32_t)0xF31219DC, .reed = 0x2E8B5D16, .open = 0x00000000, .curve = 0x529C7908, .slope = (int32_t)0xEF9AC668, .top = 0x00000000, .knee = 0x418B229A, .lowPass = 0x676ECEDC, .keep = 0x18913122, .reflection = (int32_t)0x9890CEE0, .filterBend =          0x00000000},
     2.038956, -2.3928, 0.582605, -0.6837, 0.86519, 0x4D91DE63}, // 7
    {{.junction =          0x0CEDE624, .damping = (int32_t)0xC5D1745E, .reed = 0x638DC71A, .open = 0x00000000, .curve = 0x3B579D7C, .slope = (int32_t)0xEABE819E, .top = 0x00000000, .knee = 0x4FD332B1, .lowPass = 0x40008000, .keep = 0x3FFF7FFE, .reflection = (int32_t)0x8295FAD6, .filterBend =          0x00000000},
     0.079301, -0.1896, 0.705967, -1.6876, 0.97880, 0x6DE4A5BB}, // 8
    {{.junction =          0x00000000, .damping = (int32_t)0xC5D1745E, .reed = 0x4D929B24, .open = 0x00000000, .curve = 0x1F6A4E5C, .slope = (int32_t)0xDB678517, .top = 0x00000000, .knee = 0x6404BD4F, .lowPass = 0x40008000, .keep = 0x3FFF7FFE, .reflection = (int32_t)0x8295FAD6, .filterBend =          0x10295FAD},
     0.164464, -0.3701, 0.649705, -1.4620, 0.84976, 0x6DE4A5BB}, // 9
    {{.junction = (int32_t)0xD9364D94, .damping = (int32_t)0xCEDE6244, .reed = 0x676ECEDC, .open = 0x0676F312, .curve = 0x1BECA478, .slope = (int32_t)0xD7545CCC, .top = 0x00000000, .knee = 0x66D26FE8, .lowPass = 0x676ECEDC, .keep = 0x18913122, .reflection = (int32_t)0xCC486770, .filterBend =          0x00000000},
     2.624386, -0.5414, 0.749883, -0.1547, 1.01192, 0x7ADCF5B8}, // 10
    {{.junction = (int32_t)0xD9364D94, .damping = (int32_t)0xCEDE6244, .reed = 0x6DE5DBCA, .open = 0x33B79890, .curve = 0x1BECA478, .slope = (int32_t)0xD7545CCC, .top = 0x00000000, .knee = 0x66D26FE8, .lowPass = 0x5A80B500, .keep = 0x257F4AFE, .reflection = (int32_t)0xCC486770, .filterBend =          0x00000000},
     2.400356, -0.5843, 0.685870, -0.1669, 0.84097, 0x7FFF1560}, // 11
    {{.junction =          0x19DBCC48, .damping = (int32_t)0xF9890CEE, .reed = 0x19DB33B6, .open = 0x40A57EB4, .curve = 0x3B579D7C, .slope = (int32_t)0xEABE819E, .top = 0x00000000, .knee = 0x4FD332B1, .lowPass = 0x40008000, .keep = 0x3FFF7FFE, .reflection = (int32_t)0x9890CEE0, .filterBend =          0x00000000},
     0.150109, 0.0000, 0.400319, 0.0000, 0.99985, 0x6598728F},   // 12
};

// ---- the words - notes §2, §3 -------------------------------------------------------------------------------------

static double clampd(double x, double lo, double hi) {
    return (x < lo) ? lo : ((x > hi) ? hi : x);
}

static int32_t fraction15(double v) {   // a dial as a 15-bit fraction, its centre exactly a half
    long d = lround(clampd(v, 0.0, 99.0));

    return (d == 50) ? 0x4000 : (int32_t)((d * 32767) / 99);
}

// notes §3a: the reed modulation at full intensity, per instrument type
static const double kReedMod[PROPH_REED_TYPES] = {0.39394, 0.35352, 0.35854, 0.20198, 0.49996, 0.49996, 0.25252, 0.63632, 0.13130, 0.20198, 0.19190, 0.14136, 0.79794};

static double reed_intensity(double amount) {   // notes §3a
    return (fabs(amount) == 50.0) ? copysign(0.5, amount) : (amount / 99.0);
}

static double unit(int32_t m) {
    return m / 32767.0;
}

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

tProphReedOscWords proph_reed_osc_words(tProphReedOsc * o, const tProphReedOscSound * s, double increment, double moving, const tProphReedOscMods * m, int32_t noiseLpf) {
    tProphReedOscWords w;
    int                type     = (s->instrumentType < 0) ? 0 : ((s->instrumentType >= PROPH_REED_TYPES) ? (PROPH_REED_TYPES - 1) : s->instrumentType);
    double             inc      = fmax(increment, 1e-6);

    w.model.tone        = kTypes[type].tone;

    double             egAmount = clampd(s->pressureEgAmount + (s->pressureEgModAmount * unit(m->pressureEgMod)), 0.0, 99.0);
    double             pressure = clampd((unit(m->pressureEg) * egAmount / 99.0) + (s->pressureLfoAmount / 99.0 * unit(m->pressureLfo)) + (s->pressureAmount / 99.0 * unit(m->pressureSource)), 0.0, 1.0);
    double             reed     = reed_intensity(s->reedAmount) * unit(m->reedSource);
    double             above    = clampd(m->note - 60.0, -36.0, 36.0);
    double             ratio    = pow(2.0, (m->smooth + (round(breath_bend(type, pressure, reed, above)) / 256.0)) / 12.0); // notes §8, §10
    double             bent     = inc * ratio;                                                                              // notes §5

    o->length[0]        = (kTypes[type].k1 * 2.0 / bent) + kTypes[type].b1;
    o->length[1]        = (kTypes[type].k2 * 2.0 / bent) + kTypes[type].b2;

    for (int t = 0; t < 2; t++) {
        double l     = clampd(o->length[t], 1.0, PROPH_REED_LINE - 2.0);
        double whole = floor(l);

        w.whole[t]    = (int32_t)whole;
        w.fraction[t] = (int32_t)fmin(2147483647.0, round((l - whole) * Q31));
    }

    w.model.pressure    = (int32_t)fmin(2147483647.0, round(pressure * pressure_by_key(type, above) * kTypes[type].pressure));
    w.model.reed        = (int32_t)clampd(kTypes[type].tone.reed + round(kReedMod[type] * Q31 * reed), -2147483647.0, 2147483647.0);
    w.model.noise       = fraction15(s->noiseLevel) * NOISE_STEP;
    w.model.filter      = (int32_t)fmin(2147483647.0, round(2.0 * sin(M_PI * fmin(moving * kTypes[type].tune * ratio, 0.5) / 2.0) * Q31));
    w.model.noiseFilter = noiseLpf;   // notes §6
    return w;
}

// ---- a sample - notes §1 ------------------------------------------------------------------------------------------

static int32_t tap(const tProphReedOsc * o, const tProphReedOscWords * w, int t) {
    uint32_t near = o->at + (uint32_t)w->whole[t];

    return pz_reed_between(o->line[near & LINE_MASK], o->line[(near + 1) & LINE_MASK], w->fraction[t]);
}

static double tap_float(const tProphReedOsc * o, const tProphReedOscWords * w, int t) {
    uint32_t near = o->at + (uint32_t)w->whole[t];
    double   a    = o->lineFloat[near & LINE_MASK];

    return a + (pz_unit(w->fraction[t]) * (o->lineFloat[(near + 1) & LINE_MASK] - a));
}

double proph_reed_osc_fixed(tProphReedOsc * o, const tProphReedOscWords * w) {
    int32_t crossing = pz_reed_crossing(&w->model, o->hole, o->bell);
    int32_t out      = pz_reed_blow(&o->model, &w->model, pz_fine(pz_from_fine(crossing) + pz_mul(o->bell, PZ_ALMOST_ONE >> 8)));

    o->line[o->at] = out;
    o->hole        = tap(o, w, 0);   // two taps of the one line
    o->bell        = pz_reed_bell(&o->model, &w->model, tap(o, w, 1));
    o->at          = (o->at - 1) & LINE_MASK;
    return out / 8388608.0;
}

double proph_reed_osc_float(tProphReedOsc * o, const tProphReedOscWords * w) {   // notes §7
    double arriving = pz_clip1(o->bellFloat + (pz_unit(w->model.tone.junction) * pz_clip1(o->holeFloat - o->bellFloat)));
    double out      = pz_reed_blow_float(&o->model, &w->model, arriving);

    o->lineFloat[o->at] = (float)out;
    o->holeFloat        = tap_float(o, w, 0);
    o->bellFloat        = pz_reed_bell_float(&o->model, &w->model, tap_float(o, w, 1));
    o->at               = (o->at - 1) & LINE_MASK;
    return out;
}

void proph_reed_osc_reset(tProphReedOsc * o) {
    memset(o, 0, sizeof(*o));
    pz_reed_reset(&o->model);
}

// ---- at rest - notes §11 -------------------------------------------------------------------------------------------

void proph_reed_rest_set(tProphReedRest * r, const tProphReedOscSound * s, double increment, bool fixedPoint) {
    tProphReedOscMods  none = {.note = REST_KEY};
    tProphReedOscWords w    = proph_reed_osc_words(&r->osc, s, increment, increment, &none, PZ_ALMOST_ONE);

    w.model.pressure = REST_PRESSURE;

    if (r->ready && (r->fixedPoint == fixedPoint) && (memcmp(&w, &r->words, sizeof(w)) == 0)) {
        return;
    }
    proph_reed_osc_reset(&r->osc);
    r->words         = w;
    r->left          = REST_FRAMES;
    r->ready         = true;
    r->fixedPoint    = fixedPoint;
}

void proph_reed_rest_run(tProphReedRest * r, uint32_t frames) {
    for ( ; (frames > 0) && (r->left > 0); frames--, r->left--) {
        if (r->fixedPoint) {
            proph_reed_osc_fixed(&r->osc, &r->words);
        } else {
            proph_reed_osc_float(&r->osc, &r->words);
        }
    }
}

void proph_reed_osc_prime(tProphReedOsc * o, const tProphReedRest * r) {
    *o        = r->osc;
    o->primed = true;
}
