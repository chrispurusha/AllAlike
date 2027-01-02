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
// Notes: Docs/code-notes/uaPlugin.md - "// notes §k" refers there.

#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <strings.h>
#include <sys/stat.h>
#include <dirent.h>
#include <stdlib.h>
#include <string.h>

#include "synthlibHeadroom.h"
#include "synthlibUndo.h"
#include "synthlibPlugin.h"
#include "synthlibLog.h"
#ifndef SYNTHLIB_NO_EDITOR   // notes §25: the MPC build has no editor
#include "synthlibPanelView.h"
#else
#include <time.h>
#include <unistd.h>          // access()
#include "synthlibPluginFiles.h"
#endif
#include "synthlibTypes.h"
#include "samplerCache.h"
#include "uaDraw.h"
#include "layerFx.h"
#include "uaEosFx.h"
#include "uaParams.h"
#ifndef SYNTHLIB_NO_EDITOR
#include "uaPrefs.h"
#endif
#include "uaBankVoice.h"
#include "synthlibCtlPoints.h"
#include "emuBank.h"

// touch /tmp/ultraalike-log, read /tmp/ultraalike.log - see SynthLib's plugin/synthlibLog.h.

#ifndef UA_VERSION_STRING
#define UA_VERSION_STRING    "0.1.0"
#endif

#ifndef UA_AU_VERSION
#define UA_AU_VERSION    (0x00000100)
#endif

// THESE MAY NEVER CHANGE: a saved project finds the plug-in by them.
static const uint8_t gProcessorUid[16]  = {0x59, 0x77, 0xA1, 0x18, 0xD5, 0xD1, 0x4B, 0x19, 0x88, 0xBD, 0x72, 0xD9, 0x3F, 0xE8, 0x7D, 0x92};
static const uint8_t gControllerUid[16] = {0x89, 0x27, 0xA3, 0xC2, 0x6D, 0x97, 0x48, 0x9B, 0x90, 0x2C, 0xF3, 0x66, 0x33, 0x2D, 0x7F, 0x72};

// THESE MUST MATCH do-plugin - the bundle identifier especially
#define FOUR_CC(a, b, c, d)    (((uint32_t)(a) << 24) | ((uint32_t)(b) << 16) | ((uint32_t)(c) << 8) | (uint32_t)(d))
#define UA_AU_TYPE             FOUR_CC('a', 'u', 'm', 'u')
#define UA_AU_SUBTYPE          FOUR_CC('U', 'l', 't', 'r')
#define UA_AU_MANUFACTURER     FOUR_CC('C', 'P', 'u', 'r')
#define UA_AU_BUNDLE_ID        "com.chrispurusha.ultraalike.au"

#define MAX_EVENTS             (256)
#define MAX_RETIRED            (64)
#define AUDITION_VELOCITY      (0.8f)
#define AUDITION_HOLD_S        (1.0)  // notes §12: a program's audition, held
#define PATH_LENGTH            (2048)
#ifdef SYNTHLIB_NO_EDITOR
#define BANK_PARAM             (UA_LAYERS * UA_LAYER_STRIDE) // notes §25: the Bank list, outside every layer
#define BANK_LIST_MAX          (128)
#define NO_BANK                (-1)
#define LIST_RESCAN_SECONDS    (2)
#define LOADER_POLL_NS         (20000000L)
#define PARAMS_TOTAL           ((UA_LAYERS * kUaParamCount) + 1)
#else
#define PARAMS_TOTAL           (UA_LAYERS * kUaParamCount)
#endif

typedef struct {
    uint32_t offset;
    uint8_t  note;
    bool     on;
    float    velocity;
} tUaEvent;

// notes §12: an E-mu bank, shared by every program made from it; main thread only
typedef struct {
    tEmuBank * bank;
    int        refs;
} tUaBankRef;

// notes §12: a bank's preset as a layer plays it, in place of a sample
typedef struct {
    tUaBankRef *   ref;
    uint32_t       preset;
    tEmuPreset     zones;
    tUaEosEnvelope env[EMU_BANK_MAX_ZONES];   // notes §15: each zone's amplifier envelope in the E5000's terms
    tUaEosEnvelope envRef;                    // the AMP ENVELOPE dials as this preset sets them
    bool           loose;                     // notes §16: a loose sample as a one-voice preset (ref NULL)
    tEmuSample     looseSample;               // its sample, borrowing the layer's tSamplerSample's data
} tUaProgram;

// notes §1: a sample or program replaced while the audio thread may still be playing it
typedef struct {
    tSamplerSample * sample;
    tUaProgram *     program;
    uint32_t         generation; // freed once the audio thread has acknowledged this generation
} tRetired;

#define STRUCK    (1u << 16)   // uaDraw notes §23: a note has been played

// notes §6: one of the four layers - all a one-sample instance was, with its own sample, settings and voices
typedef struct {
    tSamplerVoices voices;
    _Atomic double values[kUaParamCount];        // normalized

    _Atomic(tSamplerSample *) sample;            // the one notes play; swapped by the main thread
    _Atomic(tUaProgram *) program;               // notes §12: or a bank's preset; never both
    _Atomic uint32_t       struck;               // uaDraw notes §23: the last note on, note | velocity << 8 | STRUCK
    tUaBankVoices          bankVoices;
    bool                   pedalWas;             // audio thread: the sustain pedal was down last block
    const tUaProgram *     playingProgram;       // audio thread: the program its bank voices were last given
    _Atomic uint32_t       generation;           // bumped after each swap
    _Atomic uint32_t       acknowledged;         // the audio thread: no voice plays anything older
    tRetired               retired[MAX_RETIRED]; // main thread
    uint32_t               retiredCount;
    const tSamplerSample * playing;              // audio thread: the sample its voices were last given

    char                   path[PATH_LENGTH];    // main thread: kept when the file cannot be read
    tUaEosFxState          eosFx;                // notes §28: the instrument's two effects, after its voices
    tLayerFxState          fx;                   // notes §9: the layer's filter and saturation, after its voices
    tSamplerCacheRequest   prefetched;           // audio thread: the last root pitch asked for
    double                 prefetchedSetting[3]; // and the Stretch, Sync and Base it was asked at
} tUaLayer;

#define NO_AUDITION    (-1)

typedef struct {
    tUaLayer           layer[UA_LAYERS];
    double             hostRate;
    double             hostTempo;                // audio thread: the host's, kept when it stops sending one
    tUaEvent           events[MAX_EVENTS];
    uint32_t           eventCount;
    _Atomic int        audition;              // notes §6: a layer, + UA_LAYERS for the stack; NO_AUDITION

    tSamplerCache      cache;                 // notes §4: resampled copies for every layer, built by its one thread
    _Atomic(const tSamplerSample *) borrowed; // the sample the cache's thread is reading; never freed under it
    _Atomic bool       oversample;            // notes §10: saturation at 2x, every layer LAYER_FX_LATENCY late
    uint32_t           auditionLeft;          // notes §12: audio thread - frames until a program's audition is let go
    uint8_t            auditionKey;
    bool               oversampling;          // audio thread: what it last ran with
    _Atomic bool       tails;                 // notes §21: a new sample or preset lets the old one's notes release
    tSynthLibCtlPoints ctl;                   // notes §19: this block's bend, wheel and pedal, each at its frame
    pthread_mutex_t    loadLock;              // notes §25: a restored state and the MPC's loader both load
#ifdef SYNTHLIB_NO_EDITOR
    pthread_mutex_t    listLock;
    char               listFolder[PATH_LENGTH];   // what the Bank list lists, and when it last looked
    time_t             listedAt;
    char *             list[BANK_LIST_MAX];       // relative to listFolder, sorted
    int                listCount;
    _Atomic double     bankValue;                 // the Bank parameter, normalized
    _Atomic int        wantBank;                  // the host asks, the loader loads; NO_BANK
    _Atomic bool       wantFirst;                 // notes §25: the Bank's own value, until a host sets one or a state brings one
    _Atomic bool       loaderRun;
    pthread_t          loader;
    bool               loaderStarted;
#endif
} tUaPlugin;

// ---- parameters: every layer's - notes §6 ------------------------------------------------------------------

static tSynthLibParam gAllParams[PARAMS_TOTAL];   // on the MPC + the Bank list, last
static char           gTitles[UA_LAYERS * kUaParamCount][2][48];
static pthread_once_t gParamsOnce = PTHREAD_ONCE_INIT;

// Layer n's copy of each parameter: its id moved up by n x UA_LAYER_STRIDE, its names numbered
static void build_params(void) {
    for (uint32_t layer = 0; layer < UA_LAYERS; layer++) {
        for (uint32_t id = 0; id < kUaParamCount; id++) {
            uint32_t         at = (layer * kUaParamCount) + id;
            tSynthLibParam * p  = &gAllParams[at];

            *p            = gUaParams[id];
            p->id         = (layer * UA_LAYER_STRIDE) + id;
            snprintf(gTitles[at][0], sizeof(gTitles[at][0]), "%s", gUaParams[id].title);   // notes §13: one layer, no number
            snprintf(gTitles[at][1], sizeof(gTitles[at][1]), "%s", gUaParams[id].shortTitle);
            p->title      = gTitles[at][0];
            p->shortTitle = gTitles[at][1];
        }
    }

#ifdef SYNTHLIB_NO_EDITOR
    gAllParams[UA_LAYERS * kUaParamCount] = (tSynthLibParam){
        .id                = BANK_PARAM,
        .title             = "Bank",
        .shortTitle        = "Bank",
        .unit              = eSynthLibUnitGeneric,
        .plainMin          = 0.0,
        .plainMax          = BANK_LIST_MAX - 1,
        .defaultNormalized = 0.0,
        .stepCount         = BANK_LIST_MAX - 1,
        .midiControl       = SYNTHLIB_MIDI_NONE,
        .flags             = SYNTHLIB_PARAM_PROGRAM | SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE,
    };
#endif
}

// A host id's layer and parameter; false for an id that is neither
static bool split_id(uint32_t globalId, uint32_t * layer, uint32_t * id) {
    *layer = globalId / UA_LAYER_STRIDE;
    *id    = globalId % UA_LAYER_STRIDE;
    return (*layer < UA_LAYERS) && (*id < kUaParamCount);
}

static uint32_t global_id(uint32_t layer, uint32_t id) {
    return (layer * UA_LAYER_STRIDE) + id;
}

// ---- the samples, across threads - notes §1 -----------------------------------------------------------------

static void program_free(tUaProgram * program) {
    if (program == NULL) {
        return;
    }

    if ((program->ref != NULL) && (--program->ref->refs == 0)) {
        emu_bank_free(program->ref->bank);
        free(program->ref);
    }
    free(program);
}

// notes §12: a preset of the bank, its samples read now if no other preset has read them
// notes §15: every zone's amplifier envelope as rates and levels; the dials take the first zone's
static void eos_envelopes(tUaProgram * program) {
    program->envRef = gUaEosDefaultEnvelope;

    for (uint32_t z = 0; z < program->zones.zoneCount; z++) {
        ua_eos_from_bank(&program->zones.zone[z].amp, &program->env[z]);

        if (z == 0) {
            program->envRef = program->env[0];
        }
    }
}

// notes §16: a loose sample as a preset of one voice across every key, its envelope the dials' own
static tUaProgram * loose_program(const tSamplerSample * sample) {
    tUaProgram * program = calloc(1, sizeof(tUaProgram));

    if (program == NULL) {
        return NULL;
    }
    program->loose           = true;
    program->looseSample     = (tEmuSample){
        .data = {sample->data[0], sample->data[1]}, .channels = sample->channels, .frames = sample->frames, .rate = sample->rate,
    };
    program->zones.zoneCount = 1;
    program->zones.zone[0]   = (tEmuZone){
        .sample = &program->looseSample, .rootNote = 60, .keyLow = 0, .keyHigh = 127, .velLow = 0, .velHigh = 127,
    };
    program->env[0]          = gUaEosDefaultEnvelope;
    program->envRef          = gUaEosDefaultEnvelope;
    return program;
}

static tUaProgram * make_program(tUaBankRef * ref, uint32_t preset) {
    uint32_t     count   = emu_bank_preset_count(ref->bank);
    tUaProgram * program = calloc(1, sizeof(tUaProgram));

    if (program == NULL) {
        return NULL;
    }
    program->ref    = ref;
    program->preset = (preset < count) ? preset : (count - 1u);
    (void)emu_bank_preset(ref->bank, program->preset, &program->zones);
    eos_envelopes(program);
    ref->refs++;
    return program;
}

static void free_acknowledged(tUaPlugin * t, tUaLayer * l) {
    uint32_t ack  = atomic_load(&l->acknowledged);
    uint32_t keep = 0;

    for (uint32_t i = 0; i < l->retiredCount; i++) {
        if (((int32_t)(ack - l->retired[i].generation) >= 0) && (l->retired[i].sample != atomic_load(&t->borrowed))) {
            sampler_sample_free(l->retired[i].sample);
            program_free(l->retired[i].program);
        } else {
            l->retired[keep++] = l->retired[i];
        }
    }

    l->retiredCount = keep;
}

// A layer's sample or program (one of them, or neither) put in place; what it replaces retired
static void install(tUaPlugin * t, tUaLayer * l, tSamplerSample * sample, tUaProgram * program) {
    tSamplerSample * old        = atomic_exchange(&l->sample, sample);
    tUaProgram *     oldProgram = atomic_exchange(&l->program, program);
    uint32_t         generation = atomic_fetch_add(&l->generation, 1) + 1;

    free_acknowledged(t, l);

    if ((old == NULL) && (oldProgram == NULL)) {
        return;
    }

    if (l->retiredCount < MAX_RETIRED) {
        l->retired[l->retiredCount++] = (tRetired){
            old, oldProgram, generation
        };
    } else {
        synthlib_log_line("retire list full - left in memory");   // never freed under the audio thread
    }
}

static void install_sample(tUaPlugin * t, tUaLayer * l, tSamplerSample * sample) {
    install(t, l, sample, NULL);
}

// notes §12: an Emulator X bank in place of a sample, at one of its presets
static bool load_bank(tUaPlugin * t, int layer, const char * path, uint32_t preset, char * error, size_t errorLength) {
    tUaLayer *   l       = &t->layer[layer];
    tEmuBank *   bank    = emu_bank_open(path, error, errorLength);
    tUaBankRef * ref     = (bank != NULL) ? calloc(1, sizeof(tUaBankRef)) : NULL;
    tUaProgram * program = (ref != NULL) ? (ref->bank = bank, make_program(ref, preset)) : NULL;

    if (program == NULL) {
        synthlib_log_line("layer %d: could not load bank %s: %s", layer + 1, path, error);
        free(ref);
        emu_bank_free(bank);
        return false;
    }
    snprintf(l->path, sizeof(l->path), "%s", path);
    install(t, l, NULL, program);
    synthlib_log_line("layer %d: bank %s, P%03u of %u, %u zones", layer + 1, path, program->preset, emu_bank_preset_count(bank), program->zones.zoneCount);
    return true;
}

static bool load_sample(tUaPlugin * t, int layer, const char * path, uint32_t preset, char * error, size_t errorLength) {
    char             unused[512];
    tUaLayer *       l      = &t->layer[layer];

    if (emu_bank_is_bank_file(path)) {
        return load_bank(t, layer, path, preset, (error != NULL) ? error : unused, (error != NULL) ? errorLength : sizeof(unused));
    }
    tSamplerSample * sample = sampler_sample_load(path, (error != NULL) ? error : unused, (error != NULL) ? errorLength : sizeof(unused));

    if (sample == NULL) {
        synthlib_log_line("layer %d: could not load %s: %s", layer + 1, path, (error != NULL) ? error : unused);
        return false;
    }
    snprintf(l->path, sizeof(l->path), "%s", path);
    install(t, l, sample, loose_program(sample));   // notes §16
    synthlib_log_line("layer %d: loaded %s: %u frames, %u ch, %.0f Hz", layer + 1, path, sample->frames, sample->channels, sample->rate);
    return true;
}

// notes §4: the cache's thread reads only a layer's current sample, and marks it first so it cannot be freed meanwhile
static const tSamplerSample * cache_borrow(void * user, uint32_t serial) {
    tUaPlugin * t = (tUaPlugin *)user;

    for (int i = 0; i < UA_LAYERS; i++) {
        const tSamplerSample * s = atomic_load(&t->layer[i].sample);

        if ((s == NULL) || (s->serial != serial)) {
            continue;
        }
        atomic_store(&t->borrowed, s);

        if (s == atomic_load(&t->layer[i].sample)) {
            return s;
        }
        atomic_store(&t->borrowed, NULL);
    }

    return NULL;
}

static void cache_give_back(void * user, const tSamplerSample * sample) {
    (void)sample;
    atomic_store(&((tUaPlugin *)user)->borrowed, NULL);
}

// ---- lifetime -----------------------------------------------------------------------------------------------

#ifdef SYNTHLIB_NO_EDITOR
static void * loader_main(void * arg);
static void list_refresh(tUaPlugin * t);
#endif

static void * ua_create(const tSynthLibPluginDesc * desc) {
    tUaPlugin * t = (tUaPlugin *)calloc(1, sizeof(tUaPlugin));
    bool        cached;

    (void)desc;

    if (t == NULL) {
        return NULL;
    }
    atomic_store(&t->tails, true); // on by default
    t->hostRate  = 48000.0;
    t->hostTempo = 120.0;          // until the host says otherwise
    atomic_store(&t->audition, NO_AUDITION);
    pthread_mutex_init(&t->loadLock, NULL);
    cached       = sampler_cache_init(&t->cache, (tSamplerCacheSource){cache_borrow, cache_give_back}, t);

    for (int i = 0; i < UA_LAYERS; i++) {
        tUaLayer * l = &t->layer[i];

        for (uint32_t id = 0; id < kUaParamCount; id++) {
            atomic_store(&l->values[id], gUaParams[id].defaultNormalized);
        }

        sampler_voices_init(&l->voices, t->hostRate);
        ua_bank_voices_init(&l->bankVoices, t->hostRate);

        if (cached) {
            sampler_voices_set_cache(&l->voices, &t->cache);
        }
    }

#ifndef SYNTHLIB_NO_EDITOR
    ua_prefs_init();
#else
    atomic_store(&t->wantBank, NO_BANK);
    atomic_store(&t->wantFirst, true);
    pthread_mutex_init(&t->listLock, NULL);
    atomic_store(&t->loaderRun, true);
    t->loaderStarted = (pthread_create(&t->loader, NULL, loader_main, t) == 0);
#endif
    synthlib_log_line("created - UltraAlike %s", UA_VERSION_STRING);
    return t;
}

static void ua_destroy(void * inst) {
    tUaPlugin * t = (tUaPlugin *)inst;

#ifdef SYNTHLIB_NO_EDITOR
    atomic_store(&t->loaderRun, false);

    if (t->loaderStarted) {
        pthread_join(t->loader, NULL);
    }

    for (int i = 0; i < t->listCount; i++) {
        free(t->list[i]);
    }
    pthread_mutex_destroy(&t->listLock);
#endif

    for (int i = 0; i < UA_LAYERS; i++) {
        sampler_voices_stop(&t->layer[i].voices);
        ua_eos_fx_free(&t->layer[i].eosFx);
    }

    sampler_cache_destroy(&t->cache);

    for (int i = 0; i < UA_LAYERS; i++) {
        tUaLayer * l = &t->layer[i];

        for (uint32_t k = 0; k < l->retiredCount; k++) {
            sampler_sample_free(l->retired[k].sample);
            program_free(l->retired[k].program);
        }

        sampler_sample_free(atomic_load(&l->sample));
        program_free(atomic_load(&l->program));
    }

    free(t);
}

// notes §10: the whole instance's; the host is told the new lateness
// The audio thread notices the change at its next block and tells the host (ua_process)
static void set_oversampling(tUaPlugin * t, bool on) {
    atomic_store(&t->oversample, on);
}

// notes §10: oversampling is in force - and every layer late - only while some layer with a sample is saturating
static bool oversampling_in_force(tUaPlugin * t) {
    if (!atomic_load(&t->oversample)) {
        return false;
    }

    for (int i = 0; i < UA_LAYERS; i++) {
        if (((atomic_load(&t->layer[i].sample) != NULL) || (atomic_load(&t->layer[i].program) != NULL)) && (lround(atomic_load(&t->layer[i].values[kUaParamSaturate])) > 0)) {
            return true;
        }
    }

    return false;
}

static uint32_t ua_latency(void * inst) {
    return oversampling_in_force((tUaPlugin *)inst) ? LAYER_FX_LATENCY : 0;
}

// notes §2: the plug-in's own state - UAS4 as OSS3 then each layer's bank preset (u32, little-endian); OSS3 the four
// layers' paths and the instance's flags, OSS2 the paths alone, OSS1 (a one-sample project) the first's
#define STATE_MAGIC        "UAS5"             // notes §13: one layer since 2026-11-14
#define STATE_LENGTH       (STATE3_LENGTH + (UA_LAYERS * 4))
#define STATE_SAVED        (STATE_LENGTH + 1) // notes §29: and a byte that says the lists are as they are now
#define STATE3_MAGIC       "OSS3"
#define STATE3_LENGTH      (4 + (UA_LAYERS * PATH_LENGTH) + 4)
#define STATE2_MAGIC       "OSS2"
#define STATE2_LENGTH      (4 + (UA_LAYERS * PATH_LENGTH))
#define FLAG_OVERSAMPLE    (1u)
#define FLAG_TAILS         (2u)
#define STATE1_MAGIC       "OSS1"
#define STATE1_LENGTH      (4 + PATH_LENGTH)

static size_t ua_get_state(void * inst, void * out, size_t len) {
    tUaPlugin * t     = (tUaPlugin *)inst;

    if ((out == NULL) || (len < STATE_SAVED)) {
        return STATE_SAVED;
    }
    memcpy(out, STATE_MAGIC, 4);

    for (int i = 0; i < UA_LAYERS; i++) {
        memcpy((uint8_t *)out + 4 + (i * PATH_LENGTH), t->layer[i].path, PATH_LENGTH);
    }

    uint32_t    flags = (atomic_load(&t->oversample) ? FLAG_OVERSAMPLE : 0u) | (atomic_load(&t->tails) ? FLAG_TAILS : 0u);
    uint8_t *   f     = (uint8_t *)out + STATE2_LENGTH;

    f[0]                           = (uint8_t)flags;
    f[1]                           = f[2] = f[3] = 0;

    for (int i = 0; i < UA_LAYERS; i++) {
        const tUaProgram * program = atomic_load(&t->layer[i].program);
        uint32_t           preset  = (program != NULL) ? program->preset : 0u;
        uint8_t *          q       = (uint8_t *)out + STATE3_LENGTH + (4 * i);

        q[0] = (uint8_t)preset;
        q[1] = (uint8_t)(preset >> 8);
        q[2] = q[3] = 0;
    }

    ((uint8_t *)out)[STATE_LENGTH] = 1;
    return STATE_SAVED;
}

static void restore_layer(tUaPlugin * t, int layer, const uint8_t * saved, uint32_t preset) {
    tUaLayer *         l       = &t->layer[layer];
    const tUaProgram * program = atomic_load(&l->program);
    char               path[PATH_LENGTH];

    memcpy(path, saved, PATH_LENGTH);
    path[PATH_LENGTH - 1] = '\0';

    if ((strcmp(path, l->path) == 0) && ((program == NULL) || (program->preset == preset))) {
        return;
    }
    pthread_mutex_lock(&t->loadLock);   // notes §25

    if ((path[0] == '\0') || !load_sample(t, layer, path, preset, NULL, 0)) {
        snprintf(l->path, sizeof(l->path), "%s", path);   // shown as Missing; the project still names it
        install_sample(t, l, NULL);
    }
    pthread_mutex_unlock(&t->loadLock);
}

static void restored_mod_dials(tUaPlugin * t);

// notes §29: where each choice of 1.1.1's shorter lists is in today's
static void list_moved(tUaLayer * l, uint32_t id, const uint8_t * now, uint32_t was, uint32_t is) {
    long old = lround(atomic_load(&l->values[id]) * (double)(was - 1u));

    atomic_store(&l->values[id], (double)now[old] / (double)(is - 1u));
}

static void lists_have_grown(tUaPlugin * t) {
    static const uint8_t kFilter[4]  = {0, 1, 2, 22};
    static const uint8_t kSource[25] = {0, 2, 3, 4, 5, 6, 8, 9, 10, 25, 26, 27, 28, 29, 30, 31, 32, 37, 38, 39, 40, 41, 42, 49, 57};
    static const uint8_t kDest[40]   = {
        0,   2,  3,  7,  8,  9, 10, 12, 13, 14, 15, 16, 17, 18, 19, 21, 22, 23, 24, 30, 31,
        39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57
    };

    for (int i = 0; i < UA_LAYERS; i++) {
        list_moved(&t->layer[i], kUaParamFilterType, kFilter, 4u, 23u);

        for (uint32_t c = 0; c < 18u; c++) {
            list_moved(&t->layer[i], kUaParamCord00Source + (3u * c), kSource, 25u, 58u);
            list_moved(&t->layer[i], kUaParamCord00Dest + (3u * c), kDest, 40u, 58u);
        }
    }
}

static void ua_set_state(void * inst, const void * data, size_t len) {
    tUaPlugin *     t  = (tUaPlugin *)inst;
    const uint8_t * p  = (const uint8_t *)data;
    static uint8_t  none[PATH_LENGTH];

    bool            v4 = (data != NULL) && (len >= STATE_LENGTH) && (memcmp(data, STATE_MAGIC, 4) == 0);
    bool            v3 = v4 || ((data != NULL) && (len >= STATE3_LENGTH) && (memcmp(data, STATE3_MAGIC, 4) == 0));

    if (v3 || ((data != NULL) && (len >= STATE2_LENGTH) && (memcmp(data, STATE2_MAGIC, 4) == 0))) {
        for (int i = 0; i < UA_LAYERS; i++) {
            const uint8_t * q = p + STATE3_LENGTH + (4 * i);

            restore_layer(t, i, p + 4 + (i * PATH_LENGTH), v4 ? ((uint32_t)q[0] | ((uint32_t)q[1] << 8)) : 0u);
        }

        set_oversampling(t, v3 && ((p[STATE2_LENGTH] & FLAG_OVERSAMPLE) != 0));
        atomic_store(&t->tails, !v3 || ((p[STATE2_LENGTH] & FLAG_TAILS) != 0));   // older states: the default, on
    } else if ((data != NULL) && (len >= STATE1_LENGTH) && (memcmp(data, STATE1_MAGIC, 4) == 0)) {
        restore_layer(t, 0, p + 4, 0);

        for (int i = 1; i < UA_LAYERS; i++) {
            restore_layer(t, i, none, 0);
        }
    }

    if (len < STATE_SAVED) {
        lists_have_grown(t);
    }
    restored_mod_dials(t);
}

static void ua_prepare(void * inst, const tSynthLibSetup * setup) {
    tUaPlugin * t = (tUaPlugin *)inst;

    t->hostRate = setup->sampleRate;

    for (int i = 0; i < UA_LAYERS; i++) {
        t->layer[i].voices.hostRate     = setup->sampleRate;
        t->layer[i].bankVoices.hostRate = setup->sampleRate;
        sampler_voices_set_offline(&t->layer[i].voices, setup->offline); // notes §11
        ua_eos_fx_prepare(&t->layer[i].eosFx, setup->sampleRate);        // notes §28
    }
}

static void ua_set_active(void * inst, bool active) {
    tUaPlugin * t = (tUaPlugin *)inst;

    (void)active;
    t->eventCount = 0;

    for (int i = 0; i < UA_LAYERS; i++) {
        sampler_voices_stop(&t->layer[i].voices);
        ua_bank_voices_stop(&t->layer[i].bankVoices);
        layer_fx_reset(&t->layer[i].fx);
        ua_eos_fx_reset(&t->layer[i].eosFx);
    }
}

// ---- playing ------------------------------------------------------------------------------------------------

static double value(const tUaLayer * l, uint32_t id) {
    return atomic_load(&((tUaLayer *)l)->values[id]);
}

static long step(const tUaLayer * l, uint32_t id) {
    return lround(value(l, id) * gUaParams[id].stepCount);
}

// notes §24: the modulation pages' dials, in the parameters' block order
static tUaModDials mod_dials(const tUaLayer * l) {
    tUaModDials    d                    = {
        .set        = step(l,      kUaParamModDialsSet) > 0,
        .filterType = (int)step(l, kUaParamFilterType),     .freq= (int)step(l, kUaParamFilterFreq), .q = (int)step(l, kUaParamFilterQ),
    };
    const uint32_t envBase[UA_MOD_ENVS] = {kUaParamFEnvRateAtk1, kUaParamAEnvRateAtk1};

    for (int e = 0; e < UA_MOD_ENVS; e++) {
        for (int s = 0; s < EMU_ENV_STAGES; s++) {
            d.envRate[e][s]  = (int)step(l, envBase[e] + (uint32_t)s);
            d.envLevel[e][s] = (int)step(l, envBase[e] + EMU_ENV_STAGES + (uint32_t)s) - 100;
        }
    }

    for (int k = 0; k < 2; k++) {
        uint32_t base = (k == 0) ? kUaParamLfo1Rate : kUaParamLfo2Rate;

        d.lfoRate[k]      = (int)step(l, base);
        d.lfoShape[k]     = (int)step(l, base + 1);
        d.lfoDelay[k]     = (int)step(l, base + 2);
        d.lfoVariation[k] = (int)step(l, base + 3);
        d.lfoSync[k]      = (int)step(l, base + 4);
        d.lag[k]          = (int)step(l, kUaParamLag0 + (uint32_t)k);
    }

    for (int m = 0; m < EMU_MORPHS; m++) {
        d.morph[m] = (int)step(l, kUaParamMorph1 + (uint32_t)m);
    }

    d.chorus      = (int)step(l, kUaParamChorus);
    d.chorusWidth = (int)step(l, kUaParamChorusWidth);
    d.chorusDelay = (int)step(l, kUaParamChorusDelay) - 32;
    d.startOffset = (int)step(l, kUaParamStartOffset);
    d.glide       = (int)step(l, kUaParamGlide);

    for (int c = 0; c < EMU_CORDS; c++) {
        uint32_t base = kUaParamCord00Source + (3 * (uint32_t)c);

        d.cordSource[c] = (int)step(l, base);
        d.cordDest[c]   = (int)step(l, base + 1);
        d.cordAmount[c] = (int)step(l, base + 2) - 100;
    }

    return d;
}

// notes §27: Master Tune, the first layer's, as semitones from A4 = 440 Hz
static double master_tune(const tUaPlugin * t) {
    return 12.0 * log2((420.0 + (double)step(&t->layer[0], kUaParamMasterTune)) / 440.0);
}

static tUaPlay make_play(const tUaPlugin * t, const tUaLayer * l) {
    const tUaLayer * all = &t->layer[0];   // notes §27: the GLOBAL page is the plug-in's, kept with the first layer
    double           values[kUaParamCount];

    for (uint32_t id = 0; id < kUaParamCount; id++) {
        values[id] = value(l, id);
    }

    return (tUaPlay){
        .sample       = {
            .tune        = (double)(step(l,         kUaParamTranspose) - 24) + (double)(step(l, kUaParamTune) - 36) + ua_fine_semitones(value(l, kUaParamFine)) + master_tune(t),
            .velocity    = value(l,                 kUaParamVelocity),
            .keyTrack    = step(l,                  kUaParamKeyTrack) > 0,
            .rootKey     = (int)step(l,             kUaParamRootKey),
            .gate        = step(l,                  kUaParamMode) > 0,
            .mono        = step(l,                  kUaParamVoices) > 0,
            .pan         = (double)(step(l,         kUaParamPan) - 64) / 64.0,
            .gain        = ua_volume_gain(value(l,  kUaParamVolume)),
            .env         = ua_env_shape(values),
            .start       = ua_start_time(value(l,   kUaParamStart)),
            .snap        = step(l,                  kUaParamSnap) > 0,
            .reverse     = step(l,                  kUaParamReverse) > 0,
            .protect     = ua_protect_time(value(l, kUaParamProtect)),
            .protectSnap = step(l,                  kUaParamProtectSnap) > 0,
            .end         = ua_end_fraction(value(l, kUaParamEnd)),
            .delay       = ua_delay_time(value(l,   kUaParamDelay)),
        },
        .mod          = mod_dials(l),
        .tempo        = t->hostTempo,
        .antiAlias    = step(all, kUaParamAntiAlias) > 0,
        .panBug       = step(all, kUaParamPanBug) > 0,
        .invert       = step(all, kUaParamPolarity) > 0,
        .outputGain   = synthlib_headroom_gain(step(all, kUaParamHeadroom)),
        .voiceLimit   = 1 + (int)step(all, kUaParamVoiceLimit),
        .stealOldest  = step(all, kUaParamSteal) > 0,
        .piano        = step(all, kUaParamSameNote) > 0,
        .eosEnv       = {
            .rate  = {
                (uint8_t)step(l, kUaParamAtk1Rate), (uint8_t)step(l, kUaParamAtk2Rate), (uint8_t)step(l, kUaParamDcy1Rate),
                (uint8_t)step(l, kUaParamDcy2Rate), (uint8_t)step(l, kUaParamRls1Rate), (uint8_t)step(l, kUaParamRls2Rate)
            },
            .level = {
                (uint8_t)step(l, kUaParamAtk1Level), (uint8_t)step(l, kUaParamAtk2Level), (uint8_t)step(l, kUaParamDcy1Level),
                (uint8_t)step(l, kUaParamDcy2Level), (uint8_t)step(l, kUaParamRls1Level), (uint8_t)step(l, kUaParamRls2Level)
            },
        },
        .depth        = (int)step(l, kUaParamEnvDepth),
        .nonTranspose = step(l, kUaParamKeyTrack) > 0,
        .solo         = step(l, kUaParamSolo) > 0,
        .pedal        = step(l, kUaParamSustainPedal) >= 64,
        .bend         = pow(2.0, ((value(l, kUaParamPitchBend) * 2.0) - 1.0) * (double)step(l, kUaParamBendRange) / 12.0),
        .modWheel     = value(l, kUaParamModWheel),
        .bendWord     = ((int)lround(value(l, kUaParamPitchBend) * 16383.0) - 8192) >> 1,   // uaBankVoice notes §17
        .modWord      = (int)lround(value(l, kUaParamModWheel) * 127.0) << 5,
        .pressureWord = (int)lround(value(l, kUaParamPressure) * 127.0) << 5,
    };
}

// notes §5: Stretch, times the base tempo over the host's with Sync on; the envelope's times follow it
static void apply_stretch(const tUaLayer * l, double hostTempo, tUaPlay * p) {
    double f = ua_stretch_multiple(value(l, kUaParamStretch));

    if (step(l, kUaParamSync) > 0) {
        f *= ua_base_tempo(value(l, kUaParamBaseTempo)) / hostTempo;
    }
    p->sample.stretch = f;

    if (f != 1.0) {
        p->sample.env.attack  *= f;
        p->sample.env.decay   *= f;
        p->sample.env.release *= f;
        p->sample.env.hold     = (p->sample.env.hold < 0.0) ? p->sample.env.hold : p->sample.env.hold * f;
    }
}

// notes §7: a muted layer takes no notes, and what it is playing fades out
static bool muted(const tUaLayer * l) {
    return step(l, kUaParamMute) > 0;
}

// notes §6: the layer's keys, Low to High inclusive
static bool in_range(const tUaLayer * l, uint8_t note) {
    return (note >= step(l, kUaParamLowKey)) && (note <= step(l, kUaParamHighKey));
}

// notes §4: the root key's copy built before its first note - the only one, with Key Track off. A change of
// the host's tempo alone asks for nothing: the next note does, so instances do not all rebuild at once.
static void prefetch(tUaPlugin * t, tUaLayer * l, const tSamplerSample * sample, const tUaPlay * p) {
    tSamplerCacheRequest want       = {sampler_voices_key(&l->voices, sample, &p->sample, (uint8_t)p->sample.rootKey), !p->sample.keyTrack};
    tSamplerCacheKey     was        = l->prefetched.key;
    double               setting[3] = {value(l, kUaParamStretch), value(l, kUaParamSync), value(l, kUaParamBaseTempo)};
    bool                 changed    = (want.key.serial != was.serial) || (want.key.reverse != was.reverse)
                                      || (want.key.step != was.step) || (want.key.hostRate != was.hostRate)
                                      || (want.key.protect != was.protect) || (want.only != l->prefetched.only)
                                      || (memcmp(setting, l->prefetchedSetting, sizeof(setting)) != 0)
                                      || ((want.key.stretch == 1.0) != (was.stretch == 1.0));

    if (changed) {
        sampler_cache_request(&t->cache, want.key, want.only);
        l->prefetched = want;
        memcpy(l->prefetchedSetting, setting, sizeof(setting));
    }
}

static void queue(tUaPlugin * t, tUaEvent e) {
    if (t->eventCount < MAX_EVENTS) {
        t->events[t->eventCount++] = e;
    }
}

static void ua_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    (void)channel;
    queue((tUaPlugin *)inst, (tUaEvent){sampleOffset, note, true, velocity});
}

static void ua_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    (void)channel;
    (void)velocity;
    queue((tUaPlugin *)inst, (tUaEvent){sampleOffset, note, false, 0.0f});
}

// notes §6: a note to every layer whose keys it falls in; a note off to all of them
static void play(tUaPlugin * t, const tSamplerSample *const * sample, const tUaProgram *const * program, const tUaPlay * p, const tUaEvent * e) {
    for (int i = 0; i < UA_LAYERS; i++) {
        tUaLayer * l = &t->layer[i];

        if (!e->on) {
            sampler_voices_note_off(&l->voices, &p[i].sample, e->note);
            ua_bank_voices_note_off(&l->bankVoices, e->note, p[i].pedal);

            if (program[i] != NULL) {   // uaBankVoice notes §13
                ua_bank_voices_release_zones(&l->bankVoices, &program[i]->zones, program[i]->env, &program[i]->envRef, &p[i], e->note);
            }
        } else if (muted(l) || !in_range(l, e->note)) {
            continue;
        } else if (program[i] != NULL) {   // notes §12, §16
            atomic_store(&l->struck, e->note | ((uint32_t)lroundf(e->velocity * 127.0f) << 8) | STRUCK);
            ua_bank_voices_note_on(&l->bankVoices, &program[i]->zones, program[i]->env, &program[i]->envRef, &p[i], e->note, e->velocity);
        } else if (sample[i] != NULL) {
            sampler_voices_note_on(&l->voices, sample[i], &p[i].sample, e->note, e->velocity);
        }
    }
}

// notes §9: the layer's effects as set
static tLayerFx make_fx(const tUaLayer * l) {
    return (tLayerFx){
        .filter   = step(l, kUaParamFilter) > 0,
        .lowHz    = ua_cut_hz(value(l, kUaParamLowCut)),
        .highHz   = ua_cut_hz(value(l, kUaParamHighCut)),
        .slope    = (tLayerSlope)step(l, kUaParamSlope),
        .saturate = step(l, kUaParamSaturate) > 0,
        .mode     = (tLayerSatMode)step(l, kUaParamSatMode),
        .gainDb   = ua_param_db(kUaParamSatGain, value(l, kUaParamSatGain)),
        .outputDb = ua_param_db(kUaParamSatOutput, value(l, kUaParamSatOutput)),
        .warmthDb = ua_param_db(kUaParamSatWarmth, value(l, kUaParamSatWarmth)),
        .hfHz     = ua_hf_hz(value(l, kUaParamSatHf)),
    };
}

// notes §28: the instrument's two effects as set
static tUaEosFx make_eos_fx(const tUaLayer * l) {
    return (tUaEosFx){
        .typeA    = (int)step(l, kUaParamFxAType), .decay = (int)step(l, kUaParamFxADecay), .damp = (int)step(l, kUaParamFxADamp),
        .bIntoA   = (int)step(l, kUaParamFxBIntoA), .sendA = (int)step(l, kUaParamFxASend),
        .typeB    = (int)step(l, kUaParamFxBType), .rate = (int)step(l, kUaParamFxBRate), .delay = (int)step(l, kUaParamFxBDelay),
        .feedback = (int)step(l, kUaParamFxBFeedback), .sendB = (int)step(l, kUaParamFxBSend),
    };
}

#define FX_CHUNK    (256)

// notes §9: each layer's voices, through its effects when it has any on, into the shared output
static void render(tUaPlugin * t, const tUaPlay * p, const tLayerFx * fx, float * left, float * right, uint32_t frames) {
    float l[FX_CHUNK], r[FX_CHUNK];

    for (int i = 0; i < UA_LAYERS; i++) {
        tUaLayer * layer   = &t->layer[i];
        tUaEosFx   eosFx   = make_eos_fx(layer);
        bool       eosOn   = ua_eos_fx_on(&layer->eosFx, &eosFx);
        bool       layerFx = fx[i].filter || fx[i].saturate || fx[i].oversample;

        if (!eosOn && !layerFx) {
            sampler_voices_render(&layer->voices, &p[i].sample, left, right, frames);
            ua_bank_voices_render(&layer->bankVoices, &p[i], left, right, frames);
            continue;
        }

        for (uint32_t at = 0; at < frames; at += FX_CHUNK) {
            uint32_t n = ((frames - at) < FX_CHUNK) ? (frames - at) : FX_CHUNK;

            memset(l, 0, n * sizeof(float));
            memset(r, 0, n * sizeof(float));
            sampler_voices_render(&layer->voices, &p[i].sample, l, (right != NULL) ? r : NULL, n);
            ua_bank_voices_render(&layer->bankVoices, &p[i], l, (right != NULL) ? r : NULL, n);

            if (eosOn) {
                if (right == NULL) {   // a mono output hears the left of both
                    memcpy(r, l, n * sizeof(float));
                }
                ua_eos_fx_process(&layer->eosFx, &eosFx, l, r, n);
            }

            if (layerFx) {
                layer_fx_process(&layer->fx, &fx[i], t->hostRate, l, (right != NULL) ? r : NULL, n);
            }

            for (uint32_t k = 0; k < n; k++) {
                left[at + k] += l[k];

                if (right != NULL) {
                    right[at + k] += r[k];
                }
            }
        }
    }
}

static void ua_set_param(void * inst, uint32_t globalId, double normalized);

// notes §19: a layer's play settings remade after a controller moved mid-block, the pedal's lift releasing as at a
// block's start
static void replay(tUaPlugin * t, int i, const tUaProgram * program, tUaPlay * p) {
    tUaLayer * l   = &t->layer[i];
    tUaPlay    now = make_play(t, l);

    now.loose   = (program != NULL) && program->loose;

    if (l->pedalWas && !now.pedal) {
        ua_bank_voices_pedal_up(&l->bankVoices);
    }
    l->pedalWas = now.pedal;
    apply_stretch(l, t->hostTempo, &now);
    *p          = now;
}

static void ua_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                       uint32_t frames, const tSynthLibTransport * transport) {
    tUaPlugin *            t            = (tUaPlugin *)inst;
    uint32_t               generation[UA_LAYERS];
    const tSamplerSample * sample[UA_LAYERS];
    const tUaProgram *     program[UA_LAYERS];
    tUaPlay                p[UA_LAYERS];
    tLayerFx               fx[UA_LAYERS];

    (void)in;
    (void)numIn;

    if ((transport != NULL) && transport->tempoValid && (transport->tempo > 0.0)) {
        t->hostTempo = transport->tempo;
    }
    // notes §10: a change of lateness starts every layer's effects afresh, and the host is told (it reads the
    // figure again on the main thread; the message is posted, so nothing re-enters the plug-in from here)
    bool                   oversampling = oversampling_in_force(t);

    if (oversampling != t->oversampling) {
        for (int i = 0; i < UA_LAYERS; i++) {
            layer_fx_reset(&t->layer[i].fx);
        }

        t->oversampling = oversampling;
        synthlib_plugin_latency_changed(t);
    }

    for (int i = 0; i < UA_LAYERS; i++) {
        tUaLayer * l       = &t->layer[i];

        generation[i]    = atomic_load(&l->generation);
        sample[i]        = atomic_load(&l->sample);
        program[i]       = atomic_load(&l->program);
        p[i]             = make_play(t, l);
        p[i].loose       = (program[i] != NULL) && program[i]->loose;   // notes §16

        if (l->pedalWas && !p[i].pedal) {   // notes §17: the pedal lifted - what it held releases
            ua_bank_voices_pedal_up(&l->bankVoices);
        }
        l->pedalWas      = p[i].pedal;
        fx[i]            = make_fx(l);
        fx[i].oversample = oversampling;
        apply_stretch(l, t->hostTempo, &p[i]);

        // notes §1: a new sample ends what the old one was playing, with a short fade - with Tails, its notes
        // release instead (notes §21)
        bool       tailing = atomic_load(&t->tails);

        if (sample[i] != l->playing) {
            if (tailing) {
                sampler_voices_release_all(&l->voices);
            } else {
                sampler_voices_fade_all(&l->voices);
            }
            l->playing = sample[i];
        }

        if (program[i] != l->playingProgram) {
            if (tailing) {
                ua_bank_voices_release_all(&l->bankVoices);
            } else {
                ua_bank_voices_fade_all(&l->bankVoices);
            }
            l->playingProgram = program[i];
        }

        if ((sample[i] != NULL) && (program[i] == NULL)) {   // notes §16: a loose sample plays through the bank voices
            prefetch(t, l, sample[i], &p[i]);
        }

        if (muted(l)) {
            sampler_voices_fade_all(&l->voices);   // notes §7
            ua_bank_voices_fade_all(&l->bankVoices);
        }
    }

    // notes §6: Play - the shown layer alone at its root key, or that key through every layer it reaches
    int audition = atomic_exchange(&t->audition, NO_AUDITION);

    if (audition != NO_AUDITION) {
        int      shown = audition % UA_LAYERS;
        uint8_t  key   = (uint8_t)p[shown].sample.rootKey;
        tUaEvent e     = {0, key, true, AUDITION_VELOCITY};

        if (audition >= UA_LAYERS) {
            play(t, sample, program, p, &e);
        } else if ((program[shown] != NULL) && !muted(&t->layer[shown])) {
            atomic_store(&t->layer[shown].struck, key | ((uint32_t)lroundf(AUDITION_VELOCITY * 127.0f) << 8) | STRUCK);
            ua_bank_voices_note_on(&t->layer[shown].bankVoices, &program[shown]->zones, program[shown]->env, &program[shown]->envRef, &p[shown], key, AUDITION_VELOCITY);
        } else if ((sample[shown] != NULL) && !muted(&t->layer[shown])) {
            sampler_voices_note_on(&t->layer[shown].voices, sample[shown], &p[shown].sample, key, AUDITION_VELOCITY);
        }
        t->auditionKey  = key;
        t->auditionLeft = (uint32_t)(AUDITION_HOLD_S * t->hostRate);
    }

    // notes §12: a program's audition is a held note, let go after a while
    if (t->auditionLeft > 0) {
        t->auditionLeft = (t->auditionLeft > frames) ? (t->auditionLeft - frames) : 0;

        for (int i = 0; (t->auditionLeft == 0) && (i < UA_LAYERS); i++) {
            ua_bank_voices_note_off(&t->layer[i].bankVoices, t->auditionKey, false);

            if (program[i] != NULL) {
                ua_bank_voices_release_zones(&t->layer[i].bankVoices, &program[i]->zones, program[i]->env, &program[i]->envRef, &p[i], t->auditionKey);
            }
        }
    }

    if ((out == NULL) || (numOut == 0) || (out[0] == NULL)) {
        for (uint32_t k = 0; k < t->ctl.count; k++) {
            ua_set_param(t, t->ctl.point[k].id, t->ctl.point[k].value);
        }

        synthlib_ctl_points_clear(&t->ctl);

        for (uint32_t i = 0; i < t->eventCount; i++) {
            play(t, sample, program, p, &t->events[i]);
        }

        t->eventCount = 0;
        return;
    }
    float *  left  = out[0];
    float *  right = (numOut > 1) ? out[1] : NULL;
    uint32_t done  = 0;

    memset(left, 0, (size_t)frames * sizeof(float));

    if (right != NULL) {
        memset(right, 0, (size_t)frames * sizeof(float));
    }

    // up to each note, then the note - every layer in the same block, on this thread (notes §6)
    for (uint32_t i = 0; i <= t->eventCount; i++) {
        uint32_t          at = (i < t->eventCount) ? ((t->events[i].offset < frames) ? t->events[i].offset : frames) : frames;
        tSynthLibCtlPoint c;

        // notes §19: each bend, wheel and pedal value at its own frame
        while (synthlib_ctl_points_due(&t->ctl, at, &c)) {
            uint32_t w = (c.offset < frames) ? c.offset : frames;

            if (w > done) {
                render(t, p, fx, left + done, (right != NULL) ? right + done : NULL, w - done);
                done = w;
            }
            ua_set_param(t, c.id, c.value);

            for (int k = 0; k < UA_LAYERS; k++) {
                replay(t, k, program[k], &p[k]);
            }
        }

        if (i == t->eventCount) {
            break;
        }

        if (at > done) {
            render(t, p, fx, left + done, (right != NULL) ? right + done : NULL, at - done);
            done = at;
        }
        play(t, sample, program, p, &t->events[i]);
    }

    t->eventCount = 0;
    synthlib_ctl_points_clear(&t->ctl);

    if (done < frames) {
        render(t, p, fx, left + done, (right != NULL) ? right + done : NULL, frames - done);
    }
    // notes §18: the Headroom dial's level; notes §14: Polarity Inverted, as the E5000's main outputs
    float headroom = (float)p[0].outputGain;
    float outGain  = p[0].invert ? -headroom : headroom;

    for (uint32_t k = 0; k < frames; k++) {
        left[k] *= outGain;

        if (right != NULL) {
            right[k] *= outGain;
        }
    }

    for (uint32_t ch = 2; ch < numOut; ch++) {
        if (out[ch] != NULL) {
            memset(out[ch], 0, (size_t)frames * sizeof(float));
        }
    }

    for (int i = 0; i < UA_LAYERS; i++) {
        if (  !sampler_voices_use_other_than(&t->layer[i].voices, sample[i])
           && !ua_bank_voices_use_other_than(&t->layer[i].bankVoices, (program[i] != NULL) ? &program[i]->zones : NULL)) {
            atomic_store(&t->layer[i].acknowledged, generation[i]);
        }
    }
}

static void ua_set_param(void * inst, uint32_t globalId, double normalized) {
    uint32_t layer, id;

    if (split_id(globalId, &layer, &id)) {
        atomic_store(&((tUaPlugin *)inst)->layer[layer].values[id], normalized);
    }
#ifdef SYNTHLIB_NO_EDITOR
    else if (globalId == BANK_PARAM) {   // notes §25: the loader reads it
        atomic_store(&((tUaPlugin *)inst)->bankValue, normalized);
        atomic_store(&((tUaPlugin *)inst)->wantBank, (int)lround(normalized * (BANK_LIST_MAX - 1)));
    }
#endif
}

// notes §19: every value a block brings, at its frame - bend, wheel and pedal kept for the block, the rest at once
static void ua_param_points(void * inst, uint32_t globalId, const tSynthLibParamPoint * points, uint32_t count) {
    uint32_t layer, id;

    if ((count == 0u) || !split_id(globalId, &layer, &id)) {
        if (count > 0u) {
            ua_set_param(inst, globalId, points[count - 1].value);   // the Bank list, on the MPC
        }
        return;
    }

    if ((id == kUaParamPitchBend) || (id == kUaParamModWheel) || (id == kUaParamSustainPedal) || (id == kUaParamPressure)) {
        synthlib_ctl_points_add(&((tUaPlugin *)inst)->ctl, globalId, points, count);
    } else {
        ua_set_param(inst, globalId, points[count - 1].value);
    }
}

static double ua_get_param(void * inst, uint32_t globalId) {
    uint32_t layer, id;

#ifdef SYNTHLIB_NO_EDITOR
    if (globalId == BANK_PARAM) {
        return atomic_load(&((tUaPlugin *)inst)->bankValue);
    }
#endif

    return split_id(globalId, &layer, &id) ? value(&((tUaPlugin *)inst)->layer[layer], id) : 0.0;
}

static bool ua_param_text_cb(const tSynthLibPluginDesc * desc, void * inst, uint32_t globalId, double normalized, char * out, size_t len) {
    uint32_t layer, id;

    (void)desc;
    (void)inst;

#ifdef SYNTHLIB_NO_EDITOR
    if ((globalId == BANK_PARAM) && (inst != NULL)) {   // notes §25: the file's name, which the MPC's program list shows
        tUaPlugin * t    = (tUaPlugin *)inst;
        int         want = (int)lround(normalized * (BANK_LIST_MAX - 1));

        pthread_mutex_lock(&t->listLock);
        list_refresh(t);
        snprintf(out, len, "%s", (want < t->listCount) ? t->list[want] : "-");
        pthread_mutex_unlock(&t->listLock);
        return true;
    }
#endif

    if (!split_id(globalId, &layer, &id)) {
        return false;
    }
    ua_param_text(id, normalized, out, len);
    return true;
}

// ---- the editor ---------------------------------------------------------------------------------------------

static void push_step(void * user, int layer, uint32_t id, int step) {
    synthlib_plugin_param_edited(user, global_id((uint32_t)layer, id), (double)step / (double)gUaParams[id].stepCount);
}

static int at_most(int v, int most) {
    return (v > most) ? most : v;
}

// notes §28: the preset's effects on the EFFECTS page
static void push_effect_dials(void * user, int layer, const tEmuEffects * e) {
    push_step(user, layer, kUaParamFxAType, (e->algorithmA < UA_EOS_FX_A_TYPES) ? e->algorithmA : 0);
    push_step(user, layer, kUaParamFxADecay, at_most(e->decay, 90));
    push_step(user, layer, kUaParamFxADamp, at_most(e->damp, 127));
    push_step(user, layer, kUaParamFxBIntoA, at_most(e->bIntoA, 127));
    push_step(user, layer, kUaParamFxASend, at_most(e->sendA[0], 100));
    push_step(user, layer, kUaParamFxBType, (e->algorithmB < UA_EOS_FX_B_TYPES) ? e->algorithmB : 0);
    push_step(user, layer, kUaParamFxBFeedback, at_most(e->feedback, 127));
    push_step(user, layer, kUaParamFxBRate, at_most(e->rate, 127));
    push_step(user, layer, kUaParamFxBDelay, at_most(e->delay, 127));
    push_step(user, layer, kUaParamFxBSend, at_most(e->sendB[0], 100));
}

// notes §24: and its first voice's modulation on the modulation pages' dials
static void push_mod_dials(void * user, int layer, const tUaProgram * program) {
    tUaModDials d;

    if (program->zones.zoneCount == 0) {
        return;
    }
    ua_mod_dials_from_zone(&program->zones.zone[0], &d);
    push_step(user, layer, kUaParamFilterType, d.filterType);
    push_step(user, layer, kUaParamFilterFreq, d.freq);
    push_step(user, layer, kUaParamFilterQ, d.q);

    for (int m = 0; m < EMU_MORPHS; m++) {
        push_step(user, layer, kUaParamMorph1 + (uint32_t)m, d.morph[m]);
    }

    push_step(user, layer, kUaParamChorus, d.chorus);
    push_step(user, layer, kUaParamChorusWidth, d.chorusWidth);
    push_step(user, layer, kUaParamChorusDelay, d.chorusDelay + 32);
    push_step(user, layer, kUaParamStartOffset, d.startOffset);
    push_step(user, layer, kUaParamGlide, d.glide);

    for (int e = 0; e < UA_MOD_ENVS; e++) {
        uint32_t base = (e == 0) ? kUaParamFEnvRateAtk1 : kUaParamAEnvRateAtk1;

        for (int s = 0; s < EMU_ENV_STAGES; s++) {
            push_step(user, layer, base + (uint32_t)s, d.envRate[e][s]);
            push_step(user, layer, base + EMU_ENV_STAGES + (uint32_t)s, d.envLevel[e][s] + 100);
        }
    }

    for (int k = 0; k < 2; k++) {
        uint32_t base = (k == 0) ? kUaParamLfo1Rate : kUaParamLfo2Rate;

        push_step(user, layer, base, d.lfoRate[k]);
        push_step(user, layer, base + 1, d.lfoShape[k]);
        push_step(user, layer, base + 2, d.lfoDelay[k]);
        push_step(user, layer, base + 3, d.lfoVariation[k]);
        push_step(user, layer, base + 4, d.lfoSync[k]);
        push_step(user, layer, kUaParamLag0 + (uint32_t)k, d.lag[k]);
    }

    for (int c = 0; c < EMU_CORDS; c++) {
        uint32_t base = kUaParamCord00Source + (3 * (uint32_t)c);

        push_step(user, layer, base, d.cordSource[c]);
        push_step(user, layer, base + 1, d.cordDest[c]);
        push_step(user, layer, base + 2, d.cordAmount[c] + 100);
    }

    push_effect_dials(user, layer, &program->zones.effects);
    push_step(user, layer, kUaParamModDialsSet, 1);   // last: the dials now hold the preset's values
}

// notes §24: a restored preset whose modulation dials were never set (a project from before them) gets them now
static void restored_mod_dials(tUaPlugin * t) {
    for (int i = 0; i < UA_LAYERS; i++) {
        const tUaProgram * program = atomic_load(&t->layer[i].program);

        if ((program != NULL) && !program->loose && (step(&t->layer[i], kUaParamModDialsSet) == 0)) {
            push_mod_dials(t, i, program);
        }
    }
}

// notes §15: a preset chosen in the editor puts its first voice's envelope on the AMP ENVELOPE dials, through the host
static void push_envelope_dials(void * user, int layer, const tUaProgram * program) {
    static const uint32_t kRate[UA_EOS_STAGES]  = {kUaParamAtk1Rate, kUaParamAtk2Rate, kUaParamDcy1Rate, kUaParamDcy2Rate, kUaParamRls1Rate, kUaParamRls2Rate};
    static const uint32_t kLevel[UA_EOS_STAGES] = {kUaParamAtk1Level, kUaParamAtk2Level, kUaParamDcy1Level, kUaParamDcy2Level, kUaParamRls1Level, kUaParamRls2Level};

    if ((program == NULL) || program->loose) {
        return;
    }

    for (int k = 0; k < UA_EOS_STAGES; k++) {
        synthlib_plugin_param_edited(user, global_id((uint32_t)layer, kRate[k]), program->envRef.rate[k] / 127.0);
        synthlib_plugin_param_edited(user, global_id((uint32_t)layer, kLevel[k]), program->envRef.level[k] / 100.0);
    }

    push_mod_dials(user, layer, program);
}

#ifdef SYNTHLIB_NO_EDITOR
// ---- the Bank list - notes §25 ------------------------------------------------------------------------------

static int compare_names(const void * a, const void * b) {
    return strcasecmp(*(char *const *)a, *(char *const *)b);
}

// The drive's own folder for UltraAlike's banks, made with a note saying what goes in it
static bool list_root(char * out, size_t len) {
    char dir[PATH_LENGTH];

    if (!synthlib_plugin_library_dir((const void *)list_root, 4, dir, sizeof(dir))) {
        return false;
    }
    snprintf(out, len, "%s/AllAlike Samples", dir);
    (void)mkdir(out, 0755);
    snprintf(out, len, "%s/AllAlike Samples/UltraAlike", dir);

    if ((mkdir(out, 0755) == 0) || (access(out, F_OK) == 0)) {
        char   readMe[PATH_LENGTH + 32];
        FILE * f;

        snprintf(readMe, sizeof(readMe), "%s/Read Me.txt", out);

        if ((access(readMe, F_OK) != 0) && ((f = fopen(readMe, "w")) != NULL)) {
            fputs("SFZ, E4B and EXB banks, WAV and AIFF files put here, or in a folder here, are UltraAlike's programs, in name order - the first 128.\n", f);
            fclose(f);
        }
    }
    return true;
}

static void list_add(tUaPlugin * t, const char * sub, const char * name) {
    char entry[PATH_LENGTH];

    if ((t->listCount >= BANK_LIST_MAX) || (name[0] == '.') || (!emu_bank_is_bank_file(name) && !sampler_sample_is_audio_file(name))) {
        return;
    }
    snprintf(entry, sizeof(entry), "%s%s%s", sub, (sub[0] != '\0') ? "/" : "", name);
    t->list[t->listCount] = strdup(entry);
    t->listCount         += (t->list[t->listCount] != NULL) ? 1 : 0;
}

// Its banks and audio files and those one folder down - an SFZ's own sample folders hold no banks, so are passed
// over by extension. Under listLock
static void list_refresh(tUaPlugin * t) {
    char            root[PATH_LENGTH];
    DIR *           dir;
    struct dirent * e;

    if (!list_root(root, sizeof(root))) {
        root[0] = '\0';
    }

    if ((strcmp(root, t->listFolder) == 0) && ((time(NULL) - t->listedAt) < LIST_RESCAN_SECONDS)) {
        return;
    }

    for (int i = 0; i < t->listCount; i++) {
        free(t->list[i]);
    }

    t->listCount = 0;
    t->listedAt  = time(NULL);
    snprintf(t->listFolder, sizeof(t->listFolder), "%s", root);

    if ((root[0] == '\0') || ((dir = opendir(root)) == NULL)) {
        return;
    }

    while ((e = readdir(dir)) != NULL) {
        char        sub[PATH_LENGTH + 256];
        struct stat st;
        DIR *       inner;

        if (e->d_name[0] == '.') {
            continue;
        }
        snprintf(sub, sizeof(sub), "%s/%s", root, e->d_name);

        if ((stat(sub, &st) == 0) && S_ISDIR(st.st_mode) && ((inner = opendir(sub)) != NULL)) {
            struct dirent * f;

            while ((f = readdir(inner)) != NULL) {
                list_add(t, e->d_name, f->d_name);
            }
            closedir(inner);
        } else {
            list_add(t, "", e->d_name);
        }
    }
    closedir(dir);
    qsort(t->list, (size_t)t->listCount, sizeof(t->list[0]), compare_names);
}

// Entry `want` of the list, loaded under loadLock - only into an empty layer when `ifEmpty`, so a sample a saved state
// brings is never replaced (notes §25) - and a bank's envelope put on the dials, as the editor's load does
static void load_entry(tUaPlugin * t, int want, bool ifEmpty) {
    char path[PATH_LENGTH * 2];
    bool loaded = false;

    path[0] = '\0';
    pthread_mutex_lock(&t->loadLock);

    if (!ifEmpty || (t->layer[0].path[0] == '\0')) {
        pthread_mutex_lock(&t->listLock);
        list_refresh(t);

        if ((want >= 0) && (want < t->listCount)) {
            snprintf(path, sizeof(path), "%s/%s", t->listFolder, t->list[want]);
        }
        pthread_mutex_unlock(&t->listLock);

        if ((path[0] != '\0') && (strcmp(path, t->layer[0].path) != 0)) {
            loaded = load_sample(t, 0, path, 0, NULL, 0);
        }
    }
    pthread_mutex_unlock(&t->loadLock);

    if (loaded) {
        push_envelope_dials(t, 0, atomic_load(&t->layer[0].program));
    }
}

// The loader: a Bank the host asked for, read here, never on the host's thread
static void * loader_main(void * arg) {
    tUaPlugin *           t    = (tUaPlugin *)arg;
    const struct timespec tick = {0, LOADER_POLL_NS};

    while (atomic_load(&t->loaderRun)) {
        int want = atomic_exchange(&t->wantBank, NO_BANK);

        if (atomic_exchange(&t->wantFirst, false) && (want == NO_BANK)) {
            load_entry(t, (int)lround(atomic_load(&t->bankValue) * (BANK_LIST_MAX - 1)), true);
        }

        if (want != NO_BANK) {
            load_entry(t, want, false);
        }
        nanosleep(&tick, NULL);
    }
    return NULL;
}
#endif // SYNTHLIB_NO_EDITOR

#ifndef SYNTHLIB_NO_EDITOR

static bool host_load(void * user, int layer, const char * path, char * error, size_t errorLength) {
    synthlib_undo_label_current("Load Sample");   // SynthLib synthlibUndo notes §5

    bool ok = load_sample((tUaPlugin *)user, layer, path, 0, error, errorLength);

    if (ok) {
        push_envelope_dials(user, layer, atomic_load(&((tUaPlugin *)user)->layer[layer].program));
    }
    return ok;
}

// ---- the neighbouring bank in the folder tree - notes §20 ----------------------------------------------------------

#define TREE_ENTRIES    (4096)    // a folder's entries looked at
#define TREE_FOLDERS    (20000)   // folders looked into in one step, so a step never sweeps a whole drive

typedef struct {
    char * name;
    bool   folder;
} tTreeEntry;

static int tree_compare(const void * a, const void * b) {
    return strcasecmp(((const tTreeEntry *)a)->name, ((const tTreeEntry *)b)->name);
}

// a folder's banks and subfolders, by name; hidden ones and a bank's SamplePool passed over
static int tree_list(const char * folder, tTreeEntry * out) {
    DIR *           dir   = opendir(folder);
    struct dirent * entry;
    int             count = 0;

    if (dir == NULL) {
        return 0;
    }

    while (((entry = readdir(dir)) != NULL) && (count < TREE_ENTRIES)) {
        char        path[4200];
        struct stat st;

        if ((entry->d_name[0] == '.') || (strcasecmp(entry->d_name, "SamplePool") == 0)) {
            continue;
        }
        snprintf(path, sizeof(path), "%s/%s", folder, entry->d_name);

        if (stat(path, &st) != 0) {
            continue;
        }
        bool        folderEntry = S_ISDIR(st.st_mode);

        if (folderEntry || (S_ISREG(st.st_mode) && emu_bank_is_bank_file(entry->d_name))) {
            out[count].name   = strdup(entry->d_name);
            out[count].folder = folderEntry;
            count            += (out[count].name != NULL) ? 1 : 0;
        }
    }
    closedir(dir);
    qsort(out, (size_t)count, sizeof(out[0]), tree_compare);
    return count;
}

static void tree_free(tTreeEntry * e, int count) {
    for (int i = 0; i < count; i++) {
        free(e[i].name);
    }
}

// the first bank in a folder, depth first, from its start (direction 1) or its end (-1)
static bool tree_first(const char * folder, int direction, int * budget, char * out, size_t size) {
    tTreeEntry * e     = (--*budget > 0) ? calloc(TREE_ENTRIES, sizeof(tTreeEntry)) : NULL;
    int          count = (e != NULL) ? tree_list(folder, e) : 0;
    bool         found = false;

    for (int k = 0; (k < count) && !found; k++) {
        int  i = (direction > 0) ? k : (count - 1 - k);
        char path[4200];

        snprintf(path, sizeof(path), "%s/%s", folder, e[i].name);

        if (!e[i].folder) {
            found = snprintf(out, size, "%s", path) < (int)size;
        } else {
            found = tree_first(path, direction, budget, out, size);
        }
    }

    tree_free(e, count);
    free(e);
    return found;
}

// notes §20: the bank after (direction 1) or before (-1) this one: the rest of its folder, then up a level and on, to
// the drive's root
static bool tree_neighbour(const char * path, int direction, char * out, size_t size) {
    char current[4200];
    int  budget = TREE_FOLDERS;

    snprintf(current, sizeof(current), "%s", path);

    for ( ; ;) {
        char *       slash = strrchr(current, '/');

        if ((slash == NULL) || (slash == current)) {
            return false;
        }
        *slash = '\0';   // current is now the folder, slash + 1 the entry within it
        const char * leaf  = slash + 1;
        char         name[1024];

        snprintf(name, sizeof(name), "%s", leaf);

        if ((strcmp(current, "/Volumes") == 0) || (current[0] == '\0')) {
            return false;   // a drive's root reached
        }
        tTreeEntry * e     = calloc(TREE_ENTRIES, sizeof(tTreeEntry));
        int          count = (e != NULL) ? tree_list(current, e) : 0;
        int          at    = -1;
        bool         found = false;

        for (int i = 0; i < count; i++) {
            at = (strcasecmp(e[i].name, name) == 0) ? i : at;
        }

        for (int i = at + direction; (i >= 0) && (i < count) && !found; i += direction) {
            char next[4200];

            snprintf(next, sizeof(next), "%s/%s", current, e[i].name);
            found = !e[i].folder ? (snprintf(out, size, "%s", next) < (int)size) : tree_first(next, direction, &budget, out, size);
        }

        tree_free(e, count);
        free(e);

        if (found || (budget <= 0)) {
            return found;
        }
    }
}

// notes §12: Prev / Next through a bank's presets, when the layer plays one
static bool host_step_preset(void * user, int layer, int direction) {
    tUaPlugin *        t       = (tUaPlugin *)user;
    tUaLayer *         l       = &t->layer[layer];
    const tUaProgram * program = atomic_load(&l->program);
    uint32_t           count   = ((program != NULL) && !program->loose) ? emu_bank_preset_count(program->ref->bank) : 0u;
    tUaProgram *       next;

    if (count == 0u) {
        return false;
    }
    int64_t            to      = (int64_t)program->preset + direction;

    if ((to < 0) || (to >= (int64_t)count)) {   // notes §20: past the bank's end - the neighbouring bank, at its first or last preset
        char path[4200], error[256];
        char from[4200];

        snprintf(from, sizeof(from), "%s", emu_bank_path(program->ref->bank));

        for (int tries = 0; (tries < 64) && tree_neighbour(from, direction, path, sizeof(path)); tries++) {
            if (load_sample(t, layer, path, (direction > 0) ? 0u : UINT32_MAX, error, sizeof(error))) {
                push_envelope_dials(user, layer, atomic_load(&l->program));
                return true;
            }
            snprintf(from, sizeof(from), "%s", path);   // one that will not load is passed over
        }
    }
    next = make_program(program->ref, (uint32_t)(((to % (int64_t)count) + (int64_t)count) % (int64_t)count));

    if (next != NULL) {
        install(t, l, NULL, next);
        push_envelope_dials(user, layer, next);
    }
    return true;
}

static bool host_preset_text(void * user, int layer, char * out, size_t size) {
    const tUaProgram * program = atomic_load(&((tUaPlugin *)user)->layer[layer].program);

    if ((program == NULL) || program->loose) {
        return false;
    }
    snprintf(out, size, "P%03u of %u: %s - %u zones%s", program->preset, emu_bank_preset_count(program->ref->bank),   // notes §15: from 000, as EOS
             emu_bank_preset_name(program->ref->bank, program->preset), program->zones.zoneCount,
             (program->zones.zoneCount == 0) ? " (its samples were not found)" : "");
    return true;
}

static double host_playhead(void * user, int layer) {
    return sampler_voices_playhead(&((tUaPlugin *)user)->layer[layer].voices);
}

static double host_bank_playhead(void * user, int layer, const tEmuSample * sample) {
    return ua_bank_voices_playhead(&((tUaPlugin *)user)->layer[layer].bankVoices, sample);
}

static const tEmuPreset * host_bank_preset(void * user, int layer) {
    const tUaProgram * program = atomic_load(&((tUaPlugin *)user)->layer[layer].program);

    return ((program == NULL) || program->loose) ? NULL : &program->zones;
}

// uaDraw notes §23: C1 (E-mu's name for key 36) at velocity 100 until a note comes
static void host_struck(void * user, int layer, uint8_t * note, uint8_t * velocity) {
    uint32_t s = atomic_load(&((tUaPlugin *)user)->layer[layer].struck);

    *note     = (s & STRUCK) ? (uint8_t)(s & 0x7F) : 36;
    *velocity = (s & STRUCK) ? (uint8_t)((s >> 8) & 0x7F) : 100;
}

static const tSamplerSample * host_sample(void * user, int layer) {
    return atomic_load(&((tUaPlugin *)user)->layer[layer].sample);
}

static const char * host_path(void * user, int layer) {
    return ((tUaPlugin *)user)->layer[layer].path;
}

static void host_audition(void * user, int layer, bool stack) {
    atomic_store(&((tUaPlugin *)user)->audition, stack ? layer + UA_LAYERS : layer);
}

// Through the host, as an edit of each, so it sees the change (and can undo it)
static void host_reset(void * user, int layer) {
    for (uint32_t id = 0; id < kUaParamCount; id++) {
        synthlib_plugin_param_edited(user, global_id((uint32_t)layer, id), gUaParams[id].defaultNormalized);
    }
}

// notes §8: the layer back to empty - its sample retired like a replaced one, its settings left alone
static void host_clear(void * user, int layer) {
    synthlib_undo_label_current("Clear Layer");   // SynthLib synthlibUndo notes §5

    tUaPlugin * t = (tUaPlugin *)user;

    t->layer[layer].path[0] = '\0';
    install_sample(t, &t->layer[layer], NULL);
    synthlib_log_line("layer %d: cleared", layer + 1);
}

static bool host_oversampling(void * user) {
    return atomic_load(&((tUaPlugin *)user)->oversample);
}

static bool host_tails(void * user) {
    return atomic_load(&((tUaPlugin *)user)->tails);
}

static void host_set_tails(void * user, bool on) {
    atomic_store(&((tUaPlugin *)user)->tails, on);
}

static void host_set_oversampling(void * user, bool on) {
    set_oversampling((tUaPlugin *)user, on);
}

static const tUaSampleHost gSampleHost = {
    .load         = host_load,         .sample          = host_sample,           .path = host_path, .audition = host_audition, .reset = host_reset, .clear = host_clear,
    .oversampling = host_oversampling, .setOversampling = host_set_oversampling,
    .tails        = host_tails,        .setTails        = host_set_tails,
    .stepPreset   = host_step_preset,  .presetText      = host_preset_text,
    .bankPreset   = host_bank_preset,  .struck          = host_struck,
    .playhead     = host_playhead,     .bankPlayhead    = host_bank_playhead,
};

// The editor is SynthLib's synthlibPanelUi with UltraAlike's part added (uaDraw.c); a dial's edit goes to the shown
// layer's copy of its parameter, by the panel's parameter base
static void ua_panel_init(void) {
    ua_draw_set_pages(gUaPages, gUaPageCount);
    ua_draw_init();
    ua_draw_set_host(&gSampleHost);
}

static void ua_panel_sync(void * user) {
    tUaPlugin * t = (tUaPlugin *)user;

    ua_draw_set_user(user);

    for (uint32_t layer = 0; layer < UA_LAYERS; layer++) {
        free_acknowledged(t, &t->layer[layer]);

        for (uint32_t id = 0; id < kUaParamCount; id++) {
            synthlib_panel_ui_set_value(global_id(layer, id), synthlib_plugin_param_value(user, global_id(layer, id)));
        }
    }
}

static const tSynthLibPanel      gPanel = {
    .canvasWidth  = UA_CANVAS_W,
    .init         = ua_panel_init,
    .sync         = ua_panel_sync,
    .frame        = synthlib_panel_ui_frame,
    .press        = synthlib_panel_ui_press,
    .dragBy       = synthlib_panel_ui_drag_by,
    .keepsPointer = synthlib_panel_ui_keeps_pointer,
    .dragTo       = synthlib_panel_ui_drag_to,
    .release      = synthlib_panel_ui_release,
    .scroll       = synthlib_panel_ui_scroll,
    .key          = synthlib_panel_ui_key,
    .pointer      = ua_draw_set_mouse,
    .menuActive   = synthlib_panel_ui_menu_active,
};

static void * ua_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height) {
    (void)desc;
    return synthlib_panel_view_create(&gPanel, inst, width, height);
}

#endif // SYNTHLIB_NO_EDITOR

static const tSynthLibBus        gOutputs[1] = {{"Out", 2, false, true}};

static const tSynthLibPluginDesc gDescriptor = {
    .name               = "UltraAlike",
    .vendor             = "Chris Purusha",
    .url                = "https://github.com/chrispurusha/AllAlike",
    .email              = "",
    .version            = UA_VERSION_STRING,

    .isInstrument       = true,
    .vst3SubCategory    = "Instrument|Sampler",
    .outputs            = gOutputs,
    .numOutputs         =                                          1,
    .wantsMidiIn        = true,
    .wantsTransport     = true,   // notes §26: the host tempo and song position
    .wantsBypass        = true,

    .vst3ProcessorUid   = gProcessorUid,
    .vst3ControllerUid  = gControllerUid,
    .auType             = UA_AU_TYPE,
    .auSubType          = UA_AU_SUBTYPE,
    .auManufacturer     = UA_AU_MANUFACTURER,
    .auVersion          = UA_AU_VERSION,
    .auBundleId         = UA_AU_BUNDLE_ID,

    .params             = gAllParams,
    .numParams          = PARAMS_TOTAL,

#ifndef SYNTHLIB_NO_EDITOR
    .editorDefaultWidth = UA_CANVAS_W,
    .editorMinWidth     = UA_CANVAS_W * 0.75,
    .editorMaxWidth     = UA_CANVAS_W * 2.0,
    .editorAspect       = UA_CANVAS_W / UA_CANVAS_H,
#endif

    .cb                 = {
        .create         = ua_create,
        .destroy        = ua_destroy,
        .prepare        = ua_prepare,
        .setActive      = ua_set_active,
        .process        = ua_process,
        .noteOn         = ua_note_on,
        .noteOff        = ua_note_off,
        .setParam       = ua_set_param,
        .paramPoints    = ua_param_points,
        .getParam       = ua_get_param,
        .paramText      = ua_param_text_cb,
        .getState       = ua_get_state,
        .setState       = ua_set_state,
        .latencySamples = ua_latency,
#ifndef SYNTHLIB_NO_EDITOR
        .createView     = ua_create_view,
#endif
    }
};

static const tSynthLibPluginSet  gSet = {
    .variants = &gDescriptor,
    .count    = 1
};

static const tSynthLibPluginSet * plugin_variants(void) {
    pthread_once(&gParamsOnce, build_params);
    return &gSet;
}

SYNTHLIB_PLUGIN_REGISTER(plugin_variants, "ultraalike")
