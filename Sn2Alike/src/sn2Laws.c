/*
 * Sn2Alike - the laws from the dials to the voice.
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
// Notes: Docs/code-notes/sn2Laws.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>

#include "sn2Laws.h"
#include "sn2Voices.h"

#define FULL_SCALE    (8388608.0)   // notes §1

static int clamp_dial(int dial) {
    return (dial < 0) ? 0 : ((dial > 127) ? 127 : dial);
}

// notes §2: 2^20 halved for each octave of the exponent, read straight across the octave
static int32_t octave_word(int32_t e) {
    int32_t n = e >> 10;
    int32_t f = e & 1023;
    int64_t m = (n >= 0) ? ((int64_t)1 << 20) >> n : ((int64_t)1 << 20) << -n;

    return (int32_t)((m * (2048 - f)) >> 11);
}

// notes §2: 1024 to 2047 in an exponent's low ten bits, shifted by its octave
static int32_t exponent(int32_t e) {
    int32_t m     = (e & 1023) | 1024;
    int32_t shift = (e >> 10) - 11;

    return (shift >= 0) ? (m << shift) : (m >> -shift);
}

// notes §3: a time's exponent - where it starts, then so much a dial step up to a bend and so much after it
typedef struct {
    int32_t start;
    int     bend;
    int32_t before, after;
} tTimeLaw;

static const tTimeLaw kTimeLaws[] = {
    [eSn2EnvDelay]   = {-1379, 20, 336,  80},
    [eSn2EnvAttack]  = {-1736, 12, 363, 107},
    [eSn2EnvDecay]   = { -302,  0,   0, 107},
    [eSn2EnvRelease] = { -302,  0,   0, 107},
    [eSn2EnvTime]    = { -355, 20, 336,  80},
};

static int32_t time_word(const tTimeLaw * law, int dial) {
    int early = (dial < law->bend) ? dial : law->bend;

    return octave_word(law->start + (law->before * early) + (law->after * (dial - early)));
}

// notes §4
int sn2_env_key_moves(int note, int track, bool attack) {
    int high = ((note - 60) * (track - 64) * 2) >> 8;

    return attack ? high : (high + (high >> 1));
}

// notes §3: Sustain Rate, its distance from the centre as a time the key moves like the others
static int32_t rate_word(int dial, int moved) {
    int s = dial - 64;

    if (s == 0) {
        return 0;
    }
    int d = 127 - clamp_dial(127 - (2 * ((abs(s) > 63) ? 63 : abs(s))) - moved);

    return (s > 0) ? (exponent((d * 107) + 14771) >> 8) : (-exponent((d * 107) + 16409) >> 8);
}

double sn2_env_step(tSn2EnvLaw law, double dial, int moved) {
    int v = clamp_dial((int)lround(dial));

    if (law == eSn2EnvRate) {
        return rate_word(v, moved) / FULL_SCALE;
    }

    if (law != eSn2EnvTime) {
        v = clamp_dial(v - moved);
    } else if (v == 127) {   // for ever, whatever the key
        return 0.0;
    } else {
        v = clamp_dial(v - moved);

        if (v == 127) {
            return 0.0;
        }
    }
    return time_word(&kTimeLaws[law], v) / FULL_SCALE;
}

#define DROPPED    (0.5)   // notes §5: what the share loses to whole steps, on average

void sn2_glide_law(double time, bool curved, double interval, double * step, double * share) {
    int32_t d    = 127 - clamp_dial((int)lround(time));
    int32_t rate = exponent((d * 93) + ((d > 112) ? ((d - 112) * 256) : 0) + 16819);

    if (!curved) {
        int32_t line = (int32_t)(((int64_t)lround(fabs(interval) * 256.0) * rate) >> 16);

        *step  = (((line < 512) ? 512 : line) >> 8) / 65536.0;
        *share = 0.0;
    } else {
        *step  = ((rate >> 13) - DROPPED) / 65536.0;
        *share = (rate >> 8) / FULL_SCALE;
    }
}

// notes §6: by the dial; none at 0
static const int32_t kSoften[128] = {
    0,       8384512, 7868416, 7360512, 6852608, 6352896, 5853184, 5361664, 4870144, 4386816, 4048896, 3811328,
    3573760, 3340288, 3106816, 2877440, 2648064, 2422784, 2197504, 2036736, 1926144, 1817600, 1709056, 1602560,
    1496064, 1391616, 1287168, 1184768, 1082368, 1015296,  965120,  915968,  866816,  818688,  770560,  723456,
    676352,   630272,  584192,  539136,  509184,  487168,  465152,  443648,  422144,  401152,  380160,  359680,
    339200,   319232,  299264,  279808,  261248,  251776,  242304,  233088,  223872,  214912,  205952,  197248,
    188544,   180096,  171648,  163456,  155264,  147328,  139392,  131712,  127552,  123840,  120128,  116544,
    112960,   109504,  106048,  102720,   99392,   96192,   92992,   89920,   86848,   83904,   80960,   78144,
    75328,     72640,   69952,   67392,   65184,   63968,   62752,   61600,   60448,   59360,   58272,   57248,
    56224,     55264,   54304,   53408,   52512,   51680,   50848,   50080,   49312,   48608,   47904,   47264,
    46624,     46048,   45472,   44960,   44448,   44000,   43552,   43168,   42784,   42464,   42144,   41888,
    41632,     41440,   41248,   41120,   40992,   40928,   40864,   40864,
};

double sn2_lfo_soften(double dial) {
    return kSoften[clamp_dial((int)lround(dial))] / FULL_SCALE;
}

// notes §7
double sn2_velocity_law(double velocity, double depth) {
    int     v     = (int)lround(velocity * 127.0);
    int32_t tilt  = (int32_t)lround(depth);

    v = (v < 1) ? 1 : ((v > 127) ? 127 : v);
    int32_t curve = (((v * v) >> 7) * v) >> 7;
    int32_t floor = 127 * 1024 * ((128 - tilt < 64) ? (128 - tilt) : 64);

    return (floor + ((tilt - 64) * 1024 * curve)) / FULL_SCALE;
}

// notes §8
double sn2_lfo_delay_step(double dial, bool fadeOut) {
    int32_t d     = 127 - (int32_t)lround(dial);
    int32_t delay = exponent((d * 80) + ((d > 95) ? ((d - 95) * 128) : 0) + 16819);

    return (fadeOut ? (-(delay * 2) >> 8) : (delay >> 9)) / FULL_SCALE;
}

// notes §9: by the setting, 1 the shortest
static const int32_t kSyncSpeed[SN2_LFO_SYNCS + 1] = {
    0,    107372, 71581, 53686, 35790, 26843, 23860, 17895, 13421, 11930, 8947, 6710,
    5965,   4473,  3355,  2982,  2236,  1677,  1491,  1118,   838,   745,  671,  559,
    497,     479,   447,   419,   372,   319,   298,   279,   248,   213,  186,
};

double sn2_lfo_sync_hz(int sync) {
    int s = (sync < 0) ? 0 : ((sync > SN2_LFO_SYNCS) ? SN2_LFO_SYNCS : sync);

    return (double)kSyncSpeed[s] * 3221248.0 / (FULL_SCALE * FULL_SCALE) * (SN2_ENGINE_HZ / 8.0);
}

// notes §10
int sn2_unison_cents(int voices, int which, int detune) {
    int part = (8 * voices) + 16;

    return ((((((8 * which) + 5 - (4 * voices)) * 256) + part) / part) * detune) >> 8;
}
