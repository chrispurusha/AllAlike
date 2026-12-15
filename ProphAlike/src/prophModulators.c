/*
 * ProphAlike - the modulators: EG 1-4 and LFO 1-4.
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
// Notes: Docs/code-notes/prophModulators.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>
#include "prophModulators.h"

// the EG times in milliseconds, Attack/Decay/Slope/Release 0..99 (notes §1)
static const uint16_t kEgMs[100]    = {
    4,         8,    13,    18,    23,    28,    32,    37,    42,    47,    52,    56,
    61,       66,    71,    76,    80,    85,    90,    95,   100,   120,   140,   160,
    180,     200,   220,   240,   260,   280,   300,   320,   340,   360,   380,   400,
    420,     440,   460,   480,   500,   650,   800,   950,  1100,  1250,  1400,  1550,
    1700,   1850,  2000,  2150,  2300,  2450,  2600,  2750,  2900,  3050,  3200,  3350,
    3500,   3650,  3800,  3950,  4100,  4250,  4400,  4550,  4700,  4850,  5000,  5862,
    6724,   7586,  8448,  9310, 10172, 11034, 11896, 12758, 13620, 14482, 15344, 16206,
    17068, 17931, 18793, 19655, 20517, 21379, 22241, 23103, 23965, 24827, 25689, 26551,
    27413, 28275, 29137, 30000
};

// the LFO phase step per tick, Frequency 0..199 (notes §3)
static const uint16_t kLfoStep[200] = {
    0,        13,    19,    26,    32,    39,    45,    52,    58,    65,    72,    78,
    85,       91,    98,   104,   111,   117,   124,   131,   137,   144,   150,   157,
    163,     170,   176,   183,   190,   196,   203,   209,   216,   222,   229,   235,
    242,     249,   255,   262,   275,   288,   301,   314,   327,   340,   353,   366,
    380,     393,   406,   419,   432,   445,   458,   471,   484,   498,   511,   524,
    543,     563,   583,   602,   622,   642,   661,   681,   701,   720,   740,   760,
    779,     799,   819,   838,   858,   878,   897,   917,   937,   956,   976,   996,
    1015,   1035,  1055,  1074,  1094,  1114,  1133,  1153,  1173,  1192,  1212,  1232,
    1251,   1271,  1291,  1310,  1336,  1363,  1389,  1415,  1441,  1467,  1494,  1520,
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

static const float    kGrowl[64]           = {
    +1.000f, +1.000f, +0.999f, +0.998f, +0.995f, +0.989f, +0.979f, +0.964f,
    +0.942f, +0.912f, +0.884f, +0.828f, +0.770f, +0.714f, +0.629f, +0.539f,
    +0.440f, +0.331f, +0.214f, +0.090f, -0.038f, -0.163f, -0.291f, -0.409f,
    -0.528f, -0.640f, -0.741f, -0.822f, -0.890f, -0.946f, -0.982f, -0.998f,
    -0.996f, -0.976f, -0.934f, -0.874f, -0.806f, -0.714f, -0.609f, -0.513f,
    -0.383f, -0.253f, -0.153f, -0.006f, +0.119f, +0.242f, +0.359f, +0.467f,
    +0.560f, +0.643f, +0.722f, +0.788f, +0.842f, +0.888f, +0.921f, +0.948f,
    +0.968f, +0.982f, +0.991f, +0.996f, +0.998f, +0.999f, +1.000f, +1.000f
};

static const float    kGtrVibrato[64]      = {
    -1.000f, -1.000f, -1.000f, -1.000f, -1.000f, -1.000f, -1.000f, -0.999f,
    -0.988f, -0.974f, -0.947f, -0.913f, -0.859f, -0.799f, -0.735f, -0.671f,
    -0.612f, -0.544f, -0.474f, -0.416f, -0.364f, -0.302f, -0.232f, -0.151f,
    -0.080f, -0.007f, +0.064f, +0.140f, +0.229f, +0.315f, +0.400f, +0.489f,
    +0.582f, +0.670f, +0.751f, +0.830f, +0.896f, +0.939f, +0.974f, +0.992f,
    +0.997f, +0.999f, +1.000f, +0.999f, +0.988f, +0.934f, +0.835f, +0.730f,
    +0.577f, +0.405f, +0.181f, -0.035f, -0.214f, -0.391f, -0.536f, -0.679f,
    -0.784f, -0.868f, -0.926f, -0.961f, -0.986f, -0.996f, -1.000f, -1.000f
};

static const float    kExpSawUp[64]        = {
    -1.000f, -1.000f, -1.000f, -1.000f, -0.999f, -0.999f, -0.998f, -0.997f,
    -0.995f, -0.994f, -0.991f, -0.989f, -0.986f, -0.982f, -0.977f, -0.972f,
    -0.967f, -0.960f, -0.952f, -0.944f, -0.935f, -0.925f, -0.914f, -0.902f,
    -0.889f, -0.875f, -0.860f, -0.842f, -0.824f, -0.806f, -0.785f, -0.763f,
    -0.740f, -0.720f, -0.689f, -0.660f, -0.636f, -0.600f, -0.566f, -0.537f,
    -0.496f, -0.456f, -0.422f, -0.376f, -0.330f, -0.286f, -0.237f, -0.185f,
    -0.131f, -0.077f, -0.023f, +0.038f, +0.101f, +0.167f, +0.217f, +0.294f,
    +0.370f, +0.447f, +0.517f, +0.590f, +0.681f, +0.769f, +0.859f, +0.952f
};

static const float    kExpSawDown[64]      = {
    +0.941f, +0.852f, +0.764f, +0.680f, +0.598f, +0.518f, +0.442f, +0.367f,
    +0.294f, +0.225f, +0.157f, +0.094f, +0.036f, -0.023f, -0.082f, -0.138f,
    -0.181f, -0.240f, -0.287f, -0.334f, -0.379f, -0.421f, -0.454f, -0.498f,
    -0.535f, -0.570f, -0.598f, -0.633f, -0.663f, -0.692f, -0.716f, -0.741f,
    -0.764f, -0.787f, -0.804f, -0.826f, -0.844f, -0.858f, -0.876f, -0.890f,
    -0.902f, -0.915f, -0.925f, -0.935f, -0.945f, -0.953f, -0.960f, -0.967f,
    -0.973f, -0.977f, -0.982f, -0.986f, -0.989f, -0.992f, -0.994f, -0.996f,
    -0.997f, -0.998f, -0.999f, -1.000f, -1.000f, -1.000f, -1.000f, -1.000f
};

static const float    kExpTri[64]          = {
    +0.000f, +0.001f, +0.004f, +0.011f, +0.021f, +0.041f, +0.068f, +0.105f,
    +0.149f, +0.215f, +0.275f, +0.378f, +0.469f, +0.602f, +0.748f, +0.915f,
    +0.902f, +0.736f, +0.593f, +0.469f, +0.364f, +0.276f, +0.204f, +0.145f,
    +0.106f, +0.066f, +0.039f, +0.022f, +0.010f, +0.004f, +0.001f, +0.000f,
    -0.000f, -0.001f, -0.004f, -0.011f, -0.023f, -0.043f, -0.068f, -0.105f,
    -0.154f, -0.211f, -0.287f, -0.380f, -0.477f, -0.607f, -0.757f, -0.900f,
    -0.902f, -0.740f, -0.597f, -0.472f, -0.364f, -0.279f, -0.216f, -0.149f,
    -0.101f, -0.065f, -0.039f, -0.022f, -0.010f, -0.004f, -0.001f, -0.000f
};

static const float    kStrVibrato[64]      = {
    -1.000f, -1.000f, -0.999f, -0.998f, -0.995f, -0.990f, -0.984f, -0.974f,
    -0.962f, -0.950f, -0.931f, -0.908f, -0.881f, -0.850f, -0.822f, -0.777f,
    -0.728f, -0.674f, -0.613f, -0.549f, -0.479f, -0.398f, -0.308f, -0.208f,
    -0.126f, -0.000f, +0.131f, +0.268f, +0.413f, +0.562f, +0.726f, +0.903f,
    +0.915f, +0.743f, +0.574f, +0.416f, +0.280f, +0.135f, +0.018f, -0.098f,
    -0.207f, -0.303f, -0.390f, -0.473f, -0.549f, -0.610f, -0.672f, -0.726f,
    -0.770f, -0.813f, -0.849f, -0.879f, -0.907f, -0.928f, -0.947f, -0.962f,
    -0.974f, -0.983f, -0.990f, -0.994f, -0.997f, -0.999f, -1.000f, -1.000f
};

#define VELOCITY_TIME_STEP    (0.13)         // notes §8: time steps per unit of control, at the full effect
#define LFO_TICK_MS           (195.0 / 48.0) // notes §3: 195 samples at 48 kHz

static double eg_ms(uint32_t time) {
    return kEgMs[(time > 99) ? 99 : time];
}

static void eg_segment(tProphModEg * eg, tProphModEgStage stage, double to, double ms) {
    eg->stage  = stage;
    eg->from   = eg->level;
    eg->to     = to;
    eg->ms     = 0.0;
    eg->length = ms;
}

// notes §8: a time setting moved by its velocity control, read between the table's steps
static double eg_time_ms(uint32_t time, double control, double velocity) {
    double w = (control >= 0.0) ? (1.0 - (velocity * velocity)) : (1.0 - ((1.0 - velocity) * (1.0 - velocity)));
    double t = fmin(99.0, fmax(0.0, (double)time - (VELOCITY_TIME_STEP * fabs(control) * w)));
    int    i = (int)t;

    return (i >= 99) ? kEgMs[99] : (kEgMs[i] + ((kEgMs[i + 1] - kEgMs[i]) * (t - i)));
}

// notes §1: a key starts the EG from its Start level; letting go releases it from wherever it is
void proph_mod_eg_gate(tProphModEg * eg, const tProphModEgSound * sound, bool on, double velocity) {
    if (on) {
        double c = fmin(1.0, fabs(sound->velocityLevel) / 99.0);

        eg->gain      = (sound->velocityLevel >= 0.0) ? (1.0 - (c * (1.0 - velocity))) : (1.0 - (c * velocity)); // notes §7
        eg->timeMs[0] = eg_time_ms(sound->attack, sound->velocityTime[0], velocity);
        eg->timeMs[1] = eg_time_ms(sound->decay, sound->velocityTime[1], velocity);
        eg->timeMs[2] = eg_time_ms(sound->slope, sound->velocityTime[2], velocity);
        eg->timeMs[3] = eg_time_ms(sound->release, sound->velocityTime[3], velocity);
        eg->level     = sound->start;
        eg_segment(eg, eProphModEgAttack, sound->attackLevel, eg->timeMs[0]);
    } else if ((eg->stage != eProphModEgIdle) && (eg->stage != eProphModEgDone)) {
        eg_segment(eg, eProphModEgRelease, sound->releaseLevel, eg->timeMs[3]);
    }
}

// notes §2: every segment eases out, (1 - (1 - u)^2) of the way from where it began
double proph_mod_eg_advance(tProphModEg * eg, const tProphModEgSound * sound, double ms) {
    while ((ms > 0.0) && (eg->stage != eProphModEgIdle) && (eg->stage != eProphModEgSustain) && (eg->stage != eProphModEgDone)) {
        double step = fmin(ms, eg->length - eg->ms);
        double u;

        eg->ms   += step;
        ms       -= step;
        u         = (eg->length > 0.0) ? fmin(1.0, eg->ms / eg->length) : 1.0;
        eg->level = eg->from + ((eg->to - eg->from) * (1.0 - ((1.0 - u) * (1.0 - u))));

        if (u >= 1.0) {
            switch (eg->stage) {
                case eProphModEgAttack:
                    eg_segment(eg, eProphModEgDecay, sound->breakPoint, eg->timeMs[1]);
                    break;

                case eProphModEgDecay:
                    eg_segment(eg, eProphModEgSlope, sound->sustain, eg->timeMs[2]);
                    break;

                case eProphModEgSlope:
                    eg->stage = eProphModEgSustain;
                    break;

                default:
                    eg->stage = eProphModEgDone;
                    break;
            }
        }
    }

    if (eg->stage == eProphModEgSustain) {
        eg->level = sound->sustain;   // a sustain changed while it is held
    }
    eg->value = eg->level * eg->gain;
    return eg->value;
}

static double next_random(uint32_t * seed) {
    uint32_t x = *seed ? *seed : 1u;

    x    ^= x << 13;
    x    ^= x >> 17;
    x    ^= x << 5;
    *seed = x;
    return ((double)x / 2147483648.0) - 1.0;
}

static double tri(double p) {
    p -= floor(p);
    return (p < 0.25) ? (4.0 * p) : ((p < 0.75) ? (2.0 - (4.0 * p)) : ((4.0 * p) - 4.0));
}

static double saw(double p) {
    p -= floor(p);
    return (p < 0.5) ? (2.0 * p) : ((2.0 * p) - 2.0);
}

static double table(const float t[64], double p) {
    double x = (p - floor(p)) * 64.0;
    int    i = (int)x;

    return t[i] + ((t[(i + 1) & 63] - t[i]) * (x - i));
}

// notes §4: the 30 waves at a phase 0..1
static double wave(uint32_t w, double p, double held) {
    static const double kStepTri[6]  = {1.0 / 3.0, 1.0, 1.0 / 3.0, -1.0 / 3.0, -1.0, -1.0 / 3.0};
    static const double kStepSaw[4]  = {1.0 / 3.0, 1.0, -1.0, -1.0 / 3.0};
    static const double kStepTri4[4] = {0.0, 1.0, 0.0, -1.0};
    static const double kStepSaw6[6] = {0.2, 0.6, 1.0, -1.0, -0.6, -0.2};

    switch (w) {
        case 0:  return sin(2.0 * M_PI * p);

        case 1:  return -sin(2.0 * M_PI * p);

        case 2:  return cos(2.0 * M_PI * p);

        case 3:  return -cos(2.0 * M_PI * p);

        case 4:  return tri(p);

        case 5:  return tri(p + 0.25);

        case 6:  return -tri(p);

        case 7:  return tri(p + 0.75);

        case 8:  return saw(p);

        case 9:  return (2.0 * p) - 1.0;

        case 10: return -saw(p);

        case 11: return 1.0 - (2.0 * p);

        case 12: return (p < 0.5) ? 1.0 : -1.0;

        case 13: return (p < 0.5) ? -1.0 : 1.0;

        case 20: return table(kGrowl, p);

        case 21: return table(kGtrVibrato, p);

        case 22: return kStepTri[(int)(p * 6.0) % 6];

        case 23: return kStepSaw[(int)(p * 4.0) % 4];

        case 24: return kStepTri4[(int)((p * 4.0) + 0.5) % 4];

        case 25: return kStepSaw6[(int)(p * 6.0) % 6];

        case 26: return table(kExpSawUp, p);

        case 27: return table(kExpSawDown, p);

        case 28: return table(kExpTri, p);

        case 29: return table(kStrVibrato, p);

        default: return held;   // notes §4: RANDOM 1-6, held a cycle
    }
}

void proph_mod_lfo_start(tProphModLfo * lfo, const tProphModLfoSound * sound, uint32_t seed) {
    if (sound->keySync) {
        lfo->phase = 0;
        lfo->ticks = 0.0;
    }
    lfo->age  = 0.0;
    lfo->seed = lfo->seed ? lfo->seed : seed;
    lfo->held = next_random(&lfo->seed);
}

// notes §3: a 16-bit phase stepped every tick by the Frequency's table entry
double proph_mod_lfo_advance(tProphModLfo * lfo, const tProphModLfoSound * sound, double ms) {
    double fade = 1.0;

    lfo->ticks += ms / LFO_TICK_MS;
    lfo->age   += ms;

    while (lfo->ticks >= 1.0) {
        uint32_t next = (uint32_t)lfo->phase + kLfoStep[(sound->frequency > 199) ? 199 : sound->frequency];

        if (next > 0xFFFFu) {
            lfo->held = next_random(&lfo->seed);
        }
        lfo->phase  = (uint16_t)next;
        lfo->ticks -= 1.0;
    }

    if (sound->mode == 1) {
        lfo->value = 0.0;   // notes §3: OFF
        return 0.0;
    }

    if ((sound->delay > 0) && (lfo->age < eg_ms(sound->delay))) {
        fade = 0.0;         // notes §6
    } else if (sound->fade != 0) {
        double into = lfo->age - ((sound->delay > 0) ? eg_ms(sound->delay) : 0.0);
        double u    = fmin(1.0, into / eg_ms((uint32_t)abs(sound->fade)));

        fade = (sound->fade > 0) ? u : (1.0 - u);
    }
    lfo->value = (wave(sound->wave, lfo->phase / 65536.0, lfo->held) + sound->offset) * fade;
    return lfo->value;
}

double proph_pitch_intensity(double intensity) {
    double a = fmin(99.0, fabs(intensity));
    int    i = (int)a;
    double s = (kPitchIntensity[i] + ((i < 99) ? (kPitchIntensity[i + 1] - kPitchIntensity[i]) * (a - i) : 0.0)) / 256.0;

    return (intensity < 0.0) ? -s : s;
}
