/*
 * UltraAlike - a sampler (a placeholder on a sample player's engine), as a VST3 and Audio Unit instrument.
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
// Notes: Docs/code-notes/uaLfo.md - "// notes §k" refers there.

#include <math.h>

#include "uaLfo.h"

#define CENTRE    (0x800)
#define FULL      (2048)
#define SEMITONE(n)    ((int)((n) * 4096 / 12))

// notes §3: phase per tick by rate, and the delay in ticks by its setting
static const uint16_t kRateStep[128]   = {
    100,     150,   200,   225,   275,   325,   375,   425,   475,   500,   550,   625,   650,   700,   750,   850,
    900,     950,  1000,  1050,  1100,  1200,  1250,  1300,  1350,  1450,  1500,  1600,  1650,  1700,  1800,  1850,
    1950,   2050,  2100,  2200,  2250,  2350,  2450,  2550,  2600,  2700,  2800,  2900,  3000,  3100,  3200,  3300,
    3400,   3500,  3600,  3700,  3900,  4000,  4100,  4200,  4300,  4500,  4600,  4700,  4900,  5000,  5100,  5300,
    5400,   5600,  5700,  5900,  6000,  6200,  6400,  6500,  6700,  6900,  7000,  7200,  7400,  7600,  7800,  8000,
    8200,   8400,  8600,  8800,  9000,  9200,  9400,  9600, 10000, 10200, 10400, 10600, 11000, 11200, 11400, 11600,
    12000, 12200, 12600, 12800, 13200, 13400, 13800, 14000, 14400, 14600, 15000, 15400, 15800, 16000, 16400, 16800,
    17200, 17600, 18000, 18400, 18800, 19200, 19600, 20000, 20400, 20800, 21200, 22000, 22400, 22800, 23200, 23600,
};

static const uint16_t kDelayTicks[128] = {
    0,       1,    1,    2,    2,    3,    4,    4,    5,    6,    7,    8,    9,   10,   11,   12,
    13,     14,   15,   16,   17,   19,   20,   22,   23,   25,   26,   28,   29,   31,   34,   35,
    37,     40,   41,   44,   46,   49,   51,   54,   57,   59,   62,   66,   69,   73,   76,   79,
    83,     87,   91,   95,  100,  104,  109,  115,  119,  125,  131,  136,  142,  149,  155,  162,
    169,   176,  184,  193,  200,  209,  218,  227,  238,  247,  258,  269,  280,  292,  304,  317,
    331,   344,  359,  374,  389,  406,  422,  440,  458,  477,  496,  517,  538,  560,  583,  607,
    632,   658,  685,  713,  742,  773,  804,  837,  871,  907,  943,  982, 1021, 1063, 1106, 1151,
    1198, 1246, 1297, 1349, 1403, 1460, 1519, 1581, 1645, 1711, 1780, 1852, 1927, 2004, 2085, 2169,
};

// notes §5: shape 14, a sine with noise in it
static const int16_t  kSineNoise[256]  = {
    -242,   -202,    88,   300,   316,   286,   -29,   618,   387,   481,    56,   388,    78,   670,   977,  1041,
    482,     520,   814,   449,   617,  1273,   816,   545,   852,   826,   448,  1304,  1160,   517,  1414,  1106,
    1350,    676,  1249,  1275,  1610,  1496,   839,  1642,   893,  1789,  1614,  1416,  1818,  1703,  1842,  1322,
    1981,   1748,  1405,  1398,  1124,  1273,  1769,  1297,  1199,  1074,  1480,  1232,  1120,  1766,  1831,  1080,
    1380,   1932,  1602,  1250,  1879,  1101,  1983,  1543,  1157,  1360,  1856,  2004,  1652,  1570,  1514,  1914,
    1264,   1923,  1128,  1519,  1477,   944,  1158,  1646,  1022,  1041,   831,  1498,  1491,  1298,   768,  1507,
    1543,   1072,   601,  1491,  1189,  1259,  1056,  1134,  1033,   736,  1273,  1141,   875,   730,  1102,  1063,
    777,     134,   524,   627,   868,   542,   788,  -125,  -118,   288,   440,   476,   103,  -207,  -219,    69,
    -142,    370,  -519,   275,   296,   153,  -424,  -327,   -19,  -258,  -340,  -762,  -201,  -737,  -857,  -562,
    -644,   -451,  -903,  -325,  -262, -1016, -1261, -1056,  -809,  -749, -1050, -1334,  -731,  -632,  -820,  -944,
    -1509, -1465, -1553,  -859, -1117, -1546,  -812, -1198, -1848,  -873, -1050, -1456,  -920, -1028, -1138, -1497,
    -1410, -1949, -1293, -1411, -1817, -1938, -1881, -1777, -1228, -1539, -1774, -1291, -1079, -1890, -1320, -1974,
    -2076, -1975, -2091, -1094, -1253, -1949, -1457, -1670, -2082, -1485, -1271, -1511, -1195, -2014, -1448, -1979,
    -1228, -1945,  -995,  -999, -1722, -1603, -1244, -1658,  -926, -1516, -1304, -1511, -1588,  -770, -1099,  -913,
    -654,  -1508,  -590,  -956,  -674,  -685, -1059, -1008, -1012, -1172,  -666,  -657,  -737,  -910,  -372,  -785,
    -668,   -935,  -254, -1019,  -841,  -595,  -237,  -374,  -815,  -432,  -612,  -576,  -295,  -494,  -294,  -195,
};

static const int8_t   kHemiquaver[16]  = {0, 4, -7, 11, -5, 9, -10, 5, 7, -3, 0, 12, -1, -8, -12, 2}; // semitones

int ua_random_word(uint32_t * seed) {
    *seed = (*seed * 0x72D138B5u) + 0x3619636Bu;
    return (int16_t)(*seed >> 16) >> 4;
}

static int saw(int i) {
    return 163 + (16 * i) - ((i >= 118) ? 4095 : 0) - ((i >= 246) ? 1 : 0);
}

// notes §5: a shape's value at one of 256 points of its cycle
static int wave(int shape, int i) {
    double x = 2.0 * M_PI * i / 256.0;

    switch (shape) {
        case 0:
            return (i < 64) ? 32 * i : (i < 192) ? FULL - (32 * (i - 64)) : (32 * (i - 192)) - FULL;

        case 1:
            return (int)(FULL * sin(x));

        case 2:
            return saw(i);

        case 3: case 4: case 5: case 6: case 7:
        {
            static const int kPart[5] = {2, 3, 4, 6, 8};
            return (i < ((256 + kPart[shape - 3] - 1) / kPart[shape - 3])) ? FULL : -FULL;
        }
        case 8:
            return (int[]) {
                0, 4096, 0, -4096
            }
                   [i >> 6];

        case 9:
            return (int[]) {
                0, SEMITONE(7), SEMITONE(12), SEMITONE(7)
            }
                   [i >> 6];

        case 10:
            return (i == 255) ? 0 : (int[]) {
                0, SEMITONE(5), SEMITONE(7)
            }
                   [i / 85];

        case 11:
            return (int[]) {
                0, -SEMITONE(2), -SEMITONE(5), -SEMITONE(2)
            }
                   [i >> 6];

        case 12:
            return (int)(1163.5 * (sin(x) + sin(2.0 * x)));

        case 13:
            return (int)(2194.76 * (sin(x) + (sin(3.0 * x) / 3.0) + (sin(5.0 * x) / 5.0)));

        case 14:
            return kSineNoise[i];

        case 15:
        {
            int n = kHemiquaver[i >> 4];
            return (n < 0) ? -SEMITONE(-n) : SEMITONE(n);
        }
        default:
            return 0;
    }
}

void ua_lfo_start(tUaLfoState * s, const tEmuLfo * l, uint64_t clockTicks, uint32_t * seed) {
    (void)ua_random_word(seed);
    int spread = ua_random_word(seed) & 0xFF;

    s->delay = kDelayTicks[l->delay & 127];
    s->shape = ((l->shape < 0) || (l->shape > 15)) ? -1 : l->shape;
    s->rate  = l->rate & 127;

    if (l->freeRun) {   // notes §2: where every free-running LFO is at this moment
        s->phase = (uint16_t)(clockTicks * (kRateStep[s->rate] >> 1));
        s->minus = (s->shape < 0) ? 0 : wave(s->shape, s->phase >> 8);
        s->plus  = s->minus + CENTRE;
    } else {
        s->phase = 0;
        s->minus = 0;
        s->plus  = 0;
    }

    if (s->shape < 0) {
        s->minus = ua_random_word(seed);
        s->plus  = s->minus + CENTRE;
    }

    if (l->variation > 0) {
        s->rate += (spread * l->variation) >> 8;
        s->rate  = (s->rate > 127) ? 127 : s->rate;
    }
}

void ua_lfo_tick(tUaLfoState * s, int rateWord, int triggerWord, uint32_t * seed) {
    if (s->delay > 0) {   // notes §3: Lfo~ is still, Lfo+ keeps its start
        s->delay--;
        s->minus = 0;
        return;
    }
    uint16_t was  = s->phase;
    int      rate = s->rate + (rateWord >> 2);   // notes §6

    rate         = (rate < 0) ? 0 : (rate > 127) ? 127 : rate;
    s->phase     = (uint16_t)(s->phase + (kRateStep[rate] >> 1));

    if ((triggerWord > 0) && !s->triggered) {
        s->phase = 0;
    }
    s->triggered = triggerWord > 0;

    if (s->shape < 0) {
        if (s->phase < was) {   // notes §5: a new value each cycle
            s->minus = ua_random_word(seed);
        }
    } else {
        s->minus = wave(s->shape, s->phase >> 8);
    }
    s->plus      = s->minus + CENTRE;
}
