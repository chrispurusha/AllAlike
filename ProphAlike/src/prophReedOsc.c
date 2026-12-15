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

#define ONE               ((int32_t)0x7FFFFFFF)
#define HALF              ((int32_t)0x3FFFFFFF)
#define MINUS_ONE         ((int32_t)-0x7FFFFFFF)
#define Q31               (2147483648.0)
#define M52               ((int64_t)0xFFFFFFFFFFFFF)
#define ACC_TOP           ((int64_t)0x7FFFFFFFFFFF)
#define LINE_MASK         (PROPH_REED_LINE - 1)
#define PRESSURE_TOP      (0x7ADCF5B8)                  // notes §3
#define REED_MOD          (0.1715)
#define NOISE_STEP        (1312)                        // notes §2: the breath noise, a 15-bit dial times this
#define NOISE_LPF_NOTE    (22542508.0)                  // notes §2: the noise's one-pole, a note's step
#define NOISE_LPF_ZERO    (-270677164.0)
#define NOISE_LPF_TOP     (0x7FFE0002)
#define MIDDLE_C_HZ       (261.663)
#define RATE              (48000.0)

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

static const int kTableAt[17]             = {0x84, 0x87, 0x88, 0x92, 0x93, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9};

// notes §4: each instrument type's words, and its two taps as k x (samples a period) + b
static const struct {
    int32_t words[17];
    double  k1, b1, k2, b2;
}                kTypes[PROPH_REED_TYPES] = {
    {{(int32_t)0x2D40A57E, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xEC9B26CA, (int32_t)0x4D929B24, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x40A57EB4, (int32_t)0x0CCD0000, (int32_t)0xAC014026, (int32_t)0x00000000, (int32_t)0x73CF0E87, (int32_t)0x5A80B500, (int32_t)0x257F4AFE, (int32_t)0x852BF5AA, (int32_t)0xFE0F83E1, (int32_t)0x00000000},
     0.072973, -0.0164, 0.649632, -0.1456},   // 0
    {{(int32_t)0x33B79890, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xE62433B8, (int32_t)0x471B8E36, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x2D40A57E, (int32_t)0x1173A6CC, (int32_t)0xC152F070, (int32_t)0x00000000, (int32_t)0x6FA979A1, (int32_t)0x676ECEDC, (int32_t)0x18913122, (int32_t)0x9890CEE0, (int32_t)0xEE38E38E, (int32_t)0x00000000},
     0.051494, -0.0450, 0.677047, -0.5919},   // 1
    {{(int32_t)0x471C71C6, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xF31219DC, (int32_t)0x40008000, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x40A57EB4, (int32_t)0x0CCD0000, (int32_t)0xAC014026, (int32_t)0x00000000, (int32_t)0x73CF0E87, (int32_t)0x5A80B500, (int32_t)0x257F4AFE, (int32_t)0xB26C9B28, (int32_t)0x00000000, (int32_t)0x00000000},
     0.170138, -0.2081, 1.701891, -2.0819},   // 2
    {{(int32_t)0xB8E38E3A, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xE62433B8, (int32_t)0x4D929B24, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x2FD6A052, (int32_t)0x0CCD0000, (int32_t)0xAC014026, (int32_t)0x00000000, (int32_t)0x73CF0E87, (int32_t)0x26C94D92, (int32_t)0x5936B26C, (int32_t)0xB26C9B28, (int32_t)0x00000000, (int32_t)0x00000000},
     1.713263, -4.1810, 0.548287, -1.3380},   // 3
    {{(int32_t)0x3A2E8BA2, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xFAD40A58, (int32_t)0x40008000, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x364D9364, (int32_t)0x0CCD0000, (int32_t)0xAC014026, (int32_t)0x00000000, (int32_t)0x73CF0E87, (int32_t)0x26C94D92, (int32_t)0x5936B26C, (int32_t)0xABF5A816, (int32_t)0x00000000, (int32_t)0x00000000},
     0.170335, -0.4065, 1.516388, -3.6187},   // 4
    {{(int32_t)0x471C71C6, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xFAD40A58, (int32_t)0x40008000, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x33B79890, (int32_t)0x0CCD0000, (int32_t)0xAC014026, (int32_t)0x00000000, (int32_t)0x73CF0E87, (int32_t)0x38E371C6, (int32_t)0x471C8E38, (int32_t)0xABF5A816, (int32_t)0x00000000, (int32_t)0x00000000},
     0.186261, -0.5412, 1.658164, -4.8181},   // 5
    {{(int32_t)0xFD6A052C, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xBF5A814C, (int32_t)0x4D929B24, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x0676F312, (int32_t)0x0CCD0000, (int32_t)0xAC014026, (int32_t)0x00000000, (int32_t)0x73CF0E87, (int32_t)0x40008000, (int32_t)0x3FFF7FFE, (int32_t)0x814AFD6C, (int32_t)0x00000000, (int32_t)0x00000000},
     0.418177, -0.3945, 1.651981, -1.5585},   // 6
    {{(int32_t)0x19DBCC48, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xF31219DC, (int32_t)0x2E8B5D16, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x00000000, (int32_t)0x529C7908, (int32_t)0xEF9AC668, (int32_t)0x00000000, (int32_t)0x418B229A, (int32_t)0x676ECEDC, (int32_t)0x18913122, (int32_t)0x9890CEE0, (int32_t)0x00000000, (int32_t)0x00000000},
     2.023665, -2.3928, 0.578234, -0.6837},   // 7
    {{(int32_t)0x0CEDE624, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xC5D1745E, (int32_t)0x638DC71A, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x00000000, (int32_t)0x3B579D7C, (int32_t)0xEABE819E, (int32_t)0x00000000, (int32_t)0x4FD332B1, (int32_t)0x40008000, (int32_t)0x3FFF7FFE, (int32_t)0x8295FAD6, (int32_t)0x00000000, (int32_t)0x00000000},
     0.079115, -0.1764, 0.704315, -1.5705},   // 8
    {{(int32_t)0x00000000, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xC5D1745E, (int32_t)0x4D929B24, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x00000000, (int32_t)0x1F6A4E5C, (int32_t)0xDB678517, (int32_t)0x00000000, (int32_t)0x6404BD4F, (int32_t)0x40008000, (int32_t)0x3FFF7FFE, (int32_t)0x8295FAD6, (int32_t)0x10295FAD, (int32_t)0x00000000},
     0.163865, -0.3733, 0.647339, -1.4746},   // 9
    {{(int32_t)0xD9364D94, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xCEDE6244, (int32_t)0x676ECEDC, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x0676F312, (int32_t)0x1BECA478, (int32_t)0xD7545CCC, (int32_t)0x00000000, (int32_t)0x66D26FE8, (int32_t)0x676ECEDC, (int32_t)0x18913122, (int32_t)0xCC486770, (int32_t)0x00000000, (int32_t)0x00000000},
     2.630084, -0.5413, 0.751510, -0.1547},   // 10
    {{(int32_t)0xD9364D94, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xCEDE6244, (int32_t)0x6DE5DBCA, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x33B79890, (int32_t)0x1BECA478, (int32_t)0xD7545CCC, (int32_t)0x00000000, (int32_t)0x66D26FE8, (int32_t)0x5A80B500, (int32_t)0x257F4AFE, (int32_t)0xCC486770, (int32_t)0x00000000, (int32_t)0x00000000},
     2.391472, -0.5842, 0.683330, -0.1669},   // 11
    {{(int32_t)0x19DBCC48, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0xF9890CEE, (int32_t)0x19DB33B6, (int32_t)0x00FFFFFF, (int32_t)0x7F000000, (int32_t)0x40A57EB4, (int32_t)0x3B579D7C, (int32_t)0xEABE819E, (int32_t)0x00000000, (int32_t)0x4FD332B1, (int32_t)0x40008000, (int32_t)0x3FFF7FFE, (int32_t)0x9890CEE0, (int32_t)0x00000000, (int32_t)0x00000000},
     0.149553, -0.0000, 0.398836, -0.0000},   // 12
};

// ---- the words - notes §2, §3 -------------------------------------------------------------------------------------

static double clampd(double x, double lo, double hi) {
    return (x < lo) ? lo : ((x > hi) ? hi : x);
}

static int32_t fraction15(double v) {   // a dial as a 15-bit fraction, its centre exactly a half
    long d = lround(clampd(v, 0.0, 99.0));

    return (d == 50) ? 0x4000 : (int32_t)((d * 32767) / 99);
}

static double unit(int32_t m) {
    return m / 32767.0;
}

tProphReedOscWords proph_reed_osc_words(tProphReedOsc * o, const tProphReedOscSound * s, double increment, double moving, const tProphReedOscMods * m) {
    tProphReedOscWords w;
    int                type     = (s->instrumentType < 0) ? 0 : ((s->instrumentType >= PROPH_REED_TYPES) ? (PROPH_REED_TYPES - 1) : s->instrumentType);
    double             inc      = fmax(increment, 1e-6);
    double             note     = 60.0 + (12.0 * log2(inc * RATE / (2.0 * MIDDLE_C_HZ)));

    memcpy(w.table, kTypes[type].words, sizeof(w.table));

    if (!o->started) {   // notes §5: the taps are set as the note starts
        o->length[0] = (kTypes[type].k1 * 2.0 / inc) + kTypes[type].b1;
        o->length[1] = (kTypes[type].k2 * 2.0 / inc) + kTypes[type].b2;
    }

    for (int t = 0; t < 2; t++) {
        double l     = clampd(o->length[t], 1.0, PROPH_REED_LINE - 2.0);
        double whole = floor(l);

        w.whole[t]    = (int32_t)whole;
        w.fraction[t] = (int32_t)fmin(2147483647.0, round((l - whole) * Q31));
    }

    double             egAmount = clampd(s->pressureEgAmount + (s->pressureEgModAmount * unit(m->pressureEgMod)), 0.0, 99.0);
    double             pressure = (unit(m->pressureEg) * egAmount / 99.0) + (s->pressureLfoAmount / 99.0 * unit(m->pressureLfo)) + (s->pressureAmount / 99.0 * unit(m->pressureSource));

    w.pressure = (int32_t)lround(clampd(pressure, 0.0, 1.0) * PRESSURE_TOP);
    w.reed     = (int32_t)clampd(kTypes[type].words[T93] + round(REED_MOD * Q31 * s->reedAmount / 99.0 * unit(m->reedSource)), -2147483647.0, 2147483647.0);
    w.noise    = fraction15(s->noiseLevel) * NOISE_STEP;
    w.filter   = (int32_t)fmin(2147483647.0, round(2.0 * sin(M_PI * fmin(moving, 0.5) / 2.0) * Q31));
    w.noiseLpf = (int32_t)clampd(round((NOISE_LPF_NOTE * note) + NOISE_LPF_ZERO), 0.0, NOISE_LPF_TOP);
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
    o->started = true;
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
