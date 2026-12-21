/*
 * 909Alike - the plug-in: a drum machine inspired by the TR-909, its voices circuits from its service notes.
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
// Notes: Docs/code-notes/x9Plugin.md - "// notes §k" refers there.

#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "synthlibPlugin.h"
#include "synthlibHeadroom.h"
#include "x9Plugin.h"
#include "x9Engine.h"

#define DIAL(id, title, shortTitle, at) \
   {id, title, shortTitle, eSynthLibUnitGeneric, 0.0, 255.0, (at) / 255.0, 255, SYNTHLIB_MIDI_NONE, 0}
#define LIST(id, title, shortTitle, steps, at) \
   {id, title, shortTitle, eSynthLibUnitIndexed, 0.0, (double)(steps), (double)(at) / (steps), steps, SYNTHLIB_MIDI_NONE, SYNTHLIB_PARAM_LIST}
#define UNITY    (180)   // notes §2: a Level's 0 dB

static const tSynthLibParam gParams[kParamCount] = {
    DIAL(kBdTune,   "BD Tune",  "Tune",       128), DIAL(kBdAttack, "BD Attack",      "Attack",        128), DIAL(kBdDecay,  "BD Decay",  "Decay",         128), DIAL(kBdLevel, "BD Level", "Level", UNITY),      DIAL(kBdPan, "BD Pan", "Pan", 128),
    DIAL(kSdTune,   "SD Tune",  "Tune",       128), DIAL(kSdTone,   "SD Tone",        "Tone",          128), DIAL(kSdSnappy, "SD Snappy", "Snappy",        128), DIAL(kSdLevel, "SD Level", "Level", UNITY),      DIAL(kSdPan, "SD Pan", "Pan", 128),
    DIAL(kLtTune,   "LT Tune",  "Tune",       128), DIAL(kLtDecay,  "LT Decay",       "Decay",         128), DIAL(kLtLevel,  "LT Level",  "Level",     UNITY),   DIAL(kLtPan,   "LT Pan",   "Pan",          128),
    DIAL(kMtTune,   "MT Tune",  "Tune",       128), DIAL(kMtDecay,  "MT Decay",       "Decay",         128), DIAL(kMtLevel,  "MT Level",  "Level",     UNITY),   DIAL(kMtPan,   "MT Pan",   "Pan",          128),
    DIAL(kHtTune,   "HT Tune",  "Tune",       128), DIAL(kHtDecay,  "HT Decay",       "Decay",         128), DIAL(kHtLevel,  "HT Level",  "Level",     UNITY),   DIAL(kHtPan,   "HT Pan",   "Pan",          128),
    DIAL(kRsLevel,  "RS Level", "Level",    UNITY), DIAL(kRsPan,    "RS Pan",         "Pan",           128),
    DIAL(kCpLevel,  "CP Level", "Level",    UNITY), DIAL(kCpPan,    "CP Pan",         "Pan",           128),
    DIAL(kChDecay,  "CH Decay", "Decay",      128), DIAL(kChLevel,  "CH Level",       "Level",       UNITY), DIAL(kChPan,    "CH Pan",    "Pan",           128),
    DIAL(kOhDecay,  "OH Decay", "Decay",      128), DIAL(kOhLevel,  "OH Level",       "Level",       UNITY), DIAL(kOhPan,    "OH Pan",    "Pan",           128),
    DIAL(kCrTune,   "CR Tune",  "Tune",       128), DIAL(kCrLevel,  "CR Level",       "Level",       UNITY), DIAL(kCrPan,    "CR Pan",    "Pan",           128),
    DIAL(kRdTune,   "RD Tune",  "Tune",       128), DIAL(kRdLevel,  "RD Level",       "Level",       UNITY), DIAL(kRdPan,    "RD Pan",    "Pan",           128),
    DIAL(kAccent,   "Accent",   "Accent",     128), DIAL(kVolume,   "Volume",         "Volume",      UNITY),
    LIST(kBdOut,    "BD Out",   "Out",           1,             0), LIST(kSdOut,      "SD Out",      "Out",               1,          0), LIST(kLtOut, "LT Out", "Out",                  1,      0), LIST(kMtOut, "MT Out",    "Out",        1,   0),LIST(kHtOut,"HT Out", "Out", 1, 0), LIST(kRsOut, "RS Out", "Out", 1, 0), LIST(kCpOut, "CP Out", "Out", 1, 0), LIST(kChOut, "CH Out", "Out", 1, 0), LIST(kOhOut, "OH Out", "Out", 1, 0), LIST(kCrOut, "CR Out", "Out", 1, 0), LIST(kRdOut, "RD Out", "Out", 1, 0),
    LIST(kHeadroom, "Headroom", "Headroom",      7,             0), LIST(kSampleSets, "Sample Sets", "Sets",              1,          1),
};

typedef struct {   // a voice's parameters: its knobs as tr909c_knobs() takes them (-1 none), its mix
    int a, b, c, level, pan, out;
} tVoiceParams;

static const tVoiceParams   kVoice[X9_VOICES] = {
    {kBdTune,  kBdAttack, kBdDecay,  kBdLevel, kBdPan, kBdOut},
    {kSdTune,  kSdTone,   kSdSnappy, kSdLevel, kSdPan, kSdOut},
    {kLtTune,  kLtDecay,         -1, kLtLevel, kLtPan, kLtOut},
    {kMtTune,  kMtDecay,         -1, kMtLevel, kMtPan, kMtOut},
    {kHtTune,  kHtDecay,         -1, kHtLevel, kHtPan, kHtOut},
    {      -1,        -1,        -1, kRsLevel, kRsPan, kRsOut},
    {      -1,        -1,        -1, kCpLevel, kCpPan, kCpOut},
    {kChDecay, kOhDecay,         -1, kChLevel, kChPan, kChOut},   // both DECAY pots reach both hats
    {kChDecay, kOhDecay,         -1, kOhLevel, kOhPan, kOhOut},
    {kCrTune,         -1,        -1, kCrLevel, kCrPan, kCrOut},
    {kRdTune,         -1,        -1, kRdLevel, kRdPan, kRdOut},
};

typedef struct {
    tX9Engine      engine;
    _Atomic double values[kParamCount];
    bool           rateOk;
} tX9Synth;

static double value(tX9Synth * s, int id) {
    return (id < 0) ? 0.5 : atomic_load(&s->values[id]);
}

static int list_value(tX9Synth * s, int id) {
    return (int)lround(value(s, id) * gParams[id].plainMax);
}

static double level_gain(double n) {   // notes §2: 0 dB at 180, +6 dB at the top
    double x = n * 255.0 / UNITY;

    return x * x;
}

static void * x9_create(const tSynthLibPluginDesc * desc) {
    tX9Synth * s = calloc(1, sizeof(tX9Synth));

    if ((s == NULL) || !x9_init(&s->engine, 48000.0)) {   // the circuits and the sets' worker, never on the audio thread
        free(s);
        return NULL;
    }

    for (int i = 0; i < kParamCount; i++) {
        atomic_store(&s->values[i], desc->params[i].defaultNormalized);
    }

    s->rateOk = true;
    return s;
}

static void x9_destroy(void * inst) {
    tX9Synth * s = (tX9Synth *)inst;

    x9_free(&s->engine);
    free(s);
}

static uint32_t x9_latency_samples(void * inst) {
    return x9_latency(&((tX9Synth *)inst)->engine);
}

static void x9_set_sample_rate(void * inst, double sampleRate) {   // not on the audio thread
    tX9Synth * s = (tX9Synth *)inst;

    s->rateOk = x9_set_rate(&s->engine, sampleRate);
    synthlib_plugin_latency_changed(s);
}

static void x9_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    long v = lroundf(velocity * 127.0f);

    (void)channel;
    x9_note(&((tX9Synth *)inst)->engine, note, (uint8_t)((v < 1) ? 1 : ((v > 127) ? 127 : v)), sampleOffset);
}

static void x9_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    (void)inst;
    (void)channel;
    (void)note;
    (void)velocity;
    (void)sampleOffset;   // every voice runs its own course
}

static void x9_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut, uint32_t frames,
                       const tSynthLibTransport * transport) {
    tX9Synth * s                  = (tX9Synth *)inst;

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
    float *    own[2 * X9_VOICES] = {NULL}; // notes §3: each voice's own pair, after Main

    for (int v = 0; v < X9_VOICES; v++) {
        const tVoiceParams * p = &kVoice[v];

        x9_knobs(&s->engine, v, value(s, p->a), value(s, p->b), value(s, p->c));
        x9_mix(&s->engine, v, level_gain(value(s, p->level)), value(s, p->pan), list_value(s, p->out) == 1);
        own[2 * v]     = (3u + 2u * (uint32_t)v < numOut) ? out[2 + 2 * v] : NULL;
        own[2 * v + 1] = (3u + 2u * (uint32_t)v < numOut) ? out[3 + 2 * v] : NULL;
    }

    x9_accent(&s->engine, value(s, kAccent));
    x9_sample_sets(&s->engine, list_value(s, kSampleSets) == 1);
    x9_render(&s->engine, out[0], out[1], own, frames);
    float      gain               = (float)level_gain(value(s, kVolume)) * synthlib_headroom_gain(list_value(s, kHeadroom));

    for (uint32_t c = 0; (gain != 1.0f) && (c < numOut); c++) {
        for (uint32_t i = 0; (out[c] != NULL) && (i < frames); i++) {
            out[c][i] *= gain;
        }
    }
}

static void x9_set_param(void * inst, uint32_t id, double normalized) {
    if (id < kParamCount) {
        atomic_store(&((tX9Synth *)inst)->values[id], normalized);
    }
}

static double x9_get_param(void * inst, uint32_t id) {
    return (id < kParamCount) ? atomic_load(&((tX9Synth *)inst)->values[id]) : 0.0;
}

static void x9_param_points(void * inst, uint32_t id, const tSynthLibParamPoint * points, uint32_t count) {   // the last
    if (count > 0u) {
        x9_set_param(inst, id, points[count - 1].value);
    }
}

bool x9_dial_text(uint32_t id, double n, char * out, size_t len) {   // notes §2
    long v = lround(n * 255.0);

    bool level = (id == kVolume), pan = false;

    for (int v = 0; v < X9_VOICES; v++) {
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

static bool x9_param_text(const tSynthLibPluginDesc * desc, void * inst, uint32_t id, double n, char * out, size_t len) {
    static const char *const kHeadroomText[] = {"0 dB", "-3 dB", "-6 dB", "-9 dB", "-12 dB", "-18 dB", "-24 dB", "-30 dB"};

    (void)desc;
    (void)inst;

    if (x9_dial_text(id, n, out, len)) {
        return true;
    }

    if ((id >= kBdOut) && (id <= kRdOut)) {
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

static const uint8_t             gProcessorUid[16]       = {0xAA, 0xBE, 0x4B, 0x46, 0xF3, 0xA0, 0x4B, 0xB0, 0x80, 0x1D, 0xFD, 0x80, 0xED, 0xF7, 0x81, 0x76};
static const uint8_t             gControllerUid[16]      = {0x52, 0x22, 0x0F, 0x56, 0x5D, 0x3C, 0x47, 0xBC, 0x90, 0x2A, 0x5E, 0x87, 0xA4, 0x73, 0x3D, 0x52};
static const tSynthLibBus        gOutputs[1 + X9_VOICES] = {   // notes §3: Main, then a voice each
    {"Main",       2, false, true},
    {"Bass Drum",  2, true,  true},
    {"Snare Drum", 2, true,  true},
    {"Low Tom",    2, true,  true},
    {"Mid Tom",    2, true,  true},
    {"Hi Tom",     2, true,  true},
    {"Rim Shot",   2, true,  true},
    {"Hand Clap",  2, true,  true},
    {"Closed Hat", 2, true,  true},
    {"Open Hat",   2, true,  true},
    {"Crash",      2, true,  true},
    {"Ride",       2, true,  true},
};

static const tSynthLibPluginDesc gDescriptor             = {
    .name               = "909Alike",
    .vendor             = "Chris Purusha",
    .url                = "",
    .email              = "",
    .version            = X9_VERSION_STRING,
    .isInstrument       = true,
    .wantsMidiIn        = true,   // without it Live refuses an instrument: "no valid event input bus"
    .vst3SubCategory    = "Instrument|Drum",
    .inputs             = NULL,
    .numInputs          =                                       0,
    .outputs            = gOutputs,
    .numOutputs         =                           1 + X9_VOICES,
    .vst3ProcessorUid   = gProcessorUid,
    .vst3ControllerUid  = gControllerUid,
    .auType             = 'aumu',
    .auSubType          = 'A909',
    .auManufacturer     = 'CPur',
    .auVersion          = X9_AU_VERSION,
    .auBundleId         = "com.chrispurusha.allalike.909alike.au",
    .params             = gParams,
    .numParams          = kParamCount,
    .editorDefaultWidth = X9_CANVAS_W,
    .editorMinWidth     = X9_CANVAS_W * 0.6,
    .editorMaxWidth     = X9_CANVAS_W * 1.6,
    .editorAspect       = X9_CANVAS_W / X9_CANVAS_H,
    .cb                 = {
        .create         = x9_create,
        .destroy        = x9_destroy,
        .setSampleRate  = x9_set_sample_rate,
        .latencySamples = x9_latency_samples,
        .process        = x9_process,
        .paramPoints    = x9_param_points,
        .noteOn         = x9_note_on,
        .noteOff        = x9_note_off,
        .setParam       = x9_set_param,
        .getParam       = x9_get_param,
        .paramText      = x9_param_text,
        .createView     = x9_editor_create_view,
    }
};

static const tSynthLibPluginSet  gSet = {
    .variants = &gDescriptor,
    .count    = 1
};

static const tSynthLibPluginSet * plugin_variants(void) {
    return &gSet;
}

SYNTHLIB_PLUGIN_REGISTER(plugin_variants, "x909alike")
