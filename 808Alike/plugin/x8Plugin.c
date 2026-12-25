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
#include <time.h>

#include "synthlibPlugin.h"
#include "synthlibHeadroom.h"
#include "synthlibLevels.h"
#include "synthlibTails.h"
#include "x8Plugin.h"
#include "x8Engine.h"
#include "fxVoiceDrive.h"

#define DIAL(id, title, shortTitle, at) \
   {id, title, shortTitle, eSynthLibUnitGeneric, 0.0, 255.0, (at) / 255.0, 255, SYNTHLIB_MIDI_NONE, 0}
#define LIST(id, title, shortTitle, steps, at) \
   {id, title, shortTitle, eSynthLibUnitIndexed, 0.0, (double)(steps), (double)(at) / (steps), steps, SYNTHLIB_MIDI_NONE, SYNTHLIB_PARAM_LIST}
#define UNITY    (180)   // notes §2: a Level's 0 dB
#define PLAIN(id, title, shortTitle, unit, lo, hi, at, flags) \
   {id, title, shortTitle, unit, lo, hi, ((at) - (lo)) / ((hi) - (lo)), (int32_t)((hi) - (lo)), SYNTHLIB_MIDI_NONE, flags}
#define RND(id, title, at)    PLAIN(id, "Random " title, title, eSynthLibUnitPercent, 0.0, 100.0, at, 0)
#define MUTE(n, what)         LIST(kMute0 + n, "Mute " what, "Mute", 1, 0), LIST(kSolo0 + n, "Solo " what, "Solo", 1, 0)

static const tSynthLibParam gParams[kParamCount] = {
    DIAL(kBdTune,        "BD Tune",        "Tune",                          128), DIAL(kBdTone,               "BD Tone",        "Tone",                                                                              128), DIAL(kBdDecay,    "BD Decay", "Decay",         128),
    DIAL(kBdLevel,       "BD Level",       "Level",    UNITY),                    DIAL(kBdPan,                "BD Pan",         "Pan",                                                                               128),
    DIAL(kSdTone,        "SD Tone",        "Tone",                          128), DIAL(kSdSnappy,             "SD Snappy",      "Snappy",                                                                            128),
    DIAL(kSdLevel,       "SD Level",       "Level",    UNITY),                    DIAL(kSdPan,                "SD Pan",         "Pan",                                                                               128),
    DIAL(kLtTuning,      "LT Tuning",      "Tuning",                        128), DIAL(kLtLevel,              "LT Level",       "Level",         UNITY),                                                                   DIAL(kLtPan,      "LT Pan",   "Pan",           128),
    DIAL(kMtTuning,      "MT Tuning",      "Tuning",                        128), DIAL(kMtLevel,              "MT Level",       "Level",         UNITY),                                                                   DIAL(kMtPan,      "MT Pan",   "Pan",           128),
    DIAL(kHtTuning,      "HT Tuning",      "Tuning",                        128), DIAL(kHtLevel,              "HT Level",       "Level",         UNITY),                                                                   DIAL(kHtPan,      "HT Pan",   "Pan",           128),
    DIAL(kRsLevel,       "RS Level",       "Level",    UNITY),                    DIAL(kRsPan,                "RS Pan",         "Pan",                                                                               128),
    DIAL(kCpLevel,       "CP Level",       "Level",    UNITY),                    DIAL(kCpPan,                "CP Pan",         "Pan",                                                                               128),
    DIAL(kChLevel,       "CH Level",       "Level",    UNITY),                    DIAL(kChPan,                "CH Pan",         "Pan",                                                                               128),
    DIAL(kOhDecay,       "OH Decay",       "Decay",                         128), DIAL(kOhLevel,              "OH Level",       "Level",         UNITY),                                                                   DIAL(kOhPan,      "OH Pan",   "Pan",           128),
    DIAL(kCyTone,        "CY Tone",        "Tone",                          128), DIAL(kCyDecay,              "CY Decay",       "Decay",                                                                             128),
    DIAL(kCyLevel,       "CY Level",       "Level",    UNITY),                    DIAL(kCyPan,                "CY Pan",         "Pan",                                                                               128),
    DIAL(kCbLevel,       "CB Level",       "Level",    UNITY),                    DIAL(kCbPan,                "CB Pan",         "Pan",                                                                               128),
    DIAL(kAccent,        "Accent",         "Accent",                        128), DIAL(kVolume,               "Volume",         "Volume",        UNITY),
    LIST(kBdOut,         "BD Out",         "Out",                              1,                         0), LIST(kSdOut,      "SD Out",        "Out",                                                                                   1,         0), LIST(kLtOut, "LT Out","Out",  1, 0),
    LIST(kMtOut,         "MT Out",         "Out",                              1,                         0), LIST(kHtOut,      "HT Out",        "Out",                                                                                   1,         0), LIST(kRsOut, "RS Out","Out",  1, 0),
    LIST(kCpOut,         "CP Out",         "Out",                              1,                         0), LIST(kChOut,      "CH Out",        "Out",                                                                                   1,         0), LIST(kOhOut, "OH Out","Out",  1, 0),
    LIST(kCyOut,         "CY Out",         "Out",                              1,                         0), LIST(kCbOut,      "CB Out",        "Out",                                                                                   1,         0),
    LIST(kHeadroom,      "Headroom",       "Headroom",                         7, SYNTHLIB_HEADROOM_DEFAULT), LIST(kSampleSets, "Sample Sets",   "Sets",                                                                                  1,         1),
    PLAIN(kProgram,      "Program",        "Program",  eSynthLibUnitGeneric,                             0.0,            127.0,             0.0, SYNTHLIB_PARAM_PROGRAM | SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE),
    LIST(kSeqSync,       "Seq Sync",       "Sync",                             1,                         1), LIST(kSeqScale,   "Seq Scale",     "Scale",                                                                                 3,         0),
    PLAIN(kSeqShuffle,   "Seq Shuffle",    "Shuffle",  eSynthLibUnitPercent,                            50.0,             75.0,            50.0,                                                                       0),
    PLAIN(kSeqFlam,      "Seq Flam",       "Flam",     eSynthLibUnitMilliseconds,                        5.0,             50.0,            20.0,                                                                       0),
    PLAIN(kSeqAccent,    "Seq Accent",     "Accent",   eSynthLibUnitPercent,                             0.0,            100.0,           100.0,                                                                       0),
    RND(kRndDensity,     "Density",               50), RND(kRndVariation,         "Variation",                             30), RND(kRndAccents, "Accents",                                                                             30),
    RND(kRndSoft,        "Soft",                  25), RND(kRndRolls,             "Rolls",                                 15),
    PLAIN(kRndTargets,   "Random Targets", "Targets",  eSynthLibUnitGeneric,                             0.0,           4095.0,          4095.0, SYNTHLIB_PARAM_HIDDEN),
    MUTE(0,              "Bass Drum"),     MUTE(1,     "Snare Drum"),             MUTE(2,                     "Low Tom"),       MUTE(3,          "Mid Tom"),                                                               MUTE(4,           "Hi Tom"),
    MUTE(5,              "Rim Shot"),      MUTE(6,     "Hand Clap"),              MUTE(7,                     "Closed Hat"),    MUTE(8,          "Open Hat"),                                                              MUTE(9,           "Cymbal"),
    MUTE(10,             "Cowbell"),
    DIAL(kSdTune,        "SD Tune",        "Tune",                          128), DIAL(kRsTune,               "RS Tune",        "Tune",                                                                              128),
    DIAL(kCpTune,        "CP Tune",        "Tune",                          128), DIAL(kChTune,               "CH Tune",        "Tune",                                                                              128),
    DIAL(kOhTune,        "OH Tune",        "Tune",                          128), DIAL(kChDecay,              "CH Decay",       "Decay",                                                                             128),
    DIAL(kLtDecay,       "LT Decay",       "Decay",                         128), DIAL(kMtDecay,              "MT Decay",       "Decay",                                                                             128),
    DIAL(kHtDecay,       "HT Decay",       "Decay",                         128),
    LIST(kSdBoard,       "SD Board",       "Board",                            1,                         0),
    DIAL(kSdC58 + 0,     "SD C58",         "C58",                           128), DIAL(kSdC58 + 1,            "SD C59",         "C59",                                                                               128), DIAL(kSdC58 + 2,  "SD R196",  "R196",          128),
    DIAL(kSdC58 + 3,     "SD R197",        "R197",                          128), DIAL(kSdC58 + 4,            "SD C60",         "C60",                                                                               128), DIAL(kSdC58 + 5,  "SD C61",   "C61",           128),
    DIAL(kSdC58 + 6,     "SD R195",        "R195",                          128), DIAL(kSdC58 + 7,            "SD R198",        "R198",                                                                              128), DIAL(kSdC58 + 8,  "SD R191",  "R191",          128),
    DIAL(kSdC58 + 9,     "SD R200",        "R200",                          128),
    DIAL(kBdC41 + 0,     "BD C41",         "C41",                           128), DIAL(kBdC41 + 1,            "BD C42",         "C42",                                                                               128), DIAL(kBdC41 + 2,  "BD R167",  "R167",          128),
    DIAL(kBdC41 + 3,     "BD R166",        "R166",                          128), DIAL(kBdC41 + 4,            "LT C76",         "C76",                                                                               128), DIAL(kBdC41 + 5,  "LT C78",   "C78",           128),
    DIAL(kBdC41 + 6,     "LT R228",        "R228",                          128), DIAL(kBdC41 + 7,            "MT C90",         "C90",                                                                               128), DIAL(kBdC41 + 8,  "MT C92",   "C92",           128),
    DIAL(kBdC41 + 9,     "MT R257",        "R257",                          128), DIAL(kBdC41 + 10,           "HT C103",        "C103",                                                                              128), DIAL(kBdC41 + 11, "HT C105",  "C105",          128),
    DIAL(kBdC41 + 12,    "HT R284",        "R284",                          128), DIAL(kBdC41 + 13,           "RS C116",        "C116",                                                                              128), DIAL(kBdC41 + 14, "RS C115",  "C115",          128),
    DIAL(kBdC41 + 15,    "RS R316",        "R316",                          128), DIAL(kBdC41 + 16,           "RS R315",        "R315",                                                                              128), DIAL(kBdC41 + 17, "CB C6",    "C6",            128),
    DIAL(kBdC41 + 18,    "CB R44",         "R44",                           128), DIAL(kBdC41 + 19,           "CB C5",          "C5",                                                                                128), DIAL(kBdC41 + 20, "CB R45",   "R45",           128),
    DIAL(kCbTune,        "CB Tune",        "Tune",                          128),
    PLAIN(kCircuitReset, "Circuit Reset",  "Reset",    eSynthLibUnitGeneric,                             0.0,              1.0,             0.0, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE),
    DIAL(kBdGain,        "BD Gain",        "Gain",                          128), DIAL(kSdGain,               "SD Gain",        "Gain",                                                                              128),
    DIAL(kLtGain,        "LT Gain",        "Gain",                          128), DIAL(kMtGain,               "MT Gain",        "Gain",                                                                              128),
    DIAL(kHtGain,        "HT Gain",        "Gain",                          128), DIAL(kRsGain,               "RS Gain",        "Gain",                                                                              128),
    DIAL(kCpGain,        "CP Gain",        "Gain",                          128), DIAL(kChGain,               "CH Gain",        "Gain",                                                                              128),
    DIAL(kOhGain,        "OH Gain",        "Gain",                          128), DIAL(kCyGain,               "CY Gain",        "Gain",                                                                              128),
    DIAL(kCbGain,        "CB Gain",        "Gain",                          128),
    LIST(kAntiAlias,     "Anti-alias",     "AA",                               1,                         1),
    LIST(kTails,         "Tails",          "Tails",                            1,                         0),
    LIST(kLtConga,       "LT/Conga",       "Sound",                            1,                         0),
    LIST(kMtConga,       "MT/Conga",       "Sound",                            1,                         0),
    LIST(kHtConga,       "HT/Conga",       "Sound",                            1,                         0),
    LIST(kRsClaves,      "Rim/Claves",     "Sound",                            1,                         0),
    LIST(kCpMaracas,     "Clap/Maracas",   "Sound",                            1,                         0),
};

_Static_assert(kCbR45 == kBdC41 + eTcParts - 1, "the CIRCUIT dials follow eTcPart");
_Static_assert(kParamCount <= 128 + 64, "the table");
_Static_assert(kCbGain - kBdGain == X8_VOICES - 1, "a Gain per voice");

// ---- The extras and the parts - notes §10, §11 -------------------------------------------------------------------

typedef struct {
    int  id, voice;
    bool tune;   // else Decay
} tExtra;

static const tExtra         kExtras[]            = {
    {kSdTune,  1, true }, {kRsTune,  5, true }, {kCpTune,  6, true }, {kChTune,  7, true }, {kOhTune,  8, true},
    {kChDecay, 7, false}, {kLtDecay, 2, false}, {kMtDecay, 3, false}, {kHtDecay, 4, false}, {kCbTune, 10, true},
};

// notes §11: the service notes' values, farads and ohms; the snare's REV 2 board, then what REV 1 has in their place
static const double         kSdRev2[eTcSdParts]  = {0.056e-6, 0.027e-6, 680.0, 820e3, 0.0068e-6, 0.015e-6, 2.2e3, 1e6, 10e3, 0.0};
static const double         kSdRev1[eTcSdParts]  = {0.027e-6, 0.027e-6, 680.0, 820e3, 0.0068e-6, 0.0068e-6, 2.2e3, 1e6, 8.2e3, 47e3};
static const double         kBoard[eTcParts]     = {
    0.015e-6,   0.015e-6,      1e6,    6.8e3,                                              // BD C41 C42 R167 R166
    0.056e-6,   0.012e-6,    820e3, 0.027e-6, 0.012e-6, 820e3, 0.027e-6, 0.0056e-6, 820e3, // the toms' C, C, R
    0.0047e-6, 0.0047e-6,      1e6,    5.6e3,                                              // RS C116 C115 R316 R315
    0.022e-6,      150e3, 0.018e-6,    100e3,                                              // CB C6 R44 C5 R45
};
static const int8_t         kPartVoice[eTcParts] = {0, 0, 0, 0, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 5, 5, 10, 10, 10, 10};

static double dial_octaves(double n) {   // -1 at 0, 0 at 128, +1 at 255
    double v = n * 255.0;

    return (v < 128.0) ? (v - 128.0) / 128.0 : (v - 128.0) / 127.0;
}

static double sd_part(int i, double n, int board) {   // notes §11: R200, 0 on REV 2, moves by up to 47k either way
    double base = (board == 1) ? kSdRev1[i] : kSdRev2[i];

    return (i == eTcSdR200) ? fmax(0.0, base + 47e3 * dial_octaves(n)) : base * pow(4.0, dial_octaves(n));
}

static bool is_part(uint32_t id) {
    return (id >= kSdC58) && (id <= kCbR45);
}

static double part_value(uint32_t id, double n, int board) {   // what the dial puts in the circuit
    return (id < kBdC41) ? sd_part((int)(id - kSdC58), n, board) : kBoard[id - kBdC41] * pow(4.0, dial_octaves(n));
}

static const char * part_name(uint32_t id) {
    return gParams[id].shortTitle;
}

static void part_text(uint32_t id, double value, char * out, size_t len) {   // farads in uF, ohms in k and M
    if (part_name(id)[0] == 'C') {
        snprintf(out, len, "%.3g uF", value * 1e6);
    } else if (value >= 1e6) {
        snprintf(out, len, "%.3g M", value / 1e6);
    } else if (value >= 1e3) {
        snprintf(out, len, "%.3g k", value / 1e3);
    } else {
        snprintf(out, len, "%.3g ohm", value);
    }
}

typedef struct {   // a voice's parameters: its knobs as tr808c_knobs() takes them (-1 none), its mix
    int a, b, c, level, pan, out;
} tVoiceParams;

static const tVoiceParams kVoice[X8_VOICES] = {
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

#define METER_FRAMES    (4096)
#define TAIL_FRAMES     (256)

typedef struct {
    tX8Engine       engine;
    _Atomic double  values[kParamCount];
    bool            rateOk;
    tFxRamp         gain;           // notes §2
    tSlLevels       levels;         // notes §5: the main output
    tSynthLibLevels own[X8_VOICES]; // and each voice's
    float           meterBuf[2 * X8_VOICES][METER_FRAMES];
    tDsPlug         seq;            // notes §8
    tDrRand         rand;           // notes §9: the editor's
    atomic_int      recall;         // notes §7: a program change's slot + 1, 0 none
    atomic_int      presetSlot[2];  // 1-based, 0 none
    tX8Engine       tail;           // notes §15: the last kit's hits
    tSynthLibTails  tails;
    float           tailGain;       // its Volume and Headroom
    bool            tailTaken;      // by this program change
    float           tailBuf[2 + 2 * X8_VOICES][TAIL_FRAMES];
} tX8Synth;

static const uint8_t  kTrackKeys[X8_TRACKS] = X8_TRACK_KEYS;

tDsPlug * x8_seq(void * inst) {
    return &((tX8Synth *)inst)->seq;
}

tDrRand * x8_rand(void * inst) {
    return &((tX8Synth *)inst)->rand;
}

// ---- Presets - notes §7 ------------------------------------------------------------------------------------------

static uint32_t       gKitIds[kParamCount];
static const uint32_t kPatternIds[]         = {kSeqScale, kSeqShuffle, kSeqFlam, kSeqAccent};

static void pattern_clear(void * extra) {
    dseq_clear(extra);
}

static bool pattern_read(void * extra, const char * line) {
    return dseq_read_line(extra, line);
}

static void pattern_write(const void * extra, FILE * f) {
    dseq_write(extra, f);
}

static tSlpDesc       gLists[2]             = {
    {"808Alike", "Kit Presets.txt",     "Kit",     gParams, kParamCount, gKitIds,     0, NULL, 0,                  0, NULL,          NULL,         NULL         },
    {"808Alike", "Pattern Presets.txt", "Pattern", gParams, kParamCount, kPatternIds, 4, NULL, 0, sizeof(tDsPattern), pattern_clear, pattern_read, pattern_write},
};

static bool in_kit(uint32_t id) {   // the sound: not the routing, the sequencer's, the plug-in's own
    return (id <= kVolume) || ((id >= kSdTune) && (id <= kCbTune)) || ((id >= kBdGain) && (id <= kCbGain)) || ((id >= kLtConga) && (id <= kCpMaracas));
}

static tSynthLibParam gOpening[kParamCount];     // notes §14: gParams, opening on the first presets
static bool           gOpenKit;

__attribute__((constructor)) static void kit_ids(void) {
    uint32_t n = 0;

    for (uint32_t id = 0; id < kParamCount; id++) {
        if (in_kit(id)) {
            gKitIds[n++] = id;
        }
    }

    gLists[0].idCount = n;
    memcpy(gOpening, gParams, sizeof(gParams));   // notes §14: a new instance opens on each list's first preset
    gOpenKit          = slp_opening(&gLists[0], gOpening, NULL);
    slp_opening(&gLists[1], gOpening, NULL);
}

const tSlpDesc * x8_presets(int list) {
    return &gLists[(list == 1) ? 1 : 0];
}

int x8_preset_slot(void * inst, int list) {
    return atomic_load(&((tX8Synth *)inst)->presetSlot[list & 1]);
}

void x8_set_preset_slot(void * inst, int list, int slot) {
    atomic_store(&((tX8Synth *)inst)->presetSlot[list & 1], slot);
}

tSlLevels * x8_levels(void * inst) {
    return &((tX8Synth *)inst)->levels;
}

tSynthLibLevels * x8_own_levels(void * inst, int voice) {
    return &((tX8Synth *)inst)->own[voice];
}

static void levels_init(tX8Synth * s, double rate) {
    sllv_init(&s->levels, rate);

    for (int v = 0; v < X8_VOICES; v++) {
        synthlib_tap_init(&s->own[v].tap, rate);
    }
}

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

static float master_gain(tX8Synth * s) {
    return (float)level_gain(value(s, kVolume)) * synthlib_headroom_gain(list_value(s, kHeadroom));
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

    fx_ramp_at(&s->gain, master_gain(s));
    s->rateOk = true;
    synthlib_tails_init(&s->tails);
    levels_init(s, 48000.0);
    dsq_init(&s->seq, X8_TRACKS);
    drand_init(&s->rand, (uint32_t)(uintptr_t)s ^ (uint32_t)time(NULL));
    atomic_store(&s->presetSlot[0], 0);
    atomic_store(&s->presetSlot[1], 0);
    slp_join(&gLists[0]);
    slp_join(&gLists[1]);
    atomic_store(&s->presetSlot[0], gOpenKit ? 1 : 0);   // notes §14
    atomic_store(&s->presetSlot[1], slp_opening(&gLists[1], NULL, dsq_lock(&s->seq)) ? 1 : 0);
    dsq_unlock(&s->seq, true);
    return s;
}

static void x8_destroy(void * inst) {
    tX8Synth * s = (tX8Synth *)inst;

    slp_leave(&gLists[0]);
    slp_leave(&gLists[1]);
    dsq_free(&s->seq);
    x8_free(&s->engine);
    free(s);
}

static uint32_t x8_latency_samples(void * inst) {
    return x8_latency(&((tX8Synth *)inst)->engine);
}

static void x8_set_sample_rate(void * inst, double sampleRate) {   // not on the audio thread
    tX8Synth * s = (tX8Synth *)inst;

    s->tails.on = false;   // the tail plays the engine's sets, made afresh here
    s->rateOk   = x8_set_rate(&s->engine, sampleRate);
    synthlib_plugin_latency_changed(s);
    levels_init(s, sampleRate);
}

static void x8_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    long v = lroundf(velocity * 127.0f);

    (void)channel;

    if (dsq_key(&((tX8Synth *)inst)->seq, note, sampleOffset)) {   // notes §8: the sequencer's own keys
        return;
    }
    x8_note(&((tX8Synth *)inst)->engine, note, (uint8_t)((v < 1) ? 1 : ((v > 127) ? 127 : v)), sampleOffset);
}

static void x8_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    (void)inst;
    (void)channel;
    (void)note;
    (void)velocity;
    (void)sampleOffset;   // every voice runs its own course
}

static void x8_set_param(void * inst, uint32_t id, double normalized);

static bool tails(tX8Synth * s) {
    return list_value(s, kTails) == 1;
}

static void tail_take(tX8Synth * s) {   // notes §15: before the first value moves
    if (!x8_ringing(&s->engine)) {   // nothing to keep, and a tail already playing may go on
        synthlib_tails_none(&s->tails);
    } else if (synthlib_tails_ready(&s->tails)) {
        x8_hand_over(&s->engine, &s->tail);
        s->tailGain = master_gain(s);
        synthlib_tails_start(&s->tails);
    }
}

static void tail_render(tX8Synth * s, float ** out, uint32_t numOut, uint32_t frames) {   // after the master gain: it has its own
    float *  buf[2 + 2 * X8_VOICES];
    uint32_t channels = (numOut < 2u + 2u * X8_VOICES) ? numOut : 2u + 2u * X8_VOICES;

    for (int c = 0; c < 2 + 2 * X8_VOICES; c++) {   // a voice whose own output is off is in the mix, as it was
        buf[c] = (((uint32_t)c < channels) && (out[c] != NULL)) ? s->tailBuf[c] : NULL;
    }

    for (uint32_t at = 0; s->tails.on && (at < frames); at += TAIL_FRAMES) {
        uint32_t n = (frames - at < TAIL_FRAMES) ? frames - at : TAIL_FRAMES;
        float *  to[2 + 2 * X8_VOICES];

        x8_render(&s->tail, buf[0], buf[1], &buf[2], NULL, n);

        for (uint32_t c = 0; c < channels; c++) {
            to[c] = (out[c] != NULL) ? out[c] + at : NULL;

            for (uint32_t i = 0; (to[c] != NULL) && (i < n); i++) {
                buf[c][i] *= s->tailGain;
            }
        }

        if (!synthlib_tails_add(&s->tails, to, (const float *const *)buf, channels, n, s->engine.hostRate, HUGE_VAL) || !x8_ringing(&s->tail)) {
            x8_tail_end(&s->tail);
            s->tails.on = false;   // its last voice has finished
        }
    }
}

void x8_before_load(void * inst, const tSlpDesc * list) {
    tX8Synth * s = (tX8Synth *)inst;

    if (tails(s) && (list == &gLists[0])) {
        synthlib_tails_begin(&s->tails);
    }
}

static void recall_param(void * inst, uint32_t id, double normalized) {   // the first value that differs takes the tail
    tX8Synth * s = (tX8Synth *)inst;

    if (tails(s) && !s->tailTaken) {
        tail_take(s);
        s->tailTaken = true;
    }
    x8_set_param(inst, id, normalized);
}

static void recall_program(tX8Synth * s) {   // notes §7
    int    recall = atomic_load(&s->recall);
    double now[kParamCount];

    if ((recall <= 0) || (tails(s) && x8_ringing(&s->engine) && !synthlib_tails_ready(&s->tails))) {   // notes §15: the last tail fades first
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

static void circuit_block(tX8Synth * s) {   // notes §10, §11: the engine passes on only what changed
    double part[X8_VOICES][X8_PARTS];
    int    board = list_value(s, kSdBoard);

    for (uint32_t e = 0; e < sizeof(kExtras) / sizeof(kExtras[0]); e++) {
        double x = dial_octaves(value(s, kExtras[e].id));

        if (kExtras[e].tune) {
            x8_tune(&s->engine, kExtras[e].voice, pow(2.0, x));
        } else {
            x8_decay(&s->engine, kExtras[e].voice, pow(4.0, x));
        }
    }

    for (int i = 0; i < eTcSdParts; i++) {
        part[1][i] = part_value((uint32_t)(kSdC58 + i), value(s, kSdC58 + i), board);
    }

    for (int i = 0, at = 0; i < eTcParts; i++) {
        int v = kPartVoice[i];

        at          = ((i > 0) && (kPartVoice[i - 1] == v)) ? at + 1 : 0;
        part[v][at] = pow(4.0, dial_octaves(value(s, kBdC41 + i)));   // a ratio over the board's
    }

    for (int v = 0; v < X8_VOICES; v++) {
        if (x8_part_count(v) > 0) {
            x8_parts(&s->engine, v, part[v]);
        }
    }
}

static uint8_t track_key(tX8Synth * s, int track) {       // notes §16
    static const uint8_t kOther[] = {64, 63, 62, 75, 70}; // LT to CP's: the congas, claves and maracas

    if ((track >= 2) && (track <= 6) && (value(s, kLtConga + (uint32_t)(track - 2)) >= 0.5)) {
        return kOther[track - 2];
    }
    return kTrackKeys[track];
}

static void sequencer_block(tX8Synth * s, const tSynthLibTransport * tr, uint32_t frames) {   // notes §8
    tDsEvent ev[DSEQ_EVENTS];
    uint16_t mutes = 0, solos = 0;
    tDsKnobs k = {
        list_value(s, kSeqScale), 50.0 + 25.0 * value(s, kSeqShuffle), 5.0 + 45.0 * value(s, kSeqFlam), value(s, kSeqAccent), 0
    };

    for (int i = 0; i < X8_TRACKS; i++) {
        mutes |= (uint16_t)((value(s, kMute0 + i) >= 0.5) << i);
        solos |= (uint16_t)((value(s, kSolo0 + i) >= 0.5) << i);
    }

    k.silent = dseq_silent(mutes, solos);
    int      n = dsq_block(&s->seq, tr, list_value(s, kSeqSync) == 1, &k, frames, s->engine.hostRate, ev, DSEQ_EVENTS);

    for (int i = 0; i < n; i++) {
        x8_note(&s->engine, track_key(s, ev[i].track), ev[i].velocity, ev[i].offset);
    }
}

static void x8_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut, uint32_t frames,
                       const tSynthLibTransport * transport) {
    tX8Synth * s                  = (tX8Synth *)inst;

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
    float *    own[2 * X8_VOICES] = {NULL}; // notes §3: each voice's own pair, after Main

    if (synthlib_tails_wanted(&s->tails)) {   // notes §15
        tail_take(s);
    }

    for (int v = 0; v < X8_VOICES; v++) {
        const tVoiceParams * p = &kVoice[v];

        x8_knobs(&s->engine, v, value(s, p->a), value(s, p->b), value(s, p->c));
        x8_gain(&s->engine, v, (int)lround(value(s, kBdGain + v) * 255.0));   // notes §13
        x8_mix(&s->engine, v, level_gain(value(s, p->level)), value(s, p->pan), list_value(s, p->out) == 1);
        own[2 * v]     = (3u + 2u * (uint32_t)v < numOut) ? out[2 + 2 * v] : NULL;
        own[2 * v + 1] = (3u + 2u * (uint32_t)v < numOut) ? out[3 + 2 * v] : NULL;
    }

    x8_accent(&s->engine, value(s, kAccent));
    x8_sample_sets(&s->engine, list_value(s, kSampleSets) == 1);
    x8_antialias(&s->engine, list_value(s, kAntiAlias) == 1);
    recall_program(s);
    circuit_block(s);
    sequencer_block(s, transport, frames);
    float * meter[2 * X8_VOICES];      // notes §5

    for (int c = 0; c < 2 * X8_VOICES; c++) {
        meter[c] = s->meterBuf[c];
    }

    x8_render(&s->engine, out[0], out[1], own, (frames <= METER_FRAMES) ? meter : NULL, frames);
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
    sllv_write(&s->levels, out[0], out[1], frames);   // notes §5: what leaves by the main output

    for (int v = 0; (v < X8_VOICES) && (frames <= METER_FRAMES); v++) {   // and what each voice sends, to its own or the mix
        for (uint32_t i = 0; (gain != 1.0f) && (i < frames); i++) {
            meter[2 * v][i]     *= gain;
            meter[2 * v + 1][i] *= gain;
        }

        synthlib_tap_write(&s->own[v].tap, meter[2 * v], meter[2 * v + 1], frames);
    }
}

static void x8_set_param(void * inst, uint32_t id, double normalized) {
    tX8Synth * s = (tX8Synth *)inst;

    if ((id == kProgram) && (normalized != atomic_load(&s->values[kProgram]))) {   // notes §7: a change, not a re-send
        atomic_store(&s->recall, (int)lround(normalized * 127.0) + 1);
    }

    if (id < kParamCount) {
        atomic_store(&s->values[id], normalized);
    }
}

static size_t x8_get_state(void * inst, void * out, size_t len) {   // notes §8: the pattern; the wrapper saves the parameters
    return dsq_get_state(&((tX8Synth *)inst)->seq, out, len);
}

static void x8_set_state(void * inst, const void * data, size_t len) {
    tX8Synth * s = (tX8Synth *)inst;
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

static double x8_get_param(void * inst, uint32_t id) {
    return (id < kParamCount) ? atomic_load(&((tX8Synth *)inst)->values[id]) : 0.0;
}

static void x8_param_points(void * inst, uint32_t id, const tSynthLibParamPoint * points, uint32_t count) {   // the last
    if (count > 0u) {
        x8_set_param(inst, id, points[count - 1].value);
    }
}

bool x8_part_text(uint32_t id, double n, bool rev1, char * out, size_t len) {   // notes §11
    if (!is_part(id)) {
        return false;
    }
    part_text(id, part_value(id, n, rev1 ? 1 : 0), out, len);
    return true;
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

    if ((id >= kBdGain) && (id <= kCbGain)) {   // notes §13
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

    if (is_part(id)) {   // notes §11: REV 2's values; the panel shows the board chosen
        part_text(id, part_value(id, n, 0), out, len);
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

static bool x8_param_text(const tSynthLibPluginDesc * desc, void * inst, uint32_t id, double n, char * out, size_t len) {
    static const char *const kHeadroomText[] = {"-30 DB", "-24 DB", "-18 DB", "-12 DB", "-9 DB", "-6 DB", "-3 DB", "0 DB"};

    (void)desc;
    (void)inst;

    if (x8_dial_text(id, n, out, len)) {
        return true;
    }

    if ((id >= kBdOut) && (id <= kCbOut)) {
        snprintf(out, len, "%s", (n >= 0.5) ? "Own" : "Main");
        return true;
    }

    if ((id == kSampleSets) || (id == kAntiAlias) || (id == kTails) || (id == kSeqSync) || ((id >= kMute0) && (id < kSolo0 + X8_TRACKS))) {
        snprintf(out, len, "%s", (n >= 0.5) ? "On" : "Off");
        return true;
    }

    if ((id >= kLtConga) && (id <= kCpMaracas)) {
        static const char *const kSounds[5][2] = {{"Tom", "Conga"}, {"Tom", "Conga"}, {"Tom", "Conga"}, {"Rim Shot", "Claves"}, {"Clap", "Maracas"}};

        snprintf(out, len, "%s", kSounds[id - kLtConga][(n >= 0.5) ? 1 : 0]);
        return true;
    }

    if (id == kSeqScale) {
        static const char *const kScaleText[] = {"1/16", "1/32", "1/8T", "1/16T"};

        snprintf(out, len, "%s", kScaleText[lround(n * 3.0) & 3]);
        return true;
    }

    if (id == kSdBoard) {
        snprintf(out, len, "%s", (n >= 0.5) ? "Rev 1" : "Rev 2");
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
    .url                = "https://github.com/chrispurusha/AllAlike",
    .email              = "",
    .version            = X8_VERSION_STRING,
    .isInstrument       = true,
    .wantsMidiIn        = true,   // without it Live refuses an instrument: "no valid event input bus"
    .wantsTransport     = true,   // notes §8: the sequencer follows the host
    .wantsBypass        = true,
    .vst3SubCategory    = "Instrument|Drum",
    .inputs             = NULL,
    .numInputs          =                                          0,
    .outputs            = gOutputs,
    .numOutputs         =                              1 + X8_VOICES,
    .vst3ProcessorUid   = gProcessorUid,
    .vst3ControllerUid  = gControllerUid,
    .auType             = 'aumu',
    .auSubType          = 'A808',
    .auManufacturer     = 'CPur',
    .auVersion          = X8_AU_VERSION,
    .auBundleId         = "com.chrispurusha.allalike.808alike.au",
    .params             = gOpening,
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
        .getState       = x8_get_state,
        .setState       = x8_set_state,
#ifndef SYNTHLIB_NO_EDITOR   // the MPC
        .createView     = x8_editor_create_view,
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

SYNTHLIB_PLUGIN_REGISTER(plugin_variants, "x808alike")
