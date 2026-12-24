/*
 * Z1Alike - the Reed oscillator, in fixed point and in floating point.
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

// Notes: Docs/code-notes/z1ReedOsc.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "z1ReedOsc.h"

#define Q31               (2147483648.0)
#define LINE_MASK         (Z1_REED_LINE - 1)
#define NOISE_STEP        (1312)                        // notes §2: the breath noise, a 15-bit dial times this
#define MIDDLE_C_HZ       (261.663)
#define RATE              (48000.0)
#define LEVEL             (1.86)                        // notes §10: the reed at the voice's output
#define OFFSET_SAMPLES    (20.0)                        // notes §4: the bore's offset at 99
#define BEND_POINTS       (6)
#define BEND_KEYS         (5)
#define BEND_REEDS        (13)

// notes §4, §10: each of the Z1's instrument types as its seventeen dials
static const struct {
    double resonance, open, ceiling, reed, knee;                                                                   // the reed and its filter
    double pressure, pressureKey, pressureCentre;                                                                  // notes §3: full pressure, moved by the key about a centre
    double reflection, junction;                                                                                   // the bell's end and the hole's
    double bore, boreFine, boreOffset, split, lowPass;                                                             // the bore's length, the hole's place along it and the bell's low-pass
    double transpose, tune;                                                                                        // semitones, and 99ths of one
}                   kTypes[Z1_REED_TYPES] = {
    {94.0, 40.0, 85.0, 25.0, 10.0, 65.0, -60.0, 30.0, -95.0,  50.0,  5.0, -10.0, -25.0, 12.0, 20.0,   0.0, -30.0}, //  0 HardSax1
    {97.0, 17.0, 85.0, 40.0, 23.0, 70.0, -66.0, 25.0, -85.0, -50.0, 52.0, -11.0,   0.0, 32.0, 30.0,   0.0,  29.0}, //  1 HardSax2
    {90.0,  0.0, 99.0, 63.0, 14.0, 50.0, -50.0, 44.0, -70.0,  51.0,  0.0,   0.0, -12.0, 13.0, 99.0,  -2.0,   0.0}, //  2 HardSax3
    {86.0,  0.0, 92.0, 47.0, 18.0, 80.0, -61.0, 32.0, -95.0, -16.0,  5.0,   0.0,  -7.0, 93.0, 99.0,  -1.0,  33.0}, //  3 SoftSax1
    {98.0,  6.0, 88.0, 25.0,  0.0, 70.0, -60.0, 32.0, -97.0,  78.0, 48.0,   0.0, -10.0, 53.0, 99.0,  -1.0,   9.0}, //  4 SoftSax2
    {98.0, 25.0, 99.0, 41.0,  0.0, 27.0,   0.0, 42.0, -95.0, -30.0,  8.0,   0.0,  -8.0, 95.0, 99.0,   0.0,  30.0}, //  5 DoubleReed1
    {98.0, 72.0, 50.0,  3.0, 28.0, 78.0, -40.0, 56.0, -83.0, -89.0, 51.0, -68.0,  -6.0, 90.0, 99.0,   0.0,  -1.0}, //  6 DoubleReed2
    {96.0, 68.0, 99.0, 26.0, 99.0, 71.0,   0.0, 35.0, -98.0, -23.0, 28.0,   0.0,  -8.0, 99.0, 99.0,  -1.0,  37.0}, //  7 Bassoon
    {98.0, 85.0, 60.0, 15.0, 15.0, 35.0,   0.0, 43.0, -95.0,   0.0, 40.0,  21.0, -10.0, 65.0, 99.0,   1.0,  35.0}, //  8 Clarinet
    {85.0, 58.0, 80.0, 40.0, 30.0, 59.0,   0.0,  0.0, -95.0,  19.0, 31.0, -39.0, -16.0,  0.0, 50.0,  -6.0,  38.0}, //  9 Flute1
    {94.0,  8.0, 76.0, 58.0, 22.0, 82.0, -30.0, 44.0, -91.0,   0.0, 37.0, -40.0, -12.0, 76.0, 99.0,  -4.0,  39.0}, // 10 Flute2
    {58.0, 58.0, 73.0, 47.0, 30.0, 60.0,   0.0, 32.0, -94.0,  19.0,  0.0, -50.0, -13.0,  0.0, 80.0, -12.0, -18.0}, // 11 PanFlute
    {76.0, 83.0, 84.0, 40.0, 37.0, 50.0, -30.0, 32.0,  59.0,  72.0, 20.0, -34.0, -11.0, 50.0,  0.0,  -5.0, -20.0}, // 12 Ocarina
    {62.0,  0.0, 94.0, 58.0, 54.0, 74.0,   0.0,  0.0,  93.0, -85.0, 60.0,   0.0,  -5.0, 85.0, 99.0,   0.0,  10.0}, // 13 Shakuhachi
    {86.0, 11.0, 73.0, 50.0, 86.0, 36.0, -20.0, 15.0, -36.0,  74.0, 42.0,  74.0,  -6.0, 80.0, 99.0,  -5.0,  64.0}, // 14 Harmonica1
    {74.0, 11.0, 73.0, 50.0, 87.0, 36.0, -20.0, 15.0,  85.0, -13.0,  0.0,  56.0, -10.0, 60.0, 99.0,  -5.0,  75.0}, // 15 Harmonica2
    {98.0, 84.0, 99.0, 17.0, 15.0, 35.0,   0.0,  0.0, -95.0, -99.0, 40.0, -70.0,  -6.0, 90.0, 99.0,  -1.0,  62.0}, // 16 ReedSynth
};

// notes §13: the cents a type's pitch moves with the breath, at middle C and away from it
static const double kBendPressure[BEND_POINTS] = {0.30, 0.45, 0.60, 0.75, 0.88, 0.99};
static const struct {
    double cents[BEND_POINTS];
    // what keys 36 48 60 72 84 add at a pressure of 0.60 and of 0.99
    double keys[2][BEND_KEYS];
    // and what a Reed Mod of -99 -75 -62 -50 -37 -25 -12 0 12 25 50 75 99 adds
    double reed[BEND_REEDS];
}                   kBend[Z1_REED_TYPES]       = {
    {{ -6.2,  -8.9, -11.6, -11.4,  -8.7,  -6.8}, {{ 2.9,  0.0, 0.0,   0.0,   2.2}, {-4.9,  7.8, 0.0,  -2.1,  -2.5}}, {  0.0,   0.0,    0.0,   0.0,   0.0,   0.0,  0.0, 0.0,   0.0,   0.0,   9.7,  19.6,  19.4}}, //  0 HardSax1
    {{-42.0, -31.3, -20.4,  -9.8,  -0.5,   7.3}, {{ 3.9,  0.0, 0.0,  20.8,  15.2}, { 3.1,  0.0, 0.0,  20.9,  15.8}}, {-21.1, -67.9, -104.0, -57.4, -95.5,  59.1,  9.0, 0.0,  12.1,  20.8,  23.7,   9.5, -21.5}}, //  1 HardSax2
    {{ 49.6,  49.8,  49.5,   6.6, -22.3, -33.3}, {{ 4.2,  0.0, 0.0,   0.0,   0.0}, { 5.6, 10.1, 0.0,  37.8,  52.3}}, { 23.6,  71.8,   71.9,  71.6,  71.6,  44.9, 19.6, 0.0, -13.3, -23.7, -26.1, -12.2,  23.3}}, //  2 HardSax3
    {{-21.6, -19.5, -16.6, -16.1, -10.1,   0.4}, {{ 3.7,  0.0, 0.0,   0.0,   0.0}, {-1.9,  4.8, 0.0,   9.7,   4.2}}, {  0.0,   0.0,    0.0,   0.0,   0.0,   0.0,  0.0, 0.0,   0.0,   0.0,   5.4,  21.1,  23.5}}, //  3 SoftSax1
    {{ 29.0,   8.2,  -8.0, -19.3, -24.9, -26.8}, {{ 3.5,  9.3, 0.0,  20.9,  28.5}, { 0.0,  9.2, 0.0,  21.5,  32.8}}, { 43.1,  56.8,   64.6,  72.4,  80.2,  87.3, 95.2, 0.0,  -9.6,  -1.9,  13.3,  28.3,  42.3}}, //  4 SoftSax2
    {{-37.5, -31.6, -23.9, -13.4,  -3.0,   7.6}, {{-1.7,  0.0, 0.0,   0.0,  -8.2}, { 1.6,  0.0, 0.0,   0.0, -29.0}}, { 89.8,   0.0,    0.0,   0.0,   0.0,   0.0, -0.3, 0.0,   2.5,  15.1,  17.0,   9.7,  10.0}}, //  5 DoubleReed1
    {{ -9.6,  -9.6,  -9.6,  -9.6,  -9.6,  -9.6}, {{ 2.1,  0.0, 0.0,   0.0,  -2.2}, { 3.0,  0.0, 0.0,   0.0,   0.0}}, {-39.4, -45.6,  -46.0,  -7.3, -10.3, -10.0,  0.0, 0.0,   0.0,   0.0,   4.2,  16.2,  28.5}}, //  6 DoubleReed2
    {{ 35.5,  36.5,  39.7,  46.4,  54.6,  62.8}, {{ 4.7,  0.0, 0.0,   0.0,   0.0}, { 0.0,  0.0, 0.0,   0.0, -18.9}}, {-63.2, -63.2,  -63.0, -63.2, -29.3, -12.1, -3.1, 0.0,  -3.4, -10.5, -32.3, -54.2, -63.0}}, //  7 Bassoon
    {{  0.0,   0.0,   0.0,  19.2,  50.7,  77.7}, {{ 3.2,  0.0, 0.0,   0.0,   0.0}, { 8.6, -7.8, 0.0, -15.4, -40.2}}, {  0.0,   0.0,    0.0,   0.0,   0.0,   0.0,  0.0, 0.0,   0.0,   0.0,  -5.4, -18.8, -30.6}}, //  8 Clarinet
    {{  0.0,   0.0,   0.0,   0.0,   0.0,   0.0}, {{ 0.0,  0.0, 0.0,   0.0,   0.0}, { 0.0,  0.0, 0.0,   0.0,   0.0}}, {  0.0,   0.0,    0.0,   0.0,   0.0,   0.0,  0.0, 0.0,   0.0,   0.0,   0.0,   0.0,   0.0}}, //  9 Flute1
    {{  0.0,   0.0,   0.0,  -7.4, -24.5, -39.0}, {{ 2.6, -1.8, 0.0,  -5.4,  -5.9}, { 5.2,  0.0, 0.0,  -2.3,  15.2}}, {  0.0,   0.0,    0.0,   0.0,   0.0,   0.0,  0.0, 0.0,   0.0,   0.0,   0.0,   0.0,   0.0}}, // 10 Flute2
    {{-39.1, -17.5,  -1.4,  10.3,  14.5,  14.5}, {{ 0.0,  0.0, 0.0,   0.0, -31.1}, { 0.0,  0.0, 0.0,  -4.1,  -3.9}}, {  0.0,   0.0,    0.0,   0.0,   0.0,   0.0,  0.0, 0.0,   0.0,   0.0,   0.0,   0.0,   0.0}}, // 11 PanFlute
    {{-40.0, -40.0, -40.0, -40.0, -40.0, -40.0}, {{ 0.0, -5.2, 0.0, -10.3, -12.1}, { 3.2, -5.1, 0.0, -10.2, -10.1}}, {  0.0,   0.0,    0.0,   0.0,   0.0,   0.0,  0.0, 0.0,   0.0,   0.0,  19.2,  40.7,  60.6}}, // 12 Ocarina
    {{  0.0,   0.0,   1.9,  16.1,  22.5,  22.5}, {{ 3.1,  0.0, 0.0,   0.0,   0.0}, { 4.1,  0.0, 0.0,   0.0,  -3.8}}, {  0.0,   0.0,    0.0,   0.0,   0.0,   0.0,  0.0, 0.0,   0.0,   0.0,   0.0,   0.0,   0.0}}, // 13 Shakuhachi
    {{ -6.8,  -6.8,  -6.8,  -6.8,  -6.8,  -6.8}, {{ 1.7,  2.4, 0.0,   4.1,   5.3}, { 0.0,  2.2, 0.0,   4.1,   4.9}}, {  8.0,   9.3,   10.5,  11.1,  12.3,  13.2, 14.7, 0.0,   0.9,   1.8,   3.6,   5.9,   7.8}}, // 14 Harmonica1
    {{  0.0,   0.0,   0.0,  -1.1,  -7.4, -15.7}, {{ 3.8,  0.0, 0.0,   0.0,   0.0}, {-8.1, 12.1, 0.0,  15.7,  16.3}}, {  0.0,   0.0,    0.0,   0.0,   0.0,   0.0,  0.0, 0.0,   0.0,   0.0,   0.0,   0.0,   0.0}}, // 15 Harmonica2
    {{ 10.9,  -0.3, -10.7, -20.1, -27.4, -33.0}, {{ 8.3,  0.0, 0.0,   0.0,   4.8}, { 3.8,  0.0, 0.0,   0.0,  10.2}}, { 24.7,  39.0,   42.2,  42.0,  42.2,  42.0, 42.2, 0.0,   0.8,   0.0,   5.7,  13.7,  24.5}}, // 16 ReedSynth
};

// ---- the words - notes §2, §3 -------------------------------------------------------------------------------------

static double clampd(double x, double lo, double hi) {
    return (x < lo) ? lo : ((x > hi) ? hi : x);
}

static int32_t fraction15(double v) {   // a dial as a 15-bit fraction, its centre exactly a half
    long d = lround(clampd(v, 0.0, 99.0));

    return (d == 50) ? 0x4000 : (int32_t)((d * 32767) / 99);
}

static int32_t word(double x) {
    return (int32_t)clampd(round(x * Q31), -2147483647.0, 2147483647.0);
}

static tPzReedTone type_tone(int type) {   // notes §2, §4: the dials as fractions
    double curve   = 0.1 + (0.9 * kTypes[type].knee / 99.0);
    double knee    = (2.0 - curve) / (2.0 + curve);
    double lowPass = kTypes[type].lowPass / 99.0;

    return (tPzReedTone){
        .junction   = word(kTypes[type].junction / 99.0),
        .damping    = word((kTypes[type].resonance / 99.0) - 1.0),
        .reed       = word(kTypes[type].reed / 99.0),
        .open       = word(kTypes[type].open / 99.0),
        .curve      = word(curve),
        .slope      = word(-1.0 / (16.0 * (1.0 - knee))),
        .knee       = word(knee),
        .lowPass    = word(lowPass),
        .keep       = word(1.0 - lowPass),
        .reflection = word(kTypes[type].reflection / 99.0),
    };
}

static double between(const double * at, const double * y, int count, double x) {   // a line through the points, held beyond them
    int i = 0;

    while ((i < (count - 2)) && (x > at[i + 1])) {
        i++;
    }
    return y[i] + (clampd((x - at[i]) / (at[i + 1] - at[i]), 0.0, 1.0) * (y[i + 1] - y[i]));
}

static double breath_bend(int type, double pressure, double key, double reedMod) {   // notes §13: semitones
    static const double kKeys[BEND_KEYS]   = {36.0, 48.0, 60.0, 72.0, 84.0};
    static const double kEnds[2]           = {0.60, 0.99};
    static const double kReeds[BEND_REEDS] = {-1.0, -0.758, -0.626, -0.505, -0.374, -0.253, -0.121, 0.0, 0.121, 0.253, 0.505, 0.758, 1.0};
    double              away[2];

    for (int p = 0; p < 2; p++) {
        away[p] = between(kKeys, kBend[type].keys[p], BEND_KEYS, key);
    }

    return (between(kBendPressure, kBend[type].cents, BEND_POINTS, pressure) + between(kEnds, away, 2, pressure) + between(kReeds, kBend[type].reed, BEND_REEDS, reedMod)) / 100.0;
}

static double full_pressure(int type, double key) {   // notes §3: 0..1
    double centre = 28.0 + kTypes[type].pressureCentre;

    return clampd((kTypes[type].pressure + (kTypes[type].pressureKey * (key - centre) / 127.0)) / 99.0, 0.0, 1.0);
}

static double reed_intensity(double amount) {   // notes §3a
    return (fabs(amount) == 50.0) ? copysign(0.5, amount) : (amount / 99.0);
}

static double type_level(int type) {   // notes §10: the three types the Z1 plays quieter
    return (type == 6) ? 0.72 : (((type == 14) || (type == 15)) ? 0.62 : 1.0);
}

static double unit(int32_t m) {
    return m / 32767.0;
}

tZ1ReedOscWords z1_reed_osc_words(tZ1ReedOsc * o, const tZ1ReedOscSound * s, double increment, double moving, const tZ1ReedOscMods * m, int32_t noiseLpf) {
    tZ1ReedOscWords w;
    int             type     = (s->instrumentType < 0) ? 0 : ((s->instrumentType >= Z1_REED_TYPES) ? (Z1_REED_TYPES - 1) : s->instrumentType);
    double          inc      = fmax(increment, 1e-6);

    w.model.tone        = type_tone(type);

    double          egAmount = clampd(s->pressureEgAmount + (s->pressureEgModAmount * unit(m->pressureEgMod)), 0.0, 99.0);
    double          pressure = clampd((unit(m->pressureEg) * egAmount / 99.0) + (s->pressureLfoAmount / 99.0 * unit(m->pressureLfo)) + (s->pressureAmount / 99.0 * unit(m->pressureSource)) + (s->pressureAmount2 / 99.0 * unit(m->pressureSource2)), 0.0, 1.0);
    double          reedMod  = reed_intensity(s->reedAmount) * unit(m->reedSource);
    double          key      = 60.0 + (12.0 * log2(inc / (2.0 * MIDDLE_C_HZ / RATE)));
    double          shift    = m->smooth + kTypes[type].transpose + (kTypes[type].tune / 99.0) + breath_bend(type, pressure, key, reedMod);
    double          ratio    = pow(2.0, shift / 12.0);                                                       // notes §5, §8, §13
    double          bore     = ((1.0 + (((5.0 * kTypes[type].bore) + kTypes[type].boreFine) / 99.0)) / (inc * ratio)) + (OFFSET_SAMPLES * kTypes[type].boreOffset / 99.0);

    o->length[0]        = bore * kTypes[type].split / 99.0; // notes §1: to the hole, and from there to the bell
    o->length[1]        = bore - o->length[0];

    for (int t = 0; t < 2; t++) {
        double l     = clampd(o->length[t], 0.0, Z1_REED_LINE - 2.0);
        double whole = floor(l);

        w.whole[t]    = (int32_t)whole;
        w.fraction[t] = (int32_t)fmin(2147483647.0, round((l - whole) * Q31));
    }

    double          reach    = reedMod * (kTypes[type].ceiling - kTypes[type].reed) / 99.0;   // notes §3a

    w.model.pressure    = word(pressure * full_pressure(type, key));
    w.model.reed        = word((kTypes[type].reed / 99.0) + reach);
    w.model.noise       = fraction15(s->noiseLevel) * NOISE_STEP;
    w.model.filter      = (int32_t)fmin(2147483647.0, round(2.0 * sin(M_PI * fmin(moving * ratio, 0.5) / 2.0) * Q31));
    w.model.noiseFilter = noiseLpf;   // notes §6
    w.gain              = LEVEL * type_level(type);
    return w;
}

// ---- a sample - notes §1 ------------------------------------------------------------------------------------------

static int32_t section(const tZ1ReedOsc * o, const tZ1ReedOscWords * w, int t) {
    uint32_t near = o->at + (uint32_t)w->whole[t];

    return pz_reed_between(o->line[t][near & LINE_MASK], o->line[t][(near + 1) & LINE_MASK], w->fraction[t]);
}

static double section_float(const tZ1ReedOsc * o, const tZ1ReedOscWords * w, int t) {
    uint32_t near = o->at + (uint32_t)w->whole[t];
    double   a    = o->lineFloat[t][near & LINE_MASK];

    return a + (pz_unit(w->fraction[t]) * (o->lineFloat[t][(near + 1) & LINE_MASK] - a));
}

double z1_reed_osc_fixed(tZ1ReedOsc * o, const tZ1ReedOscWords * w) {
    int32_t crossing = pz_reed_crossing(&w->model, o->hole, o->bell);
    int32_t on       = pz_sample(pz_from_fine(crossing) + pz_mul(o->hole, PZ_ALMOST_ONE >> 8));   // past the hole, toward the bell
    int32_t out      = pz_reed_blow(&o->model, &w->model, pz_fine(pz_from_fine(crossing) + pz_mul(o->bell, PZ_ALMOST_ONE >> 8)));

    o->line[0][o->at] = out;
    o->line[1][o->at] = on;
    o->hole           = section(o, w, 0);
    o->bell           = pz_reed_bell(&o->model, &w->model, section(o, w, 1));
    o->at             = (o->at - 1) & LINE_MASK;
    return out / 8388608.0 * w->gain;
}

double z1_reed_osc_float(tZ1ReedOsc * o, const tZ1ReedOscWords * w) {   // notes §7
    double crossing = pz_unit(w->model.tone.junction) * pz_clip1(o->holeFloat - o->bellFloat);
    double out      = pz_reed_blow_float(&o->model, &w->model, pz_clip1(o->bellFloat + crossing));

    o->lineFloat[0][o->at] = (float)out;
    o->lineFloat[1][o->at] = (float)pz_clip1(o->holeFloat + crossing);
    o->holeFloat           = section_float(o, w, 0);
    o->bellFloat           = pz_reed_bell_float(&o->model, &w->model, section_float(o, w, 1));
    o->at                  = (o->at - 1) & LINE_MASK;
    return out * w->gain;
}

void z1_reed_osc_init(tZ1ReedOsc * o) {
    pz_reed_init(&o->model);
}

void z1_reed_osc_reset(tZ1ReedOsc * o) {
    memset(o, 0, sizeof(*o));
    pz_reed_reset(&o->model);
}
