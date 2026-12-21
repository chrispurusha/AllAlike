/*
 * 808Alike - the plug-in: a drum machine inspired by the TR-808, every voice a circuit from its service notes.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If not, see
 * <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/x8Plugin.md - "// notes §k" refers there.

#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "synthlibPlugin.h"
#include "synthlibHeadroom.h"
#include "x8Plugin.h"
#include "x8Engine.h"

#define DIAL(id, title, shortTitle, at) \
   {id, title, shortTitle, eSynthLibUnitGeneric, 0.0, 255.0, (at) / 255.0, 255, SYNTHLIB_MIDI_NONE, 0}
#define LIST(id, title, shortTitle, steps, at) \
   {id, title, shortTitle, eSynthLibUnitIndexed, 0.0, (double)(steps), (double)(at) / (steps), steps, SYNTHLIB_MIDI_NONE, SYNTHLIB_PARAM_LIST}
#define UNITY    (180)   // notes §2: a Level's 0 dB

static const tSynthLibParam gParams[kParamCount] = {
    DIAL(kBdTune,   "BD Tune",   "Tune",       128), DIAL(kBdTone,   "BD Tone",        "Tone",          128), DIAL(kBdDecay, "BD Decay", "Decay",         128),
    DIAL(kBdLevel,  "BD Level",  "Level",    UNITY), DIAL(kBdPan,    "BD Pan",         "Pan",           128),
    DIAL(kSdTone,   "SD Tone",   "Tone",       128), DIAL(kSdSnappy, "SD Snappy",      "Snappy",        128),
    DIAL(kSdLevel,  "SD Level",  "Level",    UNITY), DIAL(kSdPan,    "SD Pan",         "Pan",           128),
    DIAL(kLtTuning, "LT Tuning", "Tuning",     128), DIAL(kLtLevel,  "LT Level",       "Level",       UNITY), DIAL(kLtPan,   "LT Pan",   "Pan",           128),
    DIAL(kMtTuning, "MT Tuning", "Tuning",     128), DIAL(kMtLevel,  "MT Level",       "Level",       UNITY), DIAL(kMtPan,   "MT Pan",   "Pan",           128),
    DIAL(kHtTuning, "HT Tuning", "Tuning",     128), DIAL(kHtLevel,  "HT Level",       "Level",       UNITY), DIAL(kHtPan,   "HT Pan",   "Pan",           128),
    DIAL(kRsLevel,  "RS Level",  "Level",    UNITY), DIAL(kRsPan,    "RS Pan",         "Pan",           128),
    DIAL(kCpLevel,  "CP Level",  "Level",    UNITY), DIAL(kCpPan,    "CP Pan",         "Pan",           128),
    DIAL(kChLevel,  "CH Level",  "Level",    UNITY), DIAL(kChPan,    "CH Pan",         "Pan",           128),
    DIAL(kOhDecay,  "OH Decay",  "Decay",      128), DIAL(kOhLevel,  "OH Level",       "Level",       UNITY), DIAL(kOhPan,   "OH Pan",   "Pan",           128),
    DIAL(kCyTone,   "CY Tone",   "Tone",       128), DIAL(kCyDecay,  "CY Decay",       "Decay",         128),
    DIAL(kCyLevel,  "CY Level",  "Level",    UNITY), DIAL(kCyPan,    "CY Pan",         "Pan",           128),
    DIAL(kCbLevel,  "CB Level",  "Level",    UNITY), DIAL(kCbPan,    "CB Pan",         "Pan",           128),
    DIAL(kAccent,   "Accent",    "Accent",     128), DIAL(kVolume,   "Volume",         "Volume",      UNITY),
    LIST(kBdOut,    "BD Out",    "Out",           1,             0), LIST(kSdOut,      "SD Out",      "Out",              1,         0), LIST(kLtOut, "LT Out","Out",  1, 0),
    LIST(kMtOut,    "MT Out",    "Out",           1,             0), LIST(kHtOut,      "HT Out",      "Out",              1,         0), LIST(kRsOut, "RS Out","Out",  1, 0),
    LIST(kCpOut,    "CP Out",    "Out",           1,             0), LIST(kChOut,      "CH Out",      "Out",              1,         0), LIST(kOhOut, "OH Out","Out",  1, 0),
    LIST(kCyOut,    "CY Out",    "Out",           1,             0), LIST(kCbOut,      "CB Out",      "Out",              1,         0),
    LIST(kHeadroom, "Headroom",  "Headroom",      7,             0), LIST(kSampleSets, "Sample Sets", "Sets",             1,         1),
};

typedef struct {   // a voice's parameters: its knobs as tr808c_knobs() takes them (-1 none), its mix
    int a, b, c, level, pan, out;
} tVoiceParams;

static const tVoiceParams   kVoice[X8_VOICES] = {
    {kBdTune,   kBdDecay,  kBdTone, kBdLevel, kBdPan, kBdOut},
    {kSdTone,   kSdSnappy,      -1, kSdLevel, kSdPan, kSdOut},
    {kLtTuning,        -1,      -1, kLtLevel, kLtPan, kLtOut},
    {kMtTuning,        -1,      -1, kMtLevel, kMtPan, kMtOut},
    {kHtTuning,        -1,      -1, kHtLevel, kHtPan, kHtOut},
    {       -1,        -1,      -1, kRsLevel, kRsPan, kRsOut},
    {       -1,        -1,      -1, kCpLevel, kCpPan, kCpOut},
    {       -1,        -1,      -1, kChLevel, kChPan, kChOut},
    {       -1, kOhDecay,       -1, kOhLevel, kOhPan, kOhOut},
    {kCyTone,   kCyDecay,       -1, kCyLevel, kCyPan, kCyOut},
    {       -1,        -1,      -1, kCbLevel, kCbPan, kCbOut},
};

typedef struct {
    tX8Engine      engine;
    _Atomic double values[kParamCount];
    bool           rateOk;
} tX8Synth;

static double value(tX8Synth * s, int id) {
    return (id < 0) ? 0.5 : atomic_load(&s->values[id]);
}

static int list_value(tX8Synth * s, int id) {
    return (int)lround(value(s, id) * gParams[id].plainMax);
}

static double level_gain(double n) {   // notes §2: 0 dB at 180, +6 dB at the top
    double x = n * 255.0 / UNITY;

    return x * x;
}

static void * x8_create(const tSynthLibPluginDesc * desc) {
    tX8Synth * s = calloc(1, sizeof(tX8Synth));

    if ((s == NULL) || !x8_init(&s->engine, 48000.0)) {   // the circuits and the sets' worker, never on the audio thread
        free(s);
        return NULL;
    }

    for (int i = 0; i < kParamCount; i++) {
        atomic_store(&s->values[i], desc->params[i].defaultNormalized);
    }

    s->rateOk = true;
    return s;
}

static void x8_destroy(void * inst) {
    tX8Synth * s = (tX8Synth *)inst;

    x8_free(&s->engine);
    free(s);
}

static uint32_t x8_latency_samples(void * inst) {
    return x8_latency(&((tX8Synth *)inst)->engine);
}

static void x8_set_sample_rate(void * inst, double sampleRate) {   // not on the audio thread
    tX8Synth * s = (tX8Synth *)inst;

    s->rateOk = x8_set_rate(&s->engine, sampleRate);
    synthlib_plugin_latency_changed(s);
}

static void x8_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    long v = lroundf(velocity * 127.0f);

    (void)channel;
    x8_note(&((tX8Synth *)inst)->engine, note, (uint8_t)((v < 1) ? 1 : ((v > 127) ? 127 : v)), sampleOffset);
}

static void x8_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    (void)inst;
    (void)channel;
    (void)note;
    (void)velocity;
    (void)sampleOffset;   // every voice runs its own course
}

static void x8_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut, uint32_t frames,
                       const tSynthLibTransport * transport) {
    tX8Synth * s                  = (tX8Synth *)inst;

    (void)in;
    (void)numIn;
    (void)transport;

    if ((numOut < 2) || !s->rateOk) {
        for (uint32_t c = 0; c < numOut; c++) {
            if (out[c] != NULL) {
                memset(out[c], 0, frames * sizeof(float));
            }
        }

        return;
    }
    float *    own[2 * X8_VOICES] = {NULL}; // notes §3: each voice's own pair, after Main

    for (int v = 0; v < X8_VOICES; v++) {
        const tVoiceParams * p = &kVoice[v];

        x8_knobs(&s->engine, v, value(s, p->a), value(s, p->b), value(s, p->c));
        x8_mix(&s->engine, v, level_gain(value(s, p->level)), value(s, p->pan), list_value(s, p->out) == 1);
        own[2 * v]     = (3u + 2u * (uint32_t)v < numOut) ? out[2 + 2 * v] : NULL;
        own[2 * v + 1] = (3u + 2u * (uint32_t)v < numOut) ? out[3 + 2 * v] : NULL;
    }

    x8_accent(&s->engine, value(s, kAccent));
    x8_sample_sets(&s->engine, list_value(s, kSampleSets) == 1);
    x8_render(&s->engine, out[0], out[1], own, frames);
    float      gain               = (float)level_gain(value(s, kVolume)) * synthlib_headroom_gain(list_value(s, kHeadroom));

    for (uint32_t c = 0; (gain != 1.0f) && (c < numOut); c++) {
        for (uint32_t i = 0; (out[c] != NULL) && (i < frames); i++) {
            out[c][i] *= gain;
        }
    }
}

static void x8_set_param(void * inst, uint32_t id, double normalized) {
    if (id < kParamCount) {
        atomic_store(&((tX8Synth *)inst)->values[id], normalized);
    }
}

static double x8_get_param(void * inst, uint32_t id) {
    return (id < kParamCount) ? atomic_load(&((tX8Synth *)inst)->values[id]) : 0.0;
}

static void x8_param_points(void * inst, uint32_t id, const tSynthLibParamPoint * points, uint32_t count) {   // the last
    if (count > 0u) {
        x8_set_param(inst, id, points[count - 1].value);
    }
}

bool x8_dial_text(uint32_t id, double n, char * out, size_t len) {   // notes §2
    long v = lround(n * 255.0);

    bool level = (id == kVolume), pan = false;

    for (int v = 0; v < X8_VOICES; v++) {
        level = level || ((int)id == kVoice[v].level);
        pan   = pan || ((int)id == kVoice[v].pan);
    }

    if (level) {
        if (v == 0) {
            snprintf(out, len, "-inf dB");
        } else {
            snprintf(out, len, "%+.1f dB", 20.0 * log10(level_gain(n)));
        }
        return true;
    }

    if (pan) {
        long p = lround((n - 128.0 / 255.0) * 100.0);

        if (p == 0) {
            snprintf(out, len, "C");
        } else {
            snprintf(out, len, "%c%ld", (p < 0) ? 'L' : 'R', labs(p));
        }
        return true;
    }

    if (id == kAccent) {
        snprintf(out, len, "%.0f %%", n * 100.0);
        return true;
    }

    if (id < kAccent) {   // the drums' own knobs, 0 to 10 as the panel marks them
        snprintf(out, len, "%.1f", n * 10.0);
        return true;
    }
    return false;
}

static bool x8_param_text(const tSynthLibPluginDesc * desc, void * inst, uint32_t id, double n, char * out, size_t len) {
    static const char *const kHeadroomText[] = {"0 dB", "-3 dB", "-6 dB", "-9 dB", "-12 dB", "-18 dB", "-24 dB", "-30 dB"};

    (void)desc;
    (void)inst;

    if (x8_dial_text(id, n, out, len)) {
        return true;
    }

    if ((id >= kBdOut) && (id <= kCbOut)) {
        snprintf(out, len, "%s", (n >= 0.5) ? "Own" : "Main");
        return true;
    }

    if (id == kSampleSets) {
        snprintf(out, len, "%s", (n >= 0.5) ? "On" : "Off");
        return true;
    }

    if (id == kHeadroom) {
        snprintf(out, len, "%s", kHeadroomText[lround(n * 7.0) & 7]);
        return true;
    }
    return false;
}

static const uint8_t             gProcessorUid[16]       = {0xC2, 0xF8, 0xD6, 0xAA, 0xB4, 0xC4, 0x49, 0x95, 0xB9, 0x38, 0x73, 0xE9, 0x21, 0x2B, 0x00, 0xF7};
static const uint8_t             gControllerUid[16]      = {0xC4, 0xDA, 0xA4, 0xB4, 0xE5, 0xA1, 0x4C, 0xE7, 0xAF, 0x73, 0xB7, 0xD4, 0x18, 0xEF, 0x8D, 0x20};
static const tSynthLibBus        gOutputs[1 + X8_VOICES] = {   // notes §3: Main, then a voice each
    {"Main",          2, false, true},
    {"Bass Drum",     2, true,  true},
    {"Snare Drum",    2, true,  true},
    {"Low Tom/Conga", 2, true,  true},
    {"Mid Tom/Conga", 2, true,  true},
    {"Hi Tom/Conga",  2, true,  true},
    {"Rim/Claves",    2, true,  true},
    {"Clap/Maracas",  2, true,  true},
    {"Closed Hat",    2, true,  true},
    {"Open Hat",      2, true,  true},
    {"Cymbal",        2, true,  true},
    {"Cowbell",       2, true,  true},
};

static const tSynthLibPluginDesc gDescriptor             = {
    .name               = "808Alike",
    .vendor             = "Chris Purusha",
    .url                = "",
    .email              = "",
    .version            = X8_VERSION_STRING,
    .isInstrument       = true,
    .wantsMidiIn        = true,   // without it Live refuses an instrument: "no valid event input bus"
    .vst3SubCategory    = "Instrument|Drum",
    .inputs             = NULL,
    .numInputs          =                                       0,
    .outputs            = gOutputs,
    .numOutputs         =                           1 + X8_VOICES,
    .vst3ProcessorUid   = gProcessorUid,
    .vst3ControllerUid  = gControllerUid,
    .auType             = 'aumu',
    .auSubType          = 'A808',
    .auManufacturer     = 'CPur',
    .auVersion          = X8_AU_VERSION,
    .auBundleId         = "com.chrispurusha.allalike.808alike.au",
    .params             = gParams,
    .numParams          = kParamCount,
    .editorDefaultWidth = X8_CANVAS_W,
    .editorMinWidth     = X8_CANVAS_W * 0.6,
    .editorMaxWidth     = X8_CANVAS_W * 1.6,
    .editorAspect       = X8_CANVAS_W / X8_CANVAS_H,
    .cb                 = {
        .create         = x8_create,
        .destroy        = x8_destroy,
        .setSampleRate  = x8_set_sample_rate,
        .latencySamples = x8_latency_samples,
        .process        = x8_process,
        .paramPoints    = x8_param_points,
        .noteOn         = x8_note_on,
        .noteOff        = x8_note_off,
        .setParam       = x8_set_param,
        .getParam       = x8_get_param,
        .paramText      = x8_param_text,
        .createView     = x8_editor_create_view,
    }
};

static const tSynthLibPluginSet  gSet = {
    .variants = &gDescriptor,
    .count    = 1
};

static const tSynthLibPluginSet * plugin_variants(void) {
    return &gSet;
}

SYNTHLIB_PLUGIN_REGISTER(plugin_variants, "x808alike")
