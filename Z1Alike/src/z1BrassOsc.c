/*
 * Z1Alike - the Brass oscillator, the instrument's own program run instruction by instruction.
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

#include <math.h>
#include <string.h>

#include "z1BrassOsc.h"

#define ONE             ((int32_t)0x7FFFFFFF)
#define Q31             (2147483648.0)
#define FIRST_KEY       (24)
#define PERIOD_KEY      (60.0)
#define PERIOD_AT       (183.469) // notes §3: the period at that key, in samples
#define ZONE_JUMP       (0.08)    // notes §3: a length this much off the last note's is another partial
#define NOISE_TOP       (0x02900000)
#define TONE_TOP        (1.07)    // notes §5: the open bell's word at Tone 99, the dial cubed
#define DAMPING_TOP     (0.885)   // notes §5: the bell's damping at Resonance 0
#define LIP_LAW         (1.4)     // notes §5: the Z1's Lip Character, the dial to this power
#define MUTE_FLOOR      (0x02800000)
#define MUTE_TOP        (0x0CCC0000)
#define DAMPING_SPAN    (0.96875)
#define REST_FRAMES     (1024)   // notes §6: long enough for the bore to settle on the rest words

#include "z1BrassTables.inc"
#include "z1BrassProgram.inc"

// notes §3: each type's own words, at 42 53 55 5A 5B 5C 65 71
static const int     kTypeAt[8]                            = {0x42, 0x53, 0x55, 0x5A, 0x5B, 0x5C, 0x65, 0x71};
static const int32_t kTypeWords[Z1_BRASS_MODELS][8]        = {
    {0x00600000, 0x4D9364D8, (int32_t)0xFB74AF20, 0x4D9364D8, 0x19DBCC48, 0x1364D936, 0x40A57EB4, (int32_t)0xCD9364DA},
    {0x00600000, 0x676F3120, (int32_t)0xFEE6F7F8, 0x471C71C6, 0x26C9B26C, 0x0CEDE624, 0x3A2E8BA2, (int32_t)0xCD9364DA},
    {0x00800000, 0x7FFFFFFF, (int32_t)0xFF876DF0, 0x40A57EB4, 0x19DBCC48, 0x33B79890, 0x4D9364D8, (int32_t)0xB3B79892},
    {0x00600000, 0x7FFFFFFF, (int32_t)0xFF876DF0, 0x40A57EB4, 0x33B79890, 0x2D40A57E, 0x4D9364D8, (int32_t)0xDA814AFE},
};
static const double  kLipGain[Z1_BRASS_MODELS]             = {1.0, 1.0, 0.808, 0.606};               // notes §4: 46 over 4C
static const double  kBreath[Z1_BRASS_MODELS]              = {0.13884, 0.11461, 0.08573, 0.04623};   // and 4F over 4C at key 60, falling with the key (§4a)
static const double  kBreathPerKey[Z1_BRASS_MODELS]        = {0.0, -0.0015899, -0.0007955, -0.00029813};
static const double  kBreathTop[Z1_BRASS_MODELS]           = {0.13884, 0.18935, 0.11362, 1.0};

// notes §8: each Z1 type's bore model, and how far that model sits over the Z1 at keys 36 48 60 72 84, in dB
static const struct {
    int    model;
    double over[5];
}                    kZ1Types[Z1_BRASS_TYPES]              = {
    {0, { 0.5,  5.9,  2.9,  3.8,  5.3}}, {3, {1.9,  3.9, 1.9,  3.6, 8.7}}, {3, {12.6, 13.4,  7.6,  6.6, 5.4}},
    {0, {10.9, 14.6, 10.6, 11.2, 14.7}}, {1, {9.7, 12.8, 2.0, -1.0, 1.3}}, {1, { 9.4,  7.1, -1.8, -2.4, 0.2}},
};

// notes §3a: each type's pitch trim by key, in 1/128 semitone, the instrument's own
static const double  kTrim[Z1_BRASS_MODELS][Z1_BRASS_KEYS] = {
    { 50,  50,  49,  49,  50,  49,  49,  50,  50,  49,  49,  50, 49, 48, 47, 47, 45, 45, 44, 43, 42, 41, 40, 39, 39, 37, 35, 32, 31, 29, 26, 24, 22, 21, 19, 17, 15, 15, 14, 12, 12, 11, 10, 10,  8,  8,  7,  6,  6,  5,  4,  5,  4,  3,  3,  2,  2,  2,  1,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
    { 55,  55,  53,  50,  48,  45,  43,  42,  39,  36,  34,  32, 30, 27, 27, 26, 24, 24, 22, 22, 21, 20, 19, 19, 17, 17, 16, 14, 14, 13, 12, 11, 10,  9,  8,  7,  6,  6,  6,  6,  6,  6,  6,  6,  6,  6,  6,  6,  6,  6,  5,  4,  4,  4,  3,  3,  2,  2,  2,  1,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
    {-71, -66, -60, -55, -50, -45, -39, -35, -30, -24, -19, -14, -9, -5, -1,  3,  8, 13, 16, 21, 25, 29, 33, 38, 42, 41, 41, 41, 40, 39, 39, 39, 37, 37, 36, 36, 35, 34, 32, 31, 30, 29, 27, 26, 25, 23, 22, 21, 19, 19, 18, 18, 18, 18, 18, 18, 18, 17, 17, 17, 17, 17, 16, 17, 17, 16, 16, 17, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16},
    {  0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},
};

// notes §1: the program's constants, by address
static const struct {
    int     at;
    int32_t value;
}                    kConstants[]                          = {
    {0x02, 0x7FFFFFFF}, {0x03, (int32_t)0x80000001}, {0x04, 0x3FFFFFFF}, {0x05, (int32_t)0xC0000001}, {0x06, 0x1FFFFFFF},
    {0x07, 0x00000001}, {0x08,          0x3D000000}, {0x10, 0x00000001}, {0x11,          0x00000001}, {0x25, 0x24000000}, {0x44, 0x03000000},
    {0x45, 0x7CFFFFFF}, {0x47,          0x00880000}, {0x48, 0x7F77FFFF}, {0x49,          0x7FFFFFFF}, {0x4A, 0x00880000}, {0x4B, 0x7F77FFFF},
    {0x4D, 0x00100000}, {0x4E,          0x7FEFFFFF}, {0x50, 0x00880000}, {0x51,          0x7F77FFFF}, {0x61, 0x00002000}, {0x6D, 0x2052BF5A},
    {0x6F, 0x7FFFFFFF}, {0x77,          0x00880000}, {0x78, 0x7F77FFFF},
};

static double clampd(double x, double lo, double hi) {
    return fmin(hi, fmax(lo, x));
}

static double level(double v) {   // a 0..99 dial as a fraction, its centre exactly a half
    return (fabs(v - 50.0) < 1e-9) ? 0.5 : (clampd(v, 0.0, 99.0) / 99.0);
}

static double unit(int32_t mod) {
    return mod / 32767.0;
}

static int32_t word(double x) {
    return (int32_t)clampd(round(x * Q31), -2147483647.0, 2147483647.0);
}

static double key_of(double increment) {
    return (increment > 0.0) ? (PERIOD_KEY + (12.0 * log2(PERIOD_AT * increment / 2.0))) : PERIOD_KEY;
}

static double along(const double * t, double key) {   // notes §3: a table by key, between its keys
    double x = clampd(key - FIRST_KEY, 0.0, Z1_BRASS_KEYS - 1);
    int    i = (int)x;

    return (i >= Z1_BRASS_KEYS - 1) ? t[i] : (t[i] + ((x - i) * (t[i + 1] - t[i])));
}

static int z1_type_of(const tZ1BrassOscSound * s) {
    return (s->instrumentType < 0) ? 0 : ((s->instrumentType >= Z1_BRASS_TYPES) ? Z1_BRASS_TYPES - 1 : s->instrumentType);
}

static int type_of(const tZ1BrassOscSound * s) {   // notes §8: the bore model the type is played on
    return kZ1Types[z1_type_of(s)].model;
}

static double type_gain(const tZ1BrassOscSound * s, double key) {   // notes §8
    double         x    = clampd((key - 36.0) / 12.0, 0.0, 4.0);
    int            i    = (int)fmin(x, 3.0);
    const double * over = kZ1Types[z1_type_of(s)].over;

    return pow(10.0, -(over[i] + ((x - i) * (over[i + 1] - over[i]))) / 20.0);
}

tZ1BrassOscWords z1_brass_osc_words(const tZ1BrassOsc * o, const tZ1BrassOscSound * s, double increment, double held, const tZ1BrassOscMods * m, int32_t noiseLpf) {
    tZ1BrassOscWords w        = {0};
    int              t        = type_of(s);
    double           key      = key_of(held);
    double           smooth   = pow(2.0, (m->smooth - (along(kTrim[t], key) / 128.0)) / 12.0);      // notes §7, §3a
    double           period   = (increment > 0.0) ? (2.0 / (increment * smooth)) : PERIOD_AT;
    double           bore     = (held > 0.0) ? (2.0 / (held * smooth)) : PERIOD_AT;
    double           egAmount = clampd(s->pressureEgAmount + (s->pressureEgModAmount * unit(m->pressureEgMod)), 0.0, 99.0);
    double           pressure = clampd((unit(m->pressureEg) * egAmount / 99.0) + (s->pressureLfoAmount / 99.0 * unit(m->pressureLfo)) + (s->pressureAmount / 99.0 * unit(m->pressureSource)) + (s->pressureAmount2 / 99.0 * unit(m->pressureSource2)), 0.0, 1.0);
    double           lip      = clampd(level(s->lip) + (s->lipAmount / 99.0 * unit(m->lipSource)), 0.0, 1.0);

    w.length      = (int32_t)round(fmin(bore * o->ratio, (double)(Z1_BRASS_MEMORY / 2 - 2)) * 65536.0);   // notes §3
    w.lipFilter   = word(2.0 * sin(M_PI * along(kLipTune[t], key) / period));
    w.boreFilter  = word(2.0 * sin(M_PI * along(kBoreTune[t], key) / period));
    w.pressure    = word(pressure);                                                                       // notes §4
    w.lipGain     = word(pressure * kLipGain[t]);
    w.breath      = word(pressure * fmin(kBreathTop[t], kBreath[t] + (kBreathPerKey[t] * (key - 60.0)))); // notes §4a
    w.noise       = (int32_t)round(NOISE_TOP * level(s->noiseLevel));                                     // notes §5
    w.lip         = word(pow(lip, LIP_LAW));                                                              // notes §5
    w.bellFilter  = s->bellType ? (int32_t)round(MUTE_FLOOR + ((MUTE_TOP - MUTE_FLOOR) * level(s->bellTone))) : word(TONE_TOP * pow(level(s->bellTone), 3.0));
    w.bellDamping = word(-DAMPING_TOP * (1.0 - (DAMPING_SPAN * level(s->bellResonance))));
    w.bellTap     = s->bellType ? 0x6A000000 : 0x69000000;   // notes §5: the bell filter's band-pass, or its high-pass
    w.noiseLpf    = noiseLpf;
    memcpy(w.type, kTypeWords[t], sizeof(w.type));
    w.gain        = type_gain(s, key);
    return w;
}

double z1_brass_osc_fixed(tZ1BrassOsc * o, const tZ1BrassOscWords * w) {
    int32_t * c = o->dsp.c;

    o->dsp.mem = o->memory;   // the voice may have moved
    c[0x41]    = w->length;
    c[0x54]    = w->lipFilter;
    c[0x70]    = w->boreFilter;
    c[0x4C]    = w->pressure;
    c[0x46]    = w->lipGain;
    c[0x4F]    = w->breath;
    c[0x52]    = w->noise;
    c[0x76]    = w->lip;
    c[0x66]    = w->bellFilter;
    c[0x67]    = w->bellDamping;
    c[0x6C]    = w->bellTap;
    c[0x12]    = w->noiseLpf;

    for (int i = 0; i < 8; i++) {
        c[kTypeAt[i]] = w->type[i];
    }

    return brass_frame(&o->dsp, 0) / 8388608.0 * w->gain;
}

void z1_brass_osc_start(tZ1BrassOsc * o, const tZ1BrassOscSound * s, double increment) {
    int    t     = type_of(s);
    int    key   = (int)lround(clampd(key_of(increment), FIRST_KEY, FIRST_KEY + Z1_BRASS_KEYS - 1));
    double ratio = kLengthRatio[t][key - FIRST_KEY];

    if ((o->ratio <= 0.0) || (fabs(ratio / o->ratio - 1.0) > ZONE_JUMP)) {   // notes §3: another partial, the other line
        o->dsp.c[0x43] = o->dsp.c[0x43] ? 0 : ONE;
    }
    o->ratio       = ratio;
    o->key         = key;
    o->dsp.c[0x49] = ONE;
}

void z1_brass_osc_prime(tZ1BrassOsc * o, const tZ1BrassOscSound * s) {
    static const struct {
        int     at;
        int32_t value;
    }                kRest[] = {    // notes §6: the words a program load leaves while no note plays
        {0x41, 0x0133CE06}, {0x46, 0}, {0x4F, 0x3445B242}, {0x54, 0x06FCC4C2}, {0x70, 0x0859E4F0}, {0x4C, 0}, {0x49, 0}, {0x43, 0},
    };
    tZ1BrassOscMods  none    = {0};
    tZ1BrassOscWords w;

    z1_brass_osc_reset(o);
    w         = z1_brass_osc_words(o, s, 0.0, 0.0, &none, ONE);
    z1_brass_osc_fixed(o, &w);

    for (size_t i = 0; i < sizeof(kRest) / sizeof(kRest[0]); i++) {
        o->dsp.c[kRest[i].at] = kRest[i].value;
    }

    for (int i = 0; i < REST_FRAMES; i++) {
        brass_frame(&o->dsp, 0);
    }

    o->primed = true;
}

void z1_brass_osc_reset(tZ1BrassOsc * o) {
    memset(o, 0, sizeof(*o));

    for (size_t i = 0; i < sizeof(kConstants) / sizeof(kConstants[0]); i++) {
        o->dsp.c[kConstants[i].at] = kConstants[i].value;
    }

    o->dsp.mem     = o->memory;
    o->dsp.memMask = Z1_BRASS_MEMORY - 1;
}
