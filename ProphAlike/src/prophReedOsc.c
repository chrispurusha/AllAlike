/*
 * ProphAlike - the Reed oscillator, in the instrument's fixed point and in floating point.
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

#define ONE            ((int32_t)0x7FFFFFFF)
#define HALF           ((int32_t)0x3FFFFFFF)
#define MINUS_ONE      ((int32_t)-0x7FFFFFFF)
#define Q31            (2147483648.0)
#define M52            ((int64_t)0xFFFFFFFFFFFFF)
#define ACC_TOP        ((int64_t)0x7FFFFFFFFFFF)
#define LINE_MASK      (PROPH_REED_LINE - 1)
#define NOISE_STEP     (1312)                           // notes §2: the breath noise, a 15-bit dial times this
#define MIDDLE_C_HZ    (261.663)
#define RATE           (48000.0)

enum {
    T84,
    T87,
    T88,
    T92,
    T93,
    T95,
    T96,
    T97,
    T98,
    T99,
    T9A,
    T9B,
    TA5,
    TA6,
    TA7,
    TA8,
    TA9
};

static const int    kTableAt[17]             = {0x84, 0x87, 0x88, 0x92, 0x93, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9};

// notes §4: each instrument type's words, and its two taps as k x (samples a period) + b
static const struct {
    int32_t words[17];
    double  k1, b1, k2, b2;
    double  tune;       // notes §4: the filter's pitch against the note's
    int32_t pressure;   // notes §3: the pressure word at full pressure
}                   kTypes[PROPH_REED_TYPES] = {
    {{(int32_t)0x2D40A57E, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xEC9B26CA, (int32_t)0x4D929B24, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x40A57EB4, (int32_t)0x0CCD0000, (int32_t)0xAC014026, (int32_t)0x00000000, (int32_t)0x73CF0E87, (int32_t)0x5A80B500, (int32_t)0x257F4AFE, (int32_t)0x852BF5AA, (int32_t)0xFE0F83E1, (int32_t)0x00000000},
     0.071529, -0.0164, 0.636782, -0.1457, 0.99108, (int32_t)0x364D4EE4}, // 0
    {{(int32_t)0x33B79890, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xE62433B8, (int32_t)0x471B8E36, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x2D40A57E, (int32_t)0x1173A6CC, (int32_t)0xC152F070, (int32_t)0x00000000, (int32_t)0x6FA979A1, (int32_t)0x676ECEDC, (int32_t)0x18913122, (int32_t)0x9890CEE0, (int32_t)0xEE38E38E, (int32_t)0x00000000},
     0.052831, -0.0973, 0.694634, -1.2787, 0.99283, (int32_t)0x563813BA}, // 1
    {{(int32_t)0x471C71C6, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xF31219DC, (int32_t)0x40008000, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x40A57EB4, (int32_t)0x0CCD0000, (int32_t)0xAC014026, (int32_t)0x00000000, (int32_t)0x73CF0E87, (int32_t)0x5A80B500, (int32_t)0x257F4AFE, (int32_t)0xB26C9B28, (int32_t)0x00000000, (int32_t)0x00000000},
     0.167107, -0.2081, 1.671571, -2.0818, 1.03027, (int32_t)0x33B73EF1}, // 2
    {{(int32_t)0xB8E38E3A, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xE62433B8, (int32_t)0x4D929B24, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x2FD6A052, (int32_t)0x0CCD0000, (int32_t)0xAC014026, (int32_t)0x00000000, (int32_t)0x73CF0E87, (int32_t)0x26C94D92, (int32_t)0x5936B26C, (int32_t)0xB26C9B28, (int32_t)0x00000000, (int32_t)0x00000000},
     1.709935, -3.0493, 0.547223, -0.9759, 0.97354, (int32_t)0x5C3E38E1}, // 3
    {{(int32_t)0x3A2E8BA2, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xFAD40A58, (int32_t)0x40008000, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x364D9364, (int32_t)0x0CCD0000, (int32_t)0xAC014026, (int32_t)0x00000000, (int32_t)0x73CF0E87, (int32_t)0x26C94D92, (int32_t)0x5936B26C, (int32_t)0xABF5A816, (int32_t)0x00000000, (int32_t)0x00000000},
     0.170968, -0.4065, 1.522024, -3.6187, 0.98165, (int32_t)0x2CCB1440}, // 4
    {{(int32_t)0x471C71C6, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xFAD40A58, (int32_t)0x40008000, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x33B79890, (int32_t)0x0CCD0000, (int32_t)0xAC014026, (int32_t)0x00000000, (int32_t)0x73CF0E87, (int32_t)0x38E371C6, (int32_t)0x471C8E38, (int32_t)0xABF5A816, (int32_t)0x00000000, (int32_t)0x00000000},
     0.185815, -0.5412, 1.654194, -4.8181, 0.99897, (int32_t)0x38EB5F08}, // 5
    {{(int32_t)0xFD6A052C, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xBF5A814C, (int32_t)0x4D929B24, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x0676F312, (int32_t)0x0CCD0000, (int32_t)0xAC014026, (int32_t)0x00000000, (int32_t)0x73CF0E87, (int32_t)0x40008000, (int32_t)0x3FFF7FFE, (int32_t)0x814AFD6C, (int32_t)0x00000000, (int32_t)0x00000000},
     0.419730, -0.3945, 1.658121, -1.5586, 0.85816, (int32_t)0x64D86DEF}, // 6
    {{(int32_t)0x19DBCC48, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xF31219DC, (int32_t)0x2E8B5D16, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x00000000, (int32_t)0x529C7908, (int32_t)0xEF9AC668, (int32_t)0x00000000, (int32_t)0x418B229A, (int32_t)0x676ECEDC, (int32_t)0x18913122, (int32_t)0x9890CEE0, (int32_t)0x00000000, (int32_t)0x00000000},
     2.038956, -2.3928, 0.582605, -0.6837, 0.86519, (int32_t)0x4D91DE63}, // 7
    {{(int32_t)0x0CEDE624, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xC5D1745E, (int32_t)0x638DC71A, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x00000000, (int32_t)0x3B579D7C, (int32_t)0xEABE819E, (int32_t)0x00000000, (int32_t)0x4FD332B1, (int32_t)0x40008000, (int32_t)0x3FFF7FFE, (int32_t)0x8295FAD6, (int32_t)0x00000000, (int32_t)0x00000000},
     0.079301, -0.1896, 0.705967, -1.6876, 0.97880, (int32_t)0x6DE4A5BB}, // 8
    {{(int32_t)0x00000000, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xC5D1745E, (int32_t)0x4D929B24, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x00000000, (int32_t)0x1F6A4E5C, (int32_t)0xDB678517, (int32_t)0x00000000, (int32_t)0x6404BD4F, (int32_t)0x40008000, (int32_t)0x3FFF7FFE, (int32_t)0x8295FAD6, (int32_t)0x10295FAD, (int32_t)0x00000000},
     0.164464, -0.3701, 0.649705, -1.4620, 0.84976, (int32_t)0x6DE4A5BB}, // 9
    {{(int32_t)0xD9364D94, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xCEDE6244, (int32_t)0x676ECEDC, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x0676F312, (int32_t)0x1BECA478, (int32_t)0xD7545CCC, (int32_t)0x00000000, (int32_t)0x66D26FE8, (int32_t)0x676ECEDC, (int32_t)0x18913122, (int32_t)0xCC486770, (int32_t)0x00000000, (int32_t)0x00000000},
     2.624386, -0.5414, 0.749883, -0.1547, 1.01192, (int32_t)0x7ADCF5B8}, // 10
    {{(int32_t)0xD9364D94, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xCEDE6244, (int32_t)0x6DE5DBCA, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x33B79890, (int32_t)0x1BECA478, (int32_t)0xD7545CCC, (int32_t)0x00000000, (int32_t)0x66D26FE8, (int32_t)0x5A80B500, (int32_t)0x257F4AFE, (int32_t)0xCC486770, (int32_t)0x00000000, (int32_t)0x00000000},
     2.400356, -0.5843, 0.685870, -0.1669, 0.84097, (int32_t)0x7FFF1560}, // 11
    {{(int32_t)0x19DBCC48, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xF9890CEE, (int32_t)0x19DB33B6, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x40A57EB4, (int32_t)0x3B579D7C, (int32_t)0xEABE819E, (int32_t)0x00000000, (int32_t)0x4FD332B1, (int32_t)0x40008000, (int32_t)0x3FFF7FFE, (int32_t)0x9890CEE0, (int32_t)0x00000000, (int32_t)0x00000000},
     0.150109, 0.0000, 0.400319, 0.0000, 0.99985, (int32_t)0x6598728F},   // 12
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

    memcpy(w.table, kTypes[type].words, sizeof(w.table));

    double             egAmount = clampd(s->pressureEgAmount + (s->pressureEgModAmount * unit(m->pressureEgMod)), 0.0, 99.0);
    double             pressure = clampd((unit(m->pressureEg) * egAmount / 99.0) + (s->pressureLfoAmount / 99.0 * unit(m->pressureLfo)) + (s->pressureAmount / 99.0 * unit(m->pressureSource)), 0.0, 1.0);
    double             reed     = reed_intensity(s->reedAmount) * unit(m->reedSource);
    double             above    = clampd(m->note - 60.0, -36.0, 36.0);
    double             ratio    = pow(2.0, (m->smooth + (round(breath_bend(type, pressure, reed, above)) / 256.0)) / 12.0); // notes §8, §10
    double             bent     = inc * ratio;                                                                              // notes §5

    o->length[0] = (kTypes[type].k1 * 2.0 / bent) + kTypes[type].b1;
    o->length[1] = (kTypes[type].k2 * 2.0 / bent) + kTypes[type].b2;

    for (int t = 0; t < 2; t++) {
        double l     = clampd(o->length[t], 1.0, PROPH_REED_LINE - 2.0);
        double whole = floor(l);

        w.whole[t]    = (int32_t)whole;
        w.fraction[t] = (int32_t)fmin(2147483647.0, round((l - whole) * Q31));
    }

    w.pressure   = (int32_t)fmin(2147483647.0, round(pressure * pressure_by_key(type, above) * kTypes[type].pressure));
    w.reed       = (int32_t)clampd(kTypes[type].words[T93] + round(kReedMod[type] * Q31 * reed), -2147483647.0, 2147483647.0);
    w.noise      = fraction15(s->noiseLevel) * NOISE_STEP;
    w.filter     = (int32_t)fmin(2147483647.0, round(2.0 * sin(M_PI * fmin(moving * kTypes[type].tune * ratio, 0.5) / 2.0) * Q31));
    w.noiseLpf   = noiseLpf;   // notes §6
    return w;
}

// ---- the instrument's arithmetic - notes §1 ------------------------------------------------------------------------

static int64_t wrap52(int64_t m) {
    return (int64_t)((uint64_t)m << 12) >> 12;
}

static int32_t wrap(int64_t v) {
    return (int32_t)(uint32_t)(uint64_t)v;
}

static int64_t times(int32_t c, int32_t a) {   // a word through the multiplier's A port
    return wrap52(((int64_t)c * (int32_t)((uint32_t)a & 0xFFFFFF00u)) >> 15);
}

static int64_t times24(int32_t c, int32_t d) {   // a coefficient times a 24-bit sample
    return wrap52(((int64_t)c * d) >> 7);
}

static int64_t read_out(int64_t m, int shift) {   // the accumulator shifted up and saturated
    int64_t before = (shift == 0) ? 0xF800000000000 : 0xFF80000000000;
    int64_t u      = wrap52(m) & M52;
    int64_t r      = wrap52(m) * ((int64_t)1 << shift);
    bool    over   = ((u & before) != 0) && ((u & before) != before);

    over |= ((r & 0xF800000000000) != 0) && ((r & 0xF800000000000) != 0xF800000000000);
    return over ? ((wrap52(m) < 0) ? (-ACC_TOP - 1) : ACC_TOP) : r;
}

static int32_t high(int64_t m, int shift) {
    return wrap(read_out(m, shift) >> 16);
}

static int32_t sample24(int64_t m) {
    return (int32_t)((uint32_t)(uint64_t)(read_out(m, 0) >> 24) << 8) >> 8;
}

static int64_t from24(int32_t d) {
    return (int64_t)d * ((int64_t)1 << 24);
}

static int64_t loaded(int32_t c) {   // a word loaded into the accumulator's high half
    return wrap52((int64_t)c * 65536);
}

static void start(tProphReedOsc * o, const tProphReedOscWords * w) {
    for (int i = 0; i < 17; i++) {
        o->c[kTableAt[i]] = w->table[i];
        o->f[kTableAt[i]] = w->table[i] / Q31;
    }

    o->c[0x85] = w->pressure;
    o->c[0x89] = w->noise;
    o->c[0x90] = w->filter;
    o->c[0x93] = w->reed;
}

double proph_reed_osc_fixed(tProphReedOsc * o, const tProphReedOscWords * w) {
    int32_t * c   = o->c;

    start(o, w);
    o->lcg         = wrap((int64_t)o->lcg * 5 + 1);                                                                 // notes §6
    o->noise       = sample24(from24(o->noise) + times(w->noiseLpf, high(((int64_t)o->lcg * 65536) + times(MINUS_ONE, o->noise * 256), 0)));

    c[0x86]        = high(times(c[0x85], c[0x87]) + times(c[0x86], c[0x88]), 0);                   // the pressure, smoothed
    c[0x94]        = high(times(c[0x93], c[0x95]) + times(c[0x94], c[0x96]), 0);                   // the reed, smoothed
    c[0x91]        = high(times(high(times(c[0x90], c[0x90]), 0), c[0xA8]) + times(c[0x90], ONE), 0);
    c[0x8A]        = high(times(c[0x86], c[0x89]), 0);                                             // the breath noise's level

    int32_t   k   = high(times(c[0x84], high(loaded(c[0x80]) + times(c[0x81], MINUS_ONE), 0)), 0); // the junction

    c[0x82]        = high(loaded(k) + times(c[0x81], ONE), 0);
    c[0x8B]        = high(loaded(c[0x82]) + times(c[0x86], ONE) + times24(c[0x8A], o->noise), 0);

    c[0x8D]        = high(loaded(c[0x8D]) + times(c[0x91], c[0x8C]), 0);   // notes §1: the state-variable filter
    c[0x8F]        = high(loaded(high(loaded(c[0x8B]) + times(c[0x8D], MINUS_ONE), 0)) + times(c[0x92], c[0x8C]), 0);
    c[0x8C]        = high(loaded(c[0x8C]) + times(c[0x91], c[0x8F]), 0);

    int32_t   x   = high(loaded(c[0x97]) + times(c[0x8F], c[0x94]), 0);

    if ((x >= 0) && (wrap((int64_t)x - c[0x9B]) >= 0)) {                    // notes §1: the reed's two regions
        c[0x9C] = wrap((int64_t)high(loaded(c[0x9A]) + times(c[0x99], wrap((int64_t)x - c[0x9B])), 4) + ONE);
    } else {
        c[0x9C] = high(loaded(x) + times(high(loaded(HALF) + times(x, HALF), 0), c[0x98]), 0);
    }
    int32_t   out = sample24(times(c[0x9C], c[0x8B]));

    o->line[o->at] = out;

    for (int t = 0; t < 2; t++) {   // two taps of the one line
        uint32_t near = (o->at + (uint32_t)w->whole[t]) & LINE_MASK;
        int32_t  a    = o->line[near] * 256;
        int32_t  b    = o->line[(near + 1) & LINE_MASK] * 256;

        c[(t == 0) ? 0x80 : 0xA3] = high(loaded(a) + times(w->fraction[t], wrap((int64_t)b - a)), 0);
    }

    c[0xA4]        = high(times(c[0xA6], c[0xA4]) + times(c[0xA5], c[0xA3]), 0); // the bell's low-pass
    c[0x81]        = high(times(c[0xA7], c[0xA4]), 0);                           // and its reflection
    o->at          = (o->at - 1) & LINE_MASK;

    c[0x85]        = w->pressure; // the host's words land after the sample
    c[0x89]        = w->noise;
    c[0x90]        = w->filter;
    c[0x93]        = w->reed;
    return out / 8388608.0;
}

// ---- floating point - notes §7 -------------------------------------------------------------------------------------

static double clip1(double x) {
    return fmin(1.0, fmax(-1.0, x));
}

double proph_reed_osc_float(tProphReedOsc * o, const tProphReedOscWords * w) {
    double * f      = o->f;

    start(o, w);
    o->lcg          = wrap((int64_t)o->lcg * 5 + 1);
    o->fnoise       = clip1(o->fnoise + ((w->noiseLpf / Q31) * ((o->lcg / Q31) - o->fnoise)));

    double   pressure = w->pressure / Q31, reed = w->reed / Q31, freq = w->filter / Q31;

    f[0x86]         = (pressure * f[0x87]) + (f[0x86] * f[0x88]);
    f[0x94]         = (reed * f[0x95]) + (f[0x94] * f[0x96]);

    double   fc     = freq + (freq * freq * f[0xA8]);
    double   toward = clip1(f[0x81] + (f[0x84] * clip1(f[0x80] - f[0x81])));
    double   dp     = clip1(toward + f[0x86] + ((f[0x86] * (w->noise / Q31)) * o->fnoise));

    f[0x8D]         = clip1(f[0x8D] + (fc * f[0x8C]));
    f[0x8F]         = clip1(clip1(dp - f[0x8D]) + (f[0x92] * f[0x8C]));
    f[0x8C]         = clip1(f[0x8C] + (fc * f[0x8F]));

    double   x      = clip1(f[0x97] + (f[0x8F] * f[0x94]));
    double   r      = ((x >= 0.0) && (x >= f[0x9B])) ? (1.0 + clip1(16.0 * (f[0x9A] + (f[0x99] * (x - f[0x9B]))))) : (x + (f[0x98] * (0.5 + (0.5 * x))));
    double   out    = clip1(r * dp);

    o->fline[o->at] = (float)out;

    for (int t = 0; t < 2; t++) {
        uint32_t near = (o->at + (uint32_t)w->whole[t]) & LINE_MASK;
        double   a    = o->fline[near];

        f[(t == 0) ? 0x80 : 0xA3] = a + ((w->fraction[t] / Q31) * (o->fline[(near + 1) & LINE_MASK] - a));
    }

    f[0xA4]         = (f[0xA6] * f[0xA4]) + (f[0xA5] * f[0xA3]);
    f[0x81]         = f[0xA7] * f[0xA4];
    o->at           = (o->at - 1) & LINE_MASK;
    return out;
}

void proph_reed_osc_reset(tProphReedOsc * o) {
    memset(o, 0, sizeof(*o));
    o->lcg = 1;
}
