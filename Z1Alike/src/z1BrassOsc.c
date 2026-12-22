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

#define ONE              ((int32_t)0x7FFFFFFF)
#define Q31              (2147483648.0)
#define PERIOD_KEY       (60.0)
#define PERIOD_AT        (183.469)    // notes §3: the period at that key, in samples
#define FIRST_KEY        (24.0)       // notes §3: the keys the bore's curves were taken over
#define LAST_KEY         (96.0)
#define ZONE_JUMP        (0.08)       // notes §3: a length this much off the last note's is another partial
#define NOISE_TOP        (0x40000000) // notes §5: the noise at 99, against the pressure
#define TONE_TOP         (1.07)       // notes §5: the open bell's word at Tone 99, the dial cubed
#define TONE_LEAST       (0.001)      // notes §5: and its least, which keeps the bore's offset out
#define DAMPING_TOP      (0.885)      // notes §5: the bell's damping at Resonance 0
#define MUTE_FLOOR       (0x02800000)
#define MUTE_TOP         (0x0CCC0000)
#define DAMPING_SPAN     (0.96875)
#define PRESSURE_KEYS    (63.5)   // notes §4a: keys over which the pressure's key slope runs in full
#define PRESSURE_TRIM    (0.74)   // notes §3a: semitones from full pressure to none

#include "z1BrassProgram.inc"

// notes §8: what an instrument type sets
typedef struct {
    double lipGain, lipDamping, lipTune, lipTuneKey;     // §8a
    double pressure, pressureKey, pressureFrom;          // §4a
    double lipDrive, section[3];                         // the pressure into the lip filter, and the three sections of the bore
    double boreOctaves, boreDamping, feedback;           // §3, §1: its low-pass and what it returns
    double fraction[6];                                  // §3
    double level;                                        // §8b
} tBrassType;

static const tBrassType kTypes[Z1_BRASS_TYPES] = {
    {32, 98, -47, 34, 17, -18, 28, 99, {68, -17, 25},   0,  0, 70, {-0.154698, -0.184906, -0.160208,  0.019825,  0.057407, -0.009356}, 1.0},
    {45, 98, -13, 12, 10,  -8,  3, 60, {80,   0,  0}, -11, 42, 70, {-0.154722, -0.140394, -0.022428,  0.044212,  0.001067, -0.091466}, 1.0},
    {31, 97, -17, 11, 32, -24,  0, 99, {53, -32, 11}, -30, 19, 74, {-0.120879, -0.090553, -0.045931,  0.016525, -0.003576, -0.021335}, 1.0},
    {46, 98, -26, 33, 18, -13,  2, 85, { 0, -30, 70},  17, 30, 57, {-0.263350, -0.121872, -0.154873, -0.189776,  0.129715,  0.211546}, 1.0},
    {25, 98, -11,  7, 25, -13, 14, 81, {34, -10,  2},   0, 20, 60, {-0.174030, -0.041307, -0.041566, -0.022353, -0.014664, -0.010534}, 3.0},
    {72, 98,   1,  0, 50, -74, 50, 70, { 0,   0,  0},   0,  0, 50, {-0.173137, -0.042570, -0.035624, -0.009933, -0.012236, -0.014257}, 3.0},
};

// notes §3: the whole periods the bore holds, up to and including each key
static const struct {
    int to, first, others;   // Brass1's, and the other types'
}                       kPeriods[]             = {
    {35, 1, 1}, {41, 2, 2}, {53, 3, 3}, {58, 4, 4}, {65, 3, 3}, {70, 4, 4}, {71, 5, 5}, {72, 5, 6}, {73, 5, 5}, {77, 5, 6}, {82, 6, 8}, {83, 7, 10}, {84, 7, 12}, {85, 7, 10}, {89, 8, 12}, {127, 8, 16},
};

static const int        kTypeAt[8]             = {0x42, 0x53, 0x55, 0x5A, 0x5B, 0x5C, 0x65, 0x71};   // notes §8: where the type's words go
#define SMOOTHING    (0x00600000)

// notes §1: the program's constants, by address
static const struct {
    int     at;
    int32_t value;
}                       kConstants[]           = {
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

static const tBrassType * type_of(const tZ1BrassOscSound * s) {
    return &kTypes[(s->instrumentType < 0) ? 0 : ((s->instrumentType >= Z1_BRASS_TYPES) ? (Z1_BRASS_TYPES - 1) : s->instrumentType)];
}

static double length_ratio(const tBrassType * t, double increment) {   // notes §3: the bore's length over the note's period
    double key = round(key_of(increment)), x = (clampd(key, FIRST_KEY, LAST_KEY) - PERIOD_KEY) / 36.0, fraction = 0.0;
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
    return clampd((t->pressure + (t->pressureKey * fmax(0.0, key - 28.0 - t->pressureFrom) / PRESSURE_KEYS)) / 99.0, 0.0, 1.0);
}

tZ1BrassOscWords z1_brass_osc_words(const tZ1BrassOsc * o, const tZ1BrassOscSound * s, double increment, double held, const tZ1BrassOscMods * m, int32_t noiseLpf) {
    tZ1BrassOscWords   w        = {0};
    const tBrassType * t        = type_of(s);
    double             key      = key_of(held);
    double             egAmount = clampd(s->pressureEgAmount + (s->pressureEgModAmount * unit(m->pressureEgMod)), 0.0, 99.0);
    double             pressure = clampd((unit(m->pressureEg) * egAmount / 99.0) + (s->pressureLfoAmount / 99.0 * unit(m->pressureLfo)) + (s->pressureAmount / 99.0 * unit(m->pressureSource)) + (s->pressureAmount2 / 99.0 * unit(m->pressureSource2)), 0.0, 1.0);
    double             lip      = clampd(level(s->lip) + (s->lipAmount / 99.0 * unit(m->lipSource)), 0.0, 1.0);
    double             moved    = pow(2.0, (m->smooth + (PRESSURE_TRIM * (1.0 - pressure))) / 12.0);   // notes §7, §3a
    double             period   = (increment > 0.0) ? (2.0 / (increment * moved)) : PERIOD_AT;
    double             bore     = (held > 0.0) ? (2.0 / (held * moved)) : PERIOD_AT;
    double             blown    = pressure * full_pressure(t, key);                                                                                                 // notes §4a
    double             lipGain  = 0.14 + (0.667 * t->lipGain / 99.0) + (0.65 * blown) - (0.2 * (key - PERIOD_KEY) / 127.0);                                         // notes §8a
    double             lipTune  = -0.17 + (4.0 * t->lipTune / 99.0) + (0.5 * t->lipTuneKey / 99.0 * pow(2.0, (key - PERIOD_KEY) / 12.0));

    w.length      = (int32_t)round(fmin(bore * o->ratio, (double)(Z1_BRASS_MEMORY / 2 - 2)) * 65536.0);   // notes §3
    w.lipFilter   = word(2.0 * sin(M_PI * fmin(0.45, pow(2.0, lipTune / 12.0) / period)));
    w.boreFilter  = word(2.0 * sin(M_PI * fmin(0.45, pow(2.0, -t->boreOctaves / 99.0) / period)));
    w.pressure    = word(blown);
    w.lipGain     = word(clampd(lipGain, 0.0, 1.0));
    w.breath      = word(blown);
    w.noise       = (int32_t)round(NOISE_TOP * level(s->noiseLevel));   // notes §5
    w.lip         = word(lip);
    w.bellFilter  = s->bellType ? (int32_t)round(MUTE_FLOOR + ((MUTE_TOP - MUTE_FLOOR) * level(s->bellTone))) : word(fmax(TONE_LEAST, TONE_TOP * pow(level(s->bellTone), 3.0)));
    w.bellDamping = word(-DAMPING_TOP * (1.0 - (DAMPING_SPAN * level(s->bellResonance))));
    w.bellTap     = s->bellType ? 0x6A000000 : 0x69000000;              // notes §5: the bell filter's band-pass, or its high-pass
    w.noiseLpf    = noiseLpf;
    w.type[0]     = SMOOTHING;
    w.type[1]     = word(t->lipDrive / 99.0);
    w.type[2]     = word(-0.1 * (1.0 - (t->lipDamping / 99.0)));
    w.type[3]     = word(t->section[0] / 99.0);
    w.type[4]     = word(t->section[1] / 99.0);
    w.type[5]     = word(t->section[2] / 99.0);
    w.type[6]     = word(t->feedback / 99.0);
    w.type[7]     = word(-1.0 + (t->boreDamping / 99.0));
    w.gain        = t->level;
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
    double ratio = length_ratio(type_of(s), increment);

    if ((o->ratio <= 0.0) || (fabs(ratio / o->ratio - 1.0) > ZONE_JUMP)) {   // notes §3: another partial, the other line
        o->dsp.c[0x43] = o->dsp.c[0x43] ? 0 : ONE;
    }
    o->ratio       = ratio;
    o->dsp.c[0x49] = ONE;
}

void z1_brass_osc_reset(tZ1BrassOsc * o) {
    memset(o, 0, sizeof(*o));

    for (size_t i = 0; i < sizeof(kConstants) / sizeof(kConstants[0]); i++) {
        o->dsp.c[kConstants[i].at] = kConstants[i].value;
    }

    o->dsp.mem     = o->memory;
    o->dsp.memMask = Z1_BRASS_MEMORY - 1;
    o->primed      = true;
}
