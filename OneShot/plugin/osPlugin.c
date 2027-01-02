/*
 * OneShot - a one-sample player, as a VST3 and Audio Unit instrument.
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
// Notes: Docs/code-notes/osPlugin.md - "// notes §k" refers there.

#include <dirent.h>
#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#ifdef SYNTHLIB_NO_EDITOR
#include <unistd.h>   // access()
#endif

#include "synthlibPlugin.h"
#include "synthlibFolder.h"
#include "synthlibUndo.h"
#include "synthlibPluginFiles.h"
#include "synthlibLog.h"
#include "synthlibTypes.h"
#include "samplerCache.h"
#ifndef SYNTHLIB_NO_EDITOR   // notes §14: the MPC build has no editor
#include "synthlibPanelView.h"
#include "synthlibPanelUi.h"
#include "osDraw.h"
#include "osBrowse.h"
#include "osPrefs.h"
#include "osPreset.h"
#endif
#include "osBody.h"
#include "layerFx.h"
#include "osMaster.h"
#include "meterView.h"   // the levels' type; the MPC build draws none
#include "osParams.h"
#include "samplerSample.h"
#include "samplerVoice.h"
#include "samplerResample.h"

// touch /tmp/oneshot-log, read /tmp/oneshot.log - see SynthLib's plugin/synthlibLog.h.

#ifndef OS_VERSION_STRING
#define OS_VERSION_STRING    "0.1.0"
#endif

#ifndef OS_AU_VERSION
#define OS_AU_VERSION    (0x00000100)
#endif

// THESE MAY NEVER CHANGE: a saved project finds the plug-in by them.
static const uint8_t gProcessorUid[16]  = {0x2C, 0xCF, 0x91, 0x2E, 0x75, 0x8C, 0x40, 0xE2, 0x84, 0x24, 0xBA, 0x80, 0x60, 0x09, 0x4E, 0xFB};
static const uint8_t gControllerUid[16] = {0x9E, 0xD2, 0xE2, 0x78, 0xA1, 0xAD, 0x43, 0x41, 0xB0, 0x66, 0x1C, 0x2F, 0xE0, 0x22, 0x67, 0xDA};

// THESE MUST MATCH do-plugin - the bundle identifier especially
#define FOUR_CC(a, b, c, d)    (((uint32_t)(a) << 24) | ((uint32_t)(b) << 16) | ((uint32_t)(c) << 8) | (uint32_t)(d))
#define OS_AU_TYPE              FOUR_CC('a', 'u', 'm', 'u')
#define OS_AU_SUBTYPE           FOUR_CC('O', 'n', 'S', 'h')
#define OS_AU_MANUFACTURER      FOUR_CC('C', 'P', 'u', 'r')
#define OS_AU_BUNDLE_ID         "com.chrispurusha.oneshot.au"

#define MAX_EVENTS              (256)
#define MAX_RETIRED             (64)
#define AUDITION_VELOCITY       (0.8f)
#define PATH_LENGTH             (2048)
#define SAMPLE_PARAM            (OS_LAYERS * OS_LAYER_STRIDE) // notes §13: the Sample list, outside every layer
#define SAMPLE_LIST_MAX         (128)
#define NO_SAMPLE               (-1)
#define LIST_RESCAN_SECONDS     (2)
#define LOADER_POLL_NS          (20000000L)
#define CLIP_HOLD_S             (1.5)
// notes §20a: a Drum layer's strikes - the whole one is the sample, the others its takes
#define STRIKE_STEPS            (8)     // from velocity 127 down
#define STRIKE_STEP             (16.0)
#define STRIKES                 (STRIKE_STEPS * STRIKE_VARIATIONS)
#ifdef SYNTHLIB_NO_EDITOR
#define STRIKE_VARIATIONS       (1)     // the MPC's circuit renders are slow
#else
#define STRIKE_VARIATIONS       (3)
#endif
#define CUT_VELOCITY_NONE       (160)   // the middle step
#define STRIKE_WAIT_PASSES      (10)    // of the loader, unchanged, before it renders one
_Static_assert(STRIKES <= SAMPLER_TAKES, "a take for every strike");

#define AUDITION_WAIT_PASSES    (8)  // notes §21: passes of the loader a preset's edits are given to arrive

typedef struct {
    uint32_t offset;
    uint8_t  note;
    bool     on;
    float    velocity;
} tOsEvent;

// notes §1: a sample replaced while the audio thread may still be playing it
typedef struct {
    tSamplerSample * sample;
    uint32_t         generation; // freed once the audio thread has acknowledged this generation
} tRetired;

// notes §6: one of the four layers - all a one-sample instance was, with its own sample, settings and voices
typedef struct {
    tSamplerVoices         voices;
    _Atomic double         values[kOsParamCount]; // normalized

    _Atomic(tSamplerSample *) sample;             // the one notes play; swapped by the main thread
    _Atomic uint32_t       generation;            // bumped after each swap
    _Atomic uint32_t       acknowledged;          // the audio thread: no voice plays anything older
    tRetired               retired[MAX_RETIRED];  // main thread
    uint32_t               retiredCount;
    const tSamplerSample * playing;               // audio thread: the sample its voices were last given

    char                   path[PATH_LENGTH];     // main thread: kept when the file cannot be read
    tLayerFxState          fx;                    // notes §9: the layer's filter and saturation, after its voices
    tSamplerCacheRequest   prefetched;            // audio thread: the last root pitch asked for
    double                 prefetchedSetting[3];  // and the Stretch, Sync and Base it was asked at

    // notes §16: the loader's - the body it last installed and what it was made from
    const tSamplerSample * bodyInstalled;
    double                 bodyValues[kOsParamCount];
    double                 bodyMadeAt[3];        // rate, Anti-alias, Precision
    uint32_t               bodyWave;             // the serial of the wave it was made with, 0 for none
    _Atomic bool           making;               // notes §23: a Body or Drum sample is being made, for the panel

    // notes §20a: the Drum layer's strikes
    _Atomic uint32_t       strikesWanted;        // a bit each: the audio thread asks, the loader renders
    int                    strikesWait;          // the loader's
    int                    struck;               // audio thread: the variation played last
    uint32_t               random;
    double                 hit;                  // osParams notes §20: the last note's velocity, 0..1

    // notes §19: the Drive wave - under waveLock
    char                   wavePath[PATH_LENGTH];
    tSamplerSample *       wave;
} tOsLayer;

#define NO_AUDITION    (-1)

typedef struct {
    tOsLayer         layer[OS_LAYERS];
    double           hostRate;
    double           hostTempo;                  // audio thread: the host's, kept when it stops sending one
    tOsEvent         events[MAX_EVENTS];
    uint32_t         eventCount;
    _Atomic int      audition;                   // notes §6: a layer, + OS_LAYERS for the stack; NO_AUDITION
    _Atomic int      auditionWhenMade;           // notes §21: the same, played once the made layers are made
    _Atomic uint32_t makes;                      // made samples installed, so the loader can tell a quiet pass

    tSamplerCache    cache;                      // notes §4: resampled copies for every layer, built by its one thread
    _Atomic(const tSamplerSample *) borrowed;    // the sample the cache's thread is reading; never freed under it
    _Atomic bool     oversample;                 // notes §10: saturation at 2x, every layer LAYER_FX_LATENCY late
    bool             oversampling;               // audio thread: what it last ran with
    _Atomic bool     minimumPhase;               // notes §18: the oversampling's filters, minimum phase: no latency
    bool             ranMinimumPhase;            // audio thread: what it last ran with
    _Atomic bool     tails;                      // notes §12: a new sample lets the old one's notes release
    _Atomic int      tab;                        // osDraw notes §28: the editor's tab, saved with the project
    char             presetPath[PATH_LENGTH];    // osDraw notes §22: the preset last loaded or saved, under loadLock; saved
    tSynthLibLevels  levels;                     // notes §22: what leaves the plug-in, for the panel's scope and meters
    _Atomic bool     clipped;                    // the audio thread saw full scale; the panel holds the lamp
    double           clipUntil;

    pthread_mutex_t  loadLock;                   // notes §13: the host's thread and the loader both load
    pthread_mutex_t  listLock;
    char             listFolder[PATH_LENGTH];    // what the Sample list lists, and when it last looked
    time_t           listedAt;
    char *           list[SAMPLE_LIST_MAX];      // relative to listFolder, sorted
    int              listCount;
    _Atomic double   sampleValue;                // the Sample parameter, normalized
    _Atomic int      wantSample;                 // the audio thread asks, the loader loads; NO_SAMPLE
    _Atomic bool     wantFirst;                  // notes §15: the Sample's own value, until a host sets one or a state brings one
    _Atomic bool     loaderRun;
    pthread_t        loader;
    bool             loaderStarted;

    _Atomic double   global[kOsGlobalCount];     // notes §17: the Global tab, normalized
    tOsMasterState   master;                     // audio thread
    tLayerFxState    masterFx;                   // notes §17: the Global saturation
    bool             masterOversampling;         // audio thread: what it last ran with
    _Atomic double   bodyRate;                   // the host's rate, for the loader
    pthread_mutex_t  waveLock;                   // notes §19: a wave is not swapped while a body is made from it

#ifndef SYNTHLIB_NO_EDITOR
    // notes §28: the browser's preview - the panel asks, the loader reads and frees, the audio thread plays
    char             previewPath[PATH_LENGTH];   // under listLock
    _Atomic bool     previewAsked;
    _Atomic bool     previewStop;
    _Atomic bool     previewFailed;
    _Atomic bool     previewing;                 // for the panel
    _Atomic(tSamplerSample *) previewNext;       // the loader's to the audio thread
    _Atomic(tSamplerSample *) previewDone;       // and back, to be freed
    tSamplerSample * preview;                    // audio thread
    double           previewAt;
    double           previewGain;                // 1, or on its way to 0
    bool             previewEnding;
    _Atomic bool     browsing;                   // osBrowse notes §1
#endif
} tOsPlugin;

// ---- parameters: every layer's - notes §6 ------------------------------------------------------------------

#define GLOBALS_AT    ((OS_LAYERS * kOsParamCount) + 1)
static tSynthLibParam gAllParams[GLOBALS_AT + kOsGlobalCount];   // + the Sample list, then the Global tab's
static char           gTitles[OS_LAYERS * kOsParamCount][2][48];
static pthread_once_t gParamsOnce = PTHREAD_ONCE_INIT;

// Layer n's copy of each parameter: its id moved up by n x OS_LAYER_STRIDE, its names numbered
static void build_params(void) {
    for (uint32_t layer = 0; layer < OS_LAYERS; layer++) {
        for (uint32_t id = 0; id < kOsParamCount; id++) {
            uint32_t         at = (layer * kOsParamCount) + id;
            tSynthLibParam * p  = &gAllParams[at];

            *p            = gOsParams[id];
            p->id         = (layer * OS_LAYER_STRIDE) + id;
            snprintf(gTitles[at][0], sizeof(gTitles[at][0]), "%u %s", layer + 1, gOsParams[id].title);
            snprintf(gTitles[at][1], sizeof(gTitles[at][1]), "%u %s", layer + 1, gOsParams[id].shortTitle);
            p->title      = gTitles[at][0];
            p->shortTitle = gTitles[at][1];
        }
    }

    gAllParams[OS_LAYERS * kOsParamCount] = (tSynthLibParam){
        .id                = SAMPLE_PARAM,
        .title             = "Sample",
        .shortTitle        = "Sample",
        .unit              = eSynthLibUnitGeneric,
        .plainMin          = 0.0,
        .plainMax          = SAMPLE_LIST_MAX - 1,
        .defaultNormalized = 0.0,
        .stepCount         = SAMPLE_LIST_MAX - 1,
        .midiControl       = SYNTHLIB_MIDI_NONE,
        .flags             = SYNTHLIB_PARAM_PROGRAM | SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE,
    };

    for (uint32_t i = 0; i < kOsGlobalCount; i++) {
        gAllParams[GLOBALS_AT + i] = gOsGlobals[i];
    }
}

// notes §17: a Global tab's id, and which of them
static bool global_index(uint32_t globalId, uint32_t * index) {
    *index = globalId - OS_GLOBAL_BASE;
    return (globalId >= OS_GLOBAL_BASE) && (*index < kOsGlobalCount);
}

// A host id's layer and parameter; false for an id that is neither
static bool split_id(uint32_t globalId, uint32_t * layer, uint32_t * id) {
    *layer = globalId / OS_LAYER_STRIDE;
    *id    = globalId % OS_LAYER_STRIDE;
    return (*layer < OS_LAYERS) && (*id < kOsParamCount);
}

static uint32_t global_id(uint32_t layer, uint32_t id) {
    return (layer * OS_LAYER_STRIDE) + id;
}

// ---- the samples, across threads - notes §1 -----------------------------------------------------------------

static void free_acknowledged(tOsPlugin * t, tOsLayer * l) {
    uint32_t ack  = atomic_load(&l->acknowledged);
    uint32_t keep = 0;

    for (uint32_t i = 0; i < l->retiredCount; i++) {
        if (((int32_t)(ack - l->retired[i].generation) >= 0) && (l->retired[i].sample != atomic_load(&t->borrowed))) {
            sampler_sample_free(l->retired[i].sample);
        } else {
            l->retired[keep++] = l->retired[i];
        }
    }

    l->retiredCount = keep;
}

static void install_sample(tOsPlugin * t, tOsLayer * l, tSamplerSample * sample) {
    tSamplerSample * old        = atomic_exchange(&l->sample, sample);
    uint32_t         generation = atomic_fetch_add(&l->generation, 1) + 1;

    free_acknowledged(t, l);

    if (old == NULL) {
        return;
    }

    if (l->retiredCount < MAX_RETIRED) {
        l->retired[l->retiredCount++] = (tRetired){
            old, generation
        };
    } else {
        synthlib_log_line("retire list full - %s left in memory", old->path);   // never freed under the audio thread
    }
}

static bool load_sample_locked(tOsPlugin * t, int layer, const char * path, char * error, size_t errorLength) {
    char             unused[512];
    tOsLayer *       l      = &t->layer[layer];
    tSamplerSample * sample = sampler_sample_load(path, (error != NULL) ? error : unused, (error != NULL) ? errorLength : sizeof(unused));

    if (sample == NULL) {
        synthlib_log_line("layer %d: could not load %s: %s", layer + 1, path, (error != NULL) ? error : unused);
        return false;
    }
    snprintf(l->path, sizeof(l->path), "%s", path);
    install_sample(t, l, sample);
    synthlib_log_line("layer %d: loaded %s: %u frames, %u ch, %.0f Hz", layer + 1, path, sample->frames, sample->channels, sample->rate);
    return true;
}

// notes §13: from the host's thread or the loader's, one at a time
static bool load_sample(tOsPlugin * t, int layer, const char * path, char * error, size_t errorLength) {
    pthread_mutex_lock(&t->loadLock);
    bool loaded = load_sample_locked(t, layer, path, error, errorLength);

    pthread_mutex_unlock(&t->loadLock);
    return loaded;
}

// ---- the Sample list - notes §13 ----------------------------------------------------------------------------

static int compare_names(const void * a, const void * b) {
    return strcasecmp(*(char *const *)a, *(char *const *)b);
}

// The folder the list lists: on the MPC always the drive's own, on the desktop the first layer's sample's
static bool list_root(tOsPlugin * t, char * out, size_t len) {
#ifdef SYNTHLIB_NO_EDITOR
    char dir[PATH_LENGTH];

    (void)t;

    if (!synthlib_plugin_library_dir((const void *)list_root, 4, dir, sizeof(dir))) {
        return false;
    }
    snprintf(out, len, "%s/AllAlike Samples", dir);
    (void)mkdir(out, 0755);
    snprintf(out, len, "%s/AllAlike Samples/OneShot", dir);

    if ((mkdir(out, 0755) == 0) || (access(out, F_OK) == 0)) {
        char   readMe[PATH_LENGTH + 32];
        FILE * f;

        snprintf(readMe, sizeof(readMe), "%s/Read Me.txt", out);

        if ((access(readMe, F_OK) != 0) && ((f = fopen(readMe, "w")) != NULL)) {
            fputs("WAV and AIFF files put here, or in a folder here, are OneShot's programs, in name order - the first 128.\n", f);
            fclose(f);
        }
    }
    return true;
#else
    char         path[PATH_LENGTH];
    const char * slash;

    pthread_mutex_lock(&t->loadLock);
    snprintf(path, sizeof(path), "%s", t->layer[0].path);
    pthread_mutex_unlock(&t->loadLock);
    slash = strrchr(path, '/');

    if (slash == NULL) {
        return false;
    }
    snprintf(out, len, "%.*s", (int)(slash - path), path);
    return true;
#endif
}

static void list_add(tOsPlugin * t, const char * sub, const char * name) {
    char entry[PATH_LENGTH];

    if ((t->listCount >= SAMPLE_LIST_MAX) || (name[0] == '.') || !sampler_sample_is_audio_file(name)) {
        return;
    }
    snprintf(entry, sizeof(entry), "%s%s%s", sub, (sub[0] != '\0') ? "/" : "", name);
    t->list[t->listCount] = strdup(entry);
    t->listCount         += (t->list[t->listCount] != NULL) ? 1 : 0;
}

// Its audio files and those one folder down. Under listLock
static void list_refresh(tOsPlugin * t) {
    char            root[PATH_LENGTH];
    DIR *           dir;
    struct dirent * e;

    if (!list_root(t, root, sizeof(root))) {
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

// notes §15: the sample the Sample parameter shows, loaded if the first layer still has none - checked and loaded under one lock,
// so a sample a saved state brings is never replaced
static void load_first(tOsPlugin * t) {
    char path[PATH_LENGTH * 2];
    int  want = (int)lround(atomic_load(&t->sampleValue) * (SAMPLE_LIST_MAX - 1));

    path[0] = '\0';
    pthread_mutex_lock(&t->listLock);   // not under loadLock: on the desktop list_root() takes it (notes §15)
    list_refresh(t);

    if (want < t->listCount) {
        snprintf(path, sizeof(path), "%s/%s", t->listFolder, t->list[want]);
    }
    pthread_mutex_unlock(&t->listLock);

    if (path[0] == '\0') {
        return;
    }
    pthread_mutex_lock(&t->loadLock);

    if (t->layer[0].path[0] == '\0') {   // checked again here, so a state restored meanwhile is kept
        (void)load_sample_locked(t, 0, path, NULL, 0);
    }
    pthread_mutex_unlock(&t->loadLock);
}

// notes §19: a layer's Drive wave - read here, swapped under waveLock; an empty path takes it away
static bool load_wave(tOsPlugin * t, int layer, const char * path, char * error, size_t errorLength) {
    tOsLayer *       l    = &t->layer[layer];
    tSamplerSample * wave = NULL;

    if ((path != NULL) && (path[0] != '\0')) {
        wave = sampler_sample_load(path, error, errorLength);

        if (wave == NULL) {
            return false;
        }
    }
    pthread_mutex_lock(&t->waveLock);
    tSamplerSample * old  = l->wave;

    l->wave = wave;
    snprintf(l->wavePath, sizeof(l->wavePath), "%s", (wave != NULL) ? path : "");
    pthread_mutex_unlock(&t->waveLock);
    sampler_sample_free(old);
    return true;
}

// notes §16: the made sample in place of whatever the layer plays, unless something was loaded meanwhile
static void install_made(tOsPlugin * t, tOsLayer * l, const tSamplerSample * now, tSamplerSample * sample, const double values[kOsParamCount],
                         const double madeAt[3], uint32_t waveSerial) {
    pthread_mutex_lock(&t->loadLock);

    if (atomic_load(&l->sample) == now) {
        install_sample(t, l, sample);
        atomic_fetch_add(&t->makes, 1u);
        l->bodyInstalled = sample;
        memcpy(l->bodyValues, values, sizeof(double) * kOsParamCount);
        memcpy(l->bodyMadeAt, madeAt, sizeof(double) * 3);
        l->bodyWave      = waveSerial;
    } else {
        sampler_sample_free(sample);
    }
    pthread_mutex_unlock(&t->loadLock);
}

// osParams notes §17: a Drum layer's strike, rendered from its circuit at the host's rate
static tSamplerSample * render_drum(const double values[kOsParamCount], double rate, double velocity, int variation) {
    tOsDrum          drum;

    os_drum_settings(values, &drum);
    drum.velocity  = velocity;
    drum.variation = variation;
    uint32_t         frames = os_drum_frames(&drum, rate);
    float *          data   = (float *)calloc(frames, sizeof(float));

    if (data == NULL) {
        return NULL;
    }
    uint32_t         used   = os_drum_render(&drum, rate, data, frames);
    float            level  = (float)os_drum_level(values[kOsParamDrumLevel]);

    if (used == 0) {   // no memory: a moment of silence, so the layer is still a Drum one
        used = 1;
    }

    for (uint32_t i = 0; i < used; i++) {
        data[i] *= level;
    }

    tSamplerSample * sample = sampler_sample_adopt(data, used, rate);

    if (sample != NULL) {
        sample->made = true;
        snprintf(sample->path, sizeof(sample->path), "Drum");
    }
    return sample;
}

static void update_drum(tOsPlugin * t, int layer, const double values[kOsParamCount], const double madeAt[3], const tSamplerSample * now) {
    tSamplerSample * sample = render_drum(values, madeAt[0], 127.0, 0);

    if (sample != NULL) {
        install_made(t, &t->layer[layer], now, sample, values, madeAt, 0);
    }
}

// notes §20a: one more of the strikes the notes asked for, once the dials have been still a moment
static void update_strikes(tOsPlugin * t, tOsLayer * l, tSamplerSample * now) {
    uint32_t wanted = atomic_load(&l->strikesWanted);
    uint32_t serial = now->serial;

    for (uint32_t i = 1; i < STRIKES; i++) {
        if (((wanted >> i) & 1u) && (atomic_load(&now->take[i]) == NULL)) {
            tSamplerSample * strike = render_drum(l->bodyValues, l->bodyMadeAt[0], 127.0 - (STRIKE_STEP * (i / STRIKE_VARIATIONS)), (int)(i % STRIKE_VARIATIONS));

            if (strike == NULL) {
                return;
            }
            pthread_mutex_lock(&t->loadLock);

            if ((atomic_load(&l->sample) == now) && (now->serial == serial)) {
                sampler_sample_give_take(now, i, strike);
            } else {
                sampler_sample_free(strike);
            }
            pthread_mutex_unlock(&t->loadLock);
            return;
        }
    }
}

// osParams notes §19: a Perc layer's sample
static void update_perc(tOsPlugin * t, int layer, const double values[kOsParamCount], const double madeAt[3], const tSamplerSample * now) {
    tOsPerc          perc;

    os_perc_settings(values, &perc);
    uint32_t         frames = os_perc_frames(&perc, madeAt[0]);
    float *          data   = (float *)calloc(frames, sizeof(float));

    if (data == NULL) {
        return;
    }
    float            level  = (float)os_perc_level(values[kOsParamPercLevel]);

    os_perc_render(&perc, madeAt[0], data, frames);

    for (uint32_t i = 0; i < frames; i++) {
        data[i] *= level;
    }

    tSamplerSample * sample = sampler_sample_adopt(data, frames, madeAt[0]);

    if (sample == NULL) {
        return;
    }
    sample->made = true;
    snprintf(sample->path, sizeof(sample->path), "Perc");
    install_made(t, &t->layer[layer], now, sample, values, madeAt, 0);
}

// notes §16: a Body layer's sample, made again when anything it is made from changes - on the loader's thread
static void update_body(tOsPlugin * t, int layer) {
    tOsLayer *       l         = &t->layer[layer];
    double           values[kOsParamCount];
    double           madeAt[3] = {
        atomic_load(&t->bodyRate), lround(atomic_load(&t->global[kOsGlobalAntiAlias])), lround(atomic_load(&t->global[kOsGlobalPrecision]))
    };

    for (uint32_t id = 0; id < kOsParamCount; id++) {
        values[id] = atomic_load(&l->values[id]);
    }

    pthread_mutex_lock(&t->loadLock);
    tSamplerSample * now       = atomic_load(&l->sample);

    if (!os_is_made(values)) {
        if ((now != NULL) && now->made) {   // back to the file it had
            if ((l->path[0] == '\0') || !load_sample_locked(t, layer, l->path, NULL, 0)) {
                install_sample(t, l, NULL);
            }
        }
        l->bodyInstalled = NULL;
        pthread_mutex_unlock(&t->loadLock);
        return;
    }
    bool             same      = (now != NULL) && (now == l->bodyInstalled) && (values[kOsParamSource] == l->bodyValues[kOsParamSource]);

    if (os_is_drum(values) || os_is_perc(values)) {   // osParams notes §17, §19
        bool drum  = os_is_drum(values);
        bool fresh = same && (drum ? os_drum_same(values, l->bodyValues) : os_perc_same(values, l->bodyValues)) && (madeAt[0] == l->bodyMadeAt[0]);

        pthread_mutex_unlock(&t->loadLock);

        if (fresh) {
            if (drum && (++l->strikesWait > STRIKE_WAIT_PASSES)) {
                l->strikesWait = STRIKE_WAIT_PASSES;
                update_strikes(t, l, now);
            }
        } else {
            l->strikesWait = 0;
            atomic_store(&l->making, true);

            if (drum) {
                update_drum(t, layer, values, madeAt, now);
            } else {
                update_perc(t, layer, values, madeAt, now);
            }
            atomic_store(&l->making, false);
        }
        return;
    }
    bool             fresh      = same && os_body_same(values, l->bodyValues) && (memcmp(madeAt, l->bodyMadeAt, sizeof(madeAt)) == 0);

    pthread_mutex_unlock(&t->loadLock);
    pthread_mutex_lock(&t->waveLock);   // notes §19: held while the body is made from the wave
    uint32_t         waveSerial = (l->wave != NULL) ? l->wave->serial : 0;

    if (fresh && (waveSerial == l->bodyWave)) {
        pthread_mutex_unlock(&t->waveLock);
        return;
    }
    tOsBody          body;

    atomic_store(&l->making, true);   // notes §23; every return below clears it
    os_body_settings(values, &body);

    if (l->wave != NULL) {
        body.wave       = l->wave->data[0];
        body.waveFrames = l->wave->frames;
    }

    if (madeAt[2] < 0.5) {   // notes §17: Precision 32-bit
        os_body_round(&body);
        body.floatMath = true;
    }
    uint32_t         frames     = os_body_frames(&body, madeAt[0]);
    float *          data       = (float *)calloc(frames, sizeof(float));

    if (data == NULL) {
        pthread_mutex_unlock(&t->waveLock);
        atomic_store(&l->making, false);
        return;
    }

    if ((madeAt[1] < 0.5) || !os_body_render_clean(&body, madeAt[0], data, frames)) {
        os_body_render(&body, madeAt[0], data, frames);
    }
    pthread_mutex_unlock(&t->waveLock);
    float            level      = (float)os_body_level(values[kOsParamBodyLevel]);       // notes §16: before the layer's stages and the Global tab's

    for (uint32_t i = 0; i < frames; i++) {
        data[i] *= level;
    }

    tSamplerSample * sample     = sampler_sample_adopt(data, frames, madeAt[0]);

    if (sample != NULL) {
        sample->made = true;
        snprintf(sample->path, sizeof(sample->path), "Body");
        install_made(t, l, now, sample, values, madeAt, waveSerial);
    }
    atomic_store(&l->making, false);
}

#ifndef SYNTHLIB_NO_EDITOR
#define PREVIEW_FADE_S    (0.005)

// notes §28, the loader's half
static void update_preview(tOsPlugin * t) {
    char             path[PATH_LENGTH];
    char             error[512];

    sampler_sample_free(atomic_exchange(&t->previewDone, NULL));

    if (!atomic_exchange(&t->previewAsked, false)) {
        return;
    }
    pthread_mutex_lock(&t->listLock);
    snprintf(path, sizeof(path), "%s", t->previewPath);
    pthread_mutex_unlock(&t->listLock);

    tSamplerSample * sample = (path[0] != '\0') ? sampler_sample_load(path, error, sizeof(error)) : NULL;

    atomic_store(&t->previewFailed, (path[0] != '\0') && (sample == NULL));

    if (sample == NULL) {
        sampler_sample_free(atomic_exchange(&t->previewNext, NULL));
        atomic_store(&t->previewing, false);
        atomic_store(&t->previewStop, true);
        return;
    }
    sampler_sample_free(atomic_exchange(&t->previewNext, sample));   // one the audio thread never took
}

// and the audio thread's: the file as it is, at the Global level; the one before it fades first
static void play_preview(tOsPlugin * t, double level, float * left, float * right, uint32_t frames) {
    if (atomic_exchange(&t->previewStop, false)) {
        t->previewEnding = true;
    }

    for (uint32_t i = 0; i < frames; i++) {
        tSamplerSample * s = t->preview;

        t->previewEnding = t->previewEnding || (atomic_load_explicit(&t->previewNext, memory_order_relaxed) != NULL);

        if ((s != NULL) && ((t->previewAt >= (double)s->frames) || (t->previewGain <= 0.0))) {
            if (atomic_load(&t->previewDone) != NULL) {
                return;   // the loader has the last one still to free
            }
            atomic_store(&t->previewDone, s);
            t->preview = s = NULL;
            atomic_store(&t->previewing, atomic_load(&t->previewNext) != NULL);
        }

        if (s == NULL) {
            t->preview       = s = atomic_exchange(&t->previewNext, NULL);
            t->previewAt     = 0.0;
            t->previewGain   = 1.0;
            t->previewEnding = false;

            if (s == NULL) {
                return;
            }
        }
        double step = s->rate / t->hostRate;
        float  l = 0.0f, r = 0.0f;

        sampler_resample_read2(s->data[0], s->data[1], s->frames, t->previewAt, sampler_resample_cutoff(step), &l, &r);
        t->previewAt   += step;
        t->previewGain -= t->previewEnding ? (1.0 / (PREVIEW_FADE_S * t->hostRate)) : 0.0;
        left[i]        += (float)(l * level * fmax(0.0, t->previewGain));

        if (right != NULL) {
            right[i] += (float)(r * level * fmax(0.0, t->previewGain));
        }
    }
}

#endif // SYNTHLIB_NO_EDITOR

// The loader: a Sample the audio thread asked for, read here, never there
static void * loader_main(void * arg) {
    tOsPlugin *           t      = (tOsPlugin *)arg;
    const struct timespec tick   = {0, LOADER_POLL_NS};
    int                   waited = 0;

    while (atomic_load(&t->loaderRun)) {
        int  want = atomic_exchange(&t->wantSample, NO_SAMPLE);
        char path[PATH_LENGTH * 2];

        path[0] = '\0';

        if (atomic_exchange(&t->wantFirst, false) && (want == NO_SAMPLE)) {
            load_first(t);
        }

        if (want != NO_SAMPLE) {
            pthread_mutex_lock(&t->listLock);
            list_refresh(t);

            if (want < t->listCount) {
                snprintf(path, sizeof(path), "%s/%s", t->listFolder, t->list[want]);
            }
            pthread_mutex_unlock(&t->listLock);
        }

        if ((path[0] != '\0') && (strcmp(path, t->layer[0].path) != 0)) {
            (void)load_sample(t, 0, path, NULL, 0);
        }
        uint32_t makes = atomic_load(&t->makes);

        for (int i = 0; i < OS_LAYERS; i++) {
            update_body(t, i);
        }

#ifndef SYNTHLIB_NO_EDITOR
        update_preview(t);
#endif

        // notes §21: a preset's audition waits for its edits to arrive and its made layers to be made
        if (atomic_load(&t->auditionWhenMade) != NO_AUDITION) {
            if (waited < AUDITION_WAIT_PASSES) {
                waited++;
            } else if (atomic_load(&t->makes) == makes) {
                atomic_store(&t->audition, atomic_exchange(&t->auditionWhenMade, NO_AUDITION));
                waited = 0;
            }
        }
        nanosleep(&tick, NULL);
    }
    return NULL;
}

// notes §4: the cache's thread reads only a layer's current sample, and marks it first so it cannot be freed meanwhile
static const tSamplerSample * cache_borrow(void * user, uint32_t serial) {
    tOsPlugin * t = (tOsPlugin *)user;

    for (int i = 0; i < OS_LAYERS; i++) {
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
    atomic_store(&((tOsPlugin *)user)->borrowed, NULL);
}

// ---- lifetime -----------------------------------------------------------------------------------------------

static void undo_ignore_tab(void * inst);

static void * os_create(const tSynthLibPluginDesc * desc) {
    tOsPlugin * t = (tOsPlugin *)calloc(1, sizeof(tOsPlugin));
    bool        cached;

    (void)desc;

    if (t == NULL) {
        return NULL;
    }
    atomic_store(&t->tails, true); // on by default
    t->hostRate  = 48000.0;
    synthlib_tap_init(&t->levels.tap, t->hostRate);
    t->hostTempo = 120.0;          // until the host says otherwise
    atomic_store(&t->audition, NO_AUDITION);
    atomic_store(&t->auditionWhenMade, NO_AUDITION);
    atomic_store(&t->wantSample, NO_SAMPLE);
    atomic_store(&t->wantFirst, true);
    atomic_store(&t->bodyRate, 48000.0);

    for (uint32_t i = 0; i < kOsGlobalCount; i++) {
        atomic_store(&t->global[i], gOsGlobals[i].defaultNormalized);
    }

    os_master_reset(&t->master);
    layer_fx_reset(&t->masterFx);
    pthread_mutex_init(&t->loadLock, NULL);
    pthread_mutex_init(&t->waveLock, NULL);
    pthread_mutex_init(&t->listLock, NULL);
    cached       = sampler_cache_init(&t->cache, (tSamplerCacheSource){cache_borrow, cache_give_back}, t);

    for (int i = 0; i < OS_LAYERS; i++) {
        tOsLayer * l = &t->layer[i];

        for (uint32_t id = 0; id < kOsParamCount; id++) {
            atomic_store(&l->values[id], gOsParams[id].defaultNormalized);
        }

        sampler_voices_init(&l->voices, t->hostRate);
        l->hit = 1.0;

        if (cached) {
            sampler_voices_set_cache(&l->voices, &t->cache);
        }
    }

#ifndef SYNTHLIB_NO_EDITOR
    os_prefs_init();
#endif
    atomic_store(&t->loaderRun, true);
    t->loaderStarted = (pthread_create(&t->loader, NULL, loader_main, t) == 0);
    synthlib_log_line("created - OneShot %s", OS_VERSION_STRING);
    undo_ignore_tab(t);
    return t;
}

static void os_destroy(void * inst) {
    tOsPlugin * t = (tOsPlugin *)inst;

    atomic_store(&t->loaderRun, false);

    if (t->loaderStarted) {
        pthread_join(t->loader, NULL);
    }

    for (int i = 0; i < t->listCount; i++) {
        free(t->list[i]);
    }

    for (int i = 0; i < OS_LAYERS; i++) {
        sampler_voices_stop(&t->layer[i].voices);
    }

    sampler_cache_destroy(&t->cache);

    for (int i = 0; i < OS_LAYERS; i++) {
        tOsLayer * l = &t->layer[i];

        for (uint32_t k = 0; k < l->retiredCount; k++) {
            sampler_sample_free(l->retired[k].sample);
        }

        sampler_sample_free(atomic_load(&l->sample));
        sampler_sample_free(l->wave);
    }

#ifndef SYNTHLIB_NO_EDITOR
    sampler_sample_free(t->preview);
    sampler_sample_free(atomic_load(&t->previewNext));
    sampler_sample_free(atomic_load(&t->previewDone));
#endif
    pthread_mutex_destroy(&t->loadLock);
    pthread_mutex_destroy(&t->waveLock);
    pthread_mutex_destroy(&t->listLock);
    free(t);
}

// notes §10: the whole instance's; the host is told the new lateness
// The audio thread notices the change at its next block and tells the host (os_process)
static void set_oversampling(tOsPlugin * t, bool on) {
    atomic_store(&t->oversample, on);
}

static void set_minimum_phase(tOsPlugin * t, bool on) {
    atomic_store(&t->minimumPhase, on);
}

// notes §10: oversampling is in force - and every layer late - only while some layer with a sample is saturating
static bool oversampling_in_force(tOsPlugin * t) {
    if (!atomic_load(&t->oversample)) {
        return false;
    }

    for (int i = 0; i < OS_LAYERS; i++) {
        if ((atomic_load(&t->layer[i].sample) != NULL) && (lround(atomic_load(&t->layer[i].values[kOsParamSaturate])) > 0)) {
            return true;
        }
    }

    return false;
}

// notes §17: the Global saturation oversamples too, after the layers - its latency adds to theirs
static bool master_oversampling(tOsPlugin * t) {
    return atomic_load(&t->oversample) && (lround(atomic_load(&t->global[kOsGlobalSaturate])) > 0);
}

static uint32_t os_latency(void * inst) {
    if (atomic_load(&((tOsPlugin *)inst)->minimumPhase)) {   // notes §18
        return 0;
    }
    return (oversampling_in_force((tOsPlugin *)inst) ? LAYER_FX_LATENCY : 0) + (master_oversampling((tOsPlugin *)inst) ? LAYER_FX_LATENCY : 0);
}

// notes §2: the plug-in's own state - OSS3 the four layers' paths and the instance's flags, OSS2 the paths alone, OSS1
// (a one-sample project) the first's
#define STATE_MAGIC           "OSS4"                       // notes §19: OSS3 and the four layers' wave paths
#define STATE_LENGTH          (STATE3_LENGTH + (OS_LAYERS * PATH_LENGTH))
#define STATE_SAVED_LENGTH    (STATE_LENGTH + PATH_LENGTH) // notes §25: the preset's path after it, under the same magic
#define STATE3_MAGIC          "OSS3"
#define STATE3_LENGTH         (4 + (OS_LAYERS * PATH_LENGTH) + 4)
#define STATE2_MAGIC          "OSS2"
#define STATE2_LENGTH         (4 + (OS_LAYERS * PATH_LENGTH))

// osDraw notes §28: the tab shown is saved, but switching it is no edit to undo (SynthLib synthlibUndo notes §6)
static void undo_ignore_tab(void * inst) {
    synthlib_undo_state_ignore(inst, STATE2_LENGTH + 1, 1);
}

#define FLAG_OVERSAMPLE       (1u)
#define FLAG_TAILS            (2u)
#define FLAG_MINIMUM_PHASE    (4u) // notes §18
#define STATE1_MAGIC          "OSS1"
#define STATE1_LENGTH         (4 + PATH_LENGTH)

static size_t os_get_state(void * inst, void * out, size_t len) {
    tOsPlugin * t     = (tOsPlugin *)inst;

    if ((out == NULL) || (len < STATE_SAVED_LENGTH)) {
        return STATE_SAVED_LENGTH;
    }
    memcpy(out, STATE_MAGIC, 4);

    for (int i = 0; i < OS_LAYERS; i++) {
        memcpy((uint8_t *)out + 4 + (i * PATH_LENGTH), t->layer[i].path, PATH_LENGTH);
    }

    uint32_t    flags = (atomic_load(&t->oversample) ? FLAG_OVERSAMPLE : 0u) | (atomic_load(&t->tails) ? FLAG_TAILS : 0u)
                        | (atomic_load(&t->minimumPhase) ? FLAG_MINIMUM_PHASE : 0u);
    uint8_t *   f     = (uint8_t *)out + STATE2_LENGTH;

    f[0] = (uint8_t)flags;
    f[1] = (uint8_t)atomic_load(&t->tab);   // osDraw notes §28; older projects hold 0, layer 1
    f[2] = f[3] = 0;
    pthread_mutex_lock(&t->waveLock);

    for (int i = 0; i < OS_LAYERS; i++) {
        memcpy((uint8_t *)out + STATE3_LENGTH + (i * PATH_LENGTH), t->layer[i].wavePath, PATH_LENGTH);
    }

    pthread_mutex_unlock(&t->waveLock);
    pthread_mutex_lock(&t->loadLock);
    memcpy((uint8_t *)out + STATE_LENGTH, t->presetPath, PATH_LENGTH);
    pthread_mutex_unlock(&t->loadLock);
    return STATE_SAVED_LENGTH;
}

static void restore_layer(tOsPlugin * t, int layer, const uint8_t * saved) {
    tOsLayer * l = &t->layer[layer];
    char       was[PATH_LENGTH], path[PATH_LENGTH];

    memcpy(was, saved, PATH_LENGTH);
    was[PATH_LENGTH - 1] = '\0';
    synthlib_folder_moved("OneShot", was, path, sizeof(path));

    if (strcmp(path, l->path) == 0) {
        return;
    }
    pthread_mutex_lock(&t->loadLock);

    if ((path[0] == '\0') || !load_sample_locked(t, layer, path, NULL, 0)) {
        snprintf(l->path, sizeof(l->path), "%s", path);   // shown as Missing; the project still names it
        install_sample(t, l, NULL);
    }
    pthread_mutex_unlock(&t->loadLock);
}

static void os_set_state(void * inst, const void * data, size_t len) {
    tOsPlugin *     t  = (tOsPlugin *)inst;
    const uint8_t * p  = (const uint8_t *)data;
    static uint8_t  none[PATH_LENGTH];

    bool            v4 = (data != NULL) && (len >= STATE_LENGTH) && (memcmp(data, STATE_MAGIC, 4) == 0);
    bool            v3 = v4 || ((data != NULL) && (len >= STATE3_LENGTH) && (memcmp(data, STATE3_MAGIC, 4) == 0));

    if (v3 || ((data != NULL) && (len >= STATE2_LENGTH) && (memcmp(data, STATE2_MAGIC, 4) == 0))) {
        for (int i = 0; i < OS_LAYERS; i++) {
            restore_layer(t, i, p + 4 + (i * PATH_LENGTH));
        }

        set_oversampling(t, v3 && ((p[STATE2_LENGTH] & FLAG_OVERSAMPLE) != 0));
        set_minimum_phase(t, v3 && ((p[STATE2_LENGTH] & FLAG_MINIMUM_PHASE) != 0)); // older states: linear, as made
        atomic_store(&t->tails, !v3 || ((p[STATE2_LENGTH] & FLAG_TAILS) != 0));     // older states: the default, on
        atomic_store(&t->tab, (v3 && (p[STATE2_LENGTH + 1] <= OS_LAYERS)) ? p[STATE2_LENGTH + 1] : 0);
        pthread_mutex_lock(&t->loadLock);                                           // notes §25: a project from before it names no preset

        if (v4 && (len >= STATE_SAVED_LENGTH)) {
            char was[PATH_LENGTH];

            memcpy(was, p + STATE_LENGTH, PATH_LENGTH);
            was[PATH_LENGTH - 1] = '\0';
            synthlib_folder_moved("OneShot", was, t->presetPath, PATH_LENGTH);
        } else {
            t->presetPath[0] = '\0';
        }
        pthread_mutex_unlock(&t->loadLock);

        for (int i = 0; i < OS_LAYERS; i++) {   // notes §19
            char wave[PATH_LENGTH] = "";

            if (v4) {
                memcpy(wave, p + STATE3_LENGTH + (i * PATH_LENGTH), PATH_LENGTH);
                wave[PATH_LENGTH - 1] = '\0';
            }
            (void)load_wave(t, i, wave, NULL, 0);   // a wave that cannot be read is dropped: Wave then mixes in a sine
        }
    } else if ((data != NULL) && (len >= STATE1_LENGTH) && (memcmp(data, STATE1_MAGIC, 4) == 0)) {
        restore_layer(t, 0, p + 4);

        for (int i = 1; i < OS_LAYERS; i++) {
            restore_layer(t, i, none);
        }
    }
}

static void os_prepare(void * inst, const tSynthLibSetup * setup) {
    tOsPlugin * t = (tOsPlugin *)inst;

    t->hostRate = setup->sampleRate;
    synthlib_tap_init(&t->levels.tap, setup->sampleRate);
    atomic_store(&t->bodyRate, setup->sampleRate);   // notes §16: bodies are made at the host's rate

    for (int i = 0; i < OS_LAYERS; i++) {
        t->layer[i].voices.hostRate = setup->sampleRate;
        sampler_voices_set_offline(&t->layer[i].voices, setup->offline);   // notes §11
    }
}

static void os_set_active(void * inst, bool active) {
    tOsPlugin * t = (tOsPlugin *)inst;

    (void)active;
    t->eventCount = 0;

    for (int i = 0; i < OS_LAYERS; i++) {
        sampler_voices_stop(&t->layer[i].voices);
        layer_fx_reset(&t->layer[i].fx);
    }

    os_master_reset(&t->master);
    layer_fx_reset(&t->masterFx);
}

// ---- playing ------------------------------------------------------------------------------------------------

static double value(const tOsLayer * l, uint32_t id) {
    return atomic_load(&((tOsLayer *)l)->values[id]);
}

static long step(const tOsLayer * l, uint32_t id) {
    return lround(value(l, id) * gOsParams[id].stepCount);
}

static tSamplerPlay make_play(const tOsLayer * l) {
    double values[kOsParamCount];

    for (uint32_t id = 0; id < kOsParamCount; id++) {
        values[id] = value(l, id);
    }

    return (tSamplerPlay){
        .tune        = (double)(step(l, kOsParamTune) - 24) + ((double)(step(l, kOsParamFine) - 50) / 100.0),
        .velocity    = value(l, kOsParamVelocity),
        .keyTrack    = step(l, kOsParamKeyTrack) > 0,
        .rootKey     = (int)step(l, kOsParamRootKey),
        .gate        = step(l, kOsParamMode) > 0,
        .mono        = step(l, kOsParamVoices) > 0,
        .pan         = (double)(step(l, kOsParamPan) - 64) / 64.0,
        .gain        = os_volume_gain(value(l, kOsParamVolume)) * sampler_normalise_gain(atomic_load(&((tOsLayer *)l)->sample), value(l, kOsParamNormalise)),
        .env         = os_env_shape(values),
        .start       = os_start_time(value(l, kOsParamStart)),
        .snap        = step(l, kOsParamSnap) > 0,
        .reverse     = step(l, kOsParamReverse) > 0,
        .protect     = os_protect_time(value(l, kOsParamProtect)),
        .protectSnap = step(l, kOsParamProtectSnap) > 0,
        .material    = (int)step(l, kOsParamMaterial),
        .end         = os_end_fraction(value(l, kOsParamEnd)),
        .delay       = os_delay_time(value(l, kOsParamDelay)),
    };
}

// notes §5: Stretch, times the base tempo over the host's with Sync on; the envelope's times follow it
static void apply_stretch(const tOsLayer * l, double hostTempo, tSamplerPlay * p) {
    double f = os_stretch_multiple(value(l, kOsParamStretch));

    if (step(l, kOsParamSync) > 0) {
        f *= os_base_tempo(value(l, kOsParamBaseTempo)) / hostTempo;
    }
    p->stretch = f;

    if (f != 1.0) {
        p->env.attack  *= f;
        p->env.decay   *= f;
        p->env.release *= f;
        p->env.hold     = (p->env.hold < 0.0) ? p->env.hold : p->env.hold * f;
    }
}

// notes §7: a muted layer takes no notes, and what it is playing fades out
static bool muted(const tOsLayer * l) {
    return step(l, kOsParamMute) > 0;
}

// notes §6: the layer's keys, Low to High inclusive
static bool in_range(const tOsLayer * l, uint8_t note) {
    return (note >= step(l, kOsParamLowKey)) && (note <= step(l, kOsParamHighKey));
}

// notes §4: the root key's copy built before its first note - the only one, with Key Track off. A change of
// the host's tempo alone asks for nothing: the next note does, so instances do not all rebuild at once.
static void prefetch(tOsPlugin * t, tOsLayer * l, const tSamplerSample * sample, const tSamplerPlay * p) {
    tSamplerCacheRequest want       = {sampler_voices_key(&l->voices, sample, p, (uint8_t)p->rootKey), !p->keyTrack};
    tSamplerCacheKey     was        = l->prefetched.key;
    double               setting[3] = {value(l, kOsParamStretch), value(l, kOsParamSync), value(l, kOsParamBaseTempo)};
    bool                 changed    = (want.key.serial != was.serial) || (want.key.reverse != was.reverse)
                                      || (want.key.step != was.step) || (want.key.hostRate != was.hostRate)
                                      || (want.key.protect != was.protect) || (want.key.material != was.material) || (want.only != l->prefetched.only)
                                      || (memcmp(setting, l->prefetchedSetting, sizeof(setting)) != 0)
                                      || ((want.key.stretch == 1.0) != (was.stretch == 1.0));

    if (changed) {
        sampler_cache_request(&t->cache, want.key, want.only);
        l->prefetched = want;
        memcpy(l->prefetchedSetting, setting, sizeof(setting));
    }
}

static void queue(tOsPlugin * t, tOsEvent e) {
    if (t->eventCount < MAX_EVENTS) {
        t->events[t->eventCount++] = e;
    }
}

static void os_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    (void)channel;
    queue((tOsPlugin *)inst, (tOsEvent){sampleOffset, note, true, velocity});
}

static void os_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    (void)channel;
    (void)velocity;
    queue((tOsPlugin *)inst, (tOsEvent){sampleOffset, note, false, 0.0f});
}

// notes §20a: a strike of a Drum layer's; NULL while it has not been rendered, which asks for it
static const tSamplerSample * strike_at(tOsLayer * l, const tSamplerSample * sample, int step, int variation) {
    uint32_t at = (uint32_t)((step * STRIKE_VARIATIONS) + variation);

    if (at == 0) {
        return sample;
    }
    atomic_fetch_or(&l->strikesWanted, 1u << at);
    return atomic_load(&((tSamplerSample *)sample)->take[at]);
}

// notes §20a: the strike nearest the note's velocity, one of its variations and never the one just played, at the
// level between the two strikes the velocity lies between. Until both are rendered the whole strike stands in, turned
// down by how much less hard the note strikes
static void strike_note(tOsLayer * l, const tSamplerSample * sample, const tSamplerPlay * play, uint8_t note, float velocity) {
    double                 v         = 127.0 * ((1.0 - play->velocity) + (play->velocity * velocity));
    double                 place     = fmax(0.0, (127.0 - v) / STRIKE_STEP);
    int                    above     = (int)fmin(STRIKE_STEPS - 1, floor(place));
    int                    below     = (int)fmin(STRIKE_STEPS - 1, ceil(place));
    const tSamplerSample * loud      = strike_at(l, sample, above, 0);
    const tSamplerSample * soft      = strike_at(l, sample, below, 0);
    int                    nearest   = ((place - above) < 0.5) ? above : below;
    int                    variation = 0;
    tSamplerPlay           p         = *play;

    p.velocity = 1.0;   // the level given is the whole of it

    if ((loud == NULL) || (soft == NULL)) {
        tOsDrumModel model = (step(l, kOsParamDrumModel) > 0) ? eOsDrum909Kick : eOsDrum808Kick;

        sampler_voices_note_on(&l->voices, sample, &p, note, (float)sqrt(os_drum_force(model, value(l, kOsParamDrumAccent), v)));
        return;
    }
    double                 peaks     = fmax(1e-6, loud->peak) * pow(fmax(1e-6, soft->peak) / fmax(1e-6, loud->peak), fmin(1.0, place - above));
    double                 lowest    = 127.0 - (STRIKE_STEP * (STRIKE_STEPS - 1));
    const tSamplerSample * strike    = (nearest == above) ? loud : soft;
    double                 level     = (peaks / fmax(1e-6, strike->peak)) * fmin(1.0, v / lowest);

    if ((STRIKE_VARIATIONS > 1) && (step(l, kOsParamDrumModel) > 0)) {   // the 808's repeats are identical (osDrum notes §11)
        l->random = (l->random * 1664525u) + 1013904223u;
        variation = (l->struck + 1 + (int)((l->random >> 16) % (STRIKE_VARIATIONS - 1))) % STRIKE_VARIATIONS;
        l->struck = variation;
        const tSamplerSample * other = strike_at(l, sample, nearest, variation);

        strike    = (other != NULL) ? other : strike;
    }
    sampler_voices_note_on(&l->voices, strike, &p, note, (float)level);
}

// osParams notes §20: the layer's filter as this note's velocity sets it
static void strike_filter(tOsLayer * l, tLayerFx * fx, double velocity) {
    double values[kOsParamCount];

    l->hit     = velocity;

    if (!fx->filter || ((step(l, kOsParamLowCutVelocity) == CUT_VELOCITY_NONE) && (step(l, kOsParamHighCutVelocity) == CUT_VELOCITY_NONE))) {
        return;
    }

    for (uint32_t id = 0; id < kOsParamCount; id++) {
        values[id] = value(l, id);
    }

    fx->lowHz  = os_cut_velocity_hz(kOsParamLowCut, values, velocity);
    fx->highHz = os_cut_velocity_hz(kOsParamHighCut, values, velocity);
    layer_fx_strike(&l->fx);
}

static void layer_note(tOsLayer * l, const tSamplerSample * sample, const tSamplerPlay * play, tLayerFx * fx, uint8_t note, float velocity) {
    bool drum = sample->made && (step(l, kOsParamSource) == 2);

    strike_filter(l, fx, velocity);

    if (drum && !sampler_voices_stretched(play)) {
        strike_note(l, sample, play, note, velocity);
    } else {
        sampler_voices_note_on(&l->voices, sample, play, note, velocity);
    }
}

// notes §6: a note to every layer whose keys it falls in; a note off to all of them
static void play(tOsPlugin * t, const tSamplerSample *const * sample, const tSamplerPlay * p, tLayerFx * fx, const tOsEvent * e) {
    if (e->on) {
        os_master_trigger(&t->master);   // notes §17: Punch starts with each note
    }

    for (int i = 0; i < OS_LAYERS; i++) {
        if (!e->on) {
            sampler_voices_note_off(&t->layer[i].voices, &p[i], e->note);
        } else if ((sample[i] != NULL) && !muted(&t->layer[i]) && in_range(&t->layer[i], e->note)) {
            layer_note(&t->layer[i], sample[i], &p[i], &fx[i], e->note, e->velocity);
        }
    }
}

// notes §9: the layer's effects as set
static tLayerFx make_fx(const tOsLayer * l) {
    double values[kOsParamCount];

    for (uint32_t id = 0; id < kOsParamCount; id++) {
        values[id] = value(l, id);
    }

    return (tLayerFx){
        .filter   = step(l, kOsParamFilter) > 0,
        .lowHz    = os_cut_velocity_hz(kOsParamLowCut, values, l->hit),
        .highHz   = os_cut_velocity_hz(kOsParamHighCut, values, l->hit),
        .slope    = (tLayerSlope)step(l, kOsParamSlope),
        .saturate = step(l, kOsParamSaturate) > 0,
        .mode     = (tLayerSatMode)step(l, kOsParamSatMode),
        .gainDb   = os_param_db(kOsParamSatGain, value(l, kOsParamSatGain)),
        .outputDb = os_param_db(kOsParamSatOutput, value(l, kOsParamSatOutput)),
        .warmthDb = os_param_db(kOsParamSatWarmth, value(l, kOsParamSatWarmth)),
        .hfHz     = os_hf_hz(value(l, kOsParamSatHf)),
    };
}

#define FX_CHUNK    (256)

// notes §9: each layer's voices, through its effects when it has any on, into the shared output
static void render(tOsPlugin * t, const tSamplerPlay * p, const tLayerFx * fx, float * left, float * right, uint32_t frames) {
    float l[FX_CHUNK], r[FX_CHUNK];

    for (int i = 0; i < OS_LAYERS; i++) {
        tOsLayer * layer = &t->layer[i];

        if (!fx[i].filter && !fx[i].saturate && !fx[i].oversample) {
            sampler_voices_render(&layer->voices, &p[i], left, right, frames);
            continue;
        }

        for (uint32_t at = 0; at < frames; at += FX_CHUNK) {
            uint32_t n = ((frames - at) < FX_CHUNK) ? (frames - at) : FX_CHUNK;

            memset(l, 0, n * sizeof(float));
            memset(r, 0, n * sizeof(float));
            sampler_voices_render(&layer->voices, &p[i], l, r, n);
            layer_fx_process(&layer->fx, &fx[i], t->hostRate, l, (right != NULL) ? r : NULL, n);

            for (uint32_t k = 0; k < n; k++) {
                left[at + k] += l[k];

                if (right != NULL) {
                    right[at + k] += r[k];
                }
            }
        }
    }
}

// notes §17: the Global tab on the sum of every layer
static void global_stage(tOsPlugin * t, const tOsMaster * master, bool neutral, const tLayerFx * sat, double level, float * left, float * right,
                         uint32_t frames) {
    if (!neutral) {
        os_master_process(&t->master, master, t->hostRate, left, right, frames);
    }

    if (sat->saturate || sat->oversample) {
        layer_fx_process(&t->masterFx, sat, t->hostRate, left, right, frames);
    }

    if (level != 1.0) {
        for (uint32_t i = 0; i < frames; i++) {
            left[i] *= (float)level;

            if (right != NULL) {
                right[i] *= (float)level;
            }
        }
    }
}

static void os_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                       uint32_t frames, const tSynthLibTransport * transport) {
    tOsPlugin *            t            = (tOsPlugin *)inst;
    uint32_t               generation[OS_LAYERS];
    const tSamplerSample * sample[OS_LAYERS];
    tSamplerPlay           p[OS_LAYERS];
    tLayerFx               fx[OS_LAYERS];

    (void)in;
    (void)numIn;

    if ((transport != NULL) && transport->tempoValid && (transport->tempo > 0.0)) {
        t->hostTempo = transport->tempo;
    }
    // notes §10: a change of lateness starts every layer's effects afresh, and the host is told (it reads the
    // figure again on the main thread; the message is posted, so nothing re-enters the plug-in from here)
    bool                   oversampling = oversampling_in_force(t);
    bool                   masterOver   = master_oversampling(t);
    bool                   minimum      = atomic_load(&t->minimumPhase);

    if ((oversampling != t->oversampling) || (masterOver != t->masterOversampling) || (minimum != t->ranMinimumPhase)) {
        for (int i = 0; i < OS_LAYERS; i++) {
            layer_fx_reset(&t->layer[i].fx);
        }

        layer_fx_reset(&t->masterFx);
        t->oversampling       = oversampling;
        t->masterOversampling = masterOver;
        t->ranMinimumPhase    = minimum;
        synthlib_plugin_latency_changed(t);
    }

    for (int i = 0; i < OS_LAYERS; i++) {
        tOsLayer * l        = &t->layer[i];

        generation[i]      = atomic_load(&l->generation);
        sample[i]          = atomic_load(&l->sample);
        p[i]               = make_play(l);
        fx[i]              = make_fx(l);
        fx[i].oversample   = oversampling;
        fx[i].minimumPhase = minimum;
        apply_stretch(l, t->hostTempo, &p[i]);

        // notes §1: a new sample ends what the old one was playing, with a short fade - with Tails, its notes
        // release instead (notes §12)
        bool       rebodied = (sample[i] != NULL) && (l->playing != NULL) && sample[i]->made && l->playing->made;

        if ((sample[i] != l->playing) && rebodied) {   // notes §16: a body made again: the next note takes it
            l->playing = sample[i];
        } else if (sample[i] != l->playing) {
            if (atomic_load(&t->tails)) {
                sampler_voices_release_all(&l->voices);
            } else {
                sampler_voices_fade_all(&l->voices);
            }
            l->playing = sample[i];
        }

        if (sample[i] != NULL) {
            prefetch(t, l, sample[i], &p[i]);
        }

        if (muted(l)) {
            sampler_voices_fade_all(&l->voices);   // notes §7
        }
    }

    // notes §6: Play - the shown layer alone at its root key, or that key through every layer it reaches
    int audition = atomic_exchange(&t->audition, NO_AUDITION);

    if (audition != NO_AUDITION) {
        int      shown = audition % OS_LAYERS;
        uint8_t  key   = (uint8_t)p[shown].rootKey;
        tOsEvent e     = {0, key, true, AUDITION_VELOCITY};

        if (audition >= OS_LAYERS) {
            play(t, sample, p, fx, &e);
        } else if ((sample[shown] != NULL) && !muted(&t->layer[shown])) {
            os_master_trigger(&t->master);
            layer_note(&t->layer[shown], sample[shown], &p[shown], &fx[shown], key, AUDITION_VELOCITY);
        }
    }

    if ((out == NULL) || (numOut == 0) || (out[0] == NULL)) {
        for (uint32_t i = 0; i < t->eventCount; i++) {
            play(t, sample, p, fx, &t->events[i]);
        }

        t->eventCount = 0;
        return;
    }
    float *   left    = out[0];
    float *   right   = (numOut > 1) ? out[1] : NULL;
    uint32_t  done    = 0;
    double    global[kOsGlobalCount];
    tOsMaster master;

    for (uint32_t i = 0; i < kOsGlobalCount; i++) {
        global[i] = atomic_load(&t->global[i]);
    }

    os_master_settings(global, &master);
    // notes §17: Punch, Clip, Shelf and EQ; then the saturation; then Level
    double    level   = master.level;
    tLayerFx  sat     = {
        .saturate     = lround(global[kOsGlobalSaturate]) > 0,
        .mode         = (tLayerSatMode)lround(global[kOsGlobalSatMode] * 2.0),
        .gainDb       = os_param_db(kOsParamSatGain,                          global[kOsGlobalSatGain]),
        .outputDb     = os_param_db(kOsParamSatOutput,                        global[kOsGlobalSatOutput]),
        .warmthDb     = os_param_db(kOsParamSatWarmth,                        global[kOsGlobalSatWarmth]),
        .lowHz        =                                                  20.0,// its filter is off
        .highHz       =                                               20000.0,
        .hfHz         = os_hf_hz(global[kOsGlobalSatHf]),
        .oversample   = masterOver,
        .minimumPhase = minimum,
    };

    master.level = 1.0;
    bool      neutral = os_master_is_neutral(&master);

    memset(left, 0, (size_t)frames * sizeof(float));

    if (right != NULL) {
        memset(right, 0, (size_t)frames * sizeof(float));
    }

    // up to each note, then the note - every layer in the same block, on this thread (notes §6)
    for (uint32_t i = 0; i < t->eventCount; i++) {
        uint32_t at = (t->events[i].offset < frames) ? t->events[i].offset : frames;

        if (at > done) {
            render(t, p, fx, left + done, (right != NULL) ? right + done : NULL, at - done);

            global_stage(t, &master, neutral, &sat, level, left + done, (right != NULL) ? right + done : NULL, at - done);
            done = at;
        }
        play(t, sample, p, fx, &t->events[i]);
    }

    t->eventCount = 0;

    if (done < frames) {
        render(t, p, fx, left + done, (right != NULL) ? right + done : NULL, frames - done);

        global_stage(t, &master, neutral, &sat, level, left + done, (right != NULL) ? right + done : NULL, frames - done);
    }
#ifndef SYNTHLIB_NO_EDITOR
    play_preview(t, level, left, right, frames);               // notes §28
#endif
    synthlib_tap_write(&t->levels.tap, left, right, frames);   // notes §22

    for (uint32_t i = 0; i < frames; i++) {
        if ((fabsf(left[i]) >= 1.0f) || ((right != NULL) && (fabsf(right[i]) >= 1.0f))) {
            atomic_store(&t->clipped, true);
            break;
        }
    }

    for (uint32_t ch = 2; ch < numOut; ch++) {
        if (out[ch] != NULL) {
            memset(out[ch], 0, (size_t)frames * sizeof(float));
        }
    }

    for (int i = 0; i < OS_LAYERS; i++) {
        if (!sampler_voices_use_other_than(&t->layer[i].voices, sample[i])) {
            atomic_store(&t->layer[i].acknowledged, generation[i]);
        }
    }
}

static void os_set_param(void * inst, uint32_t globalId, double normalized) {
    uint32_t    layer, id;
    tOsPlugin * t = (tOsPlugin *)inst;

    if (global_index(globalId, &id)) {   // before split_id: the Global tab's ids are inside layer 1's stride
        atomic_store(&t->global[id], normalized);
    } else if (split_id(globalId, &layer, &id)) {
        atomic_store(&t->layer[layer].values[id], normalized);
    } else if (globalId == SAMPLE_PARAM) {   // notes §13: the loader reads it
        atomic_store(&t->sampleValue, normalized);
        atomic_store(&t->wantSample, (int)lround(normalized * (SAMPLE_LIST_MAX - 1)));
    }
}

static double os_get_param(void * inst, uint32_t globalId) {
    uint32_t layer, id;

    if (globalId == SAMPLE_PARAM) {
        return atomic_load(&((tOsPlugin *)inst)->sampleValue);
    }

    if (global_index(globalId, &id)) {
        return atomic_load(&((tOsPlugin *)inst)->global[id]);
    }
    return split_id(globalId, &layer, &id) ? value(&((tOsPlugin *)inst)->layer[layer], id) : 0.0;
}

static bool os_param_text_cb(const tSynthLibPluginDesc * desc, void * inst, uint32_t globalId, double normalized, char * out, size_t len) {
    uint32_t layer, id;

    (void)desc;

    if ((globalId == SAMPLE_PARAM) && (inst != NULL)) {   // notes §13: the file's name, which the MPC's program list shows
        tOsPlugin * t    = (tOsPlugin *)inst;
        int         want = (int)lround(normalized * (SAMPLE_LIST_MAX - 1));

        pthread_mutex_lock(&t->listLock);
        list_refresh(t);
        snprintf(out, len, "%s", (want < t->listCount) ? t->list[want] : "-");
        pthread_mutex_unlock(&t->listLock);
        return true;
    }

    if (global_index(globalId, &id)) {
        os_global_text(id, normalized, out, len);
        return true;
    }

    if (!split_id(globalId, &layer, &id)) {
        return false;
    }
    os_param_text(id, normalized, out, len);
    return true;
}

// ---- the editor ---------------------------------------------------------------------------------------------

#ifndef SYNTHLIB_NO_EDITOR

// notes §16: a sample loaded into a Body layer makes it a Sample layer again
static bool host_load(void * user, int layer, const char * path, char * error, size_t errorLength) {
    synthlib_undo_label_current("Load Sample");   // SynthLib synthlibUndo notes §5

    tOsPlugin * t      = (tOsPlugin *)user;
    double      source = atomic_load(&t->layer[layer].values[kOsParamSource]);
    bool        body   = lround(source * gOsParams[kOsParamSource].stepCount) > 0;

    if (body) {
        atomic_store(&t->layer[layer].values[kOsParamSource], 0.0);   // at once, so the loader leaves the file in
    }
    bool        loaded = load_sample(t, layer, path, error, errorLength);

    if (body) {
        synthlib_plugin_param_edited(user, global_id((uint32_t)layer, kOsParamSource), loaded ? 0.0 : source);
        atomic_store(&t->layer[layer].values[kOsParamSource], loaded ? 0.0 : source);
    }
    return loaded;
}

static const tSamplerSample * host_sample(void * user, int layer) {
    return atomic_load(&((tOsPlugin *)user)->layer[layer].sample);
}

static const char * host_path(void * user, int layer) {
    return ((tOsPlugin *)user)->layer[layer].path;
}

// notes §19: main thread; the path is only written there too
static const char * host_wave_path(void * user, int layer) {
    return ((tOsPlugin *)user)->layer[layer].wavePath;
}

static bool host_load_wave(void * user, int layer, const char * path, char * error, size_t errorLength) {
    synthlib_undo_label_current("Load Wave");   // SynthLib synthlibUndo notes §5

    return load_wave((tOsPlugin *)user, layer, path, error, errorLength);
}

static void host_audition_when_made(void * user, int layer) {
    atomic_store(&((tOsPlugin *)user)->auditionWhenMade, layer + OS_LAYERS);
}

static void host_audition(void * user, int layer, bool stack) {
    atomic_store(&((tOsPlugin *)user)->audition, stack ? layer + OS_LAYERS : layer);
}

// Through the host, as an edit of each, so it sees the change (and can undo it)
static void host_reset(void * user, int layer) {
    for (uint32_t id = 0; id < kOsParamCount; id++) {
        synthlib_plugin_param_edited(user, global_id((uint32_t)layer, id), gOsParams[id].defaultNormalized);
    }
}

static void host_clear(void * user, int layer);

// notes §24: the whole instance as a new one starts - every layer empty with its controls at their defaults,
// no Drive wave, the Global tab and the menu's switches at theirs; through the host, so it sees each change
static void host_init(void * user) {
    tOsPlugin * t = (tOsPlugin *)user;

    for (int layer = 0; layer < OS_LAYERS; layer++) {
        host_clear(user, layer);
        host_reset(user, layer);
        (void)load_wave(t, layer, "", NULL, 0);
    }

    for (uint32_t i = 0; i < kOsGlobalCount; i++) {
        synthlib_plugin_param_edited(user, OS_GLOBAL_BASE + i, gOsGlobals[i].defaultNormalized);
    }

    set_oversampling(t, false);
    set_minimum_phase(t, false);
    atomic_store(&t->tails, true);
    synthlib_log_line("init");
}

// notes §8: the layer back to empty - its sample retired like a replaced one, its settings left alone
static void host_clear(void * user, int layer) {
    synthlib_undo_label_current("Clear Layer");   // SynthLib synthlibUndo notes §5

    tOsPlugin * t = (tOsPlugin *)user;

    if (lround(atomic_load(&t->layer[layer].values[kOsParamSource]) * gOsParams[kOsParamSource].stepCount) > 0) {   // notes §16: an empty layer is a Sample one
        atomic_store(&t->layer[layer].values[kOsParamSource], 0.0);
        synthlib_plugin_param_edited(user, global_id((uint32_t)layer, kOsParamSource), 0.0);
    }
    pthread_mutex_lock(&t->loadLock);
    t->layer[layer].path[0] = '\0';
    install_sample(t, &t->layer[layer], NULL);
    pthread_mutex_unlock(&t->loadLock);
    synthlib_log_line("layer %d: cleared", layer + 1);
}

static bool host_oversampling(void * user) {
    return atomic_load(&((tOsPlugin *)user)->oversample);
}

static bool host_minimum_phase(void * user) {
    return atomic_load(&((tOsPlugin *)user)->minimumPhase);
}

static void host_set_minimum_phase(void * user, bool on) {
    set_minimum_phase((tOsPlugin *)user, on);
}

static void host_set_oversampling(void * user, bool on) {
    set_oversampling((tOsPlugin *)user, on);
}

static bool host_tails(void * user) {
    return atomic_load(&((tOsPlugin *)user)->tails);
}

static void host_set_tails(void * user, bool on) {
    atomic_store(&((tOsPlugin *)user)->tails, on);
}

static double host_playhead(void * user, int layer) {
    return sampler_voices_playhead(&((tOsPlugin *)user)->layer[layer].voices);
}

static bool host_making(void * user, int layer) {
    return atomic_load(&((tOsPlugin *)user)->layer[layer].making);
}

static void host_preset_path(void * user, char * out, size_t len) {
    tOsPlugin * t = (tOsPlugin *)user;

    pthread_mutex_lock(&t->loadLock);
    snprintf(out, len, "%s", t->presetPath);
    pthread_mutex_unlock(&t->loadLock);
}

static void host_set_preset_path(void * user, const char * path) {
    tOsPlugin * t = (tOsPlugin *)user;

    pthread_mutex_lock(&t->loadLock);
    snprintf(t->presetPath, sizeof(t->presetPath), "%s", path);
    pthread_mutex_unlock(&t->loadLock);
}

static int host_tab(void * user) {
    return atomic_load(&((tOsPlugin *)user)->tab);
}

static void host_set_tab(void * user, int tab) {
    atomic_store(&((tOsPlugin *)user)->tab, tab);
}

// osPreset notes: the whole instance, as the panel shows it
static bool host_save_preset(void * user, const char * path, char * error, size_t errorLength) {
    tOsPlugin *  t      = (tOsPlugin *)user;
    tOsPreset *  preset = calloc(1, sizeof(tOsPreset));

    if (preset == NULL) {
        return false;
    }
    const char * base   = strrchr(path, '/');

    snprintf(preset->name, sizeof(preset->name), "%s", (base != NULL) ? base + 1 : path);
    char *       dot    = strrchr(preset->name, '.');

    if (dot != NULL) {
        *dot = '\0';
    }

    for (uint32_t layer = 0; layer < OS_LAYERS; layer++) {
        snprintf(preset->sample[layer], OS_PRESET_PATH, "%s", t->layer[layer].path);
        pthread_mutex_lock(&t->waveLock);
        snprintf(preset->wave[layer], OS_PRESET_PATH, "%s", t->layer[layer].wavePath);
        pthread_mutex_unlock(&t->waveLock);

        for (uint32_t id = 0; id < kOsParamCount; id++) {
            preset->value[layer][id] = synthlib_plugin_param_value(user, global_id(layer, id));
        }
    }

    for (uint32_t i = 0; i < kOsGlobalCount; i++) {
        preset->global[i] = synthlib_plugin_param_value(user, OS_GLOBAL_BASE + i);
    }

    preset->oversample   = atomic_load(&t->oversample);
    preset->minimumPhase = atomic_load(&t->minimumPhase);
    preset->tails        = atomic_load(&t->tails);
    bool ok = os_preset_write(path, preset, error, errorLength);

    free(preset);
    return ok;
}

// Every layer, its controls through the host as edits (as Reset); a sample that will not load is kept as Missing
static bool host_load_preset(void * user, const char * path, char * error, size_t errorLength) {
    synthlib_undo_label_current("Load Preset");   // SynthLib synthlibUndo notes §5

    tOsPlugin * t      = (tOsPlugin *)user;
    tOsPreset * preset = calloc(1, sizeof(tOsPreset));

    if ((preset == NULL) || !os_preset_read(path, preset, error, errorLength)) {
        free(preset);
        return false;
    }
    error[0] = '\0';

    for (uint32_t layer = 0; layer < OS_LAYERS; layer++) {
        const char * sample   = preset->sample[layer];
        char         why[256] = "";

        if (!load_wave(t, (int)layer, preset->wave[layer], why, sizeof(why))) {   // notes §19
            snprintf(error + strlen(error), errorLength - strlen(error), "%sLayer %u's wave: %s", (error[0] != '\0') ? "\n" : "", layer + 1, why);
            (void)load_wave(t, (int)layer, "", NULL, 0);
            why[0] = '\0';
        }
        bool         body     = lround(preset->value[layer][kOsParamSource] * gOsParams[kOsParamSource].stepCount) > 0;

        if (body) {   // notes §16: a Body or Drum layer is made from the controls; the file is kept for Source back to Sample
            atomic_store(&t->layer[layer].values[kOsParamSource], preset->value[layer][kOsParamSource]);
            pthread_mutex_lock(&t->loadLock);
            snprintf(t->layer[layer].path, sizeof(t->layer[layer].path), "%s", sample);
            pthread_mutex_unlock(&t->loadLock);
        } else if (sample[0] == '\0') {
            host_clear(user, (int)layer);
        } else if (!load_sample(t, (int)layer, sample, why, sizeof(why))) {
            pthread_mutex_lock(&t->loadLock);
            snprintf(t->layer[layer].path, sizeof(t->layer[layer].path), "%s", sample);
            install_sample(t, &t->layer[layer], NULL);
            pthread_mutex_unlock(&t->loadLock);
            size_t used = strlen(error);

            snprintf(error + used, errorLength - used, "%sLayer %u: %s", (used > 0) ? "\n" : "", layer + 1,
                     (strrchr(sample, '/') != NULL) ? strrchr(sample, '/') + 1 : sample);
        }

        for (uint32_t id = 0; id < kOsParamCount; id++) {
            synthlib_plugin_param_edited(user, global_id(layer, id), preset->value[layer][id]);
        }
    }

    for (uint32_t i = 0; i < kOsGlobalCount; i++) {
        synthlib_plugin_param_edited(user, OS_GLOBAL_BASE + i, preset->global[i]);
    }

    set_oversampling(t, preset->oversample);
    set_minimum_phase(t, preset->minimumPhase);
    atomic_store(&t->tails, preset->tails);

    if (error[0] != '\0') {
        size_t used = strlen(error);

        snprintf(error + used, errorLength - used, "\n\ncould not be read; the preset's other settings are in.");
    }
    synthlib_log_line("preset: %s", preset->name);
    free(preset);
    return true;
}

static void host_preview(void * user, const char * path) {
    tOsPlugin * t = (tOsPlugin *)user;

    pthread_mutex_lock(&t->listLock);
    snprintf(t->previewPath, sizeof(t->previewPath), "%s", (path != NULL) ? path : "");
    pthread_mutex_unlock(&t->listLock);
    atomic_store(&t->previewFailed, false);
    atomic_store(&t->previewing, path != NULL);
    atomic_store(&t->previewAsked, true);
}

static bool host_previewing(void * user) {
    return atomic_load(&((tOsPlugin *)user)->previewing);
}

static bool host_preview_failed(void * user) {
    return atomic_load(&((tOsPlugin *)user)->previewFailed);
}

static bool host_browsing(void * user) {
    return atomic_load(&((tOsPlugin *)user)->browsing);
}

static void host_set_browsing(void * user, bool on) {
    atomic_store(&((tOsPlugin *)user)->browsing, on);
}

static const tOsSampleHost gSampleHost = {
    .preview       = host_preview,
    .previewing    = host_previewing,
    .previewFailed = host_preview_failed,
    .browsing      = host_browsing,
    .setBrowsing   = host_set_browsing,
    .load          = host_load,          .sample           = host_sample,            .path   = host_path,    .audition = host_audition, .auditionWhenMade = host_audition_when_made, .reset = host_reset, .clear = host_clear, .init = host_init,
    .oversampling  = host_oversampling,  .setOversampling  = host_set_oversampling,
    .minimumPhase  = host_minimum_phase, .setMinimumPhase  = host_set_minimum_phase,
    .wavePath      = host_wave_path,     .loadWave         = host_load_wave,
    .tails         = host_tails,         .setTails         = host_set_tails,
    .presetPath    = host_preset_path,   .setPresetPath    = host_set_preset_path,
    .making        = host_making,        .tab              = host_tab,               .setTab = host_set_tab,
    .savePreset    = host_save_preset,   .loadPreset       = host_load_preset,
    .playhead      = host_playhead,
};

// The editor is SynthLib's synthlibPanelUi with OneShot's part added (osDraw.c); a dial's edit goes to the shown
// layer's copy of its parameter, by the panel's parameter base
static void os_panel_init(void) {
    os_draw_init();
    os_draw_set_host(&gSampleHost);
}

static void os_panel_sync(void * user) {
    tOsPlugin *     t       = (tOsPlugin *)user;

    os_draw_set_user(user);
    struct timespec now;

    clock_gettime(CLOCK_MONOTONIC, &now);
    double          seconds = (double)now.tv_sec + ((double)now.tv_nsec * 1e-9);

    if (atomic_exchange(&t->clipped, false)) {   // notes §22: the lamp held a moment, as the other Alikes'
        t->clipUntil = seconds + CLIP_HOLD_S;
    }
    os_draw_set_levels(&t->levels, seconds < t->clipUntil);

    for (uint32_t layer = 0; layer < OS_LAYERS; layer++) {
        free_acknowledged(t, &t->layer[layer]);

        for (uint32_t id = 0; id < kOsParamCount; id++) {
            synthlib_panel_ui_set_value(global_id(layer, id), synthlib_plugin_param_value(user, global_id(layer, id)));
        }
    }

    for (uint32_t i = 0; i < kOsGlobalCount; i++) {
        synthlib_panel_ui_set_value(OS_GLOBAL_BASE + i, synthlib_plugin_param_value(user, OS_GLOBAL_BASE + i));
    }
}

// The browser's presses are its own until the release; everything else is the panel's
static bool panel_press(void * user, double x, double y) {
    return synthlib_panel_ui_press(user, x, y) || os_browse_held();
}

static bool panel_keeps_pointer(void * user) {
    return os_browse_held() || synthlib_panel_ui_keeps_pointer(user);
}

static void panel_drag_to(void * user, double x, double y) {
    if (os_browse_held()) {
        os_browse_drag_to((tCoord){x, y});
    } else {
        synthlib_panel_ui_drag_to(user, x, y);
    }
}

static void panel_release(void * user, double x, double y) {
    if (os_browse_held()) {
        os_browse_release((tCoord){x, y});
    }
    synthlib_panel_ui_release(user, x, y);
}

static void panel_scroll(void * user, double x, double y, double dy) {
    if (!os_draw_browsing() || synthlib_panel_ui_menu_active() || !os_browse_scroll((tCoord){x, y}, dy / 20.0)) {
        synthlib_panel_ui_scroll(user, x, y, dy);
    }
}

static const tSynthLibPanel      gPanel = {
    .canvasWidth  = OS_CANVAS_W,
    .init         = os_panel_init,
    .sync         = os_panel_sync,
    .frame        = synthlib_panel_ui_frame,
    .press        = panel_press,
    .dragBy       = synthlib_panel_ui_drag_by,
    .keepsPointer = panel_keeps_pointer,
    .dragTo       = panel_drag_to,
    .release      = panel_release,
    .scroll       = panel_scroll,
    .key          = synthlib_panel_ui_key,
    .pointer      = os_draw_set_mouse,
    .menuActive   = synthlib_panel_ui_menu_active,
    .dropOver     = os_draw_drop_over,
    .drop         = os_draw_drop,
};

static void * os_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height) {
    (void)desc;
    return synthlib_panel_view_create(&gPanel, inst, width, height);
}

#endif // SYNTHLIB_NO_EDITOR

static const tSynthLibBus        gOutputs[1] = {{"Out", 2, false, true}};

static const tSynthLibPluginDesc gDescriptor = {
    .name               = "OneShot",
    .vendor             = "Chris Purusha",
    .url                = "https://github.com/chrispurusha/AllAlike",
    .email              = "",
    .version            = OS_VERSION_STRING,

    .isInstrument       = true,
    .vst3SubCategory    = "Instrument|Sampler",
    .outputs            = gOutputs,
    .numOutputs         =                                          1,
    .wantsMidiIn        = true,
    .wantsTransport     = true,   // notes §26: the host tempo and song position
    .wantsBypass        = true,

    .vst3ProcessorUid   = gProcessorUid,
    .vst3ControllerUid  = gControllerUid,
    .auType             = OS_AU_TYPE,
    .auSubType          = OS_AU_SUBTYPE,
    .auManufacturer     = OS_AU_MANUFACTURER,
    .auVersion          = OS_AU_VERSION,
    .auBundleId         = OS_AU_BUNDLE_ID,

    .params             = gAllParams,
    .numParams          = GLOBALS_AT + kOsGlobalCount,

#ifndef SYNTHLIB_NO_EDITOR
    .editorDefaultWidth = OS_CANVAS_W,
    .editorMinWidth     = OS_CANVAS_W * 0.75,
    .editorMaxWidth     = OS_CANVAS_W * 2.0,
    .editorAspect       = OS_CANVAS_W / OS_CANVAS_H,
#endif

    .cb                 = {
        .create         = os_create,
        .destroy        = os_destroy,
        .prepare        = os_prepare,
        .setActive      = os_set_active,
        .process        = os_process,
        .noteOn         = os_note_on,
        .noteOff        = os_note_off,
        .setParam       = os_set_param,
        .getParam       = os_get_param,
        .paramText      = os_param_text_cb,
        .getState       = os_get_state,
        .setState       = os_set_state,
        .latencySamples = os_latency,
#ifndef SYNTHLIB_NO_EDITOR
        .createView     = os_create_view,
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

SYNTHLIB_PLUGIN_REGISTER(plugin_variants, "oneshot")
