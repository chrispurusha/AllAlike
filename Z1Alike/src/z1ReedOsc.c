/*
 * Z1Alike - the Reed oscillator, in the instrument's fixed point and in floating point.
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

#define ONE            ((int32_t)0x7FFFFFFF)
#define HALF           ((int32_t)0x3FFFFFFF)
#define MINUS_ONE      ((int32_t)-0x7FFFFFFF)
#define Q31            (2147483648.0)
#define M52            ((int64_t)0xFFFFFFFFFFFFF)
#define ACC_TOP        ((int64_t)0x7FFFFFFFFFFF)
#define LINE_MASK      (Z1_REED_LINE - 1)
#define NOISE_STEP     (1312)                           // notes §2: the breath noise, a 15-bit dial times this
#define MIDDLE_C_HZ    (261.663)
#define RATE           (48000.0)
#define LEVEL          (4.074)                          // notes §10: the fitted types' level at the voice's output, +12.2 dB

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

static const int kTableAt[17]          = {0x84, 0x87, 0x88, 0x92, 0x93, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9};

// notes §10: each of the Z1's instrument types, fitted to the Z1's own takes - the words as dials (§2), the bore's
// period over the note's, its share in the first tap and their offset (§4, §5), the filter's tune and full pressure
static const struct {
    double t84, damping, reed, t97, knee, ta5, ta7, ta8;
    double period, split, offset, tune, pressure;
    double law;                                                                                                                                                            // the pressure's power (notes §10)
    double smooth;                                                                                                                                                         // the breath's smoothing a sample (notes §12)
    double ceiling, floor;                                                                                                                                                 // the reed word at full positive and negative reed modulation (notes §3a)
    double trim[5];                                                                                                                                                        // cents above the note to play at keys 36 48 60 72 84 (notes §10)
}                kTypes[Z1_REED_TYPES] = {
    {-22.53,  0.30, 14.03, 82.27, 75.64,  6.49, -91.16,  82.14, 1.47677, 0.9776, -4.7313, 0.9745, 0.3426, 1.320, 0.0078125, 92.58, -74.49, {  -6.6,   -3.3,    1.6,   19.8,   32.9}}, //  0 HardSax1
    {-43.66,  2.38, 22.33, 88.80, 62.24, 24.05, -76.86,  34.23, 0.36409, 0.2053, -4.0127, 1.0321, 0.3132, 0.889, 0.0231100, 98.75,  -1.44, { -58.0,  -61.0,  -60.9,  -64.8,  -52.1}}, //  1 HardSax2
    { 26.86, 20.81, 57.35, 99.00, 56.83, 41.75, -90.22,  30.37, 0.89995, 0.7653, -0.7677, 0.9603, 0.4987, 0.633, 0.0078125, 78.50,  30.92, {  -6.6,   -3.3,   -8.2,   -0.8,    4.5}}, //  2 HardSax3
    { 14.71, -0.86, 23.73, 64.73, 75.31, 69.70, -98.98, -25.20, 0.95964, 0.6427, -3.1724, 1.0143, 0.3003, 1.030, 0.0607700, 60.57,  -7.28, {  -5.6,   -7.6,    2.8,   25.6,   48.2}}, //  3 SoftSax1
    { -2.32,  1.45,  8.62, 67.69, 78.86, 51.14, -69.32, -23.46, 1.40342, 0.1063, -1.9114, 1.0112, 0.6311, 1.418, 0.0078125, 54.52,  -9.57, { -13.1,  -16.4,  -13.1,   -7.4,   -1.2}}, //  4 SoftSax2
    {-65.36, 34.51, 57.26, 97.87, 68.13, 36.42, -82.08,  -8.36, 3.26065, 0.6654, -4.0493, 0.8340, 0.3597, 0.367, 0.0078125, 78.46,  30.84, {   6.6,   29.5,   13.2,   12.4,   12.8}}, //  5 DoubleReed1
    { 56.05, 43.36, 74.27, 45.09, 70.88, 60.63, -42.81,  -2.00, 1.53801, 0.6803, -3.2948, 0.9850, 0.4257, 0.754, 0.0078125, 86.83,  44.97, {  -6.6,   -6.6,  -14.8,  -23.8,  -41.8}}, //  6 DoubleReed2
    { -8.69,  8.97, 68.81, 94.12, 64.17, 68.59, -57.57,  86.83, 0.95595, 0.8648, -3.1499, 0.9475, 0.2397, 0.240, 0.0078125, 84.14,  40.43, {  13.1,   13.1,    4.9,   -0.0,  -13.4}}, //  7 Bassoon
    { 90.56, 15.93, 53.60, 97.12, 74.98, 26.90, -85.45,  65.37, 1.40426, 0.6510, -5.8634, 1.2342, 0.8327, 0.768, 0.0031400, 59.58,  37.71, {  48.8,   39.0,   25.3,    5.9,  -36.4}}, //  8 Clarinet
    {  0.85, 11.14, 65.68, 43.47, 62.37, 97.52, -78.62,  34.36, 2.26314, 0.3114, -4.2103, 0.8389, 0.4964, 1.102, 0.0012600, 99.00,  -0.32, {  48.6,   47.0,   42.2,   31.1,    7.3}}, //  9 Flute1
    {-101.70, 69.25, 42.30, 95.26, 11.47,  4.67, -23.87, -42.78, 1.21477, 0.9899, -4.4083, 0.8001, 0.4821, 0.803, 0.0083100, 68.73,  30.53, { -76.1,  -75.0,  -61.9,  -54.5,  -72.7}}, // 10 Flute2
    { -0.67,  6.56, 78.97, 32.78, 76.68, 76.55, -94.66, -20.60, 3.96423, 0.6131, -4.2361, 0.7666, 0.2395, 1.363, 0.0213300, 84.17,  11.34, {  29.0,   37.1,   38.8,   36.0,   29.0}}, // 11 PanFlute
    { 70.46, 39.45, 59.23, 79.16, 90.18, 45.53, -65.38,  36.03, 1.58765, 0.4322, -0.4493, 0.7865, 0.8205, 0.750, 0.0078125, 79.43,  32.48, { -13.3,  -13.3,  -11.7,  -30.3,  -54.9}}, // 12 Ocarina
    {-97.16, 26.56, 29.99, 95.13, 61.51, 18.21, -26.73, -10.65, 2.39048, 0.5540, -1.7835, 0.9767, 0.6758, 0.959, 0.0078125, 65.04,   8.18, {  -0.0,   23.1,    3.3,    6.6,   15.8}}, // 13 Shakuhachi
    { 21.47, 15.46, 71.08, 35.06, 32.18, 46.80, -36.25, -43.83, 0.81239, 0.2704, -4.9635, 0.9802, 0.5411, 0.965, 0.0078125, 85.26,  42.32, { -19.7,  -13.1,  -14.8,  -19.7,  -22.1}}, // 14 Harmonica1
    { 55.54, 26.29, 85.04, 95.71, 38.20, 79.44, -50.20,  25.22, 2.82971, 0.5934, -0.3423, 0.9321, 0.2598, 0.952, 0.0078125, 92.13,  53.92, { -13.2,   -6.6,   -4.9,   -0.8,   -4.5}}, // 15 Harmonica2
    {-81.62, 59.59, 34.04, 98.76, 32.24, 63.32, -83.23,  25.80, 3.30001, 0.6566, -1.7048, 0.8112, 0.4066, 0.787, 0.0078125, 67.03,  11.54, {  -0.0,   16.5,    6.6,    5.0,    3.7}}, // 16 ReedSynth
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

static void type_words(int type, int32_t * table) {   // notes §10: the dials as words, by the laws of §4
    double t98 = 0.1 + (0.9 * kTypes[type].knee / 99.0);
    double t9b = (2.0 - t98) / (2.0 + t98);
    double ta5 = kTypes[type].ta5 / 99.0;

    table[T84] = word(kTypes[type].t84 / 99.0);
    table[T87] = word(kTypes[type].smooth) - 1;   // notes §12: the instrument's 1/128 is 0x00FFFFFF
    table[T88] = word(1.0 - kTypes[type].smooth);
    table[T92] = word(-kTypes[type].damping / 99.0);
    table[T93] = word(kTypes[type].reed / 99.0);
    table[T95] = (int32_t)0x00FFFFFF;
    table[T96] = (int32_t)0x7F000000;
    table[T97] = word(kTypes[type].t97 / 99.0);
    table[T98] = word(t98);
    table[T99] = word(-1.0 / (16.0 * (1.0 - t9b)));
    table[T9A] = 0;
    table[T9B] = word(t9b);
    table[TA5] = word(ta5);
    table[TA6] = word(1.0 - ta5);
    table[TA7] = word(kTypes[type].ta7 / 99.0);
    table[TA8] = word(kTypes[type].ta8 / 4.0 / 99.0);
    table[TA9] = 0;
}

static double pitch_trim(int type, double inc) {   // notes §10: semitones, along the key, held beyond
    double key = 60.0 + (12.0 * log2(inc / (2.0 * MIDDLE_C_HZ / RATE)));
    double x   = clampd((key - 36.0) / 12.0, 0.0, 4.0);
    int    i   = (int)fmin(x, 3.0);

    return (kTypes[type].trim[i] + ((x - i) * (kTypes[type].trim[i + 1] - kTypes[type].trim[i]))) / 100.0;
}

static double reed_move(int type, double amount) {   // notes §3a: toward the ceiling or the floor
    double end = (amount >= 0.0) ? kTypes[type].ceiling : kTypes[type].floor;

    return fabs(amount) * (end - kTypes[type].reed) / 99.0;
}

static double reed_intensity(double amount) {   // notes §3a
    return (fabs(amount) == 50.0) ? copysign(0.5, amount) : (amount / 99.0);
}

static double unit(int32_t m) {
    return m / 32767.0;
}

tZ1ReedOscWords z1_reed_osc_words(tZ1ReedOsc * o, const tZ1ReedOscSound * s, double increment, double moving, const tZ1ReedOscMods * m, int32_t noiseLpf) {
    tZ1ReedOscWords w;
    int             type     = (s->instrumentType < 0) ? 0 : ((s->instrumentType >= Z1_REED_TYPES) ? (Z1_REED_TYPES - 1) : s->instrumentType);
    double          inc      = fmax(increment, 1e-6);

    type_words(type, w.table);

    double          shift    = m->smooth + pitch_trim(type, inc);
    double          bent     = inc * pow(2.0, shift / 12.0);      // notes §5, §8, §10

    double          share[2] = {kTypes[type].split, 1.0 - kTypes[type].split};

    for (int t = 0; t < 2; t++) {
        o->length[t] = share[t] * ((kTypes[type].period * 2.0 / bent) + kTypes[type].offset);
    }

    for (int t = 0; t < 2; t++) {
        double l     = clampd(o->length[t], 1.0, Z1_REED_LINE - 2.0);
        double whole = floor(l);

        w.whole[t]    = (int32_t)whole;
        w.fraction[t] = (int32_t)fmin(2147483647.0, round((l - whole) * Q31));
    }

    double          egAmount = clampd(s->pressureEgAmount + (s->pressureEgModAmount * unit(m->pressureEgMod)), 0.0, 99.0);
    double          pressure = (unit(m->pressureEg) * egAmount / 99.0) + (s->pressureLfoAmount / 99.0 * unit(m->pressureLfo)) + (s->pressureAmount / 99.0 * unit(m->pressureSource)) + (s->pressureAmount2 / 99.0 * unit(m->pressureSource2));

    w.pressure = word(pow(clampd(pressure, 0.0, 1.0), kTypes[type].law) * kTypes[type].pressure);
    w.reed     = (int32_t)clampd(w.table[T93] + round(Q31 * reed_move(type, reed_intensity(s->reedAmount) * unit(m->reedSource))), -2147483647.0, 2147483647.0);
    w.noise    = fraction15(s->noiseLevel) * NOISE_STEP;
    w.filter   = (int32_t)fmin(2147483647.0, round(2.0 * sin(M_PI * fmin(moving * kTypes[type].tune * pow(2.0, shift / 12.0), 0.5) / 2.0) * Q31));
    w.noiseLpf = noiseLpf;     // notes §6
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

static void start(tZ1ReedOsc * o, const tZ1ReedOscWords * w) {
    for (int i = 0; i < 17; i++) {
        o->c[kTableAt[i]] = w->table[i];
        o->f[kTableAt[i]] = w->table[i] / Q31;
    }

    o->c[0x85] = w->pressure;
    o->c[0x89] = w->noise;
    o->c[0x90] = w->filter;
    o->c[0x93] = w->reed;
}

double z1_reed_osc_fixed(tZ1ReedOsc * o, const tZ1ReedOscWords * w) {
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
    return out / 8388608.0 * LEVEL;
}

// ---- floating point - notes §7 -------------------------------------------------------------------------------------

static double clip1(double x) {
    return fmin(1.0, fmax(-1.0, x));
}

double z1_reed_osc_float(tZ1ReedOsc * o, const tZ1ReedOscWords * w) {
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
    return out * LEVEL;
}

void z1_reed_osc_reset(tZ1ReedOsc * o) {
    memset(o, 0, sizeof(*o));
    o->lcg = 1;
}
