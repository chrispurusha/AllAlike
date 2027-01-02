/*
 * Sn2Alike - the effects section.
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
// Notes: Docs/code-notes/sn2Effects.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "sn2Effects.h"
#include "sn2Filter.h"

#define FULL               (0.97665f)              // notes §1: full scale inside, as it leaves
#define CONTROL            (16u)
#define RAW                (8388608.0)             // the control words' full scale
#define RATE               (SN2_ENGINE_HZ)
#define ROUTE_GLIDE        (0.25f)                 // notes §1
#define EQ_LOW             (0.0403137f)            // notes §3
#define EQ_HIGH            (0.3222656f)
#define COMB_SAMPLES       (152.0)                 // notes §4
#define LEAST_SAMPLES      (2.0f)
#define CONTROL_RATE       (687.0)                 // notes §5: the rates' common step
#define CROSSOVER          (0.1280003f)            // notes §5a
#define REVERB_SPREAD      (0.7000122f)            // notes §6
#define MS_PER_TIME        (6.592)                 // notes §7
#define LONGEST_SAMPLES    (32760.0)
#define DELAY_GLIDE_MS     (40.0)                  // notes §7a
#define DELAY_NEAR         (0.02f)
#define PAN_RATE           (8635.0)                // notes §9
#define QUIET_SAMPLES      (SN2_REVERB_RING + 8192u)
#define FLOOR              (1.0e-6f)

// notes §7: each side's share of the time, in 65536ths
static const double kRatio[13][2]  = {
    {65535.0, 65535.0}, {65535.0, 49152.0}, {49152.0, 65535.0}, {65535.0, 43691.0}, {43691.0, 65535.0}, {65535.0, 32768.0}, {32768.0, 65535.0},
    {65535.0, 21845.0}, {21845.0, 65535.0}, {65535.0, 16384.0}, {16384.0, 65535.0}, {65535.0,     0.0}, {    0.0, 65535.0},
};

// beats, by Sync; 0 is Off
static const double kSyncBeats[35] = {
    0.0,  1.0 / 12.0, 1.0 / 8.0, 1.0 / 6.0,  1.0 / 4.0, 1.0 / 3.0, 3.0 / 8.0,  1.0 / 2.0, 2.0 / 3.0,  3.0 / 4.0,  1.0, 4.0 / 3.0,  3.0 / 2.0,
    2.0,   8.0 / 3.0,       3.0,       4.0, 16.0 / 3.0,       6.0,       8.0, 32.0 / 3.0,      12.0, 40.0 / 3.0, 16.0,      18.0, 56.0 / 3.0,20.0, 64.0 / 3.0, 24.0, 28.0, 30.0,
    32.0,       36.0,      42.0,      48.0,
};

// notes §5: how fast each speed follows its dial, the four taps' rates, the rotor, the reach, how each tap reaches the two
// sides (2 near, 1 far, 0 whole, times the level beside it), and how the taps' sweeps lie to one another
static const struct {
    double lag[2], rate[4], rotor, reach;
    int    side[4];
    double level[4];
    double lead[2];    // the first over its pair, in cycles; 1 is by Width, 2 is free
    int    pair[2];
}                   kChorus[5]     = {
    {{255.0, 255.0}, {255.0, 216.0, 255.0, 216.0}, 0.0, 255.0, {2, 1, 2, 1}, { 50.0, 50.0, 50.0,  50.0}, {0.5, 0.5}, {2, 3}},
    {{255.0, 255.0}, {255.0, 255.0, 255.0, 255.0}, 0.0, 255.0, {2, 1, 0, 0}, { 80.0, 80.0,  0.0,   0.0}, {0.5, 2.0}, {2, 3}},
    {{255.0, 255.0}, {160.0, 160.0, 160.0, 160.0}, 0.0,   0.0, {2, 1, 0, 0}, { 64.0, 64.0,  0.0,   0.0}, {0.5, 2.0}, {2, 3}},
    {{255.0, 255.0}, {255.0, 116.0, 196.0, 151.0}, 0.0, 128.0, {2, 1, 2, 1}, { 54.0, 54.0, 54.0,  54.0}, {2.0, 2.0}, {2, 3}},
    {{255.0,  80.0}, {255.0, 255.0, 210.0, 210.0}, 1.0,  64.0, {0, 0, 0, 0}, {126.0,  0.0,  0.0, 126.0}, {1.0, 1.0}, {1, 3}},
};

// notes §6
static const struct {
    int kind, shapes, base, slope, shrink;
    int first[3];
    int last[6];
}                   kReverb[16]    = {
    {1, 0x47,  0,   0, 192, { 500, 39322, 50}, { 111,  375,   10,  184,  271,   10}},
    {1, 0x43,  0,   0, 192, { 500, 39322, 50}, { 111,  375,   10,  184,  271,   10}},
    {1, 0x41,  0,   0, 192, { 500, 39322, 50}, { 111,  375,   10,  184,  271,   10}},
    {1, 0x40,  0, 127, 192, { 500, 39322, 50}, { 111,  375,   10,  184,  271,   10}},
    {6, 0x40, 30, 110,  64, {1000, 24638,  0}, { 400,  700,  735,  500,  600,  720}},
    {6, 0x00, 32, 115,  40, {1000, 25206,  0}, { 500, 1050,  710,  700,  750,  800}},
    {6, 0x00, 32, 130,   0, {1200, 24638,  0}, { 400, 1040, 1600, 1000,  440, 1592}},
    {6, 0x00, 32, 140,   0, {1200, 25206,  0}, { 500, 1300, 2000, 1250,  550, 1990}},
    {0, 0x00, 32, 150,   0, {1100, 25206,  0}, {1550, 1690, 3330, 1290, 1890, 3520}},
    {6, 0x00, 32, 155,   0, {1100, 24638,  0}, { 700, 1820, 2800, 1750,  770, 2786}},
    {0, 0x20, 32, 160,   0, {1100, 18524,  0}, {1550, 1690, 3330, 1290, 1890, 3520}},
    {6, 0x20, 32, 165,   0, {1100, 19389,  0}, { 700, 1820, 2800, 1750,  770, 2786}},
    {0, 0x00, 32, 170,   0, {1300, 25206,  0}, {1550, 1864, 5640, 1290, 2440, 5576}},
    {6, 0x00, 32, 170,   0, {1300, 24638,  0}, {1000, 2600, 4000, 2500, 1100, 3980}},
    {0, 0x20, 32, 170,   0, {1300, 18524,  0}, {1550, 1864, 5640, 1290, 2440, 5576}},
    {6, 0x20, 32, 170,   0, {1300, 19389,  0}, {1000, 2600, 4000, 2500, 1100, 3980}},
};
static const double kTaps[4][5]    = {
    {-0.6500244, 0.5770264, 0.375, 0.25, 0.1999512}, {0.1999512, 0.25, 0.375, 0.5770264, -0.6500244},
    {      -0.5,       0.5,   0.5,  0.5,       0.0}, {      0.0,  0.5,   0.5,       0.5,       -0.5},
};

// notes §8: what feeds each of chorus, reverb and delay, then which of them are heard; 0 no, 1 yes, 2 Morph, 3 less it
static const struct {
    uint8_t feed[9], heard[3];
}                   kOrders[19]    = {
    {{1, 0, 0, 1, 0, 0, 1, 0, 0}, {0, 0, 0}},
    {{3, 2, 0, 3, 0, 2, 1, 0, 0}, {2, 1, 1}},
    {{3, 0, 2, 3, 2, 0, 1, 0, 0}, {1, 2, 1}},
    {{3, 0, 2, 1, 0, 0, 3, 0, 2}, {2, 1, 1}},
    {{3, 2, 0, 1, 0, 0, 3, 2, 0}, {1, 1, 2}},
    {{1, 0, 0, 3, 0, 2, 3, 2, 0}, {1, 2, 1}},
    {{1, 0, 0, 3, 2, 0, 3, 0, 2}, {1, 1, 2}},
    {{3, 2, 0, 1, 0, 0, 1, 0, 0}, {2, 1, 0}},
    {{1, 0, 0, 3, 2, 0, 1, 0, 0}, {1, 2, 0}},
    {{3, 0, 2, 1, 0, 0, 1, 0, 0}, {2, 0, 1}},
    {{1, 0, 0, 1, 0, 0, 3, 2, 0}, {1, 0, 2}},
    {{1, 0, 0, 3, 0, 2, 1, 0, 0}, {0, 2, 1}},
    {{1, 0, 0, 1, 0, 0, 3, 0, 2}, {0, 1, 2}},
    {{3, 0, 2, 3, 0, 2, 1, 0, 0}, {2, 2, 1}},
    {{3, 2, 0, 1, 0, 0, 3, 2, 0}, {2, 1, 2}},
    {{1, 0, 0, 3, 2, 0, 3, 2, 0}, {1, 2, 2}},
    {{1, 0, 0, 1, 0, 0, 3, 2, 2}, {3, 3, 2}},
    {{1, 0, 0, 3, 2, 2, 1, 0, 0}, {3, 2, 3}},
    {{3, 2, 2, 1, 0, 0, 1, 0, 0}, {2, 3, 3}},
};

// notes §9: how far each side moves with the sweep and with the same a quarter on
static const double kPan[12][2] = {
    {     -1.0,        0.0}, { 1.0, 0.0}, {0.0, -1.0}, {0.0, 1.0}, {-0.6500244, 0.5770264}, {0.375, 0.25}, {0.1999512, 0.1999512}, {0.25, 0.375},
    {0.5770264, -0.6500244}, {-0.5, 0.5}, {0.5,  0.5}, {0.0, 0.0},
};

static inline float limit(float x) {
    return fminf(1.0f, fmaxf(-1.0f, x));
}

static inline double clamp(double x, double low, double high) {
    return fmin(high, fmax(low, x));
}

static double about(double dial) {   // a dial with none in its middle, -1 .. 1
    return (dial - 64.0) / 64.0;
}

static double sync_beats(int sync) {
    return kSyncBeats[(sync < 0) ? 0 : ((sync > 34) ? 34 : sync)];
}

// cycles a control step, one of them to the length Sync names
static double sync_step(int sync, double tempo) {
    return CONTROL * tempo / (60.0 * RATE * sync_beats(sync));
}

double sn2_effects_delay_ms(double time) {
    return MS_PER_TIME * time;
}

double sn2_effects_chorus_hz(int type, double speed) {
    return (speed * speed * 256.0 / RAW) * (CONTROL_RATE * kChorus[((type >= 0) && (type < 5)) ? type : 0].rate[0] / (2.0 * RAW)) * (RATE / CONTROL);
}

double sn2_effects_chorus_ms(double delay) {
    return 1000.0 * floor(delay * 1220.0 / 256.0) / RATE;
}

double sn2_effects_comb_hz(double frequency) {
    return RATE / ((COMB_SAMPLES * (1.0 + about(frequency))) + LEAST_SAMPLES);
}

double sn2_effects_comb_sweep_hz(double speed) {
    return CONTROL_RATE * speed * speed / (256.0 * 2.0 * RAW) * (RATE / CONTROL);
}

double sn2_effects_pan_hz(double speed) {
    return PAN_RATE * speed * speed / (256.0 * RAW * 2.0 * M_PI) * (RATE / CONTROL);
}

static double eq_bass(double dial) {
    return 1.0 + ((dial < 64.0) ? (2.0 * about(dial)) : about(dial));
}

static double eq_treble(double dial) {
    return (dial < 64.0) ? about(dial) : (2.0 * about(dial));
}

double sn2_effects_eq_db(double dial, bool treble) {
    if (!treble) {
        return 20.0 * log10((1.0 + eq_bass(dial)) / 2.0);
    }
    double reach = 2.0 / (2.0 - EQ_HIGH);   // the high part, at half the rate

    return 20.0 * log10(fabs(1.0 + (eq_treble(dial) * reach)));
}

void sn2_effects_bypass(tSn2Effects * e, const float * in, float * left, float * right, uint32_t frames) {
    for (uint32_t f = 0; f < frames; f++) {
        e->clipped = e->clipped || (fabsf(in[f]) > FULL);
        left[f]    = fminf(FULL, fmaxf(-FULL, in[f]));
        right[f]   = left[f];
    }
}

void sn2_effects_reset(tSn2Effects * e) {
    memset(e, 0, sizeof(*e));
}

// ---- a sound into the engine's units ---------------------------------------------------------------------------

static void front_words(tSn2EffectsWords * w, const tSn2EffectsSound * s, double wheel) {
    double level = clamp((s->distLevel / 127.0) + (wheel * (s->distWheel - 64.0) / ((s->distWheel < 64.0) ? 64.0 : 63.0)), 0.0, 1.0);   // notes §2
    double boost = clamp(fmax(about(s->combBoost), -63.0 / 64.0) + (wheel * fmax(about(s->combBoostWheel), -63.0 / 64.0)), -1.0, 1.0);  // notes §4
    double spread = about(s->combSpread), depth = about(s->combDepth);

    w->drive         = (float)(1.0 - ((1.0 - level) * (1.0 - level)));
    w->distGain      = (float)(2.0 * (s->distOutput / 128.0) * (1.0 - (w->drive * s->distComp * 15.0 / 2048.0)));
    w->eqBass        = (float)eq_bass(s->eqBass);   // notes §3
    w->eqTreble      = (float)eq_treble(s->eqTreble);

    w->combBoost[0]  = (float)boost;
    w->combBoost[1]  = (float)((spread < 0.0) ? -boost : boost);
    w->combOn        = boost != 0.0;
    w->combFrequency = (float)clamp(about(s->combFrequency) + (wheel * about(s->combFrequencyWheel)), -1.0, 1.0);
    w->combDepth[0]  = (float)(depth * depth);
    w->combDepth[1]  = (float)((depth < 0.0) ? -(depth * depth) : (depth * depth));
    w->combStep      = (float)(sn2_effects_comb_sweep_hz(s->combSpeed) * CONTROL / RATE);
}

static void chorus_words(tSn2EffectsWords * w, const tSn2EffectsSound * s) {
    int    type   = (s->chorusType < 0) ? 0 : ((s->chorusType > 4) ? 4 : s->chorusType);
    double wave   = s->chorusWave - 64.0;
    double fold   = 4.0 * ((wave >= 0.0) ? wave : (-wave - 1.0));
    double soft = clamp(fold, 0.0, 127.0) / 128.0, hard = fmax(0.0, fold - 128.0) / 128.0;
    double inside = 127.0 - s->chorusWidth;
    double near = (253.0 - floor(inside / 2.0)) / 256.0, far = (inside + floor(inside / 2.0)) / 256.0;
    double speed  = (s->chorusWheelSpeed && ((s->wheel * 127.0) > s->chorusWheel)) ? s->chorusSpeed2 : s->chorusSpeed;

    for (int i = 0; i < 2; i++) {
        w->speedLag[i] = (float)((135.0 - s->chorusInertia) * kChorus[type].lag[i] / RAW);
        w->lead[i]     = (float)((kChorus[type].lead[i] == 1.0) ? (s->chorusWidth / 256.0) : ((kChorus[type].lead[i] == 2.0) ? -1.0 : kChorus[type].lead[i]));
    }

    w->speed    = (float)(speed * speed * 256.0 / RAW);

    for (int i = 0; i < 4; i++) {
        double sync = sync_step(s->chorusSync, s->tempo);

        w->rate[i] = (float)((s->chorusSync > 0) ? sync : (CONTROL_RATE * kChorus[type].rate[i] / (2.0 * RAW)));
        w->side[i] = (float)((kChorus[type].level[i] / 128.0) * ((kChorus[type].side[i] == 2) ? near : ((kChorus[type].side[i] == 1) ? far : 1.0)));
    }

    if (s->chorusSync > 0) {
        w->speed = -1.0f;   // the rates stand as they are
    }
    w->shape[0] = (float)((wave >= 0.0) ? soft : hard);
    w->shape[1] = (float)((wave >= 0.0) ? hard : soft);
    w->rotor    = (float)kChorus[type].rotor;
    w->feedback = (float)(0.9 * about(s->chorusFeedback));

    if (type == eSn2ChorusPhaser) {
        w->depth[0] = (float)(s->chorusDepth * 255.0 / 65536.0);
        w->centre   = (float)clamp(s->chorusDelay * 255.0 / 32768.0, w->depth[0] + 0.0078125, 0.99997 - w->depth[0]);
    } else {
        w->depth[0] = (float)floor(s->chorusDepth * 4.0 * floor(kChorus[type].reach * 2.0 * RATE / 65536.0) / 512.0);
        w->centre   = (float)clamp(floor(s->chorusDelay * 1220.0 / 256.0), w->depth[0] + 8.0, 768.0 - (w->depth[0] + 8.0));
    }
    w->depth[1] = w->depth[0];

    if (type == eSn2ChorusRotary) {
        w->depth[0] = floorf(0.5f * w->depth[0]);
    }
}

static void reverb_words(tSn2EffectsWords * w, const tSn2EffectsSound * s) {
    int    type  = (s->reverbType < 0) ? 0 : ((s->reverbType > 15) ? 15 : s->reverbType);
    double decay = s->reverbDecay;
    double tank  = ((decay * kReverb[type].slope) + (256.0 * kReverb[type].base)) / 32768.0;
    double scale = floor((65535.0 - (2.0 * floor(127.0 - decay) * kReverb[type].shrink)) * RATE / 65536.0);
    double size  = kReverb[type].first[0];

    w->tank       = (float)tank;
    w->absorb     = (float)(REVERB_SPREAD * (((166.0 * floor(sqrt(65536.0 * tank))) + 22938.0) / 65536.0));   // notes §6a
    w->reverbDamp = (float)(s->reverbDamp * 205.0 / 32768.0);
    w->early      = (float)(s->reverbEarly / 8.0);

    for (int i = 0; i < 12; i++) {
        double units = (i < 6) ? size : kReverb[type].last[i - 6];

        w->reverbLength[i] = (int)fmax(1.0, floor(2.0 * units * scale / 65536.0));
        size               = floor(2.0 * size * kReverb[type].first[1] / 65536.0) + kReverb[type].first[2];
    }

    for (int k = 0; k < 3; k++) {
        const double * from = kTaps[((kReverb[type].shapes >> k) & 1) + (2 * ((kReverb[type].shapes >> (k + 3)) & 1))];

        for (int i = 0; i < 5; i++) {
            w->taps[k][i] = (float)from[i];
        }
    }
}

static void delay_words(tSn2EffectsWords * w, const tSn2EffectsSound * s) {
    int    ratio   = ((s->delayRatio >= 0) && (s->delayRatio < 13)) ? s->delayRatio : 0;
    double samples = (s->delaySync > 0) ? (sync_beats(s->delaySync) * 60.0 * RATE / s->tempo) : (MS_PER_TIME * RATE * s->delayTime / 1000.0);

    samples          = clamp(floor(samples), 4.0, LONGEST_SAMPLES);
    w->delayTime[0]  = (float)floor(samples * kRatio[ratio][0] / 65536.0);   // notes §7: whole samples
    w->delayTime[1]  = (float)floor(samples * kRatio[ratio][1] / 65536.0);
    w->delayTime[2]  = (float)samples;
    w->delayDamp     = (float)(s->delayDamp * 205.0 / 32768.0);
    w->delayFeedback = (float)(s->delayFeedback / 128.0);
    w->delayCross    = (float)((127.0 - s->delayWidth) / 127.0);
}

// notes §8: the order as a sum over every way through, so no effect waits on another
static void route_words(tSn2EffectsWords * w, const tSn2EffectsSound * s, double wheel) {
    int              order   = ((s->order >= 0) && (s->order < 19)) ? s->order : 0;
    double           morph = s->orderMorph / 128.0, rest = (127.0 - s->orderMorph) / 128.0;
    double           send[3] = {
        clamp((s->chorusSend / 128.0) + (s->chorusWheelSpeed ? 0.0 : (wheel * about(s->chorusWheel))), 0.0,       1.0),
        s->reverbOn ? clamp((s->reverbSend / 128.0) + (wheel * about(s->reverbWheel)),                 0.0, 1.0) : 0.0,
        s->delayOn ? clamp((s->delaySend / 128.0) + (wheel * about(s->delayWheel)),                    0.0, 1.0) : 0.0,
    };
    double           feed[3][3], past[3], heard[3];

    for (int to = 0; to < 3; to++) {
        for (int k = 0; k < 3; k++) {
            int code = kOrders[order].feed[(to * 3) + k];

            feed[to][k] = (code == 0) ? 0.0 : ((code == 1) ? 1.0 : ((code == 2) ? morph : rest));
        }

        int    code = kOrders[order].heard[to];
        double left = 1.0 - send[to];

        past[to]  = left * ((code == 0) ? 0.0 : ((code == 3) ? (0.5 * morph) : morph));
        heard[to] = ((code == 0) || (code == 2)) ? 1.0 : rest;
    }

    // for each effect: its two neighbours, in the order the table names them
    static const int kFrom[3][2] = {{1, 2}, {0, 2}, {0, 1}};

    for (int to = 0; to < 3; to++) {
        int    a = kFrom[to][0], b = kFrom[to][1];
        double fromA = feed[to][1], fromB = feed[to][2];
        double aFromB = feed[a][(kFrom[a][0] == b) ? 1 : 2], bFromA = feed[b][(kFrom[b][0] == a) ? 1 : 2];
        double viaA = fromA + (past[b] * bFromA * fromB), viaB = fromB + (past[a] * aFromB * fromA);
        double voice = feed[to][0] + (past[a] * feed[a][0] * viaA) + (past[b] * feed[b][0] * viaB);

        w->route[to * 3]       = (float)(send[to] * fmin(voice, 1.0));
        w->route[(to * 3) + 1] = (float)(send[to] * fmin(viaA, 1.0));
        w->route[(to * 3) + 2] = (float)(send[to] * fmin(viaB, 1.0));

        // what is heard of it, itself and through what comes after it
        double aFromThis = feed[a][(kFrom[a][0] == to) ? 1 : 2], bFromThis = feed[b][(kFrom[b][0] == to) ? 1 : 2];

        w->out[to]             = (float)fmin(1.0, heard[to] + (aFromThis * past[a] * heard[a]) + (bFromThis * past[b] * heard[b])
                                             + (past[a] * past[b] * ((aFromThis * bFromA) + (bFromThis * aFromB))));
    }
}

static void pan_words(tSn2EffectsWords * w, const tSn2EffectsSound * s) {
    int    type  = ((s->panType >= 0) && (s->panType < 12)) ? s->panType : 0;
    double depth = s->panDepth / 128.0;

    w->panCentre  = (float)((s->pan <= 64.0) ? about(s->pan) : ((s->pan - 64.0) / 63.0));
    w->panMove[0] = (float)depth;
    w->panMove[1] = (float)(depth * kPan[type][0]);
    w->panMove[2] = (float)(depth * kPan[type][1]);
    w->panStep    = (float)((s->panSync > 0) ? sync_step(s->panSync, s->tempo) : (sn2_effects_pan_hz(s->panSpeed) * CONTROL / RATE));
    w->dry        = (float)(s->dry / 128.0);
    w->wetPans    = s->panEffects;
}

// ---- the control rate - notes §1 -------------------------------------------------------------------------------

static inline float wrap(float phase) {   // -1 .. 1, a cycle
    return phase - (2.0f * floorf((phase + 1.0f) * 0.5f));
}

static void control(tSn2Effects * e) {
    const tSn2EffectsWords * w     = &e->words;
    bool                     first = !e->primed;

    // notes §4: the comb's length
    e->combPhase = wrap(e->combPhase + (2.0f * w->combStep));
    float                    swing = (2.0f * fabsf(e->combPhase)) - 1.0f;

    for (int c = 0; c < 2; c++) {
        float to = ((float)COMB_SAMPLES * (1.0f + limit(w->combFrequency + (swing * w->combDepth[c])))) + LEAST_SAMPLES;

        e->combAt[c]  = first ? to : (e->combAt[c] + (CONTROL * e->combInc[c]));
        e->combInc[c] = (to - e->combAt[c]) / CONTROL;
    }

    // notes §5: four sweeps, two speeds
    for (int i = 0; i < 2; i++) {
        e->speed[i] = ((w->speed < 0.0f) || first) ? w->speed : (e->speed[i] + (w->speedLag[i] * (w->speed - e->speed[i])));
    }

    for (int i = 0; i < 4; i++) {
        e->phase[i] = wrap(e->phase[i] + (2.0f * w->rate[i] * ((w->speed < 0.0f) ? 1.0f : e->speed[i >> 1])));
    }

    if (w->rotor > 0.0f) {
        e->phase[0] = wrap(e->phase[1] + (2.0f * w->lead[0]));
        e->phase[2] = wrap(e->phase[3] + (2.0f * w->lead[1]));
    } else {
        for (int i = 0; i < 2; i++) {
            if (w->lead[i] >= 0.0f) {
                e->phase[i] = wrap(e->phase[i + 2] + (2.0f * w->lead[i]));
            }
        }
    }

    for (int i = 0; i < 4; i++) {
        float x = fabsf(e->phase[i]);

        x         = limit(x + (w->shape[0] * (x - (x * x))));
        x        -= w->shape[1] * (x - (x * x));
        e->lfo[i] = (2.0f * x) - 1.0f;
    }

    if (e->sound.chorusType == eSn2ChorusPhaser) {
        e->pole[0] = 1.0f - limit(w->centre - (w->depth[0] * e->lfo[0]));
        e->pole[1] = 1.0f - limit(w->centre - (w->depth[1] * e->lfo[2]));
    } else {
        for (int i = 0; i < 4; i++) {
            float to = w->centre + (w->depth[i >> 1] * e->lfo[i]);

            e->tapAt[i]   = first ? to : (e->tapAt[i] + (CONTROL * e->tapInc[i]));
            e->tapInc[i]  = (to - e->tapAt[i]) / CONTROL;
            e->tapGain[i] = (i < 2) ? (0.3125f - (0.25f * e->lfo[i])) : (0.035f - (0.03125f * e->lfo[i]));   // notes §5a
        }
    }
    // notes §9
    e->panPhase = fmodf(e->panPhase + w->panStep, 1.0f);
    float       turn                = 2.0f * (float)M_PI * e->panPhase;
    float       s = sinf(turn), c = cosf(turn);
    float       side[2]             = {
        w->dry * (1.0f - limit(w->panCentre - (w->panMove[0] * s))),
        w->dry * (1.0f + limit(w->panCentre + (w->panMove[1] * s) + (w->panMove[2] * c))),
    };

    for (int i = 0; i < 2; i++) {
        e->panAt[i]  = first ? side[i] : (e->panAt[i] + (CONTROL * e->panInc[i]));
        e->panInc[i] = (side[i] - e->panAt[i]) / CONTROL;
    }

    // a dial's step is a ramp to the audio
    const float front[SN2_FX_FRONT] = {w->drive, w->distGain, w->eqBass, w->eqTreble, w->combBoost[0], w->combBoost[1]};

    for (int i = 0; i < SN2_FX_FRONT; i++) {
        e->frontAt[i]  = first ? front[i] : (e->frontAt[i] + (CONTROL * e->frontInc[i]));
        e->frontInc[i] = (front[i] - e->frontAt[i]) * ROUTE_GLIDE / CONTROL;
    }

    for (int i = 0; i < SN2_FX_ROUTES; i++) {
        e->route[i] = first ? w->route[i] : (e->route[i] + (ROUTE_GLIDE * (w->route[i] - e->route[i])));
    }

    for (int i = 0; i < 3; i++) {
        e->out[i] = first ? w->out[i] : (e->out[i] + (ROUTE_GLIDE * (w->out[i] - e->out[i])));
    }

    e->primed = true;
}

// ---- the audio -------------------------------------------------------------------------------------------------

// notes §4: `back` samples behind the one being written, less one
static inline float read_line(const float * line, uint32_t mask, uint32_t write, float back) {
    uint32_t whole = (uint32_t)back;
    float    part  = back - (float)whole;
    float    near = line[(write - whole + 1u) & mask], far = line[(write - whole) & mask];

    return near + (part * (far - near));
}

static inline void comb_tick(tSn2Effects * e, const float * boost, float in, float * out, float at) {
    for (int c = 0; c < 2; c++) {
        float y = limit(in + (boost[c] * e->combBack[c]));

        e->combLine[c][e->lineWrite & (SN2_COMB_LINE - 1u)] = y;
        e->combBack[c]                                      = read_line(e->combLine[c], SN2_COMB_LINE - 1u, e->lineWrite, e->combAt[c] + (at * e->combInc[c]));
        out[c]                                              = y;
    }
}

// notes §5b: three passes of two poles, one sample round with the feedback
static inline float phaser_tick(tSn2Effects * e, int c, float in, float feedback) {
    float a = e->pole[c], square = a * a, twice = -2.0f * a;
    float x = e->stageIn[c];

    for (int i = 0; i < 3; i++) {
        float * was = e->stage[c][i], * next = e->stage[c][i + 1];
        float   y = (square * x) + (twice * was[0]) + was[1] - (twice * next[0]) - (square * next[1]);

        was[1] = was[0];
        was[0] = x;
        x      = y;
    }

    e->stage[c][3][1] = e->stage[c][3][0];
    e->stage[c][3][0] = x;
    e->stageIn[c]     = 0.5f * limit(in + (feedback * 2.0f * x));
    return 2.0f * x;
}

static inline void chorus_tick(tSn2Effects * e, const tSn2EffectsWords * w, float inL, float inR, float * wet, float at) {
    float in[2] = {inL, inR};

    wet[0] = 0.0f;
    wet[1] = 0.0f;

    if (e->sound.chorusType == eSn2ChorusPhaser) {
        for (int c = 0; c < 2; c++) {
            float y = phaser_tick(e, c, in[c], w->feedback);

            wet[c]     += y * w->side[0];
            wet[1 - c] += y * w->side[1];
        }

        return;
    }

    if (w->rotor > 0.0f) {   // notes §5a: the top to the horn, the rest to the drum
        e->crossLow  += CROSSOVER * e->crossBand;
        in[0]         = (0.5f * (inL + inR)) - (2.0f * e->crossBand) - e->crossLow;
        in[1]         = e->crossLow;
        e->crossBand += CROSSOVER * in[0];
    }

    for (int c = 0; c < 2; c++) {
        float * line = e->chorusLine[c];
        float   tap[2];

        for (int k = 0; k < 2; k++) {
            int i = (2 * c) + k;

            tap[k] = read_line(line, SN2_CHORUS_LINE - 1u, e->lineWrite, e->tapAt[i] + (at * e->tapInc[i]));

            if (w->rotor > 0.0f) {
                e->tapLow[i] += e->tapGain[i] * (tap[k] - e->tapLow[i]);
                tap[k]        = e->tapLow[i];
            }
        }

        line[e->lineWrite & (SN2_CHORUS_LINE - 1u)] = limit(in[c] + (w->feedback * tap[0]));
        wet[c]                                     += (tap[0] * w->side[0]) + (tap[1] * w->side[2]);
        wet[1 - c]                                 += (tap[0] * w->side[1]) + (tap[1] * w->side[3]);
    }
}

#define RING(back)    e->reverbRing[(at + (uint32_t)(back)) & (SN2_REVERB_RING - 1u)]

// notes §6: one ring holds every line end to end; `at` walks along it
static inline float diffuse(tSn2Effects * e, uint32_t * place, int length, float in, float absorb) {
    uint32_t at  = *place;
    float    was = RING(length);
    float    w   = in - (absorb * was);

    RING(0) = w;
    *place  = at + (uint32_t)length;
    return was + (REVERB_SPREAD * w);
}

static inline float smear(tSn2Effects * e, uint32_t * place, int length, float in, const float * taps) {
    uint32_t at  = *place;

    RING(0) = in;
    float    sum = (taps[0] * in) + (taps[1] * RING(length)) + (taps[2] * RING(2 * length)) + (taps[3] * RING(3 * length)) + (taps[4] * RING(4 * length));

    *place  = at + (4u * (uint32_t)length);
    return sum;
}

static inline void reverb_tick(tSn2Effects * e, const tSn2EffectsWords * w, float in, float * wet) {
    const int * n    = w->reverbLength;
    int         kind = kReverb[e->sound.reverbType & 15].kind;
    uint32_t    at   = --e->reverbWrite;

    if (kind & 1) {   // the gated ones: a cluster that ends, and no tank
        for (int i = 0; i < 6; i++) {
            in = smear(e, &at, n[i], in, w->taps[i >> 1]);
        }

        for (int c = 0; c < 2; c++) {
            wet[c] = diffuse(e, &at, n[7 + (c * 3)], diffuse(e, &at, n[6 + (c * 3)], in, w->absorb), w->absorb);
        }

        return;
    }

    for (int i = 0; i < 4; i++) {
        in = diffuse(e, &at, n[i], in, w->absorb);
    }

    in       = smear(e, &at, n[4], in, w->taps[2]);
    RING(0)  = in;
    float       early[2];

    early[0] = (w->taps[2][1] * RING(n[5])) + (w->taps[2][2] * RING(2 * n[5]));
    early[1] = (w->taps[2][0] * in) + (w->taps[2][3] * RING(3 * n[5])) + (w->taps[2][4] * RING(4 * n[5]));
    in       = early[0] + early[1];
    at      += 4u * (uint32_t)n[5];

    for (int c = 0; c < 2; c++) {
        const int * m    = &n[6 + (c * 3)];
        float       tank = in + (w->tank * e->tankLow[(kind & 2) ? c : (1 - c)]);

        tank          = diffuse(e, &at, m[1], diffuse(e, &at, m[0], tank, w->absorb), w->absorb);
        float       late = RING(m[2]);

        RING(0)       = tank;
        at           += (uint32_t)m[2];
        e->tankLow[c] = late + (w->reverbDamp * (e->tankLow[c] - late));

        if (kind & 4) {
            tank = 0.5f * (tank + e->tankLow[1 - c]);
        }
        wet[c]        = tank + (2.0f * w->early * early[c]);
    }
}

static inline void delay_tick(tSn2Effects * e, const tSn2EffectsWords * w, float in, float glide, float * wet) {
    float echo[3];

    e->delayWrite++;

    for (int c = 0; c < 3; c++) {   // notes §7a: a length glides, and stands on a whole sample when it gets there
        float gap = w->delayTime[c] - e->delayTime[c];

        e->delayTime[c] = (fabsf(gap) < DELAY_NEAR) ? w->delayTime[c] : (e->delayTime[c] + (glide * gap));
        echo[c]         = (e->delayTime[c] >= 1.0f) ? read_line(e->delayRing, SN2_DELAY_RING - 1u, e->delayWrite, e->delayTime[c] + 1.0f) : 0.0f;
    }

    float late = echo[2];

    e->delayLow                                         = late + (w->delayDamp * (e->delayLow - late));
    e->delayRing[e->delayWrite & (SN2_DELAY_RING - 1u)] = limit(in + (w->delayFeedback * e->delayLow));
    wet[0]                                              = echo[0] + (w->delayCross * echo[1]);
    wet[1]                                              = echo[1] + (w->delayCross * echo[0]);
}

// notes §10: an effect with nothing in it and nothing coming is not run
static inline bool awake(uint32_t * quiet, float in, const float * wet) {
    *quiet = ((fabsf(in) + fabsf(wet[0]) + fabsf(wet[1])) > FLOOR) ? 0u : (*quiet + 1u);
    return *quiet < QUIET_SAMPLES;
}

void sn2_effects_process(tSn2Effects * e, const tSn2EffectsSound * s, const float * in, float * left, float * right, uint32_t frames) {
    tSn2EffectsWords * w         = &e->words;
    const float        glide     = (float)(1.0 - exp(-1000.0 / (DELAY_GLIDE_MS * RATE)));

    if (!e->primed || (memcmp(s, &e->sound, sizeof(*s)) != 0)) {
        double wheel = clamp(s->wheel, 0.0, 1.0) * 127.0 / 128.0;

        memcpy(&e->sound, s, sizeof(*s));
        front_words(w, s, wheel);
        chorus_words(w, s);
        reverb_words(w, s);
        delay_words(w, s);
        route_words(w, s, wheel);
        pan_words(w, s);
    }

    if (!e->primed) {
        memcpy(e->delayTime, w->delayTime, sizeof(e->delayTime));
    }
    float              wet[3][2] = {{0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f}};   // chorus, reverb, delay
    bool               on[3]     = {e->quiet[0] < QUIET_SAMPLES, e->quiet[1] < QUIET_SAMPLES, e->quiet[2] < QUIET_SAMPLES};

    for (uint32_t f = 0; f < frames; f++) {
        if ((e->tick % CONTROL) == 0) {
            control(e);
        }
        float at     = (float)(e->tick % CONTROL);

        e->tick++;
        e->lineWrite++;

        float g[SN2_FX_FRONT];

        for (int i = 0; i < SN2_FX_FRONT; i++) {
            g[i] = e->frontAt[i] + (at * e->frontInc[i]);
        }

        // notes §2, §3
        float x      = in[f] / FULL;
        bool  over   = fabsf(x) > 1.0f;

        x          = limit(x);
        x          = limit(g[1] * x / fmaxf(1.0e-6f, 1.0f - (g[0] * (1.0f - fabsf(x)))));
        e->eqLow   = e->eqLow + (EQ_LOW * limit(x - e->eqLow));
        float high   = limit(x - e->eqHigh);

        e->eqHigh += EQ_HIGH * high;
        x          = limit(x + (g[2] * e->eqLow) + (g[3] * high));

        float dry[2] = {x, x};

        if (w->combOn || (fabsf(g[4]) > FLOOR)) {
            comb_tick(e, &g[4], x, dry, at);
            e->combRan = true;
        } else if (e->combRan) {
            memset(e->combLine, 0, sizeof(e->combLine));
            memset(e->combBack, 0, sizeof(e->combBack));
            e->combRan = false;
        }

        // notes §8: each takes what the last sample sent it
        if (on[0]) {
            chorus_tick(e, w, e->send[0], e->send[1], wet[0], at);
        }

        if (on[1]) {
            reverb_tick(e, w, e->send[2], wet[1]);
        }

        if (on[2]) {
            delay_tick(e, w, e->send[3], glide, wet[2]);
        }
        const float * r         = e->route;
        float         chorus[2] = {2.0f * wet[0][0], 2.0f * wet[0][1]};

        e->send[0] = limit((r[0] * dry[0]) + (r[1] * wet[1][0]) + (r[2] * wet[2][0]));
        e->send[1] = limit((r[0] * dry[1]) + (r[1] * wet[1][1]) + (r[2] * wet[2][1]));
        e->send[2] = 0.5f * (limit((r[3] * dry[0]) + (r[4] * chorus[0]) + (r[5] * wet[2][0])) + limit((r[3] * dry[1]) + (r[4] * chorus[1]) + (r[5] * wet[2][1])));
        e->send[3] = limit((r[6] * dry[0]) + (r[7] * chorus[0]) + (r[8] * wet[1][0]));
        on[0]      = awake(&e->quiet[0], fabsf(e->send[0]) + fabsf(e->send[1]), wet[0]);
        on[1]      = awake(&e->quiet[1], e->send[2], wet[1]);
        on[2]      = awake(&e->quiet[2], e->send[3], wet[2]);

        for (int c = 0; c < 2; c++) {   // notes §9
            float side = e->panAt[c] + (at * e->panInc[c]);
            float all  = (chorus[c] * e->out[0]) + (wet[1][c] * e->out[1]) + (wet[2][c] * e->out[2]);

            all                          = (dry[c] * side) + (w->wetPans ? (all * side) : all); // notes §9: Dry with it
            over                         = over || (fabsf(all) > 1.0f);
            ((c == 0) ? left : right)[f] = FULL * limit(all);
        }

        e->clipped = e->clipped || over;
    }
}
