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
#include <time.h>

#include "synthlibPlugin.h"
#include "synthlibHeadroom.h"
#include "synthlibLevels.h"
#include "synthlibTails.h"
#include "x9Plugin.h"
#include "x9Engine.h"
#include "fxVoiceDrive.h"

#define DIAL(id, title, shortTitle, at) \
   {id, title, shortTitle, eSynthLibUnitGeneric, 0.0, 255.0, (at) / 255.0, 255, SYNTHLIB_MIDI_NONE, 0}
#define LIST(id, title, shortTitle, steps, at) \
   {id, title, shortTitle, eSynthLibUnitIndexed, 0.0, (double)(steps), (double)(at) / (steps), steps, SYNTHLIB_MIDI_NONE, SYNTHLIB_PARAM_LIST}
#define UNITY    (180)   // notes §2: a Level's 0 dB
#define PLAIN(id, title, shortTitle, unit, lo, hi, at, flags) \
   {id, title, shortTitle, unit, lo, hi, ((at) - (lo)) / ((hi) - (lo)), (int32_t)((hi) - (lo)), SYNTHLIB_MIDI_NONE, flags}
#define RND(id, title, at)       PLAIN(id, "Random " title, title, eSynthLibUnitPercent, 0.0, 100.0, at, 0)
#define MUTE(n, what)            LIST(kMute0 + n, "Mute " what, "Mute", 1, 0), LIST(kSolo0 + n, "Solo " what, "Solo", 1, 0)
#define PART(n, voice, title)    DIAL(kBdC14 + n, voice " " title, title, 128)

static const tSynthLibParam gParams[kParamCount] = {
    DIAL(kBdTune,        "BD Tune",        "Tune",                          128), DIAL(kBdAttack,             "BD Attack",      "Attack",                                                                            128), DIAL(kBdDecay,  "BD Decay",  "Decay",         128), DIAL(kBdLevel, "BD Level", "Level", UNITY),      DIAL(kBdPan, "BD Pan", "Pan", 128),
    DIAL(kSdTune,        "SD Tune",        "Tune",                          128), DIAL(kSdTone,               "SD Tone",        "Tone",                                                                              128), DIAL(kSdSnappy, "SD Snappy", "Snappy",        128), DIAL(kSdLevel, "SD Level", "Level", UNITY),      DIAL(kSdPan, "SD Pan", "Pan", 128),
    DIAL(kLtTune,        "LT Tune",        "Tune",                          128), DIAL(kLtDecay,              "LT Decay",       "Decay",                                                                             128), DIAL(kLtLevel,  "LT Level",  "Level",     UNITY),   DIAL(kLtPan,   "LT Pan",   "Pan",          128),
    DIAL(kMtTune,        "MT Tune",        "Tune",                          128), DIAL(kMtDecay,              "MT Decay",       "Decay",                                                                             128), DIAL(kMtLevel,  "MT Level",  "Level",     UNITY),   DIAL(kMtPan,   "MT Pan",   "Pan",          128),
    DIAL(kHtTune,        "HT Tune",        "Tune",                          128), DIAL(kHtDecay,              "HT Decay",       "Decay",                                                                             128), DIAL(kHtLevel,  "HT Level",  "Level",     UNITY),   DIAL(kHtPan,   "HT Pan",   "Pan",          128),
    DIAL(kRsLevel,       "RS Level",       "Level",    UNITY),                    DIAL(kRsPan,                "RS Pan",         "Pan",                                                                               128),
    DIAL(kCpLevel,       "CP Level",       "Level",    UNITY),                    DIAL(kCpPan,                "CP Pan",         "Pan",                                                                               128),
    DIAL(kChDecay,       "CH Decay",       "Decay",                         128), DIAL(kChLevel,              "CH Level",       "Level",         UNITY),                                                                   DIAL(kChPan,    "CH Pan",    "Pan",           128),
    DIAL(kOhDecay,       "OH Decay",       "Decay",                         128), DIAL(kOhLevel,              "OH Level",       "Level",         UNITY),                                                                   DIAL(kOhPan,    "OH Pan",    "Pan",           128),
    DIAL(kCrTune,        "CR Tune",        "Tune",                          128), DIAL(kCrLevel,              "CR Level",       "Level",         UNITY),                                                                   DIAL(kCrPan,    "CR Pan",    "Pan",           128),
    DIAL(kRdTune,        "RD Tune",        "Tune",                          128), DIAL(kRdLevel,              "RD Level",       "Level",         UNITY),                                                                   DIAL(kRdPan,    "RD Pan",    "Pan",           128),
    DIAL(kAccent,        "Accent",         "Accent",                        128), DIAL(kVolume,               "Volume",         "Volume",        UNITY),
    LIST(kBdOut,         "BD Out",         "Out",                              1,                         0), LIST(kSdOut,      "SD Out",        "Out",                                                                                 1,          0), LIST(kLtOut, "LT Out", "Out",                  1,      0), LIST(kMtOut, "MT Out",    "Out",        1,   0),LIST(kHtOut,"HT Out", "Out", 1, 0), LIST(kRsOut, "RS Out", "Out", 1, 0), LIST(kCpOut, "CP Out", "Out", 1, 0), LIST(kChOut, "CH Out", "Out", 1, 0), LIST(kOhOut, "OH Out", "Out", 1, 0), LIST(kCrOut, "CR Out", "Out", 1, 0), LIST(kRdOut, "RD Out", "Out", 1, 0),
    LIST(kHeadroom,      "Headroom",       "Headroom",                         7, SYNTHLIB_HEADROOM_DEFAULT), LIST(kSampleSets, "Sample Sets",   "Sets",                                                                                1,          1),
    PLAIN(kProgram,      "Program",        "Program",  eSynthLibUnitGeneric,                             0.0,            127.0,             0.0, SYNTHLIB_PARAM_PROGRAM | SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE),
    LIST(kSeqSync,       "Seq Sync",       "Sync",                             1,                         1), LIST(kSeqScale,   "Seq Scale",     "Scale",                                                                               3,          0),
    PLAIN(kSeqShuffle,   "Seq Shuffle",    "Shuffle",  eSynthLibUnitPercent,                            50.0,             75.0,            50.0,                                                                       0),
    PLAIN(kSeqFlam,      "Seq Flam",       "Flam",     eSynthLibUnitMilliseconds,                        5.0,             50.0,            20.0,                                                                       0),
    PLAIN(kSeqAccent,    "Seq Accent",     "Accent",   eSynthLibUnitPercent,                             0.0,            100.0,           100.0,                                                                       0),
    RND(kRndDensity,     "Density",               50), RND(kRndVariation,         "Variation",                             30), RND(kRndAccents, "Accents",                                                                           30),
    RND(kRndSoft,        "Soft",                  25), RND(kRndRolls,             "Rolls",                                 15),
    PLAIN(kRndTargets,   "Random Targets", "Targets",  eSynthLibUnitGeneric,                             0.0,           4095.0,          4095.0, SYNTHLIB_PARAM_HIDDEN),
    MUTE(0,              "Bass Drum"),     MUTE(1,     "Snare Drum"),             MUTE(2,                     "Low Tom"),       MUTE(3,          "Mid Tom"),                                                               MUTE(4,         "Hi Tom"),
    MUTE(5,              "Rim Shot"),      MUTE(6,     "Hand Clap"),              MUTE(7,                     "Closed Hat"),    MUTE(8,          "Open Hat"),                                                              MUTE(9,         "Crash"),
    MUTE(10,             "Ride"),
    DIAL(kRsTune,        "RS Tune",        "Tune",                          128), DIAL(kCpTune,               "CP Tune",        "Tune",                                                                              128),
    DIAL(kChTune,        "CH Tune",        "Tune",                          128), DIAL(kOhTune,               "OH Tune",        "Tune",                                                                              128),
    DIAL(kCrDecay,       "CR Decay",       "Decay",                         128), DIAL(kRdDecay,              "RD Decay",       "Decay",                                                                             128),
    PART(0,              "BD",             "C14"),     PART(1,                    "BD",                       "R59"),           PART(2,          "BD",                                                                     "C9"),          PART(3,      "BD",        "C8"),
    PART(4,              "SD",             "C69"),     PART(5,                    "SD",                       "C71"),
    PART(6,              "LT",             "C18"),     PART(7,                    "LT",                       "C19"),           PART(8,          "LT",                                                                     "C20"),
    PART(9,              "MT",             "C32"),     PART(10,                   "MT",                       "C33"),           PART(11,         "MT",                                                                     "C34"),
    PART(12,             "HT",             "C97"),     PART(13,                   "HT",                       "C102"),          PART(14,         "HT",                                                                     "C103"),
    PART(15,             "RS",             "C112"),    PART(16,                   "RS",                       "C115"),          PART(17,         "RS",                                                                     "C117"),
    PLAIN(kCircuitReset, "Circuit Reset",  "Reset",    eSynthLibUnitGeneric,                             0.0,              1.0,             0.0, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE),
    DIAL(kBdGain,        "BD Gain",        "Gain",                          128), DIAL(kSdGain,               "SD Gain",        "Gain",                                                                              128),
    DIAL(kLtGain,        "LT Gain",        "Gain",                          128), DIAL(kMtGain,               "MT Gain",        "Gain",                                                                              128),
    DIAL(kHtGain,        "HT Gain",        "Gain",                          128), DIAL(kRsGain,               "RS Gain",        "Gain",                                                                              128),
    DIAL(kCpGain,        "CP Gain",        "Gain",                          128), DIAL(kChGain,               "CH Gain",        "Gain",                                                                              128),
    DIAL(kOhGain,        "OH Gain",        "Gain",                          128), DIAL(kCrGain,               "CR Gain",        "Gain",                                                                              128),
    DIAL(kRdGain,        "RD Gain",        "Gain",                          128),
    LIST(kAntiAlias,     "Anti-alias",     "AA",                               1,                         1),
    LIST(kTails,         "Tails",          "Tails",                            1,                         0),
    LIST(kHatSamples,    "Hat Samples",    "Hats",                             1,                         0),
};

_Static_assert(kRdGain - kBdGain == X9_VOICES - 1, "a Gain per voice");

// ---- The extras and the parts - notes §10, §11 -------------------------------------------------------------------

typedef struct {
    int  id, voice;
    bool tune;   // else Decay
} tExtra;

static const tExtra         kExtras[]      = {
    {kRsTune, 5, true}, {kCpTune, 6, true}, {kChTune, 7, true}, {kOhTune, 8, true}, {kCrDecay, 9, false}, {kRdDecay, 10, false},
};

// notes §11: the service notes' values, farads and ohms, in the order of the dials
static const double         kBoard[18]     = {
    0.033e-6,     47e3, 0.33e-6,0.33e-6, // BD C14 R59 C9 C8
    0.01e-6,  6800e-12,                                                // SD C69 C71
    22e-9,       33e-9,   12e-9,18e-9, 27e-9, 10e-9, 15e-9, 22e-9, 8.2e-9, // the toms' VCO1, VCO2, VCO3
    0.01e-6,  0.027e-6,0.0047e-6,       // RS C112 C115 C117
};
static const int8_t         kPartVoice[18] = {0, 0, 0, 0, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 5};

static double dial_octaves(double n) {   // -1 at 0, 0 at 128, +1 at 255
    double v = n * 255.0;

    return (v < 128.0) ? (v - 128.0) / 128.0 : (v - 128.0) / 127.0;
}

static bool is_part(uint32_t id) {
    return (id >= kBdC14) && (id <= kPartLast);
}

static void part_text(uint32_t id, double value, char * out, size_t len) {   // farads in uF, ohms in k
    if (gParams[id].shortTitle[0] == 'C') {
        snprintf(out, len, "%.3g uF", value * 1e6);
    } else {
        snprintf(out, len, "%.3g k", value / 1e3);
    }
}

typedef struct {   // a voice's parameters: its knobs as tr909c_knobs() takes them (-1 none), its mix
    int a, b, c, level, pan, out;
} tVoiceParams;

static const tVoiceParams kVoice[X9_VOICES] = {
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

#define METER_FRAMES    (4096)
#define TAIL_FRAMES     (256)

typedef struct {
    tX9Engine       engine;
    _Atomic double  values[kParamCount];
    bool            rateOk;
    tFxRamp         gain;           // notes §2
    tSlLevels       levels;         // notes §6: the main output
    tSynthLibLevels own[X9_VOICES]; // and each voice's
    float           meterBuf[2 * X9_VOICES][METER_FRAMES];
    tDsPlug         seq;            // notes §8
    tDrRand         rand;           // notes §9: the editor's
    atomic_int      recall;         // notes §7: a program change's slot + 1, 0 none
    atomic_int      presetSlot[2];  // 1-based, 0 none
    tX9Engine       tail;           // notes §14: the last kit's hits
    tSynthLibTails  tails;
    float           tailGain;       // its Volume and Headroom
    bool            tailTaken;      // by this program change
    float           tailBuf[2 + 2 * X9_VOICES][TAIL_FRAMES];
} tX9Synth;

static const uint8_t kTrackKeys[X9_TRACKS] = X9_TRACK_KEYS;

tSlLevels * x9_levels(void * inst) {
    return &((tX9Synth *)inst)->levels;
}

tSynthLibLevels * x9_own_levels(void * inst, int voice) {
    return &((tX9Synth *)inst)->own[voice];
}

tDsPlug * x9_seq(void * inst) {
    return &((tX9Synth *)inst)->seq;
}

tDrRand * x9_rand(void * inst) {
    return &((tX9Synth *)inst)->rand;
}

static void levels_init(tX9Synth * s, double rate) {
    sllv_init(&s->levels, rate);

    for (int v = 0; v < X9_VOICES; v++) {
        synthlib_tap_init(&s->own[v].tap, rate);
    }
}

// ---- Presets - notes §7 ------------------------------------------------------------------------------------------

static uint32_t       gKitIds[kParamCount];
static const uint32_t kPatternIds[] = {kSeqScale, kSeqShuffle, kSeqFlam, kSeqAccent};

static void pattern_clear(void * extra) {
    dseq_clear(extra);
}

static bool pattern_read(void * extra, const char * line) {
    return dseq_read_line(extra, line);
}

static void pattern_write(const void * extra, FILE * f) {
    dseq_write(extra, f);
}

static tSlpDesc       gLists[2]     = {
    {"909Alike", "Kit Presets.txt",     "Kit",     gParams, kParamCount, gKitIds,     0, NULL, 0,                  0, NULL,          NULL,         NULL         },
    {"909Alike", "Pattern Presets.txt", "Pattern", gParams, kParamCount, kPatternIds, 4, NULL, 0, sizeof(tDsPattern), pattern_clear, pattern_read, pattern_write},
};

static bool in_kit(uint32_t id) {   // the sound: not the routing, the sequencer's, the plug-in's own
    return (id <= kVolume) || ((id >= kRsTune) && (id <= kPartLast)) || ((id >= kBdGain) && (id <= kRdGain));
}

static tSynthLibParam gOpening[kParamCount];   // notes §13: gParams, opening on the first presets
static bool           gOpenKit;

__attribute__((constructor)) static void kit_ids(void) {
    uint32_t n = 0;

    for (uint32_t id = 0; id < kParamCount; id++) {
        if (in_kit(id)) {
            gKitIds[n++] = id;
        }
    }

    gLists[0].idCount = n;
    memcpy(gOpening, gParams, sizeof(gParams));   // notes §13: a new instance opens on each list's first preset
    gOpenKit          = slp_opening(&gLists[0], gOpening, NULL);
    slp_opening(&gLists[1], gOpening, NULL);
}

const tSlpDesc * x9_presets(int list) {
    return &gLists[(list == 1) ? 1 : 0];
}

int x9_preset_slot(void * inst, int list) {
    return atomic_load(&((tX9Synth *)inst)->presetSlot[list & 1]);
}

void x9_set_preset_slot(void * inst, int list, int slot) {
    atomic_store(&((tX9Synth *)inst)->presetSlot[list & 1], slot);
}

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

static float master_gain(tX9Synth * s) {
    return (float)level_gain(value(s, kVolume)) * synthlib_headroom_gain(list_value(s, kHeadroom));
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

    fx_ramp_at(&s->gain, master_gain(s));
    s->rateOk = true;
    synthlib_tails_init(&s->tails);
    levels_init(s, 48000.0);
    dsq_init(&s->seq, X9_TRACKS);
    drand_init(&s->rand, (uint32_t)(uintptr_t)s ^ (uint32_t)time(NULL));
    slp_join(&gLists[0]);
    slp_join(&gLists[1]);
    atomic_store(&s->presetSlot[0], gOpenKit ? 1 : 0);   // notes §13
    atomic_store(&s->presetSlot[1], slp_opening(&gLists[1], NULL, dsq_lock(&s->seq)) ? 1 : 0);
    dsq_unlock(&s->seq, true);
    return s;
}

static void x9_destroy(void * inst) {
    tX9Synth * s = (tX9Synth *)inst;

    slp_leave(&gLists[0]);
    slp_leave(&gLists[1]);
    dsq_free(&s->seq);
    x9_free(&s->engine);
    free(s);
}

static uint32_t x9_latency_samples(void * inst) {
    return x9_latency(&((tX9Synth *)inst)->engine);
}

static void x9_set_sample_rate(void * inst, double sampleRate) {   // not on the audio thread
    tX9Synth * s = (tX9Synth *)inst;

    s->tails.on = false;   // the tail plays the engine's sets, made afresh here
    s->rateOk   = x9_set_rate(&s->engine, sampleRate);
    synthlib_plugin_latency_changed(s);
    levels_init(s, sampleRate);
}

static void x9_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    long v = lroundf(velocity * 127.0f);

    (void)channel;

    if (dsq_key(&((tX9Synth *)inst)->seq, note, sampleOffset)) {   // notes §8: the sequencer's own keys
        return;
    }
    x9_note(&((tX9Synth *)inst)->engine, note, (uint8_t)((v < 1) ? 1 : ((v > 127) ? 127 : v)), sampleOffset);
}

static void x9_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    (void)inst;
    (void)channel;
    (void)note;
    (void)velocity;
    (void)sampleOffset;   // every voice runs its own course
}

static void x9_set_param(void * inst, uint32_t id, double normalized);

static bool tails(tX9Synth * s) {
    return list_value(s, kTails) == 1;
}

static void tail_take(tX9Synth * s) {   // notes §14: before the first value moves
    if (!x9_ringing(&s->engine)) {   // nothing to keep, and a tail already playing may go on
        synthlib_tails_none(&s->tails);
    } else if (synthlib_tails_ready(&s->tails)) {
        x9_hand_over(&s->engine, &s->tail);
        s->tailGain = master_gain(s);
        synthlib_tails_start(&s->tails);
    }
}

static void tail_render(tX9Synth * s, float ** out, uint32_t numOut, uint32_t frames) {   // after the master gain: it has its own
    float *  buf[2 + 2 * X9_VOICES];
    uint32_t channels = (numOut < 2u + 2u * X9_VOICES) ? numOut : 2u + 2u * X9_VOICES;

    for (int c = 0; c < 2 + 2 * X9_VOICES; c++) {   // a voice whose own output is off is in the mix, as it was
        buf[c] = (((uint32_t)c < channels) && (out[c] != NULL)) ? s->tailBuf[c] : NULL;
    }

    for (uint32_t at = 0; s->tails.on && (at < frames); at += TAIL_FRAMES) {
        uint32_t n = (frames - at < TAIL_FRAMES) ? frames - at : TAIL_FRAMES;
        float *  to[2 + 2 * X9_VOICES];

        x9_render(&s->tail, buf[0], buf[1], &buf[2], NULL, n);

        for (uint32_t c = 0; c < channels; c++) {
            to[c] = (out[c] != NULL) ? out[c] + at : NULL;

            for (uint32_t i = 0; (to[c] != NULL) && (i < n); i++) {
                buf[c][i] *= s->tailGain;
            }
        }

        if (!synthlib_tails_add(&s->tails, to, (const float *const *)buf, channels, n, s->engine.hostRate, HUGE_VAL) || !x9_ringing(&s->tail)) {
            x9_tail_end(&s->tail);
            s->tails.on = false;   // its last voice has finished
        }
    }
}

void x9_before_load(void * inst, const tSlpDesc * list) {
    tX9Synth * s = (tX9Synth *)inst;

    if (tails(s) && (list == &gLists[0])) {
        synthlib_tails_begin(&s->tails);
    }
}

static void recall_param(void * inst, uint32_t id, double normalized) {   // the first value that differs takes the tail
    tX9Synth * s = (tX9Synth *)inst;

    if (tails(s) && !s->tailTaken) {
        tail_take(s);
        s->tailTaken = true;
    }
    x9_set_param(inst, id, normalized);
}

static void recall_program(tX9Synth * s) {   // notes §7
    int    recall = atomic_load(&s->recall);
    double now[kParamCount];

    if ((recall <= 0) || (tails(s) && x9_ringing(&s->engine) && !synthlib_tails_ready(&s->tails))) {   // notes §14: the last tail fades first
        return;
    }

    for (int i = 0; i < kParamCount; i++) {
        now[i] = atomic_load(&s->values[i]);
    }

    s->tailTaken = false;

    if (slp_recall(&gLists[0], recall - 1, s, recall_param, now)) {
        atomic_store(&s->recall, 0);
        atomic_store(&s->presetSlot[0], recall);
    }
}

static void circuit_block(tX9Synth * s) {   // notes §10, §11: the engine passes on only what changed
    double part[X9_VOICES][X9_PARTS];

    for (uint32_t e = 0; e < sizeof(kExtras) / sizeof(kExtras[0]); e++) {
        double x = dial_octaves(value(s, kExtras[e].id));

        if (kExtras[e].tune) {
            x9_tune(&s->engine, kExtras[e].voice, pow(2.0, x));
        } else {
            x9_decay(&s->engine, kExtras[e].voice, pow(4.0, x));
        }
    }

    for (int i = 0, at = 0; i < 18; i++) {
        int v = kPartVoice[i];

        at          = ((i > 0) && (kPartVoice[i - 1] == v)) ? at + 1 : 0;
        part[v][at] = pow(4.0, dial_octaves(value(s, kBdC14 + i)));
    }

    for (int v = 0; v < X9_VOICES; v++) {
        if (x9_part_count(v) > 0) {
            x9_parts(&s->engine, v, part[v]);
        }
    }
}

static void sequencer_block(tX9Synth * s, const tSynthLibTransport * tr, uint32_t frames) {   // notes §8
    tDsEvent ev[DSEQ_EVENTS];
    uint16_t mutes = 0, solos = 0;
    tDsKnobs k = {
        list_value(s, kSeqScale), 50.0 + 25.0 * value(s, kSeqShuffle), 5.0 + 45.0 * value(s, kSeqFlam), value(s, kSeqAccent), 0
    };

    for (int i = 0; i < X9_TRACKS; i++) {
        mutes |= (uint16_t)((value(s, kMute0 + i) >= 0.5) << i);
        solos |= (uint16_t)((value(s, kSolo0 + i) >= 0.5) << i);
    }

    k.silent = dseq_silent(mutes, solos);
    int      n = dsq_block(&s->seq, tr, list_value(s, kSeqSync) == 1, &k, frames, s->engine.hostRate, ev, DSEQ_EVENTS);

    for (int i = 0; i < n; i++) {
        x9_note(&s->engine, kTrackKeys[ev[i].track], ev[i].velocity, ev[i].offset);
    }
}

static void x9_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut, uint32_t frames,
                       const tSynthLibTransport * transport) {
    tX9Synth * s                  = (tX9Synth *)inst;

    (void)in;
    (void)numIn;

    if ((numOut < 2) || !s->rateOk) {
        for (uint32_t c = 0; c < numOut; c++) {
            if (out[c] != NULL) {
                memset(out[c], 0, frames * sizeof(float));
            }
        }

        return;
    }
    float *    own[2 * X9_VOICES] = {NULL}; // notes §3: each voice's own pair, after Main

    if (synthlib_tails_wanted(&s->tails)) {   // notes §14
        tail_take(s);
    }

    for (int v = 0; v < X9_VOICES; v++) {
        const tVoiceParams * p = &kVoice[v];

        x9_knobs(&s->engine, v, value(s, p->a), value(s, p->b), value(s, p->c));
        x9_gain(&s->engine, v, (int)lround(value(s, kBdGain + v) * 255.0));   // notes §12
        x9_mix(&s->engine, v, level_gain(value(s, p->level)), value(s, p->pan), list_value(s, p->out) == 1);
        own[2 * v]     = (3u + 2u * (uint32_t)v < numOut) ? out[2 + 2 * v] : NULL;
        own[2 * v + 1] = (3u + 2u * (uint32_t)v < numOut) ? out[3 + 2 * v] : NULL;
    }

    x9_accent(&s->engine, value(s, kAccent));
    x9_sample_sets(&s->engine, list_value(s, kSampleSets) == 1);
    x9_antialias(&s->engine, list_value(s, kAntiAlias) == 1);
    x9_stand_ins(&s->engine, list_value(s, kHatSamples) == 1);
    recall_program(s);
    circuit_block(s);
    sequencer_block(s, transport, frames);
    float * meter[2 * X9_VOICES];      // notes §6

    for (int c = 0; c < 2 * X9_VOICES; c++) {
        meter[c] = s->meterBuf[c];
    }

    x9_render(&s->engine, out[0], out[1], own, (frames <= METER_FRAMES) ? meter : NULL, frames);
    float   gain = master_gain(s);
    tFxRamp from = s->gain;      // notes §2: Volume and Headroom glide too

    fx_ramp_to(&from, gain, s->engine.glide);

    for (uint32_t c = 0; ((gain != 1.0f) || (from.left > 0)) && (c < numOut); c++) {
        tFxRamp at = from;

        for (uint32_t i = 0; (out[c] != NULL) && (i < frames); i++) {
            out[c][i] *= fx_ramp(&at);
        }

        if (c == 0) {
            s->gain = at;
        }
    }

    tail_render(s, out, numOut, frames);
    sllv_write(&s->levels, out[0], out[1], frames);   // notes §6: what leaves by the main output

    for (int v = 0; (v < X9_VOICES) && (frames <= METER_FRAMES); v++) {   // and what each voice sends, to its own or the mix
        for (uint32_t i = 0; (gain != 1.0f) && (i < frames); i++) {
            meter[2 * v][i]     *= gain;
            meter[2 * v + 1][i] *= gain;
        }

        synthlib_tap_write(&s->own[v].tap, meter[2 * v], meter[2 * v + 1], frames);
    }
}

static void x9_set_param(void * inst, uint32_t id, double normalized) {
    tX9Synth * s = (tX9Synth *)inst;

    if ((id == kProgram) && (normalized != atomic_load(&s->values[kProgram]))) {   // notes §7: a change, not a re-send
        atomic_store(&s->recall, (int)lround(normalized * 127.0) + 1);
    }

    if (id < kParamCount) {
        atomic_store(&s->values[id], normalized);
    }
}

static size_t x9_get_state(void * inst, void * out, size_t len) {   // notes §8: the pattern; the wrapper saves the parameters
    return dsq_get_state(&((tX9Synth *)inst)->seq, out, len);
}

static void x9_set_state(void * inst, const void * data, size_t len) {
    tX9Synth * s = (tX9Synth *)inst;
    double     now[kParamCount];

    atomic_store(&s->recall, 0);   // a program change still waiting would land on this sound
    dsq_set_state(&s->seq, data, len);

    for (int i = 0; i < kParamCount; i++) {    // in already: the wrapper puts them back first
        now[i] = atomic_load(&s->values[i]);
    }

    for (int list = 0; list < 2; list++) {      // notes §7: the presets these are, if any
        const void * pattern = (list == 1) ? dsq_lock(&s->seq) : NULL;
        int          slot    = slp_find(&gLists[list], now, pattern, atomic_load(&s->presetSlot[list]) - 1);

        if (list == 1) {
            dsq_unlock(&s->seq, false);
        }
        atomic_store(&s->presetSlot[list], slot + 1);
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

    if ((id >= kBdGain) && (id <= kRdGain)) {   // notes §12
        if (v == 0) {
            snprintf(out, len, "-inf dB");
        } else {
            snprintf(out, len, (v == 128) ? "%.1f dB" : "%+.1f dB", fx_voice_drive_display_db((int)v));
        }
        return true;
    }

    for (uint32_t e = 0; e < sizeof(kExtras) / sizeof(kExtras[0]); e++) {   // notes §10
        if ((int)id == kExtras[e].id) {
            if (kExtras[e].tune) {
                snprintf(out, len, "%+.1f st", 12.0 * dial_octaves(n));
            } else {
                snprintf(out, len, "x%.2f", pow(4.0, dial_octaves(n)));
            }
            return true;
        }
    }

    if (is_part(id)) {   // notes §11
        part_text(id, kBoard[id - kBdC14] * pow(4.0, dial_octaves(n)), out, len);
        return true;
    }

    if ((id >= kSeqShuffle) && (id <= kRndRolls) && (id != kSeqFlam)) {
        snprintf(out, len, "%.0f %%", gParams[id].plainMin + n * (gParams[id].plainMax - gParams[id].plainMin));
        return true;
    }

    if (id == kSeqFlam) {
        snprintf(out, len, "%.0f ms", 5.0 + 45.0 * n);
        return true;
    }

    if (id < kAccent) {   // the drums' own knobs, 0 to 10 as the panel marks them
        snprintf(out, len, "%.1f", n * 10.0);
        return true;
    }
    return false;
}

static bool x9_param_text(const tSynthLibPluginDesc * desc, void * inst, uint32_t id, double n, char * out, size_t len) {
    static const char *const kHeadroomText[] = {"-30 DB", "-24 DB", "-18 DB", "-12 DB", "-9 DB", "-6 DB", "-3 DB", "0 DB"};

    (void)desc;
    (void)inst;

    if (x9_dial_text(id, n, out, len)) {
        return true;
    }

    if ((id >= kBdOut) && (id <= kRdOut)) {
        snprintf(out, len, "%s", (n >= 0.5) ? "Own" : "Main");
        return true;
    }

    if ((id == kSampleSets) || (id == kAntiAlias) || (id == kTails) || (id == kSeqSync) || ((id >= kMute0) && (id < kSolo0 + X9_TRACKS))) {
        snprintf(out, len, "%s", (n >= 0.5) ? "On" : "Off");
        return true;
    }

    if (id == kHatSamples) {
        snprintf(out, len, "%s", (n >= 0.5) ? "Generated" : "Yours");
        return true;
    }

    if (id == kSeqScale) {
        static const char *const kScaleText[] = {"1/16", "1/32", "1/8T", "1/16T"};

        snprintf(out, len, "%s", kScaleText[lround(n * 3.0) & 3]);
        return true;
    }

    if ((id == kProgram) || (id == kRndTargets)) {
        snprintf(out, len, "%ld", lround(n * gParams[id].plainMax));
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
    .url                = "https://github.com/chrispurusha/AllAlike",
    .email              = "",
    .version            = X9_VERSION_STRING,
    .isInstrument       = true,
    .wantsMidiIn        = true,   // without it Live refuses an instrument: "no valid event input bus"
    .wantsTransport     = true,   // notes §8: the sequencer follows the host
    .wantsBypass        = true,
    .vst3SubCategory    = "Instrument|Drum",
    .inputs             = NULL,
    .numInputs          =                                          0,
    .outputs            = gOutputs,
    .numOutputs         =                              1 + X9_VOICES,
    .vst3ProcessorUid   = gProcessorUid,
    .vst3ControllerUid  = gControllerUid,
    .auType             = 'aumu',
    .auSubType          = 'A909',
    .auManufacturer     = 'CPur',
    .auVersion          = X9_AU_VERSION,
    .auBundleId         = "com.chrispurusha.allalike.909alike.au",
    .params             = gOpening,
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
        .getState       = x9_get_state,
        .setState       = x9_set_state,
#ifndef SYNTHLIB_NO_EDITOR   // the MPC
        .createView     = x9_editor_create_view,
#endif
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
