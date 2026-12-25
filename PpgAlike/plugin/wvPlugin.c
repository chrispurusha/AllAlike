/*
 * PpgAlike - the plug-in: parameters, notes, the ROM and SynthLib's descriptor.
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
// Notes: Docs/code-notes/wvPlugin.md - "// notes §k" refers there.

#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "prefs.h"
#include "synthlibHeadroom.h"
#include "synthlibKeyRing.h"
#include "synthlibPlugin.h"
#include "synthlibPluginFiles.h"
#include "synthlibSwapFade.h"
#include "wvPlugin.h"
#include "wvFactory.h"
#include "wvBanks.h"

#define PRODUCT       "PpgAlike"
#define QUEUE         (256)
#define CHUNK         (256)
#define TAIL_FADE     (0.005)   // seconds
#define TAIL_FLOOR    (1.0e-5f) // -100 dB
#define TAIL_QUIET    (3.0)     // seconds under it
#define MOST_FADE     (1024)
#define TAIL_WAIT     (100)     // milliseconds
#define OPEN_STEP     (500.0)   // hertz a step of kOpen
#define RES_STEP      (100.0)   // ohms a step of kResTrim

#define GEN           eSynthLibUnitGeneric
#define KNOB(id, title, at)         {id, title, title, GEN, 0.0, 127.0, (at) / 127.0, 127, SYNTHLIB_MIDI_NONE, 0}
#define LIST(id, title, top, at)    {id, title, title, eSynthLibUnitIndexed, 0.0, top, (at) / (double)(top), top, SYNTHLIB_MIDI_NONE, SYNTHLIB_PARAM_LIST}
#define SEMI(n)                     {kSemi1 + (n) - 1, "Voice " # n " Semitones", "Semi " # n, GEN, -24.0, 36.0, 24.0 / 60.0, 60, SYNTHLIB_MIDI_NONE, 0}

static const tSynthLibParam gParams[kParamCount] = {
    KNOB(eWvLfoDelay,   "LFO Delay",                      0),
    KNOB(eWvLfoShape,   "LFO Shape",                      0),
    KNOB(eWvLfoRate,    "LFO Rate",                      60),
    KNOB(eWvEnv3Attack, "Env 3 Attack",                   0),
    KNOB(eWvEnv3Decay,  "Env 3 Decay",                   60),
    KNOB(eWvEnv3Amount, "Env 3 Amount",                  64),
    KNOB(eWvModWheel,   "Mod",                            0),
    KNOB(eWvAttack1,    "Env 1 Attack",                   0),
    KNOB(eWvDecay1,     "Env 1 Decay",                   80),
    KNOB(eWvSustain1,   "Env 1 Sustain",                 40),
    KNOB(eWvRelease1,   "Env 1 Release",                 50),
    KNOB(eWvAttack2,    "Env 2 Attack",                   0),
    KNOB(eWvDecay2,     "Env 2 Decay",                   80),
    KNOB(eWvSustain2,   "Env 2 Sustain",                100),
    KNOB(eWvRelease2,   "Env 2 Release",                 50),
    KNOB(eWvCutoff,     "Cutoff",                        70),
    KNOB(eWvEmphasis,   "Emphasis",                      20),
    KNOB(eWvEnv1Vcf,    "Env 1 to Filter",               50),
    KNOB(eWvEnv2Loud,   "Env 2 to Loudness",            127),
    KNOB(eWvEnv1Waves,  "Env 1 to Waves",                60),
    KNOB(eWvWavesOsc,   "Waves Osc",                     10),
    KNOB(eWvWavesSub,   "Waves Sub",                      0),
    LIST(eWvUw,         "Upper Waves",                     1,                         0),
    LIST(eWvSw,         "Sub Waves Mode",                  3,                         0),
    LIST(eWvKw,         "Key to Waves",                    7,                         0),
    LIST(eWvKf,         "Key to Filter",                   7,                         2),
    LIST(eWvKl,         "Key to Loudness",                 7,                         4),
    LIST(eWvMw,         "LFO to Waves",                    1,                         0),
    LIST(eWvMf,         "LFO to Filter",                   1,                         0),
    LIST(eWvMl,         "LFO to Loudness",                 1,                         0),
    LIST(eWvTw,         "Touch to Waves",                  1,                         0),
    LIST(eWvTf,         "Touch to Filter",                 1,                         0),
    LIST(eWvTl,         "Touch to Loudness",               1,                         0),
    LIST(eWvTm,         "Touch to Mod",                    1,                         0),
    LIST(eWvVf,         "Velocity to Filter",              1,                         0),
    LIST(eWvVl,         "Velocity to Loudness",            1,                         0),
    LIST(eWvBd,         "Bender To",                       7,                         1),
    LIST(eWvBi,         "Bend Interval",                   3,                         0),
    LIST(eWvDetune,     "Detune",                          7,                         2),
    LIST(eWvMo,         "LFO to Pitch",                    1,                         0),
    LIST(eWvMs,         "LFO to Sub Pitch",                1,                         0),
    LIST(eWvEo,         "Env 3 to Pitch",                  1,                         0),
    LIST(eWvEs,         "Env 3 to Sub Pitch",              1,                         0),
    LIST(kTable,        "Wavetable",                      29,                         0),
    LIST(kKeyb,         "Keyboard",                        3,                         0),
    SEMI(1),            SEMI(2),                SEMI(3),     SEMI(4),                    SEMI(5), SEMI(6), SEMI(7),          SEMI(8),
    KNOB(kVolume,       "Volume",                       100),
    {kTune,             "Master Tune",          "Tune",      GEN,                            0.0,    80.0,              0.5,      80,SYNTHLIB_MIDI_NONE,                                                                              0},
    LIST(kHeadroom,     "Headroom",                        7,SYNTHLIB_HEADROOM_DEFAULT),
    LIST(kBleed,        "Idle Bleed",                      1,                         0),
    {kOpen,             "Filter Open",          "Open",      GEN,                         4000.0, 30000.0,      32.0 / 52.0,      52,SYNTHLIB_MIDI_NONE,                                                                              0},
    {kResTrim,          "Resonance Trim",       "Trim",      GEN,                            0.0, 10000.0,             0.47,     100,SYNTHLIB_MIDI_NONE,                                                                              0},
    {kPitchBend,        "Pitch Bend",           "Bend",      GEN,                            0.0,     1.0, 8192.0 / 16383.0,   16383,SYNTHLIB_MIDI_PITCH_BEND,  SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kPressure,         "Pressure",             "Touch",     GEN,                            0.0,   127.0,              0.0,     127,SYNTHLIB_MIDI_AFTERTOUCH,  SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kPedal,            "Sustain Pedal",        "Pedal",     eSynthLibUnitIndexed,           0.0,     1.0,              0.0,       1,SYNTHLIB_MIDI_SUSTAIN,     SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kProgram,          "Program",              "Prog",      GEN,                            0.0,   127.0,              0.0,     127,SYNTHLIB_MIDI_NONE,        SYNTHLIB_PARAM_PROGRAM | SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE},
    LIST(kAntiAlias,    "Anti-alias",                      1,                         1),
    LIST(kSmoothScan,   "Smooth Scan",                     1,                         0),
    LIST(kBank,         "Bank",                 WV_BANKS - 1,                         0),
    LIST(kTails,        "Tails",                           1,                         1),
};

typedef struct {
    uint32_t offset;
    uint8_t  note, velocity;
} tEvent;

typedef struct {
    tWvEngine         engines[2];
    tWvEngine *       engine;                 // the one played
    tWvEngine *       tail;                   // the last preset's, its notes let go. notes §4
    bool              tailOn, tailTaken;
    _Atomic bool      tailWanted;             // a load on the main thread waits for the audio thread to take it
    float             drop[MOST_FADE];        // the end of a tail another replaced
    int               dropAt, dropCount;
    int               tailQuiet;              // samples under TAIL_FLOOR
    tSynthLibSwapFade fade;                   // Tails off
    _Atomic double    values[kParamCount];
    const tWvRom *    rom;                    // the one the engine has
    tEvent            events[QUEUE];          // the audio thread's, this block's
    int               eventCount;
    _Atomic int       recall, slot, slotBank; // a preset asked for by a program change, 1-based; the one shown and its bank
    tSlLevels         levels;
    tSynthLibKeyRing  panelKeys;              // notes §5
    double            rate;
    float             gain;
} tWv;

// ---- The ROM - notes §2 ----------------------------------------------------------------------------------------

static pthread_mutex_t gRomLock = PTHREAD_MUTEX_INITIALIZER;
static _Atomic(tWvRom *) gRom = NULL;       // never freed once an audio thread may have it: one a choice, 64 KB
static bool            gRomTried;
static char            gRomPath[1024];

static bool take_rom(const char * path, const char ** why) {   // locked
    tWvRom * rom = wv_rom_load(path, why);

    if (rom == NULL) {
        return false;
    }
    snprintf(gRomPath, sizeof(gRomPath), "%s", path);
    atomic_store(&gRom, rom);
    return true;
}

static void open_saved_rom(void) {   // the first instance looks for the one chosen before
    const char * why;

    pthread_mutex_lock(&gRomLock);

    if (!gRomTried) {
        const char * path = getenv("PPGALIKE_ROM");   // the tools', which leave the preferences alone

        gRomTried = true;
#ifndef SYNTHLIB_NO_EDITOR
        path      = (path != NULL) ? path : prefs_get_string_from(PRODUCT, "rom", "");
#else // the MPC: put on its drive, in the folder the other plug-ins' banks go in. notes §2
        char         onDrive[1024];

        if ((path == NULL) && (  synthlib_plugin_user_file((const void *)take_rom, 4, "AllAlike Presets", "PpgAlike.bin", onDrive, sizeof(onDrive))
                              || synthlib_plugin_user_file((const void *)take_rom, 4, "AllAlike Presets", "PpgAlike.rom", onDrive, sizeof(onDrive)))) {
            path = onDrive;
        }
        path      = (path != NULL) ? path : "";
#endif

        if (path[0] != '\0') {
            (void)take_rom(path, &why);
        }
    }
    pthread_mutex_unlock(&gRomLock);
}

bool wv_choose_rom(const char * path, const char ** why) {
    pthread_mutex_lock(&gRomLock);
    bool ok = take_rom(path, why);

    pthread_mutex_unlock(&gRomLock);

#ifndef SYNTHLIB_NO_EDITOR
    if (ok) {
        prefs_set_string_in(PRODUCT, "rom", path);
    }
#endif
    return ok;
}

bool wv_has_rom(void) {
    return atomic_load(&gRom) != NULL;
}

const char * wv_rom_path(void) {
    return gRomPath;
}

// ---- Values as they read - notes §3 ----------------------------------------------------------------------------

const char *const        wvOffOn[2]     = {"Off", "On"};
static const char *const kSwNames[]     = {"Offset", "Own", "Env 3", "Sub Off"};
static const char *const kKeyNames[]    = {"0", "1", "2", "3", "4", "5", "6", "7"};
static const char *const kKlNames[]     = {"Low 4", "Low 3", "Low 2", "Low 1", "Even", "High 1", "High 2", "High 3"};
static const char *const kBdNames[]     = {"Off", "Pitch", "Filter", "Waves", "Sub", "Pit+Filt", "Pit+Wave", "Filt+Wave"};
static const char *const kBiNames[]     = {"Second", "Third", "Fifth", "Octave"};
static const char *const kDetuneNames[] = {"Off", "3 ct", "6 ct", "12 ct", "25 ct", "7 st", "12 st", "24 st"};
static const char *const kKeybNames[]   = {"Poly 8", "Poly 4x2", "Poly 2x4", "Mono x8"};
static const char *const kHeadNames[]   = {"-30 DB", "-24 DB", "-18 DB", "-12 DB", "-9 DB", "-6 DB", "-3 DB", "0 DB"};
static const char *const kTableNames[]  = {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21", "22", "23", "24", "25", "26", "27", "28 Ramps", "29 Pulses"};

int wv_param_steps(uint32_t id) {
    return (id < kParamCount) ? gParams[id].stepCount : 1;
}

const char * const * wv_names(uint32_t id) {
    switch (id) {
        case eWvSw:     return kSwNames;

        case eWvKw:
        case eWvKf:     return kKeyNames;

        case eWvKl:     return kKlNames;

        case eWvBd:     return kBdNames;

        case eWvBi:     return kBiNames;

        case eWvDetune: return kDetuneNames;

        case kTable:    return kTableNames;

        case kKeyb:     return kKeybNames;

        case kBank:     return wv_bank_names(NULL);

        case kHeadroom: return kHeadNames;

        default:        return ((id < kParamCount) && (gParams[id].flags & SYNTHLIB_PARAM_LIST)) ? wvOffOn : NULL;
    }
}

static void seconds_text(double s, char * out, size_t len) {
    if (s < 0.9995) {
        snprintf(out, len, "%.0f ms", s * 1000.0);
    } else {
        snprintf(out, len, "%.1f s", s);
    }
}

void wv_cutoff_text(int value, double open, char * out, size_t len) {
    double hz = wv_cutoff_hz((float)(255 - 2 * value), (float)(4000.0 + lround(open * gParams[kOpen].stepCount) * OPEN_STEP));

    snprintf(out, len, (hz < 1000.0) ? "%.0f Hz" : "%.1f kHz", (hz < 1000.0) ? hz : hz / 1000.0);
}

bool wv_text(uint32_t id, int value, char * out, size_t len) {
    static const char *const kShapes[4] = {"Triangle", "Saw", "Ramp Dn", "Square"};
    const tWvRom *           rom        = atomic_load(&gRom);
    const char *const *      names      = wv_names(id);

    if (names != NULL) {
        snprintf(out, len, "%s", names[value]);
        return true;
    }

    switch (id) {
        case eWvLfoShape:
            snprintf(out, len, "%s", kShapes[(value >> 5) & 3]);
            return true;

        case eWvLfoRate:
            snprintf(out, len, "%.2f Hz", (value + 1) * WV_TICK_HZ / 8.0 / 256.0);
            return true;

        case eWvLfoDelay:
            seconds_text(ceil(255.0 / (((128 - value) >> 3) + 1)) * 8.0 / WV_TICK_HZ, out, len);
            return true;

        case eWvEnv3Attack:
        case eWvEnv3Decay:

            if (rom == NULL) {
                return false;
            }

            if ((id == eWvEnv3Decay) && (value >= 120)) {
                snprintf(out, len, "Hold");
                return true;
            }
            seconds_text(wv_control_seconds(rom, 2, value), out, len);
            return true;

        case eWvEnv3Amount:
            snprintf(out, len, "%+d", value - 64);
            return true;

        case eWvAttack1:
        case eWvAttack2:
        case eWvDecay1:
        case eWvDecay2:
        case eWvRelease1:
        case eWvRelease2:

            if (rom == NULL) {
                return false;
            }
            seconds_text(wv_control_seconds(rom, ((id == eWvAttack1) || (id == eWvAttack2)) ? 0 : 1, value), out, len);
            return true;

        case eWvSustain1:
        case eWvSustain2:
        case kVolume:
            snprintf(out, len, "%.0f%%", value * 100.0 / 127.0);
            return true;

        case kTune:
            snprintf(out, len, "%+.0f ct", (value - 40) * 1.25 * 100.0 / 32.0);
            return true;

        case kOpen:
            snprintf(out, len, "%.1f kHz", (4000.0 + value * OPEN_STEP) / 1000.0);
            return true;

        case kResTrim:
            snprintf(out, len, "%.0f ohm", value * RES_STEP);
            return true;

        default:

            if ((id >= kSemi1) && (id <= kSemi8)) {
                snprintf(out, len, "%+d st", value - 24);
                return true;
            }
            return false;
    }
}

static bool param_text(const tSynthLibPluginDesc * desc, void * inst, uint32_t id, double n, char * out, size_t len) {
    (void)desc;

    if (id >= kParamCount) {
        return false;
    }
    int value = (int)lround(n * gParams[id].stepCount);

    if ((id == eWvCutoff) && (inst != NULL)) {
        wv_cutoff_text(value, atomic_load(&((tWv *)inst)->values[kOpen]), out, len);
        return true;
    }

    if (!wv_text(id, value, out, len)) {
        snprintf(out, len, "%d", value);
    }
    return true;
}

// ---- Presets ---------------------------------------------------------------------------------------------------

#define SOUND_IDS    (kSemi8 + 1)
static uint32_t       gSoundIds[SOUND_IDS];   // every setting, the table, the keyboard and its semitones
#define LIST_OF(file, factory, count)    {PRODUCT, file, "Preset", gParams, kParamCount, gSoundIds, SOUND_IDS, factory, count, 0, NULL, NULL, NULL}
static tSlpDesc       gLists[WV_BANKS]     = {LIST_OF("Starter Presets.txt", kWvFactory, sizeof(kWvFactory) / sizeof(kWvFactory[0]))};
static const char *   gBankNames[WV_BANKS] = {"Starter"};
static int            gBanks               = 1;
static pthread_once_t gBanksRead           = PTHREAD_ONCE_INIT;
static tSynthLibParam gOpening[kParamCount];

__attribute__((constructor)) static void opening(void) {
    for (uint32_t i = 0; i < SOUND_IDS; i++) {
        gSoundIds[i] = i;
    }

    memcpy(gOpening, gParams, sizeof(gParams));
    slp_opening(&gLists[0], gOpening, NULL);
}

static void read_banks(void) {   // notes, "Banks"
    static tWvFileBank * found[WV_BANKS];
    int                  count = wv_banks_read(PRODUCT, found, WV_BANKS - gBanks - 1);

    for (int i = 0; i < count; i++) {
        gLists[gBanks]       = (tSlpDesc)LIST_OF(found[i]->file, found[i]->preset, found[i]->count);
        gBankNames[gBanks++] = found[i]->name;
    }

    gLists[gBanks]       = (tSlpDesc)LIST_OF("User Presets.txt", NULL, 0);   // last: empty, it leaves no gap in the letters
    gBankNames[gBanks++] = "User";

    for (int i = gBanks; i < WV_BANKS; i++) {
        gBankNames[i] = "-";
    }
}

const char * const * wv_bank_names(int * count) {
    pthread_once(&gBanksRead, read_banks);

    if (count != NULL) {
        *count = gBanks;
    }
    return gBankNames;
}

static int bank_now(tWv * s) {   // a project may come from a machine with more of them
    int bank = (int)lround(atomic_load(&s->values[kBank]) * (WV_BANKS - 1));

    return (bank < gBanks) ? bank : 0;
}

const tSlpDesc * wv_bank_at(int index) {
    return &gLists[index];
}

int wv_bank_index(const tSlpDesc * bank) {
    return (int)(bank - gLists);
}

const tSlpDesc * wv_bank(void * inst) {
    return &gLists[bank_now((tWv *)inst)];
}

int wv_preset_slot(void * inst, const tSlpDesc * bank) {
    tWv * s = (tWv *)inst;

    return (bank == &gLists[atomic_load(&s->slotBank)]) ? atomic_load(&s->slot) : 0;
}

void wv_set_preset_slot(void * inst, const tSlpDesc * bank, int slot) {
    tWv * s = (tWv *)inst;

    atomic_store(&s->slotBank, wv_bank_index(bank));
    atomic_store(&s->values[kBank], (double)wv_bank_index(bank) / (WV_BANKS - 1));
    atomic_store(&s->slot, slot);
}

tSlLevels * wv_levels(void * inst) {
    return &((tWv *)inst)->levels;
}

// ---- The instance ----------------------------------------------------------------------------------------------

static int value_of(tWv * s, uint32_t id) {
    return (int)lround(atomic_load(&s->values[id]) * gParams[id].stepCount);
}

static void * create(const tSynthLibPluginDesc * desc) {
    tWv * s = calloc(1, sizeof(tWv));

    if (s == NULL) {
        return NULL;
    }

    for (int i = 0; i < kParamCount; i++) {
        atomic_store(&s->values[i], desc->params[i].defaultNormalized);
    }

    s->rate   = 48000.0;
    s->engine = &s->engines[0];
    s->tail   = &s->engines[1];
    synthlib_swap_fade_init(&s->fade);
    wv_engine_init(s->engine, s->rate);
    sllv_init(&s->levels, s->rate);

    (void)wv_bank_names(NULL);   // read first

    for (int i = 0; i < gBanks; i++) {
        slp_join(&gLists[i]);
    }

    atomic_store(&s->slot, 1);
    open_saved_rom();
    return s;
}

static void destroy(void * inst) {
    for (int i = 0; i < gBanks; i++) {
        slp_leave(&gLists[i]);
    }

    free(inst);
}

static void set_sample_rate(void * inst, double rate) {
    tWv * s = (tWv *)inst;

    s->rate      = rate;
    s->rom       = NULL; // the next block gives it back
    s->tailOn    = false;
    s->dropCount = 0;
    wv_engine_init(s->engine, rate);
    sllv_init(&s->levels, rate);
    synthlib_plugin_latency_changed(s);
}

static uint32_t latency(void * inst) {
    return wv_engine_latency(((tWv *)inst)->engine);
}

static void reset(void * inst) {
    ((tWv *)inst)->eventCount = 0;
    wv_engine_all_off(((tWv *)inst)->engine);
}

static void queue(tWv * s, uint8_t note, uint8_t velocity, uint32_t offset) {   // kept in the order of their times
    if (note > 127) {
        return;
    }

    if (s->eventCount >= QUEUE) {
        wv_engine_note(s->engine, note, velocity);
        return;
    }
    int at = s->eventCount++;

    for ( ; (at > 0) && (s->events[at - 1].offset > offset); at--) {
        s->events[at] = s->events[at - 1];
    }

    s->events[at] = (tEvent){
        offset, note, velocity
    };
}

static void note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t offset) {
    long v = lroundf(velocity * 127.0f);

    (void)channel;
    queue((tWv *)inst, note, (uint8_t)((v < 1) ? 1 : (v > 127) ? 127 : v), offset);
    sllv_note(&((tWv *)inst)->levels, note, true);
}

static void note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t offset) {
    (void)channel;
    (void)velocity;
    queue((tWv *)inst, note, 0, offset);
    sllv_note(&((tWv *)inst)->levels, note, false);
}

void wv_play_key(void * inst, int note, double velocity) {
    synthlib_key_ring_put(&((tWv *)inst)->panelKeys, note, velocity);
}

static void take_panel_keys(tWv * s) {   // at the block's start. notes §5
    uint8_t note;
    float   velocity;

    while (synthlib_key_ring_take(&s->panelKeys, &note, &velocity)) {
        if (velocity > 0.0f) {
            note_on(s, 0, note, velocity, 0);
        } else {
            note_off(s, 0, note, 0.0f, 0);
        }
    }
}

// ---- A change of preset - notes §4 -----------------------------------------------------------------------------

static bool tails(tWv * s) {
    return value_of(s, kTails) != 0;
}

static void tail_drop(tWv * s) {   // its next few milliseconds, fading, kept to be played under what follows
    if (!s->tailOn) {
        return;
    }
    float next[MOST_FADE];
    int   count = (int)(TAIL_FADE * s->rate), left = s->dropCount - s->dropAt;

    count        = (count > MOST_FADE) ? MOST_FADE : count;
    wv_engine_render(s->tail, next, (uint32_t)count);

    for (int i = 0; i < count; i++) {
        s->drop[i] = next[i] * (1.0f - (float)(i + 1) / (float)count) + ((i < left) ? s->drop[s->dropAt + i] : 0.0f);
    }

    s->dropAt    = 0;
    s->dropCount = count;
    s->tailOn    = false;
}

static void tail_take(tWv * s) {
    tWvEngine * old = s->engine;

    if (s->rom == NULL) {
        return;
    }
    tail_drop(s);
    s->engine    = s->tail;
    s->tail      = old;
    wv_engine_hand_over(s->engine, old);
    s->tailOn    = true;
    s->tailQuiet = 0;
}

static void tail_render(tWv * s, float * out, uint32_t frames) {
    float part[CHUNK];

    for (uint32_t at = 0; s->tailOn && (at < frames); at += CHUNK) {
        uint32_t count = (frames - at < CHUNK) ? frames - at : CHUNK;

        wv_engine_render(s->tail, part, count);

        for (uint32_t i = 0; i < count; i++) {
            out[at + i] += part[i];
            s->tailQuiet = (fabsf(part[i]) < TAIL_FLOOR) ? s->tailQuiet + 1 : 0;
        }
    }

    for (uint32_t i = 0; (i < frames) && (s->dropAt < s->dropCount); i++) {
        out[i] += s->drop[s->dropAt++];
    }

    if (s->tailOn && (wv_engine_done(s->tail) || (s->tailQuiet > TAIL_QUIET * s->rate))) {   // what is left, if Idle Bleed leaves something, fades from the next block
        tail_drop(s);
    }
}

void wv_before_load(void * inst, const tSlpDesc * list) {
    (void)list;
    const struct timespec tick = {0, 1000000};
    tWv *                 s    = (tWv *)inst;

    if (!tails(s)) {
        synthlib_swap_fade_begin(&s->fade);
        return;
    }
    atomic_store(&s->tailWanted, true);

    for (int ms = 0; (ms < TAIL_WAIT) && atomic_load(&s->tailWanted); ms++) {
        nanosleep(&tick, NULL);
    }

    atomic_store(&s->tailWanted, false);   // not playing: nothing to keep
}

void wv_after_load(void * inst, const tSlpDesc * list) {
    (void)list;
    synthlib_swap_fade_end(&((tWv *)inst)->fade);
}

// ---- Parameters and audio --------------------------------------------------------------------------------------

static void set_param(void * inst, uint32_t id, double normalized) {
    tWv * s = (tWv *)inst;

    if (id >= kParamCount) {
        return;
    }
    normalized = !(normalized > 0.0) ? 0.0 : (normalized > 1.0) ? 1.0 : normalized;

    if ((id == kProgram) && (normalized != atomic_load(&s->values[id]))) {   // a change, not a re-send
        atomic_store(&s->recall, (int)lround(normalized * 127.0) + 1);

        if (!tails(s)) {
            synthlib_swap_fade_start(&s->fade);
        }
    }
    atomic_store(&s->values[id], normalized);
}

static double get_param(void * inst, uint32_t id) {
    return (id < kParamCount) ? atomic_load(&((tWv *)inst)->values[id]) : 0.0;
}

// The host putting a sound back: a program change still waiting for its fade would land on it
static void set_state(void * inst, const void * data, size_t len) {
    tWv * s = (tWv *)inst;

    (void)data;
    (void)len;
    atomic_store(&s->recall, 0);
    synthlib_swap_fade_end(&s->fade);
}

static void recall_param(void * inst, uint32_t id, double normalized) {
    tWv * s = (tWv *)inst;

    if (!s->tailTaken && tails(s)) {   // with the first value that differs: an empty slot stops nothing
        tail_take(s);
    }
    s->tailTaken = true;
    set_param(inst, id, normalized);
}

static void recall(tWv * s) {
    int    slot = atomic_load(&s->recall);
    double now[kParamCount];

    if ((slot == 0) || (!tails(s) && !synthlib_swap_fade_silent(&s->fade))) {
        return;
    }
    s->tailTaken = false;

    for (int i = 0; i < kParamCount; i++) {
        now[i] = atomic_load(&s->values[i]);
    }

    if (slp_recall(wv_bank(s), slot - 1, s, recall_param, now)) {
        atomic_store(&s->recall, 0);
        synthlib_swap_fade_end(&s->fade);
        wv_set_preset_slot(s, wv_bank(s), slot);
    }
}

static void take_values(tWv * s) {   // once a block
    tWvEngine *    e   = s->engine;
    const tWvRom * rom = atomic_load(&gRom);

    if ((rom != NULL) && (rom != s->rom)) {
        wv_engine_rom(e, rom);
        s->rom = rom;
    }

    for (int i = 0; i < eWvSettings; i++) {
        e->control.set[i] = (uint8_t)value_of(s, (uint32_t)i);
    }

    for (int i = 0; i < WV_VOICES; i++) {
        e->semitones[i] = value_of(s, (uint32_t)(kSemi1 + i));
    }

    wv_engine_table(e, value_of(s, kTable));
    e->keyb             = value_of(s, kKeyb);
    e->bleed            = value_of(s, kBleed) != 0;
    e->antiAlias        = value_of(s, kAntiAlias) != 0;
    e->smoothScan       = value_of(s, kSmoothScan) != 0;
    e->openHz           = (float)(4000.0 + value_of(s, kOpen) * OPEN_STEP);
    e->resTrim          = (float)(value_of(s, kResTrim) * RES_STEP);
    e->control.tune     = value_of(s, kTune);
    e->control.bend     = (uint16_t)value_of(s, kPitchBend);
    e->control.pressure = (uint8_t)(value_of(s, kPressure) >> 1);
    e->control.pedal    = value_of(s, kPedal) != 0;
}

static void process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut, uint32_t frames, const tSynthLibTransport * transport) {
    tWv *    s  = (tWv *)inst;
    uint32_t at = 0;

    (void)in;
    (void)numIn;
    (void)transport;

    if (numOut < 1) {
        return;
    }

    if (atomic_exchange(&s->tailWanted, false)) {
        tail_take(s);
    }
    take_panel_keys(s);
    recall(s);
    take_values(s);

    for (int i = 0; i <= s->eventCount; i++) {
        uint32_t to = (i < s->eventCount) ? s->events[i].offset : frames;

        to = (to > frames) ? frames : to;
        wv_engine_render(s->engine, out[0] + at, to - at);
        at = to;

        if (i < s->eventCount) {
            wv_engine_note(s->engine, s->events[i].note, s->events[i].velocity);
        }
    }

    s->eventCount = 0;
    tail_render(s, out[0], frames);
    synthlib_swap_fade_apply(&s->fade, out[0], NULL, frames, s->rate);
    float volume = value_of(s, kVolume) / 127.0f, gain = volume * volume * synthlib_headroom_gain(value_of(s, kHeadroom));

    for (uint32_t i = 0; i < frames; i++) {
        s->gain   += (gain - s->gain) * 0.002f;   // no step on a turned dial
        out[0][i] *= s->gain;
    }

    if (numOut > 1) {
        memcpy(out[1], out[0], frames * sizeof(float));
    }
    sllv_write(&s->levels, out[0], out[(numOut > 1) ? 1 : 0], frames);
}

// ---- The descriptor --------------------------------------------------------------------------------------------

static const uint8_t             gProcessorUid[16]  = {0xD2, 0xFE, 0x71, 0x5A, 0x37, 0x2D, 0x40, 0xBF, 0xA8, 0x0F, 0x9D, 0x93, 0xA8, 0x5B, 0x07, 0x92};
static const uint8_t             gControllerUid[16] = {0xAD, 0x23, 0x00, 0xEF, 0xE9, 0x44, 0x44, 0x2B, 0x8A, 0xF6, 0xF5, 0x61, 0xFC, 0x92, 0x4A, 0xDC};
static const tSynthLibBus        gOutputs[1]        = {{"Out", 2, false, true}};

static const tSynthLibPluginDesc gDescriptor        = {
    .name               = PRODUCT,
    .vendor             = "Chris Purusha",
    .url                = "https://github.com/chrispurusha/AllAlike",
    .email              = "",
    .version            = WV_VERSION_STRING,
    .isInstrument       = true,
    .wantsMidiIn        = true,
    .vst3SubCategory    = "Instrument|Synth",
    .outputs            = gOutputs,
    .numOutputs         =                                          1,
    .vst3ProcessorUid   = gProcessorUid,
    .vst3ControllerUid  = gControllerUid,
    .auType             = 'aumu',
    .auSubType          = 'WvAl',
    .auManufacturer     = 'CPur',
    .auVersion          = WV_AU_VERSION,
    .auBundleId         = "com.chrispurusha.ppgalike.au",
    .params             = gOpening,
    .numParams          = kParamCount,
    .wantsBypass        = true,
    .editorDefaultWidth = WV_CANVAS_W,
    .editorMinWidth     = WV_CANVAS_W * 0.6,
    .editorMaxWidth     = WV_CANVAS_W * 1.6,
    .editorAspect       = WV_CANVAS_W / WV_CANVAS_H,
    .cb                 = {
        .create         = create,
        .destroy        = destroy,
        .setSampleRate  = set_sample_rate,
        .latencySamples = latency,
        .reset          = reset,
        .process        = process,
        .noteOn         = note_on,
        .noteOff        = note_off,
        .setParam       = set_param,
        .getParam       = get_param,
        .paramText      = param_text,
        .setState       = set_state,
#ifndef SYNTHLIB_NO_EDITOR   // the MPC
        .createView     = wv_editor_create_view,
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

SYNTHLIB_PLUGIN_REGISTER(plugin_variants, "ppgalike")
