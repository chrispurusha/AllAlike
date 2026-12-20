/*
 * Z1Alike - the modulators: EG 1-4 and LFO 1-4.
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
// Notes: Docs/code-notes/z1Modulators.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>
#include "z1Modulators.h"

// the EG times in milliseconds, Attack/Decay/Slope/Release 0..99 (notes §1)
static const uint16_t kEgMs[100]    = {
    0,         8,    13,    18,    23,    28,    32,    37,    42,    47,    52,    56,
    61,       66,    71,    76,    80,    85,    90,    95,   120,   140,   161,   181,
    202,     222,   243,   263,   284,   304,   325,   345,   366,   386,   407,   427,
    448,     468,   489,   509,   530,   550,   571,   591,   612,   632,   652,   673,
    693,     714,   734,   755,   775,   796,   816,   837,   857,   878,   898,   919,
    939,     960,   980,  1001,  1021,  1533,  2045,  2557,  3069,  3581,  4093,  4605,
    5117,   5629,  6141,  6653,  7165,  7677,  8189,  8701,  9213,  9725, 10237, 11261,
    12285, 13309, 14333, 15357, 16381, 17405, 18429, 19453, 20477, 21501, 22525, 23549,
    24573, 25597, 26621, 27645
};

// the LFO phase step per tick, Frequency 0..199 (notes §3)
static const uint16_t kLfoStep[200] = {
    0,         9,    14,    20,    24,    30,    36,    40,    46,    51,    56,    61,
    67,       72,    77,    82,    88,    93,    98,   103,   109,   114,   119,   124,
    130,     135,   140,   146,   151,   156,   161,   167,   172,   177,   182,   188,
    193,     198,   203,   209,   214,   219,   224,   230,   235,   240,   245,   251,
    256,     261,   274,   287,   300,   313,   327,   340,   353,   366,   379,   392,
    406,     419,   432,   445,   458,   471,   484,   498,   511,   524,   550,   576,
    602,     629,   655,   681,   707,   733,   760,   786,   812,   838,   864,   891,
    917,     943,   969,   995,  1022,  1048,  1074,  1100,  1127,  1153,  1179,  1205,
    1231,   1258,  1284,  1310,  1336,  1363,  1389,  1415,  1441,  1467,  1494,  1520,
    1546,   1572,  1599,  1625,  1651,  1677,  1703,  1730,  1756,  1782,  1808,  1834,
    1861,   1887,  1913,  1939,  1966,  1992,  2018,  2044,  2070,  2097,  2123,  2149,
    2175,   2201,  2228,  2254,  2280,  2306,  2333,  2359,  2385,  2411,  2437,  2464,
    2490,   2516,  2542,  2568,  2595,  2621,  2883,  3145,  3407,  3669,  3932,  4194,
    4456,   4718,  4980,  5242,  5504,  5767,  6029,  6291,  6553,  6815,  7077,  7339,
    7602,   7864,  8126,  8388,  8650,  8912,  9174,  9437,  9699,  9961, 10223, 10485,
    10747, 11009, 11272, 11534, 11796, 12058, 12320, 12582, 12844, 13107, 13369, 13631,
    13893, 14155, 14417, 14679, 14941, 15204, 15466, 15728
};

// semitones x 256 at each modulation intensity 0..99 (notes §5)
static const uint16_t kPitchIntensity[100] = {
    0,       8,   16,   24,   32,   40,   48,   64,   80,   96,  112,  128,
    144,   160,  176,  192,  208,  224,  240,  256,  288,  320,  352,  384,
    416,   448,  480,  512,  544,  576,  608,  640,  672,  704,  736,  768,
    800,   832,  864,  896,  928,  960,  992, 1024, 1088, 1152, 1216, 1280,
    1344, 1408, 1472, 1536, 1600, 1664, 1728, 1792, 1856, 1920, 1984, 2048,
    2112, 2176, 2240, 2304, 2368, 2432, 2496, 2560, 2624, 2688, 2752, 2816,
    2880, 2944, 3008, 3072, 3200, 3328, 3456, 3584, 3712, 3840, 3968, 4096,
    4224, 4352, 4480, 4608, 4736, 4864, 4992, 5120, 5248, 5376, 5504, 5632,
    5760, 5888, 6016, 6144
};

// notes §4: the Gtr Vibrato wave, 256 steps and the end point
static const uint16_t kGtrVibrato[257]     = {
    0,         0,     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
    0,         0,     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
    0,         0,     0,     0,     0,     0,     0,    44,    66,    88,   176,   256,
    270,     312,   396,   494,   592,   704,   836,   968,  1100,  1292,  1496,  1672,
    1848,   2068,  2288,  2508,  2728,  2992,  3256,  3476,  3696,  3960,  4268,  4532,
    4796,   5060,  5324,  5544,  5764,  6028,  6336,  6600,  6864,  7172,  7436,  7744,
    8052,   8316,  8580,  8804,  9020,  9301,  9514,  9727, 10011, 10153, 10366, 10579,
    10792, 11076, 11360, 11644, 11928, 12212, 12567, 12896, 13268, 13594, 13846, 14161,
    14413, 14665, 14980, 15295, 15547, 15925, 16188, 16555, 16896, 17152, 17408, 17691,
    18030, 18319, 18595, 18949, 19273, 19712, 20020, 20398, 20776, 21112, 21476, 21788,
    22204, 22516, 22880, 23192, 23608, 23920, 24336, 24648, 25064, 25476, 25876, 26208,
    26624, 26988, 27352, 27716, 28028, 28392, 28652, 28964, 29326, 29626, 29926, 30176,
    30476, 30744, 30976, 31232, 31426, 31582, 31750, 31918, 32084, 32214, 32352, 32454,
    32532, 32592, 32632, 32669, 32694, 32712, 32726, 32736, 32748, 32754, 32759, 32764,
    32765, 32766, 32767, 32765, 32763, 32759, 32754, 32739, 32714, 32664, 32592, 32484,
    32316, 32076, 31785, 31410, 31010, 30604, 30194, 29825, 29415, 28964, 28472, 27939,
    27242, 26586, 25848, 25233, 24577, 23912, 23192, 22328, 21392, 20456, 19592, 18728,
    17720, 16856, 16064, 15200, 14480, 13688, 12896, 12248, 11456, 10664, 10016,  9440,
    8864,   8288,  7712,  7105,  6580,  6020,  5460,  4865,  4375,  3990,  3535,  3150,
    2870,   2520,  2205,  1960,  1715,  1505,  1295,  1085,   910,   770,   630,   525,
    455,     350,   245,   175,   140,   105,    70,    35,     0,     0,     0,     0,
    0,         0,     0,     0, 0
};

// notes §6: the fade level's step per tick at Fade In 0..99
static const uint16_t kFadeStep[100] = {
    32767, 6553, 3276, 2184, 1638, 1310, 1092, 936, 819, 728, 655, 595,
    546,    504,  468,  436,  409,  385,  364, 344, 327, 312, 297, 284,
    273,    262,  254,  244,  235,  227,  219, 212, 206, 199, 193, 188,
    183,    178,  173,  168,  164,  160,  156, 153, 149, 146, 143, 140,
    137,    134,  131,  222,  192,  169,  151, 137, 125, 114, 106,  98,
    92,      86,   81,   77,   73,   69,   66,  63,  60,  58,  56,  53,
    52,      50,   48,   46,   45,   44,   42,  41,  40,  39,  38,  37,
    36,      35,   34,   33,   32,   32,   31,  30,  30,  29,  28,  28,
    27,      27,   26, 26
};

#define LFO_TICK_MS    (4.096)               // notes §3: the Z1 ticks every 4.096 ms

#define Z1_EG_TICK_MS    (4.096)   // notes §2a: the instrument's EG tick

static void eg_segment(tZ1ModEg * eg, tZ1ModEgStage stage, double to, double ms) {
    eg->stage  = stage;
    eg->from   = eg->level;
    eg->to     = to;
    eg->ms     = 0.0;
    eg->dwell  = (ms <= 0.0);   // notes §2a
    eg->length = eg->dwell ? Z1_EG_TICK_MS : ms;
    eg->share  = 1.0;
}

// notes §8, §8a: a time setting, shortened by its velocity control and moved by the key
// notes §9: `steps` the time modulation's, along the table
static double eg_time_ms(uint32_t time, double steps, double control, double velocity, double keyControl, double note) {
    int    at  = (int)time + (int)floor(steps * 0.99);   // notes §9: floored, as a shifted word is
    double w   = (control >= 0.0) ? (1.0 - (velocity * velocity)) : (1.0 - ((1.0 - velocity) * (1.0 - velocity)));
    double x   = keyControl * (note - 60.0);
    double key = (x >= 0.0) ? (1.0 + (x / 297.0)) : fmax(0.0, 1.0 + (x / 1100.0));

    return kEgMs[(at > 99) ? 99 : ((at < 0) ? 0 : at)] * (1.0 - (fmin(1.0, fabs(control) / 99.0) * w)) * key;
}

// a segment as it begins: Attack, Decay, Slope, Release
static double segment_ms(const tZ1ModEg * eg, const tZ1ModEgSound * sound, int k) {
    const uint32_t time[4] = {sound->attack, sound->decay, sound->slope, sound->release};

    return eg_time_ms(time[k], eg->timeSteps[k], sound->velocityTime[k], eg->velocity, sound->keyTime[k], eg->note);
}

// notes §9
void z1_mod_eg_modulate(tZ1ModEg * eg, const tZ1ModEgSound * sound, double level, double time, double node) {
    double i  = sound->levelMod.intensity / 99.0;

    eg->levelDrop = (sound->levelMod.source == 0) ? 0.0 : fmax(-1.0, (i * level) - fmax(0.0, i));

    for (int k = 0; k < 4; k++) {
        eg->timeSteps[k] = ((sound->timeMod.source == 0) ? 0.0 : (sound->timeMod.intensity * time))
                           + ((sound->nodeSource == 0) ? 0.0 : (sound->nodeIntensity[k] * node));
    }

    if ((sound->timeMod.source == 0) && (sound->nodeSource == 0)) {
        return;
    }
    int    at = (eg->stage == eZ1ModEgAttack) ? 0 : ((eg->stage == eZ1ModEgDecay) ? 1 : ((eg->stage == eZ1ModEgSlope) ? 2 : ((eg->stage == eZ1ModEgRelease) ? 3 : -1)));

    if ((at >= 0) && (eg->length > 0.0) && !eg->dwell) {   // a segment under way keeps its place and goes on at the new rate
        double length = fmax(1e-3, segment_ms(eg, sound, at) * eg->share);

        eg->ms    *= length / eg->length;
        eg->length = length;
    }
}

// notes §1: a key starts the EG from its Start level; letting go releases it from wherever it is
void z1_mod_eg_gate(tZ1ModEg * eg, const tZ1ModEgSound * sound, bool on, double velocity, double note) {
    if (on) {
        double c = fmin(1.0, fabs(sound->velocityLevel) / 99.0);

        eg->gain     = (sound->velocityLevel >= 0.0) ? (1.0 - (c * (1.0 - velocity))) : (1.0 - (c * velocity));  // notes §7
        eg->velocity = velocity;
        eg->note     = note;
        eg->level    = sound->start;
        eg->value    = eg->level * eg->gain * (1.0 + eg->levelDrop);    // notes §9: what another time modulation reads as the note begins
        eg_segment(eg, eZ1ModEgAttack, sound->attackLevel, segment_ms(eg, sound, 0));
    } else if ((eg->stage != eZ1ModEgIdle) && (eg->stage != eZ1ModEgDone)) {
        eg_segment(eg, eZ1ModEgRelease, sound->releaseLevel, segment_ms(eg, sound, 3));
    }
}

// voices notes §48: the attack just started goes on from `value` (level x gain) - never below where a fresh note
// starts - and takes only the share of its time still to go, as a rate-based envelope would
void z1_mod_eg_start_at(tZ1ModEg * eg, const tZ1ModEgSound * sound, double value) {
    if ((eg->stage != eZ1ModEgAttack) || (eg->gain <= 0.0)) {
        return;
    }
    double now  = value / (eg->gain * fmax(1e-3, 1.0 + eg->levelDrop));
    double span = eg->to - sound->start;

    now       = (span >= 0.0) ? fmax(now, sound->start) : fmin(now, sound->start);

    if (fabs(span) > 1e-9) {
        eg->share   = fmin(1.0, fmax(0.0, (eg->to - now) / span));
        eg->length *= eg->share;
    }
    eg->level = eg->from = now;
    eg->value = now * eg->gain;
}

// notes §2: every segment eases out, (1 - (1 - u)^2) of the way from where it began
double z1_mod_eg_advance(tZ1ModEg * eg, const tZ1ModEgSound * sound, double ms) {
    while ((ms > 0.0) && (eg->stage != eZ1ModEgIdle) && (eg->stage != eZ1ModEgSustain) && (eg->stage != eZ1ModEgDone)) {
        double step = fmin(ms, eg->length - eg->ms);
        double u;

        eg->ms   += step;
        ms       -= step;
        u         = (eg->length > 0.0) ? fmin(1.0, eg->ms / eg->length) : 1.0;
        eg->level = eg->dwell ? eg->to : (eg->from + ((eg->to - eg->from) * (1.0 - ((1.0 - u) * (1.0 - u)))));

        if (u >= 1.0) {
            switch (eg->stage) {
                case eZ1ModEgAttack:
                    eg_segment(eg, eZ1ModEgDecay, sound->breakPoint, segment_ms(eg, sound, 1));
                    break;

                case eZ1ModEgDecay:
                    eg_segment(eg, eZ1ModEgSlope, sound->sustain, segment_ms(eg, sound, 2));
                    break;

                case eZ1ModEgSlope:
                    eg->stage = eZ1ModEgSustain;
                    break;

                default:
                    eg->stage = eZ1ModEgDone;
                    break;
            }
        }
    }

    if (eg->stage == eZ1ModEgSustain) {
        eg->level = sound->sustain;   // a sustain changed while it is held
    }
    eg->value = eg->level * eg->gain * (1.0 + eg->levelDrop);
    return eg->value;
}

static int16_t gSine[257];   // notes §4: a quarter of a sine

static void make_sine(void) {
    if (gSine[256] == 0) {
        for (int i = 0; i < 257; i++) {
            gSine[i] = (int16_t)floor(32767.0 * sin(i * M_PI / 512.0));
        }
    }
}

static int16_t sine(uint16_t phase) {
    uint16_t a = phase & 0x7FFFu;

    if (a >= 0x4000u) {
        a = (uint16_t)(0x8000u - a);
    }
    int      i = a >> 6;
    int32_t  v = gSine[i];
    uint32_t f = a & 0x3Fu;

    if (f != 0) {
        v += (int32_t)(((((uint32_t)(gSine[i + 1] - gSine[i]) & 0xFFu) * f) << 2) >> 8) & 0xFF;
    }
    return (phase & 0x8000u) ? (int16_t)-v : (int16_t)v;
}

static int16_t tri(uint16_t phase) {
    int32_t x = (int32_t)(int16_t)phase * 2;

    if (x > 0x7FFF) {
        x = 0xFFFE - x;
    } else if (x < -0x8000) {
        x = -0x10000 - x;
    }
    return (int16_t)x;
}

static int16_t negate(uint16_t x) {
    return (x == 0x8000u) ? 0x7FFF : (int16_t)-(int16_t)x;
}

static uint16_t cube(uint16_t u) {
    uint32_t h = ((uint32_t)u * u) >> 16;

    return (uint16_t)((h * u) >> 16);
}

// notes §4: the instrument's random register, a bit a step
uint16_t z1_mod_random(uint16_t r) {
    uint32_t bit = ((r >> 15) ^ (r >> 11) ^ (r >> 8) ^ (r >> 2)) & 1u;

    return (uint16_t)((r >> 1) | (bit << 15));
}

// notes §4: a triangle whose peak the random value moves
static int16_t bent_tri(uint16_t phase, uint16_t r) {
    uint32_t a = (phase & 0x8000u) ? (uint16_t)-(int16_t)phase : phase;
    int16_t  q = (int16_t)r >> 2;
    uint16_t b = (uint16_t)(q + (q >> 1) + 0x3FFF);
    uint32_t w = (a <= b) ? ((a << 14) / b) : ((((a - b) & 0xFFFFu) << 14) / (uint16_t)(0x7FFF - b)) + 0x3FFF;

    return tri((phase & 0x8000u) ? (uint16_t)-(int32_t)w : (uint16_t)w);
}

static int16_t step(int16_t x, int n, const int16_t * at, const int16_t * level) {
    for (int i = 0; i < n; i++) {
        if (x < at[i]) {
            return level[i];
        }
    }

    return level[n];
}

// notes §4: wave 0..31 at the phase, as the instrument computes it; the random waves draw at the phase's crossings
static int16_t wave(uint32_t w, uint16_t phase, uint16_t previous, uint16_t * r) {
    static const int16_t kTri3At[3] = {-0x5555, 0, 0x5555}, kTri3[4] = {-0x7FFF, -10922, 0x2AAA, 0x7FFF};
    static const int16_t kSaw3At[3] = {-0x4000, 0, 0x4000};
    static const int16_t kTri4At[2] = {-0x3FFF, 0x3FFF}, kTri4[3] = {-0x7FFF, 0, 0x7FFF};
    static const int16_t kSaw6At[5] = {-0x5555, -0x2AAB, 0, 0x2AAA, 0x5555};
    static const int16_t kSaw6[6]   = {-0x7FFF, -19660, -6553, 0x1999, 0x4CCC, 0x7FFF};
    bool                 crossed    = ((previous ^ phase) & 0x8000u) != 0;
    bool                 rose       = crossed && !(phase & 0x8000u);

    switch (w) {
        case 0:  return sine(phase);

        case 1:  return sine(phase + 0x8000u);

        case 2:  return sine(phase + 0x4000u);

        case 3:  return sine(phase - 0x4000u);

        case 4:  return tri(phase);

        case 5:  return tri(phase + 0x4000u);

        case 6:  return tri(phase + 0x8000u);

        case 7:  return tri(phase - 0x4000u);

        case 8:  return (int16_t)phase;

        case 9:  return (int16_t)(phase + 0x8000u);

        case 10: return negate(phase);

        case 11: return negate(phase + 0x8000u);

        case 12: return (phase & 0x8000u) ? -0x7FFF : 0x7FFF;

        case 13: return (phase & 0x8000u) ? 0x7FFF : -0x7FFF;

        case 14:
        case 15:

            if ((w == 14) ? rose : crossed) {
                *r = z1_mod_random(*r);
            }
            return (int16_t)(((int32_t)tri(phase) * (*r >> 1) * 2) >> 16);

        case 16:

            if (rose) {
                *r = z1_mod_random(*r);
            }
            return (phase & 0x8000u) ? (int16_t)-(int16_t)(*r << 1) : (int16_t)(*r << 1);

        case 17:

            if (crossed) {
                *r = z1_mod_random(*r);
            }
            return (int16_t)*r;

        case 18:
        case 19:

            if ((w == 18) ? rose : crossed) {
                *r = z1_mod_random(*r);
            }
            return bent_tri(phase, *r);

        case 20:
        {
            uint16_t u = (uint16_t)sine(phase - 0x4000u) ^ 0x8000u;
            uint16_t h = (uint16_t)(((uint32_t)u * u) >> 16);

            return (int16_t)-(int16_t)((h ? h : 1u) ^ 0x8000u);
        }

        case 21:
        {
            int     i  = phase >> 8;
            int16_t lo = (int16_t)((kGtrVibrato[i] - 0x4000) * 2);
            int16_t hi = (int16_t)((kGtrVibrato[i + 1] - 0x3FFF) * 2);
            int32_t p  = (int32_t)(phase & 0xFFu) * (int16_t)(hi - lo);

            return (int16_t)(((p >> 8) & 0xFFFF) + lo);
        }

        case 22: return step(tri(phase), 3, kTri3At, kTri3);

        case 23: return step((int16_t)phase, 3, kSaw3At, kTri3);

        case 24: return step(tri(phase), 2, kTri4At, kTri4);

        case 25: return step((int16_t)phase, 5, kSaw6At, kSaw6);

        case 26: return (int16_t)(cube(phase) ^ 0x8000u);

        case 27:
        {
            uint16_t x = phase + 0x8000u;

            return (int16_t)(cube((uint16_t)(-(int32_t)((x == 0x8000u) ? 0x8001u : x)) ^ 0x8000u) ^ 0x8000u);
        }

        case 28:
        {
            int16_t  t = tri(phase);
            uint16_t a = (uint16_t)(((t < 0) ? -(int32_t)((t == -0x8000) ? -0x7FFF : t) : t) << 1);
            uint16_t c = (uint16_t)(cube(a) >> 1);

            return (t < 0) ? (int16_t)-(int16_t)c : (int16_t)c;
        }

        case 29: return (int16_t)(cube((uint16_t)tri(phase - 0x4000u) ^ 0x8000u) ^ 0x8000u);

        case 30:   // notes §4a: Vector, from the last draw to this one over the half cycle
        {
            if (crossed) {
                *r = z1_mod_random(*r);
            }
            int32_t from = (int16_t)(uint16_t)(*r << 1);

            return (int16_t)(from + ((((int16_t)*r - from) * (int32_t)(phase & 0x7FFFu)) >> 15));
        }

        case 31: return tri(phase);   // notes §4a: TRI Random, its phase moved by the start drawn at sync

        default: return tri(phase);
    }
}

// notes §6: an intensity -99..99 as the instrument's word, 50 exactly a half
int32_t z1_mod_word(double v) {
    long o = lround(fmin(99.0, fmax(-99.0, v)));

    return (labs(o) == 50) ? ((o > 0) ? 16384 : -16384) : (int32_t)((o * 32767) / 99);
}

// notes §3a: the phase step after Frequency modulation, m -0x7FFF..0x7FFF
static uint16_t lfo_step(uint32_t frequency, int32_t m) {
    int32_t step = kLfoStep[(frequency > 199) ? 199 : frequency];

    if (m >= 0) {
        int32_t top    = kLfoStep[199];
        int32_t target = (step ? step : 1) * 8;

        if (target > top) {
            target = top;
        }
        return (uint16_t)(step + (((target - step) * m * 2) >> 16));
    }
    return (uint16_t)(step + ((step * m * 2) >> 16));
}

// notes §6: the level a tick of Fade In moves
static void fade_tick(tZ1ModLfo * lfo, const tZ1ModLfoSound * sound) {
    int32_t step = kFadeStep[(abs(sound->fade) > 99) ? 99 : abs(sound->fade)];
    int32_t l    = lfo->fadeLevel;

    if (sound->fade < 0) {
        step = -step;
    }

    if ((l == 0x7FFF) || ((step < 0) && (l == 0))) {
        return;
    }
    l              = l + step;
    lfo->fadeLevel = (l > 0x7FFF) ? 0x7FFF : ((l < 0) ? 0 : l);
}

void z1_mod_lfo_sync(tZ1ModLfo * lfo) {
    lfo->startPhase = (uint16_t)(((uint32_t)lfo->startPhase + lfo->random) * 25173u + 13849u);   // notes §4a
    lfo->previous = 0x8000u;
    lfo->phase    = 0;
    lfo->ticks    = 0.0;
}

void z1_mod_lfo_start(tZ1ModLfo * lfo, const tZ1ModLfoSound * sound, uint32_t seed) {
    int32_t delay = (z1_mod_word(sound->delay) * 7500 * 2) >> 16;   // notes §6: ticks

    make_sine();

    if (lfo->random == 0) {
        lfo->random = (uint16_t)((seed >> 8) | 1u);   // notes §4: the instrument's register is never cleared
    }

    if (sound->keySync == 2) {   // notes §12: by Voice
        z1_mod_lfo_sync(lfo);
    }
    lfo->delayCount = delay;
    lfo->fadeLevel  = 0x7FFF;

    if (sound->mode == 1) {
        lfo->delayCount = 0;
        lfo->fadeLevel  = (sound->fade > 0) ? 0 : 0x7FFF;
    } else if (sound->fade > 0) {
        lfo->fadeLevel = 0;
    } else if (sound->fade < 0) {
        lfo->fadeLevel  = 0x7FFE;  // a level of 0x7FFF would never fade
        lfo->delayCount = -delay;  // full until the Delay is over, then fading
    }
    lfo->raw        = wave(sound->wave, (sound->wave == 31) ? (uint16_t)(lfo->phase + lfo->startPhase) : lfo->phase, lfo->previous, &lfo->random);
}

int32_t z1_mod_lfo_key_track(int32_t keyTrack, double note) {
    int32_t k = (int32_t)((note - 60.0) * 27.576) * keyTrack;

    return (k > 0x7FFF) ? 0x7FFF : ((k < -0x7FFF) ? -0x7FFF : k);
}

// notes §3: a 16-bit phase stepped every tick; the wave is worked out each tick
double z1_mod_lfo_advance(tZ1ModLfo * lfo, const tZ1ModLfoSound * sound, double ms, int32_t frequencyMod) {
    lfo->ticks += ms / LFO_TICK_MS;

    while (lfo->ticks >= 1.0) {
        lfo->ticks -= 1.0;

        if (sound->mode == 1) {
            continue;          // notes §3: OFF holds the value it had as the note began
        }

        if (lfo->delayCount > 0) {
            if (--lfo->delayCount != 0) {
                continue;      // notes §6: the LFO waits out the Delay
            }
            fade_tick(lfo, sound);
        } else if (lfo->delayCount < 0) {
            if (++lfo->delayCount == 0) {
                fade_tick(lfo, sound);
            }
        } else {
            fade_tick(lfo, sound);
        }

        if (lfo->previous == 0x8000u) {
            lfo->previous = 0x8001u;   // a Key Sync start holds its first tick
        } else {
            uint16_t next = (uint16_t)(lfo->phase + ((sound->syncHz > 0.0) ? (uint16_t)lround(sound->syncHz * LFO_TICK_MS * 65.536) : lfo_step(sound->frequency, frequencyMod)));

            lfo->previous = lfo->phase;
            lfo->phase    = (next == 0x8000u) ? 0x8001u : next;
        }
        lfo->raw = wave(sound->wave, (sound->wave == 31) ? (uint16_t)(lfo->phase + lfo->startPhase) : lfo->phase, lfo->previous, &lfo->random);
    }
    int32_t o = z1_mod_word(sound->offset * 99.0);   // notes §6: Offset scales the wave to make room
    int32_t x = ((((int32_t)lfo->raw * (0x7FFF - abs(o))) * 2) >> 16) + o;

    x          = (x > 0x7FFF) ? 0x7FFF : ((x < -0x7FFF) ? -0x7FFF : x);
    x          = (x * lfo->fadeLevel * 2) >> 16;
    lfo->value = x / 32767.0;
    return lfo->value;
}

double z1_pitch_intensity(double intensity) {
    double a = fmin(99.0, fabs(intensity));
    int    i = (int)a;
    double s = (kPitchIntensity[i] + ((i < 99) ? (kPitchIntensity[i + 1] - kPitchIntensity[i]) * (a - i) : 0.0)) / 256.0;

    return (intensity < 0.0) ? -s : s;
}
