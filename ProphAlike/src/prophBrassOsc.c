/*
 * ProphAlike - the Brass oscillator, the instrument's own program run instruction by instruction.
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

#include <math.h>
#include <string.h>

#include "prophBrassOsc.h"

#define ONE             ((int32_t)0x7FFFFFFF)
#define Q31             (2147483648.0)
#define PERIOD_KEY      (60.0)
#define PERIOD_AT       (183.469) // notes §3: the period at that key, in samples
#define ZONE_JUMP       (0.08)    // notes §3: a length this much off the last note's is another partial
#define NOISE_TOP       (0x02900000)
#define TONE_TOP        (0.1)     // notes §5
#define MUTE_FLOOR      (0x02800000)
#define MUTE_TOP        (0x0CCC0000)
#define DAMPING_SPAN    (0.96875)
#define REST_FRAMES     (8192)   // notes §6: long enough for the bore to settle on the rest words
#define REST_BREATH     (0x3445B242)

#include "prophBrassTables.inc"
#include "prophBrassProgram.inc"

// notes §3: each type's own words, at 42 53 55 5A 5B 5C 65 71
static const int     kTypeAt[8]                       = {0x42, 0x53, 0x55, 0x5A, 0x5B, 0x5C, 0x65, 0x71};
static const int32_t kTypeWords[PROPH_BRASS_TYPES][8] = {
    {0x00600000, 0x4D9364D8, (int32_t)0xFB74AF20, 0x4D9364D8, 0x19DBCC48, 0x1364D936, 0x40A57EB4, (int32_t)0xCD9364DA},
    {0x00600000, 0x676F3120, (int32_t)0xFEE6F7F8, 0x471C71C6, 0x26C9B26C, 0x0CEDE624, 0x3A2E8BA2, (int32_t)0xCD9364DA},
    {0x00800000, 0x7FFFFFFF, (int32_t)0xFF876DF0, 0x40A57EB4, 0x19DBCC48, 0x33B79890, 0x4D9364D8, (int32_t)0xB3B79892},
    {0x00600000, 0x7FFFFFFF, (int32_t)0xFF876DF0, 0x40A57EB4, 0x33B79890, 0x2D40A57E, 0x4D9364D8, (int32_t)0xDA814AFE},
};
static const double  kLipGain[PROPH_BRASS_TYPES]      = {1.0, 1.0, 80.0 / 99.0, 60.0 / 99.0};                         // notes §4: 46 over 4C
static const double  kLipTune[PROPH_BRASS_TYPES]      = {92.0 / 99.0, 1.0, 98.0 / 99.0, 96.0 / 99.0};                 // notes §3: cycles a period
static const double  kBoreOctaves[PROPH_BRASS_TYPES]  = {15.0 / 99.0, 15.0 / 99.0, 20.0 / 99.0, 0.0};                 // notes §3: above the note
static const int     kKeyShift[PROPH_BRASS_TYPES]     = {0, -1, 0, 0};                                                // notes §3: type 1 reads a key down
static const double  kBreath[PROPH_BRASS_TYPES]       = {55.0 / 99.0, 75.0 / 99.0, 45.0 / 99.0, 24.0 / 99.0};         // notes §4a
static const double  kBreathKey[PROPH_BRASS_TYPES]    = {0.0, -80.0 / 99.0, -40.0 / 99.0, -15.0 / 99.0};
static const int     kBreathFrom[PROPH_BRASS_TYPES]   = {12, 12, 25, 12};

// notes §1: the program's constants, by address
static const struct {
    int     at;
    int32_t value;
}                    kConstants[]                     = {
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

static double along(const int16_t * t, double key) {   // notes §3a: a curve by octave, between its points
    double x = clampd(key / 12.0, 0.0, 11.0);
    int    i = (int)x;

    return ((i >= 11) ? t[i] : (t[i] + ((x - i) * (t[i + 1] - t[i])))) / 32768.0;
}

static double pressure_trim(int type, double key, double p, double lip) {   // notes §3a: in semitones
    double x = 0.0;

    if (type < 2) {
        x = (p - 0.7) * along(kPressurePitch[type], key);
    } else if (type == 2) {
        x  = (lip - 0.8) * along(kBlownPitch[4], key);
        x += (p >= 0.6) ? (2.0 * (p - 0.6) * along(kBlownPitch[0], key))
                        : -(along(kBlownPitch[1], key) + (4.0 * p * along(kBlownPitch[2], key)) + (8.0 * p * p * along(kBlownPitch[3], key)));
    }
    return floor(x * 128.0) / 128.0;
}

static int type_of(const tProphBrassOscSound * s) {
    return (s->instrumentType < 0) ? 0 : ((s->instrumentType >= PROPH_BRASS_TYPES) ? PROPH_BRASS_TYPES - 1 : s->instrumentType);
}

static double length_ratio(int type, double increment) {   // notes §3: the bore's length over the note's period
    int key = (int)lround(clampd(key_of(increment) + kKeyShift[type], 0.0, 127.0));

    return pow(2.0, (((key - kKeyShift[type]) * 256) - kBorePitch[type][key]) / 3072.0);
}

tProphBrassOscWords proph_brass_osc_words(const tProphBrassOsc * o, const tProphBrassOscSound * s, double increment, double held, const tProphBrassOscMods * m, int32_t noiseLpf, bool gate) {
    tProphBrassOscWords w        = {0};
    int                 t        = type_of(s);
    double              key      = key_of(held);
    double              egAmount = clampd(s->pressureEgAmount + (s->pressureEgModAmount * unit(m->pressureEgMod)), 0.0, 99.0);
    double              pressure = clampd((unit(m->pressureEg) * egAmount / 99.0) + (s->pressureLfoAmount / 99.0 * unit(m->pressureLfo)) + (s->pressureAmount / 99.0 * unit(m->pressureSource)), 0.0, 1.0);
    double              lip      = clampd(level(s->lip) + (s->lipAmount / 99.0 * unit(m->lipSource)), 0.0, 1.0);
    double              low      = key + kKeyShift[t];
    double              moved    = pow(2.0, (m->smooth + pressure_trim(t, low, pressure, lip)) / 12.0);   // notes §7, §3a
    double              period   = (increment > 0.0) ? (2.0 / (increment * moved * pow(2.0, kKeyShift[t] / 12.0))) : PERIOD_AT;
    double              bore     = (held > 0.0) ? (2.0 / (held * moved)) : PERIOD_AT;
    double              breath   = kBreath[t] + (kBreathKey[t] * fmax(0.0, key - kBreathFrom[t]) / 127.0);

    w.length      = (int32_t)round(fmin(bore * o->ratio, (double)(PROPH_BRASS_MEMORY / 2 - 2)) * 65536.0);   // notes §3
    w.lipFilter   = word(2.0 * sin(M_PI * kLipTune[t] / period));
    w.boreFilter  = word(2.0 * sin(M_PI * pow(2.0, kBoreOctaves[t]) / period));
    w.pressure    = word(pressure);                                   // notes §4
    w.lipGain     = word(pressure * kLipGain[t]);
    w.breath      = word(pressure * fmax(0.0, breath) / 4.0);         // notes §4a
    w.noise       = (int32_t)round(NOISE_TOP * level(s->noiseLevel)); // notes §5
    w.lip         = word(lip);
    w.bellFilter  = s->bellType ? (int32_t)round(MUTE_FLOOR + ((MUTE_TOP - MUTE_FLOOR) * level(s->bellTone))) : word(TONE_TOP * level(s->bellTone));
    w.bellDamping = word(-1.0 + (DAMPING_SPAN * level(s->bellResonance)));
    w.bellTap     = s->bellType ? 0x6A000000 : 0x69000000; // notes §5: the bell filter's band-pass, or its high-pass
    w.noiseLpf    = noiseLpf;
    w.gate        = gate ? ONE : 0;                        // notes §6
    memcpy(w.type, kTypeWords[t], sizeof(w.type));
    return w;
}

double proph_brass_osc_fixed(tProphBrassOsc * o, const tProphBrassOscWords * w) {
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
    c[0x49]    = w->gate;

    for (int i = 0; i < 8; i++) {
        c[kTypeAt[i]] = w->type[i];
    }

    return brass_frame(&o->dsp, 0) / 8388608.0;
}

void proph_brass_osc_start(tProphBrassOsc * o, const tProphBrassOscSound * s, double increment) {
    double ratio = length_ratio(type_of(s), increment);

    if ((o->ratio <= 0.0) || (fabs(ratio / o->ratio - 1.0) > ZONE_JUMP)) {   // notes §3: another partial, the other line
        o->dsp.c[0x43] = o->dsp.c[0x43] ? 0 : ONE;
    }
    o->ratio = ratio;
}

void proph_brass_rest_set(tProphBrassRest * r, const tProphBrassOscSound * s, double increment, double restEg) {
    int                 t    = type_of(s);
    tProphBrassOscMods  none = {0};
    tProphBrassOsc      o    = {.ratio = length_ratio(t, increment)};
    tProphBrassOscWords w    = proph_brass_osc_words(&o, s, increment, increment, &none, ONE, false);

    w.lipGain          = word(kLipGain[t] * clampd(restEg, 0.0, 1.0)); // notes §6
    w.breath           = REST_BREATH;

    if (r->ready && (memcmp(&w, &r->words, sizeof(w)) == 0)) {
        return;
    }
    proph_brass_osc_reset(&r->osc);
    r->osc.dsp.c[0x43] = 0;
    r->words           = w;
    r->left            = REST_FRAMES;
    r->ready           = true;
}

void proph_brass_rest_run(tProphBrassRest * r, uint32_t frames) {
    for ( ; (frames > 0) && (r->left > 0); frames--, r->left--) {
        proph_brass_osc_fixed(&r->osc, &r->words);
    }
}

void proph_brass_osc_prime(tProphBrassOsc * o, const tProphBrassRest * r) {
    *o        = r->osc;
    o->ratio  = 0.0;
    o->primed = true;
}

void proph_brass_osc_reset(tProphBrassOsc * o) {
    memset(o, 0, sizeof(*o));

    for (size_t i = 0; i < sizeof(kConstants) / sizeof(kConstants[0]); i++) {
        o->dsp.c[kConstants[i].at] = kConstants[i].value;
    }

    o->dsp.mem     = o->memory;
    o->dsp.memMask = PROPH_BRASS_MEMORY - 1;
}
