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
#include "synthlibPluginFiles.h"
#include "synthlibLog.h"
#include "synthlibTypes.h"
#include "osCache.h"
#ifndef SYNTHLIB_NO_EDITOR   // notes §14: the MPC build has no editor
#include "synthlibPanelView.h"
#include "synthlibPanelUi.h"
#include "osDraw.h"
#include "osPrefs.h"
#include "osPreset.h"
#endif
#include "osFx.h"
#include "osParams.h"
#include "osSample.h"
#include "osVoice.h"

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
#define OS_AU_TYPE             FOUR_CC('a', 'u', 'm', 'u')
#define OS_AU_SUBTYPE          FOUR_CC('O', 'n', 'S', 'h')
#define OS_AU_MANUFACTURER     FOUR_CC('C', 'P', 'u', 'r')
#define OS_AU_BUNDLE_ID        "com.chrispurusha.oneshot.au"

#define MAX_EVENTS             (256)
#define MAX_RETIRED            (64)
#define AUDITION_VELOCITY      (0.8f)
#define PATH_LENGTH            (2048)
#define SAMPLE_PARAM           (OS_LAYERS * OS_LAYER_STRIDE)  // notes §13: the Sample list, outside every layer
#define SAMPLE_LIST_MAX        (128)
#define NO_SAMPLE              (-1)
#define LIST_RESCAN_SECONDS    (2)
#define LOADER_POLL_NS         (20000000L)

typedef struct {
    uint32_t offset;
    uint8_t  note;
    bool     on;
    float    velocity;
} tOsEvent;

// notes §1: a sample replaced while the audio thread may still be playing it
typedef struct {
    tOsSample * sample;
    uint32_t    generation;    // freed once the audio thread has acknowledged this generation
} tRetired;

// notes §6: one of the four layers - all a one-sample instance was, with its own sample, settings and voices
typedef struct {
    tOsVoices         voices;
    _Atomic double    values[kOsParamCount];     // normalized

    _Atomic(tOsSample *) sample;                 // the one notes play; swapped by the main thread
    _Atomic uint32_t  generation;                // bumped after each swap
    _Atomic uint32_t  acknowledged;              // the audio thread: no voice plays anything older
    tRetired          retired[MAX_RETIRED];      // main thread
    uint32_t          retiredCount;
    const tOsSample * playing;                   // audio thread: the sample its voices were last given

    char              path[PATH_LENGTH];         // main thread: kept when the file cannot be read
    tOsFxState        fx;                        // notes §9: the layer's filter and saturation, after its voices
    tOsCacheRequest   prefetched;                // audio thread: the last root pitch asked for
    double            prefetchedSetting[3];      // and the Stretch, Sync and Base it was asked at
} tOsLayer;

#define NO_AUDITION    (-1)

typedef struct {
    tOsLayer        layer[OS_LAYERS];
    double          hostRate;
    double          hostTempo;                   // audio thread: the host's, kept when it stops sending one
    tOsEvent        events[MAX_EVENTS];
    uint32_t        eventCount;
    _Atomic int     audition;                    // notes §6: a layer, + OS_LAYERS for the stack; NO_AUDITION

    tOsCache        cache;                       // notes §4: resampled copies for every layer, built by its one thread
    _Atomic(const tOsSample *) borrowed;         // the sample the cache's thread is reading; never freed under it
    _Atomic bool    oversample;                  // notes §10: saturation at 2x, every layer OS_FX_LATENCY late
    bool            oversampling;                // audio thread: what it last ran with
    _Atomic bool    tails;                       // notes §12: a new sample lets the old one's notes release

    pthread_mutex_t loadLock;                    // notes §13: the host's thread and the loader both load
    pthread_mutex_t listLock;
    char            listFolder[PATH_LENGTH];     // what the Sample list lists, and when it last looked
    time_t          listedAt;
    char *          list[SAMPLE_LIST_MAX];       // relative to listFolder, sorted
    int             listCount;
    _Atomic double  sampleValue;                 // the Sample parameter, normalized
    _Atomic int     wantSample;                  // the audio thread asks, the loader loads; NO_SAMPLE
    _Atomic bool    wantFirst;                   // notes §15: the Sample's own value, until a host sets one or a state brings one
    _Atomic bool    loaderRun;
    pthread_t       loader;
    bool            loaderStarted;
} tOsPlugin;

// ---- parameters: every layer's - notes §6 ------------------------------------------------------------------

static tSynthLibParam gAllParams[(OS_LAYERS * kOsParamCount) + 1];   // + the Sample list, last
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
            os_sample_free(l->retired[i].sample);
        } else {
            l->retired[keep++] = l->retired[i];
        }
    }

    l->retiredCount = keep;
}

static void install_sample(tOsPlugin * t, tOsLayer * l, tOsSample * sample) {
    tOsSample * old        = atomic_exchange(&l->sample, sample);
    uint32_t    generation = atomic_fetch_add(&l->generation, 1) + 1;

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
    char        unused[512];
    tOsLayer *  l      = &t->layer[layer];
    tOsSample * sample = os_sample_load(path, (error != NULL) ? error : unused, (error != NULL) ? errorLength : sizeof(unused));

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

    if ((t->listCount >= SAMPLE_LIST_MAX) || (name[0] == '.') || !os_sample_is_audio_file(name)) {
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

// The loader: a Sample the audio thread asked for, read here, never there
static void * loader_main(void * arg) {
    tOsPlugin *           t    = (tOsPlugin *)arg;
    const struct timespec tick = {0, LOADER_POLL_NS};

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
        nanosleep(&tick, NULL);
    }
    return NULL;
}

// notes §4: the cache's thread reads only a layer's current sample, and marks it first so it cannot be freed meanwhile
static const tOsSample * cache_borrow(void * user, uint32_t serial) {
    tOsPlugin * t = (tOsPlugin *)user;

    for (int i = 0; i < OS_LAYERS; i++) {
        const tOsSample * s = atomic_load(&t->layer[i].sample);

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

static void cache_give_back(void * user, const tOsSample * sample) {
    (void)sample;
    atomic_store(&((tOsPlugin *)user)->borrowed, NULL);
}

// ---- lifetime -----------------------------------------------------------------------------------------------

static void * os_create(const tSynthLibPluginDesc * desc) {
    tOsPlugin * t = (tOsPlugin *)calloc(1, sizeof(tOsPlugin));
    bool        cached;

    (void)desc;

    if (t == NULL) {
        return NULL;
    }
    atomic_store(&t->tails, true); // on by default
    t->hostRate      = 48000.0;
    t->hostTempo     = 120.0;      // until the host says otherwise
    atomic_store(&t->audition, NO_AUDITION);
    atomic_store(&t->wantSample, NO_SAMPLE);
    atomic_store(&t->wantFirst, true);
    pthread_mutex_init(&t->loadLock, NULL);
    pthread_mutex_init(&t->listLock, NULL);
    cached           = os_cache_init(&t->cache, (tOsCacheSource){cache_borrow, cache_give_back}, t);

    for (int i = 0; i < OS_LAYERS; i++) {
        tOsLayer * l = &t->layer[i];

        for (uint32_t id = 0; id < kOsParamCount; id++) {
            atomic_store(&l->values[id], gOsParams[id].defaultNormalized);
        }

        os_voices_init(&l->voices, t->hostRate);

        if (cached) {
            os_voices_set_cache(&l->voices, &t->cache);
        }
    }

#ifndef SYNTHLIB_NO_EDITOR
    os_prefs_init();
#endif
    atomic_store(&t->loaderRun, true);
    t->loaderStarted = (pthread_create(&t->loader, NULL, loader_main, t) == 0);
    synthlib_log_line("created - OneShot %s", OS_VERSION_STRING);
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
        os_voices_stop(&t->layer[i].voices);
    }

    os_cache_destroy(&t->cache);

    for (int i = 0; i < OS_LAYERS; i++) {
        tOsLayer * l = &t->layer[i];

        for (uint32_t k = 0; k < l->retiredCount; k++) {
            os_sample_free(l->retired[k].sample);
        }

        os_sample_free(atomic_load(&l->sample));
    }

    pthread_mutex_destroy(&t->loadLock);
    pthread_mutex_destroy(&t->listLock);
    free(t);
}

// notes §10: the whole instance's; the host is told the new lateness
// The audio thread notices the change at its next block and tells the host (os_process)
static void set_oversampling(tOsPlugin * t, bool on) {
    atomic_store(&t->oversample, on);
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

static uint32_t os_latency(void * inst) {
    return oversampling_in_force((tOsPlugin *)inst) ? OS_FX_LATENCY : 0;
}

// notes §2: the plug-in's own state - OSS3 the four layers' paths and the instance's flags, OSS2 the paths alone, OSS1
// (a one-sample project) the first's
#define STATE_MAGIC        "OSS3"
#define STATE_LENGTH       (4 + (OS_LAYERS * PATH_LENGTH) + 4)
#define STATE2_MAGIC       "OSS2"
#define STATE2_LENGTH      (4 + (OS_LAYERS * PATH_LENGTH))
#define FLAG_OVERSAMPLE    (1u)
#define FLAG_TAILS         (2u)
#define STATE1_MAGIC       "OSS1"
#define STATE1_LENGTH      (4 + PATH_LENGTH)

static size_t os_get_state(void * inst, void * out, size_t len) {
    tOsPlugin * t     = (tOsPlugin *)inst;

    if ((out == NULL) || (len < STATE_LENGTH)) {
        return STATE_LENGTH;
    }
    memcpy(out, STATE_MAGIC, 4);

    for (int i = 0; i < OS_LAYERS; i++) {
        memcpy((uint8_t *)out + 4 + (i * PATH_LENGTH), t->layer[i].path, PATH_LENGTH);
    }

    uint32_t    flags = (atomic_load(&t->oversample) ? FLAG_OVERSAMPLE : 0u) | (atomic_load(&t->tails) ? FLAG_TAILS : 0u);
    uint8_t *   f     = (uint8_t *)out + STATE2_LENGTH;

    f[0] = (uint8_t)flags;
    f[1] = f[2] = f[3] = 0;
    return STATE_LENGTH;
}

static void restore_layer(tOsPlugin * t, int layer, const uint8_t * saved) {
    tOsLayer * l = &t->layer[layer];
    char       path[PATH_LENGTH];

    memcpy(path, saved, PATH_LENGTH);
    path[PATH_LENGTH - 1] = '\0';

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

    bool            v3 = (data != NULL) && (len >= STATE_LENGTH) && (memcmp(data, STATE_MAGIC, 4) == 0);

    if (v3 || ((data != NULL) && (len >= STATE2_LENGTH) && (memcmp(data, STATE2_MAGIC, 4) == 0))) {
        for (int i = 0; i < OS_LAYERS; i++) {
            restore_layer(t, i, p + 4 + (i * PATH_LENGTH));
        }

        set_oversampling(t, v3 && ((p[STATE2_LENGTH] & FLAG_OVERSAMPLE) != 0));
        atomic_store(&t->tails, !v3 || ((p[STATE2_LENGTH] & FLAG_TAILS) != 0));   // older states: the default, on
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

    for (int i = 0; i < OS_LAYERS; i++) {
        t->layer[i].voices.hostRate = setup->sampleRate;
        os_voices_set_offline(&t->layer[i].voices, setup->offline);   // notes §11
    }
}

static void os_set_active(void * inst, bool active) {
    tOsPlugin * t = (tOsPlugin *)inst;

    (void)active;
    t->eventCount = 0;

    for (int i = 0; i < OS_LAYERS; i++) {
        os_voices_stop(&t->layer[i].voices);
        os_fx_reset(&t->layer[i].fx);
    }
}

// ---- playing ------------------------------------------------------------------------------------------------

static double value(const tOsLayer * l, uint32_t id) {
    return atomic_load(&((tOsLayer *)l)->values[id]);
}

static long step(const tOsLayer * l, uint32_t id) {
    return lround(value(l, id) * gOsParams[id].stepCount);
}

static tOsPlay make_play(const tOsLayer * l) {
    double values[kOsParamCount];

    for (uint32_t id = 0; id < kOsParamCount; id++) {
        values[id] = value(l, id);
    }

    return (tOsPlay){
        .tune        = (double)(step(l, kOsParamTune) - 24) + ((double)(step(l, kOsParamFine) - 50) / 100.0),
        .velocity    = value(l, kOsParamVelocity),
        .keyTrack    = step(l, kOsParamKeyTrack) > 0,
        .rootKey     = (int)step(l, kOsParamRootKey),
        .gate        = step(l, kOsParamMode) > 0,
        .mono        = step(l, kOsParamVoices) > 0,
        .pan         = (double)(step(l, kOsParamPan) - 64) / 64.0,
        .gain        = os_volume_gain(value(l, kOsParamVolume)) * os_normalise_gain(atomic_load(&((tOsLayer *)l)->sample), value(l, kOsParamNormalise)),
        .env         = os_env_shape(values),
        .start       = os_start_time(value(l, kOsParamStart)),
        .snap        = step(l, kOsParamSnap) > 0,
        .reverse     = step(l, kOsParamReverse) > 0,
        .protect     = os_protect_time(value(l, kOsParamProtect)),
        .protectSnap = step(l, kOsParamProtectSnap) > 0,
        .end         = os_end_fraction(value(l, kOsParamEnd)),
        .delay       = os_delay_time(value(l, kOsParamDelay)),
    };
}

// notes §5: Stretch, times the base tempo over the host's with Sync on; the envelope's times follow it
static void apply_stretch(const tOsLayer * l, double hostTempo, tOsPlay * p) {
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
static void prefetch(tOsPlugin * t, tOsLayer * l, const tOsSample * sample, const tOsPlay * p) {
    tOsCacheRequest want       = {os_voices_key(&l->voices, sample, p, (uint8_t)p->rootKey), !p->keyTrack};
    tOsCacheKey     was        = l->prefetched.key;
    double          setting[3] = {value(l, kOsParamStretch), value(l, kOsParamSync), value(l, kOsParamBaseTempo)};
    bool            changed    = (want.key.serial != was.serial) || (want.key.reverse != was.reverse)
                                 || (want.key.step != was.step) || (want.key.hostRate != was.hostRate)
                                 || (want.key.protect != was.protect) || (want.only != l->prefetched.only)
                                 || (memcmp(setting, l->prefetchedSetting, sizeof(setting)) != 0)
                                 || ((want.key.stretch == 1.0) != (was.stretch == 1.0));

    if (changed) {
        os_cache_request(&t->cache, want.key, want.only);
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

// notes §6: a note to every layer whose keys it falls in; a note off to all of them
static void play(tOsPlugin * t, const tOsSample *const * sample, const tOsPlay * p, const tOsEvent * e) {
    for (int i = 0; i < OS_LAYERS; i++) {
        if (!e->on) {
            os_voices_note_off(&t->layer[i].voices, &p[i], e->note);
        } else if ((sample[i] != NULL) && !muted(&t->layer[i]) && in_range(&t->layer[i], e->note)) {
            os_voices_note_on(&t->layer[i].voices, sample[i], &p[i], e->note, e->velocity);
        }
    }
}

// notes §9: the layer's effects as set
static tOsFx make_fx(const tOsLayer * l) {
    return (tOsFx){
        .filter   = step(l, kOsParamFilter) > 0,
        .lowHz    = os_cut_hz(value(l, kOsParamLowCut)),
        .highHz   = os_cut_hz(value(l, kOsParamHighCut)),
        .slope    = (tOsSlope)step(l, kOsParamSlope),
        .saturate = step(l, kOsParamSaturate) > 0,
        .mode     = (tOsSatMode)step(l, kOsParamSatMode),
        .gainDb   = os_param_db(kOsParamSatGain, value(l, kOsParamSatGain)),
        .outputDb = os_param_db(kOsParamSatOutput, value(l, kOsParamSatOutput)),
        .warmthDb = os_param_db(kOsParamSatWarmth, value(l, kOsParamSatWarmth)),
        .hfHz     = os_hf_hz(value(l, kOsParamSatHf)),
    };
}

#define FX_CHUNK    (256)

// notes §9: each layer's voices, through its effects when it has any on, into the shared output
static void render(tOsPlugin * t, const tOsPlay * p, const tOsFx * fx, float * left, float * right, uint32_t frames) {
    float l[FX_CHUNK], r[FX_CHUNK];

    for (int i = 0; i < OS_LAYERS; i++) {
        tOsLayer * layer = &t->layer[i];

        if (!fx[i].filter && !fx[i].saturate && !fx[i].oversample) {
            os_voices_render(&layer->voices, &p[i], left, right, frames);
            continue;
        }

        for (uint32_t at = 0; at < frames; at += FX_CHUNK) {
            uint32_t n = ((frames - at) < FX_CHUNK) ? (frames - at) : FX_CHUNK;

            memset(l, 0, n * sizeof(float));
            memset(r, 0, n * sizeof(float));
            os_voices_render(&layer->voices, &p[i], l, r, n);
            os_fx_process(&layer->fx, &fx[i], t->hostRate, l, (right != NULL) ? r : NULL, n);

            for (uint32_t k = 0; k < n; k++) {
                left[at + k] += l[k];

                if (right != NULL) {
                    right[at + k] += r[k];
                }
            }
        }
    }
}

static void os_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                       uint32_t frames, const tSynthLibTransport * transport) {
    tOsPlugin *       t            = (tOsPlugin *)inst;
    uint32_t          generation[OS_LAYERS];
    const tOsSample * sample[OS_LAYERS];
    tOsPlay           p[OS_LAYERS];
    tOsFx             fx[OS_LAYERS];

    (void)in;
    (void)numIn;

    if ((transport != NULL) && transport->tempoValid && (transport->tempo > 0.0)) {
        t->hostTempo = transport->tempo;
    }
    // notes §10: a change of lateness starts every layer's effects afresh, and the host is told (it reads the
    // figure again on the main thread; the message is posted, so nothing re-enters the plug-in from here)
    bool              oversampling = oversampling_in_force(t);

    if (oversampling != t->oversampling) {
        for (int i = 0; i < OS_LAYERS; i++) {
            os_fx_reset(&t->layer[i].fx);
        }

        t->oversampling = oversampling;
        synthlib_plugin_latency_changed(t);
    }

    for (int i = 0; i < OS_LAYERS; i++) {
        tOsLayer * l = &t->layer[i];

        generation[i]    = atomic_load(&l->generation);
        sample[i]        = atomic_load(&l->sample);
        p[i]             = make_play(l);
        fx[i]            = make_fx(l);
        fx[i].oversample = oversampling;
        apply_stretch(l, t->hostTempo, &p[i]);

        // notes §1: a new sample ends what the old one was playing, with a short fade - with Tails, its notes
        // release instead (notes §12)
        if (sample[i] != l->playing) {
            if (atomic_load(&t->tails)) {
                os_voices_release_all(&l->voices);
            } else {
                os_voices_fade_all(&l->voices);
            }
            l->playing = sample[i];
        }

        if (sample[i] != NULL) {
            prefetch(t, l, sample[i], &p[i]);
        }

        if (muted(l)) {
            os_voices_fade_all(&l->voices);   // notes §7
        }
    }

    // notes §6: Play - the shown layer alone at its root key, or that key through every layer it reaches
    int audition = atomic_exchange(&t->audition, NO_AUDITION);

    if (audition != NO_AUDITION) {
        int      shown = audition % OS_LAYERS;
        uint8_t  key   = (uint8_t)p[shown].rootKey;
        tOsEvent e     = {0, key, true, AUDITION_VELOCITY};

        if (audition >= OS_LAYERS) {
            play(t, sample, p, &e);
        } else if ((sample[shown] != NULL) && !muted(&t->layer[shown])) {
            os_voices_note_on(&t->layer[shown].voices, sample[shown], &p[shown], key, AUDITION_VELOCITY);
        }
    }

    if ((out == NULL) || (numOut == 0) || (out[0] == NULL)) {
        for (uint32_t i = 0; i < t->eventCount; i++) {
            play(t, sample, p, &t->events[i]);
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
    for (uint32_t i = 0; i < t->eventCount; i++) {
        uint32_t at = (t->events[i].offset < frames) ? t->events[i].offset : frames;

        if (at > done) {
            render(t, p, fx, left + done, (right != NULL) ? right + done : NULL, at - done);
            done = at;
        }
        play(t, sample, p, &t->events[i]);
    }

    t->eventCount = 0;

    if (done < frames) {
        render(t, p, fx, left + done, (right != NULL) ? right + done : NULL, frames - done);
    }

    for (uint32_t ch = 2; ch < numOut; ch++) {
        if (out[ch] != NULL) {
            memset(out[ch], 0, (size_t)frames * sizeof(float));
        }
    }

    for (int i = 0; i < OS_LAYERS; i++) {
        if (!os_voices_use_other_than(&t->layer[i].voices, sample[i])) {
            atomic_store(&t->layer[i].acknowledged, generation[i]);
        }
    }
}

static void os_set_param(void * inst, uint32_t globalId, double normalized) {
    uint32_t    layer, id;
    tOsPlugin * t = (tOsPlugin *)inst;

    if (split_id(globalId, &layer, &id)) {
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

    if (!split_id(globalId, &layer, &id)) {
        return false;
    }
    os_param_text(id, normalized, out, len);
    return true;
}

// ---- the editor ---------------------------------------------------------------------------------------------

#ifndef SYNTHLIB_NO_EDITOR

static bool host_load(void * user, int layer, const char * path, char * error, size_t errorLength) {
    return load_sample((tOsPlugin *)user, layer, path, error, errorLength);
}

static const tOsSample * host_sample(void * user, int layer) {
    return atomic_load(&((tOsPlugin *)user)->layer[layer].sample);
}

static const char * host_path(void * user, int layer) {
    return ((tOsPlugin *)user)->layer[layer].path;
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

// notes §8: the layer back to empty - its sample retired like a replaced one, its settings left alone
static void host_clear(void * user, int layer) {
    tOsPlugin * t = (tOsPlugin *)user;

    pthread_mutex_lock(&t->loadLock);
    t->layer[layer].path[0] = '\0';
    install_sample(t, &t->layer[layer], NULL);
    pthread_mutex_unlock(&t->loadLock);
    synthlib_log_line("layer %d: cleared", layer + 1);
}

static bool host_oversampling(void * user) {
    return atomic_load(&((tOsPlugin *)user)->oversample);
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

        for (uint32_t id = 0; id < kOsParamCount; id++) {
            preset->value[layer][id] = synthlib_plugin_param_value(user, global_id(layer, id));
        }
    }

    preset->oversample = atomic_load(&t->oversample);
    preset->tails      = atomic_load(&t->tails);
    bool         ok     = os_preset_write(path, preset, error, errorLength);

    free(preset);
    return ok;
}

// Every layer, its controls through the host as edits (as Reset); a sample that will not load is kept as Missing
static bool host_load_preset(void * user, const char * path, char * error, size_t errorLength) {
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

        if (sample[0] == '\0') {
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

    set_oversampling(t, preset->oversample);
    atomic_store(&t->tails, preset->tails);

    if (error[0] != '\0') {
        size_t used = strlen(error);

        snprintf(error + used, errorLength - used, "\n\ncould not be read; the preset's other settings are in.");
    }
    synthlib_log_line("preset: %s", preset->name);
    free(preset);
    return true;
}

static const tOsSampleHost gSampleHost = {
    .load         = host_load,         .sample          = host_sample,           .path = host_path, .audition = host_audition, .reset = host_reset, .clear = host_clear,
    .oversampling = host_oversampling, .setOversampling = host_set_oversampling,
    .tails        = host_tails,        .setTails        = host_set_tails,
    .savePreset   = host_save_preset,  .loadPreset      = host_load_preset,
};

// The editor is SynthLib's synthlibPanelUi with OneShot's part added (osDraw.c); a dial's edit goes to the shown
// layer's copy of its parameter, by the panel's parameter base
static void os_panel_init(void) {
    os_draw_init();
    os_draw_set_host(&gSampleHost);
}

static void os_panel_sync(void * user) {
    tOsPlugin * t = (tOsPlugin *)user;

    os_draw_set_user(user);

    for (uint32_t layer = 0; layer < OS_LAYERS; layer++) {
        free_acknowledged(t, &t->layer[layer]);

        for (uint32_t id = 0; id < kOsParamCount; id++) {
            synthlib_panel_ui_set_value(global_id(layer, id), synthlib_plugin_param_value(user, global_id(layer, id)));
        }
    }
}

static const tSynthLibPanel      gPanel = {
    .canvasWidth  = OS_CANVAS_W,
    .init         = os_panel_init,
    .sync         = os_panel_sync,
    .frame        = synthlib_panel_ui_frame,
    .press        = synthlib_panel_ui_press,
    .dragBy       = synthlib_panel_ui_drag_by,
    .keepsPointer = synthlib_panel_ui_keeps_pointer,
    .dragTo       = synthlib_panel_ui_drag_to,
    .release      = synthlib_panel_ui_release,
    .scroll       = synthlib_panel_ui_scroll,
    .key          = synthlib_panel_ui_key,
    .pointer      = os_draw_set_mouse,
    .menuActive   = synthlib_panel_ui_menu_active,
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
    .url                = "",
    .email              = "",
    .version            = OS_VERSION_STRING,

    .isInstrument       = true,
    .vst3SubCategory    = "Instrument|Sampler",
    .outputs            = gOutputs,
    .numOutputs         =                               1,
    .wantsMidiIn        = true,

    .vst3ProcessorUid   = gProcessorUid,
    .vst3ControllerUid  = gControllerUid,
    .auType             = OS_AU_TYPE,
    .auSubType          = OS_AU_SUBTYPE,
    .auManufacturer     = OS_AU_MANUFACTURER,
    .auVersion          = OS_AU_VERSION,
    .auBundleId         = OS_AU_BUNDLE_ID,

    .params             = gAllParams,
    .numParams          = (OS_LAYERS * kOsParamCount) + 1,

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
