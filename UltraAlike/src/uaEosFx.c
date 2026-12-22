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
// Notes: Docs/code-notes/uaEosFx.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "uaEosFx.h"

#define NATIVE_RATE     (44100.0)
#define FADE_S          (0.010)     // notes §4
#define GLIDE_S         (0.050)
#define QUIET           (1e-6f)
#define REVERB_INPUT    (0.8f)      // notes §2
#define DELAY_STEP      (220.5)     // notes §3: 5 ms
#define DELAY_MAX       (31995.0)
#define LFO_UNIT_HZ     (0.002861)
#define DC_BLOCK_HZ     (5.0)

// notes §2: level of 255, decay of 128, damping of 16, both chains crossed or in a ring, then sixteenths a stage
typedef struct {
    uint8_t level, decay, damp;
    bool    crossed;
    uint8_t tap[UA_REVERB_STAGES], diffusion[UA_REVERB_STAGES];
} tReverb;

static const tReverb  kReverb[UA_EOS_FX_A_TYPES] = {
    {120, 56, 10, true,  { 5,  3,  2,  5,  6,  9}, {10, 10,  9,  9,  8,  8}},
    { 96, 40, 12, true,  {15, 10,  5,  4,  4,  4}, {10, 10,  9,  9,  8,  8}},
    {120, 44,  8, true,  { 8,  5,  2,  2,  5,  8}, {10, 10,  9,  9,  8,  8}},
    {120, 48, 12, true,  { 8,  5,  2,  2,  5,  8}, {12, 12, 11, 11, 10, 10}},
    {120, 56,  8, true,  { 8,  5,  2,  2,  5,  8}, {11, 11, 10, 10,  9,  9}},
    {120, 56, 10, true,  { 5,  3,  2,  5,  6,  9}, {10, 10,  9,  9,  8,  8}},
    {192, 56,  8, true,  { 3,  3,  3,  3,  3,  3}, {10, 10,  9,  9,  8,  8}},
    {176, 56, 15, true,  { 0,  0,  0,  0,  0, 15}, { 0,  0,  0,  0,  0,  0}},
    {192, 36, 15, false, { 0,  0,  0,  0,  0, 15}, { 0,  0,  0,  0,  0,  0}},
    {255, 24,  8, true,  { 5,  5,  5,  5,  5,  5}, { 0,  0,  0,  0,  0,  0}},
    {255, 24,  8, false, { 5,  5,  5,  5,  5,  5}, { 0,  0,  0,  0,  0,  0}},
    {255, 24,  8, true,  { 0,  7,  0,  7,  0,  7}, { 0,  0,  0,  0,  0,  0}},
    {255, 24,  8, false, { 0,  7,  0,  7,  0,  7}, { 0,  0,  0,  0,  0,  0}},
    {136, 48,  8, true,  { 5,  5,  5,  5,  5,  5}, { 6,  6,  6,  6,  6,  6}},
    {128, 48,  8, true,  { 5,  5,  5,  5,  5,  5}, { 8,  8,  8,  8,  8,  8}},
    {120, 48,  8, true,  { 5,  5,  5,  5,  5,  5}, {10, 10, 10, 10, 10, 10}},
    {112, 48,  8, true,  { 5,  5,  5,  5,  5,  5}, {12, 12, 12, 12, 12, 12}},
    { 96, 48,  8, true,  { 5,  5,  5,  5,  5,  5}, {14, 14, 14, 14, 14, 14}},
    {136, 40,  8, true,  { 0,  0,  0, 10, 10, 10}, {10, 10, 10, 10, 10, 10}},
    {136, 37, 15, true,  { 0,  0,  0, 10, 10, 10}, { 0,  0,  0, 10, 10, 10}},
    {136, 60, 15, true,  { 1,  2,  4,  6,  9, 13}, {11, 11, 10, 10,  9,  8}},
    {136, 30, 15, false, { 1,  2,  4,  6,  9, 13}, {11, 11, 10, 10,  9,  8}},
    {136, 45, 15, true,  { 0,  0,  0,  0,  0, 15}, {14, 14, 14, 14, 14,  0}},
    {136, 48,  0, true,  { 0,  0,  0,  0, 13, 13}, { 0,  0,  0,  0, 12, 12}},
    {136, 72,  0, true,  { 0,  0,  0,  0,  0, 15}, { 5,  5,  5,  5,  5,  5}},
    {104, 80,  0, true,  { 0,  0,  2,  4,  7, 13}, { 2,  4,  6,  8, 10, 12}},
    {136, 64, 12, true,  { 0,  0,  0,  0,  0, 15}, {10, 10, 10, 10, 10, 10}},
    {136, 32, 12, false, { 0,  0,  0,  0,  0, 15}, {10, 10, 10, 10, 10,  0}},
    {136,  0,  0, true,  { 0,  0,  0,  0,  0, 15}, { 5,  5,  5,  5,  5,  5}},
    {136,  0, 12, true,  { 3,  5,  7,  9, 12, 15}, {11,  9,  7,  5,  3,  1}},
    {184,  0,  8, false, { 2,  3,  5,  7, 15, 10}, { 4,  3,  2,  0,  0,  0}},
    {136, 60, 15, true,  { 0,  0,  0,  0,  0, 15}, {10, 10, 10, 10,  0, 10}},
    {136, 60, 15, true,  { 0,  0,  0,  0,  0, 15}, {10, 10, 10, 10,  0,  0}},
    {136, 64, 12, true,  { 0,  0,  0,  0,  0, 15}, {10, 12, 11,  0,  0,  0}},
    {184, 48, 12, false, { 0,  0,  0,  0,  0, 15}, {10, 12, 11,  0,  0,  0}},
    {136, 80,  0, true,  { 0,  0,  0,  0,  0, 15}, { 9, 10,  0, 11,  0,  0}},
    {160, 64, 15, true,  { 0,  0,  0,  0,  0, 15}, { 4,  4,  4,  4,  4,  0}},
    {160, 60,  1, true,  { 0,  0,  0,  0,  0, 15}, { 0,  0,  4,  4,  0,  0}},
    {176, 60, 13, true,  { 0,  0,  0,  0,  0, 15}, { 0,  0,  0,  0,  0,  5}},
    {255, 40, 13, false, { 0,  0,  0,  0,  0, 15}, { 0,  0,  3,  6,  3,  0}},
    {255, 48, 14, false, { 0,  0,  0,  8,  0,  8}, { 0,  0,  3,  6,  3,  0}},
    {136, 52, 14, true,  { 0,  0,  0,  0, 15,  0}, { 0,  0,  0,  0,  0, 12}},
    {160, 40, 10, true,  { 0,  0,  0,  0,  0, 15}, { 0,  0,  3,  6,  3,  0}},
    {255, 32,  7, true,  { 0,  0,  0,  8,  0,  8}, { 2, 10,  2,  0,  0,  4}},
    {136, 56,  4, true,  { 0,  0, 10, 10,  0,  4}, { 6,  6,  0,  0,  9,  2}},
};

static const uint16_t kLength[2][UA_REVERB_STAGES] = {
    {402, 614, 941, 1189, 1508, 1578}, {383, 645, 896, 1249, 1436, 1657}
};

// notes §3: mode, feedback of 128, delay in samples, sweep in sixteens of them, the right side's lead, LFO rate
typedef struct {
    int8_t   mode;
    uint8_t  feedback;
    uint16_t delay;
    uint8_t  depth;
    float    lead;
    uint16_t rate;
} tDelay;

static const tDelay   kDelay[UA_EOS_FX_B_TYPES]    = {
    { 0,   0,     0,  0,    0.0,    0},
    { 0,   0,  1014,  5,    0.0,  109},
    { 0,   4,   794, 13,    0.0,  380},
    { 0,   8,   794, 16,    0.0,  131},
    { 0,  16,   617, 13,    0.0,  380},
    { 0,  64,  1235, 20,    0.0,   91},
    { 0,   0,  1746,  0, 1024.0,    0},
    { 0,   0,  2822,  0, 1760.0,    0},
    { 0,  88,    32,  3,    0.0,   96},
    { 0,  64,   256,  4,    0.0,   54},
    { 0,  64,   112,  6,   48.0,  192},
    { 0, 104,    64,  7,    0.0,  160},
    {-1,  72,    16,  1,    0.0,   64},
    {-1,  16,   320,  4,    0.0,  790},
    {-1, 112,    64,  7,    0.0,   32},
    { 0,  16,  2822,  9, 1760.0,  128},
    { 0,  48,  2822,  4, 1760.0,  768},
    { 0,  64,  2000,  6,  512.0,  288},
    { 1,  32, 11025,  0,    0.0,    0},
    { 1,  32, 13230,  0, 1536.0,    0},
    { 1,  32, 17640,  0, 3072.0,    0},
    { 2,  32, 17640,  0, 8820.0,    0},
    { 1,  16,  8820,  6,    0.0,  288},
    { 2,  24,  5512,  3, 2756.0,  768},
    { 2,  24, 11025,  8, 5512.0,   98},
    { 3,  32, 22050,  0, 7350.0,    0},
    { 4,  32, 22050,  0, 5512.0,    0},
    { 0,   0,    64,  1,    0.0, 2240},
    {-2, 100,     1,  0,    0.0,    0},
    {-2,  70,     6,  0,    3.0,   32},
    {-2,  90,   112,  7,   32.0,  192},
    {-2,  20,   794, 13,    0.0,  131},
    {-2,   0,  1746,  0, 1024.0,    0},
};

const char *const     gUaEosFxANames[] = {
    "Off",           "Room 1",        "Room 2",         "Room 3",         "Hall 1",       "Hall 2",       "Plate",        "Delay",
    "Panning Delay", "Multitap 1",    "Multitap Pan",   "3 Tap",          "3 Tap Pan",    "Soft Room",    "Warm Room",    "Perfect Room",
    "Tiled Room",    "Hard Plate",    "Warm Hall",      "Spacious Hall",  "Bright Hall",  "Brt Hall Pan", "Bright Plate", "BBall Court",
    "Gymnasium",     "Cavern",        "Concert 9",      "Concert 10 Pan", "Reverse Gate", "Gate 2",       "Gate Pan",     "Concert 11",
    "MediumConcert", "Large Concert", "Lg Concert Pan", "Canyon",         "DelayVerb 1",  "DelayVerb 2",  "DelayVerb 3",  "DelayVerb4Pan",
    "DelayVerb5Pan", "DelayVerb 6",   "DelayVerb 7",    "DelayVerb 8",    "DelayVerb 9",
};

const char *const     gUaEosFxBNames[] = {
    "Off",            "Chorus 1",    "Chorus 2",    "Chorus 3",     "Chorus 4",       "Chorus 5",      "Doubling",      "Slapback",
    "Flange 1",       "Flange 2",    "Flange 3",    "Flange 4",     "Flange 5",       "Flange 6",      "Flange 7",      "Big Chorus",
    "Symphonic",      "Ensemble",    "Delay",       "Delay Stereo", "Delay Stereo 2", "Panning Delay", "Delay Chorus",  "Pan Dly Chrs 1",
    "Pan Dly Chrs 2", "DualTap 1/3", "DualTap 1/4", "Vibrato",      "Distortion 1",   "Distortion 2",  "DistortFlange", "DistortChorus",
    "DistortDouble",
};

_Static_assert(sizeof(gUaEosFxANames) / sizeof(gUaEosFxANames[0]) == UA_EOS_FX_A_TYPES, "FX A's names");
_Static_assert(sizeof(gUaEosFxBNames) / sizeof(gUaEosFxBNames[0]) == UA_EOS_FX_B_TYPES, "FX B's names");

static int clamp_type(int type, int count) {
    return ((type < 0) || (type >= count)) ? 0 : type;
}

void ua_eos_fx_a_defaults(int type, int * decay, int * damp) {
    const tReverb * r = &kReverb[clamp_type(type, UA_EOS_FX_A_TYPES)];

    *decay = r->decay;
    *damp  = r->damp << 3;
}

void ua_eos_fx_b_defaults(int type, int * feedback, int * rate, int * delay) {
    const tDelay * d = &kDelay[clamp_type(type, UA_EOS_FX_B_TYPES)];

    *feedback = d->feedback;
    *rate     = d->rate >> 5;
    *delay    = ua_eos_fx_b_has_delay(type) ? (int)lround(d->delay / DELAY_STEP) : 0;
}

bool ua_eos_fx_b_has_delay(int type) {
    return kDelay[clamp_type(type, UA_EOS_FX_B_TYPES)].mode > 0;
}

bool ua_eos_fx_b_has_lfo(int type) {
    return kDelay[clamp_type(type, UA_EOS_FX_B_TYPES)].depth > 0;
}

double ua_eos_fx_b_hz(int rate) {
    return 32.0 * rate * LFO_UNIT_HZ;
}

bool ua_eos_fx_prepare(tUaEosFxState * s, double rate) {
    uint32_t total = 0;
    float *  at;

    if ((s->memory != NULL) && (s->rate == rate)) {
        ua_eos_fx_reset(s);
        return true;
    }
    ua_eos_fx_free(s);
    s->rate       = rate;
    s->scale      = rate / NATIVE_RATE;

    for (int c = 0; c < 2; c++) {
        for (int k = 0; k < UA_REVERB_STAGES; k++) {
            s->length[c][k] = (uint32_t)lround(kLength[c][k] * s->scale);
            total          += s->length[c][k];
        }
    }

    s->reverbSize = total;
    s->lineSize   = (uint32_t)ceil((DELAY_MAX + 2.0) * s->scale) + 2u;
    s->memory     = calloc((size_t)total + s->lineSize, sizeof(float));

    if (s->memory == NULL) {
        return false;
    }
    at            = s->memory;

    for (int c = 0; c < 2; c++) {
        for (int k = 0; k < UA_REVERB_STAGES; k++) {
            s->stage[c][k] = at;
            at            += s->length[c][k];
        }
    }

    s->line       = at;
    ua_eos_fx_reset(s);
    return true;
}

void ua_eos_fx_free(tUaEosFxState * s) {
    free(s->memory);
    memset(s, 0, sizeof(*s));
}

static void clear_reverb(tUaEosFxState * s) {
    memset(s->memory, 0, s->reverbSize * sizeof(float));
    memset(s->at, 0, sizeof(s->at));
    memset(s->past, 0, sizeof(s->past));
    s->ring[0] = s->ring[1] = 0.0f;
    s->quietA  = 0;
}

static void clear_delay(tUaEosFxState * s) {
    memset(s->line, 0, s->lineSize * sizeof(float));
    memset(s->dcIn, 0, sizeof(s->dcIn));
    memset(s->dcOut, 0, sizeof(s->dcOut));
    s->write  = 0;
    s->echo   = 0.0f;
    s->phase  = 0.0;
    s->quietB = 0;
}

void ua_eos_fx_reset(tUaEosFxState * s) {
    if (s->memory != NULL) {
        clear_reverb(s);
        clear_delay(s);
    }
    s->typeA = s->typeB = 0;
    s->wetA  = s->wetB = 0.0f;
}

bool ua_eos_fx_on(const tUaEosFxState * s, const tUaEosFx * fx) {
    return (s->memory != NULL) && ((fx->typeA > 0) || (fx->typeB > 0) || (s->typeA > 0) || (s->typeB > 0));
}

// notes §2: one chain - six allpasses in a row, a share of each one's output heard
static inline float chain(tUaEosFxState * s, int c, float x, const float * tap, const float * g) {
    float   heard = 0.0f;

    for (int k = 0; k < UA_REVERB_STAGES; k++) {
        float * at = &s->stage[c][k][s->at[c][k]];
        float   d  = *at;
        float   w  = x - (d * g[k]);

        *at         = w;
        s->at[c][k] = (s->at[c][k] + 1u == s->length[c][k]) ? 0u : s->at[c][k] + 1u;
        x           = d + (w * g[k]);
        heard      += tap[k] * x;
    }

    float * past  = s->past[c];
    float   out   = (s->fir[0] * x) + (s->fir[1] * past[(s->pastAt - s->spread) & (UA_REVERB_PAST - 1)])
                    + (s->fir[2] * past[(s->pastAt - (2u * s->spread)) & (UA_REVERB_PAST - 1)]);

    past[s->pastAt & (UA_REVERB_PAST - 1)] = x;
    s->ring[c]                             = out;
    return heard;
}

// notes §2: the damping's three taps in sixteenths
static void set_damping(tUaEosFxState * s, int damp) {
    static const uint8_t kTap[16][3] = {
        {5, 5, 6}, {5, 6, 5}, {6,  5, 5}, {6,  6, 4}, {6,  7, 3}, {7,  7, 2}, {6,  8, 2}, {7,  8, 1},
        {6, 9, 1}, {7, 9, 0}, {6, 10, 0}, {5, 11, 0}, {4, 12, 0}, {3, 13, 0}, {2, 14, 0}, {1, 15, 0},
    };

    for (int k = 0; k < 3; k++) {
        s->fir[k] = kTap[(damp >> 3) & 15][k] / 16.0f;
    }

    s->spread = (uint32_t)fmax(1.0, round(s->scale));
}

// notes §4: an effect fades out, changes and fades in; 0 when it is off
static float wet_step(const tUaEosFxState * s) {
    return (float)(1.0 / (FADE_S * s->rate));
}

static float ramp(float now, float to, float by) {
    return (now < to) ? fminf(to, now + by) : fmaxf(to, now - by);
}

static float peak(const float * a, const float * b, uint32_t frames) {
    float p = 0.0f;

    for (uint32_t i = 0; i < frames; i++) {
        p = fmaxf(p, fmaxf(fabsf(a[i]), fabsf(b[i])));
    }

    return p;
}

// notes §3: a place in the line, between two samples of it
static inline float read_line(const tUaEosFxState * s, double back) {
    double   at   = (double)s->write - back;

    at += (at < 0.0) ? (double)s->lineSize : 0.0;
    uint32_t i    = (uint32_t)at;
    float    part = (float)(at - i);
    uint32_t next = (i + 1u >= s->lineSize) ? 0u : i + 1u;

    i   = (i >= s->lineSize) ? 0u : i;
    return s->line[i] + (part * (s->line[next] - s->line[i]));
}

// notes §3: into outL and outR, on their own
static void run_delay(tUaEosFxState * s, const tUaEosFx * fx, const float * inL, const float * inR, float * outL, float * outR, uint32_t frames) {
    float          by = wet_step(s), dc = (float)exp(-2.0 * M_PI * DC_BLOCK_HZ / s->rate);

    if ((s->wetB == 0.0f) && (s->typeB != fx->typeB)) {
        clear_delay(s);
        s->typeB = fx->typeB;
        s->delay = -1.0;
        s->openB = 0.0f;
    }
    const tDelay * d        = &kDelay[clamp_type(s->typeB, UA_EOS_FX_B_TYPES)];
    double         native   = (d->mode > 0) ? fmin(fx->delay * DELAY_STEP, DELAY_MAX) : d->delay;
    double         lead     = ((d->mode > 1) ? native / d->mode : d->lead) * s->scale;
    double         target   = native * s->scale;
    double         depth    = d->depth * 16.0 * s->scale;
    double         turn     = 2.0 * ua_eos_fx_b_hz(fx->rate) / s->rate;
    double         glide    = 1.0 - exp(-1.0 / (GLIDE_S * s->rate));
    double         most     = (double)s->lineSize - 2.0;
    float          feedback = ((d->mode >= 0) ? -1.0f : 1.0f) * (float)fx->feedback / 128.0f;
    float          to       = (s->typeB == fx->typeB) ? 1.0f : 0.0f;
    float          send = s->sendB, sendBy = ((fx->sendB / 100.0f) - send) / (float)frames;

    s->sendB = fx->sendB / 100.0f;

    if ((s->typeB == 0) || ((s->quietB > s->lineSize) && (peak(inL, inR, frames) < QUIET))) {
        memset(outL, 0, frames * sizeof(float));
        memset(outR, 0, frames * sizeof(float));
        s->wetB = (s->typeB == 0) ? 0.0f : ramp(s->wetB, to, by * (float)frames);
        return;
    }
    s->delay = (s->delay < 0.0) ? target : s->delay;
    s->lead  = (s->delay == target) ? lead : s->lead;

    for (uint32_t i = 0; i < frames; i++) {
        float  x   = (inL[i] + inR[i]) * (send += sendBy) * (s->openB = ramp(s->openB, 1.0f, by));
        float  quiet;

        x                 = (d->mode == -2) ? fabsf(x) : x;
        s->line[s->write] = x + (s->echo * feedback);
        s->phase         += turn;
        s->phase         -= (s->phase >= 1.0) ? 2.0 : 0.0;
        s->delay         += glide * (target - s->delay);
        s->lead          += glide * (lead - s->lead);
        double mod = fabs(s->phase) * depth;
        float  l   = read_line(s, fmin(most, fmax(0.0, s->delay + mod)));
        float  r   = read_line(s, fmin(most, fmax(0.0, s->delay + depth - mod - s->lead)));

        s->write          = (s->write + 1u == s->lineSize) ? 0u : s->write + 1u;
        s->echo           = l;

        if (d->mode == -2) {   // notes §3
            float in[2] = {l, r};

            for (int c = 0; c < 2; c++) {
                s->dcOut[c] = in[c] - s->dcIn[c] + (dc * s->dcOut[c]);
                s->dcIn[c]  = in[c];
            }

            l = s->dcOut[0];
            r = s->dcOut[1];
        }
        quiet             = fmaxf(fabsf(x), fmaxf(fabsf(l), fabsf(r)));
        s->quietB         = (quiet < QUIET) ? s->quietB + 1u : 0u;
        s->wetB           = ramp(s->wetB, to, by);
        outL[i]           = l * s->wetB;
        outR[i]           = r * s->wetB;
    }
}

// notes §2: added to left and right; bL and bR are effect B's output
static void run_reverb(tUaEosFxState * s, const tUaEosFx * fx, const float * bL, const float * bR, float * left, float * right, uint32_t frames) {
    float           tap[UA_REVERB_STAGES], g[UA_REVERB_STAGES];
    float           by     = wet_step(s);

    if ((s->wetA == 0.0f) && (s->typeA != fx->typeA)) {
        clear_reverb(s);
        s->typeA = fx->typeA;
        s->openA = 0.0f;   // notes §4: what goes in fades in too
    }
    const tReverb * r      = &kReverb[clamp_type(s->typeA, UA_EOS_FX_A_TYPES)];
    float           to     = (s->typeA == fx->typeA) ? 1.0f : 0.0f;
    float           decay = (float)fx->decay / 128.0f, level = (float)r->level / 255.0f;
    float           send = s->sendA, sendBy = ((fx->sendA / 100.0f) - send) / (float)frames;
    float           across = REVERB_INPUT * (float)fx->bIntoA / 127.0f;

    s->sendA = fx->sendA / 100.0f;

    if (  (s->typeA == 0)
       || ((s->quietA > s->reverbSize) && (peak(left, right, frames) < QUIET) && (peak(bL, bR, frames) < QUIET))) {
        s->wetA = (s->typeA == 0) ? 0.0f : ramp(s->wetA, to, by * (float)frames);
        return;
    }

    for (int k = 0; k < UA_REVERB_STAGES; k++) {
        tap[k] = r->tap[k] / 16.0f;
        g[k]   = r->diffusion[k] / 16.0f;
    }

    set_damping(s, fx->damp);

    for (uint32_t i = 0; i < frames; i++) {
        float in = (((left[i] + right[i]) * REVERB_INPUT * (send += sendBy)) + ((bL[i] + bR[i]) * across)) * (s->openA = ramp(s->openA, 1.0f, by));
        float one = s->ring[0], two = s->ring[1];
        float a  = r->crossed ? (in + ((two + one) * decay)) : (in + (two * decay));
        float b  = r->crossed ? (in + ((two - one) * decay)) : one;
        float l  = chain(s, 0, a, tap, g);
        float rr = chain(s, 1, b, tap, g);

        s->pastAt++;
        s->quietA = (fmaxf(fabsf(in), fmaxf(fabsf(s->ring[0]), fabsf(s->ring[1]))) < QUIET) ? s->quietA + 1u : 0u;
        s->wetA   = ramp(s->wetA, to, by);
        left[i]  += l * level * s->wetA;
        right[i] += rr * level * s->wetA;
    }
}

void ua_eos_fx_process(tUaEosFxState * s, const tUaEosFx * fx, float * left, float * right, uint32_t frames) {
    float bL[UA_EOS_FX_CHUNK], bR[UA_EOS_FX_CHUNK];

    for (uint32_t at = 0; at < frames; at += UA_EOS_FX_CHUNK) {
        uint32_t n = ((frames - at) < UA_EOS_FX_CHUNK) ? (frames - at) : UA_EOS_FX_CHUNK;

        run_delay(s, fx, left + at, right + at, bL, bR, n);
        run_reverb(s, fx, bL, bR, left + at, right + at, n);

        for (uint32_t i = 0; i < n; i++) {
            left[at + i]  += bL[i];
            right[at + i] += bR[i];
        }
    }
}
