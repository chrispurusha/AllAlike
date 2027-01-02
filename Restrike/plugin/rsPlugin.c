/*
 * Restrike - the plug-in: eight pads, their sounds, the learning and the saved state.
 *
 * Copyright (C) 2027 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/rsPlugin.md - "// notes §k" refers there.

#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "synthlibPlugin.h"
#include "synthlibLog.h"
#include "synthlibPanelUi.h"
#include "synthlibUndo.h"
#include "samplerSample.h"
#include "audioFile.h"

#include "rsDraw.h"
#include "rsLearn.h"
#include "rsPlugin.h"

#ifndef RS_VERSION_STRING
#define RS_VERSION_STRING    "0.0.0"
#endif
#ifndef RS_AU_VERSION
#define RS_AU_VERSION        (0)
#endif

#define FIRST_NOTE           (36)
#define FIRST_KEY            (48) // notes §2: a pad played by the keys: from here up, its own pitch at C3
#define MIDDLE_KEY           (60)
#define MAX_EVENTS           (256)
#define MAX_RETIRED          (64)
#define MAX_JOBS             (16)
#define STRIKE               (0.85f) // the panel's own velocity
#define CLIP_LEVEL           (0.5f)

static const uint8_t gProcessorUid[16]  = {0x6B, 0xA4, 0x1E, 0xD0, 0x93, 0x57, 0x4C, 0x2A, 0xB1, 0x0E, 0x7D, 0x38, 0xF4, 0x62, 0xC9, 0x15};
static const uint8_t gControllerUid[16] = {0xD7, 0x20, 0x5A, 0x8C, 0x1F, 0xE3, 0x46, 0xB9, 0x8D, 0x74, 0x02, 0xAB, 0x59, 0xC6, 0x3E, 0xF1};

typedef struct {
    _Atomic(tRsModel *) model;             // what the audio thread plays; NULL none
    tRsKind kind;                          // the rest under the lock
    float   off;
    char    path[RS_PATH];
} tSlot;

typedef struct {
    void *   what;
    uint32_t when;                         // the count of blocks as it was let go
} tRetired;

typedef struct {
    int  pad, side;                        // pad -1: to be heard as it is
    char path[RS_PATH];
} tJob;

typedef struct {
    uint32_t frames, at;                   // at: the audio thread's
    float *  left, * right;
} tClip;

typedef struct {
    uint32_t at;
    uint8_t  note;
    float    velocity;
} tEvent;

typedef struct {
    tRsEngine        engine;               // the audio thread's
    _Atomic double   pad[RS_PADS][kRsPadCount];
    _Atomic double   global[kRsGlobalCount];
    tSlot            slot[RS_PADS][2];
    _Atomic uint32_t blocks;               // notes §1: odd while one is being made
    tRetired         retired[MAX_RETIRED];
    int              retiredCount;
    pthread_mutex_t  lock;                 // the slots, the jobs, the retired; never the audio thread's
    tEvent           event[MAX_EVENTS];
    int              events;
    _Atomic uint32_t strike;               // a bit a pad
    _Atomic uint32_t hits[RS_PADS];
    atomic_bool      silence;
    float            volume;               // as it is now, on its way to the dial's
    _Atomic double   rate;
    _Atomic(tClip *)     clip;
    tSlLevels        levels;
    // the learning: notes §3
    pthread_t        worker;
    bool             workerRuns;
    pthread_cond_t   wake;
    tJob             job[MAX_JOBS];
    int              jobs;
    tJob             now;                  // what the worker is at
    bool             busy;
    _Atomic float    done;
    atomic_bool      stop, quit;
    char             failure[640];
    int              shown;
    char             kitName[RS_NAME];
} tRestrike;

// ---- What the audio thread may still be reading - notes §1 -------------------------------------------------------

static void free_clip(tClip * c) {
    if (c != NULL) {
        free(c->left);
        free(c->right);
        free(c);
    }
}

static void sweep(tRestrike * t) {                     // under the lock
    uint32_t now  = atomic_load(&t->blocks);
    int      kept = 0;

    for (int i = 0; i < t->retiredCount; i++) {
        tRetired r = t->retired[i];

        if (((r.when & 1u) == 0u) || (r.when != now)) {
            free(r.what);
        } else {
            t->retired[kept++] = r;
        }
    }

    t->retiredCount = kept;
}

static void retire(tRestrike * t, void * what) {       // under the lock, after it was taken from where it was
    sweep(t);

    if ((what != NULL) && (t->retiredCount < MAX_RETIRED)) {
        t->retired[t->retiredCount++] = (tRetired){
            what, atomic_load(&t->blocks)
        };
    }
    sweep(t);
}

static void put_slot(tRestrike * t, int pad, int side, tRsModel * model, tRsKind kind, float off, const char * path) {   // takes the model
    tSlot * s = &t->slot[pad][side];

    s->kind = (model != NULL) ? kind : eRsNone;
    s->off  = off;
    snprintf(s->path, sizeof(s->path), "%s", (path != NULL) ? path : "");
    retire(t, atomic_exchange(&s->model, model));
}

static void put_factory(tRestrike * t, int pad, int side, int sound) {
    tRsModel * m = (sound >= 0) ? malloc(sizeof(tRsModel)) : NULL;

    if (m != NULL) {
        rs_sound_make(sound, m);
    }
    put_slot(t, pad, side, m, eRsFactory, 0.0f, NULL);
}

// ---- The learning - notes §3 -------------------------------------------------------------------------------------

static void name_of(const char * path, char * out, size_t len) {
    const char * base = path;

    for (const char * p = path; *p != '\0'; p++) {
        base = ((*p == '/') || (*p == '\\')) ? (p + 1) : base;
    }

    snprintf(out, len, "%s", base);
    char *       dot  = strrchr(out, '.');

    if ((dot != NULL) && (dot != out)) {
        *dot = '\0';
    }
}

static void fail(tRestrike * t, const char * path, const char * why) {
    char name[256];

    name_of(path, name, sizeof(name));
    pthread_mutex_lock(&t->lock);
    snprintf(t->failure, sizeof(t->failure), "%s\n\n%s", name, why);
    pthread_mutex_unlock(&t->lock);
}

static void make_clip(tRestrike * t, const tSamplerSample * s) {
    tClip *  c     = calloc(1, sizeof(tClip));
    uint32_t count = 0;
    double   rate  = atomic_load(&t->rate);

    if (c == NULL) {
        return;
    }
    c->left   = audio_resample(s->data[0], s->frames, s->rate, rate, &c->frames);
    c->right  = (s->data[1] == s->data[0]) ? NULL : audio_resample(s->data[1], s->frames, s->rate, rate, &count);
    c->frames = ((c->right != NULL) && (count < c->frames)) ? count : c->frames;

    if (c->left == NULL) {
        free_clip(c);
        return;
    }
    // what was there is kept until the audio thread is past it
    tClip *  old   = atomic_exchange(&t->clip, c);

    pthread_mutex_lock(&t->lock);

    if (old != NULL) {
        retire(t, old->left);
        retire(t, old->right);
        retire(t, old);
    }
    pthread_mutex_unlock(&t->lock);
}

static void learn_one(tRestrike * t, const tJob * job) {
    char             error[512] = "";
    tSamplerSample * s          = sampler_sample_load(job->path, error, sizeof(error));

    if (s == NULL) {
        fail(t, job->path, error);
        return;
    }

    if (job->pad < 0) {
        make_clip(t, s);
        sampler_sample_free(s);
        return;
    }
    tRsModel *       m          = malloc(sizeof(tRsModel));
    char             name[RS_NAME];
    float            off        = 0.0f;
    tRsLearnWatch    watch      = {&t->done, &t->stop};

    name_of(job->path, name, sizeof(name));

    bool             good       = (m != NULL) && rs_learn(s->data[0], s->data[1], s->frames, s->rate, name, &watch, m, &off, error, sizeof(error));

    sampler_sample_free(s);

    if (good) {
        pthread_mutex_lock(&t->lock);
        put_slot(t, job->pad, job->side, m, eRsLearned, off, job->path);
        pthread_mutex_unlock(&t->lock);
        atomic_fetch_or(&t->strike, 1u << job->pad);
        synthlib_log_line("learned %s: %d modes, %.1f dB off", job->path, m->modes, (double)off);
    } else {
        free(m);

        if (!atomic_load(&t->stop)) {
            fail(t, job->path, error);
        }
    }
}

static void * worker_main(void * arg) {
    tRestrike * t = (tRestrike *)arg;

    pthread_mutex_lock(&t->lock);

    while (!atomic_load(&t->quit)) {
        if (t->jobs == 0) {
            pthread_cond_wait(&t->wake, &t->lock);
            continue;
        }
        t->now  = t->job[0];
        t->busy = true;
        t->jobs--;
        memmove(&t->job[0], &t->job[1], (size_t)t->jobs * sizeof(tJob));
        atomic_store(&t->done, 0.0f);
        atomic_store(&t->stop, atomic_load(&t->quit));
        pthread_mutex_unlock(&t->lock);
        learn_one(t, &t->now);
        pthread_mutex_lock(&t->lock);
        t->busy = false;
    }
    pthread_mutex_unlock(&t->lock);
    return NULL;
}

static void add_job(tRestrike * t, int pad, int side, const char * path) {
    pthread_mutex_lock(&t->lock);

    if (t->jobs < MAX_JOBS) {
        t->job[t->jobs] = (tJob){
            .pad = pad, .side = side
        };
        snprintf(t->job[t->jobs].path, sizeof(t->job[0].path), "%s", path);
        t->jobs++;
        pthread_cond_signal(&t->wake);
    }
    pthread_mutex_unlock(&t->lock);
}

// ---- What is saved - notes §4 ------------------------------------------------------------------------------------

#define STATE_MAGIC    "RSK1"
#define KIT_MAGIC      "RSKIT1\n"
#define SOUND_MAGIC    "RSSND1\n"

typedef struct {
    uint8_t * to;              // NULL: only counted
    size_t    size, at;
} tWriter;

typedef struct {
    const uint8_t * from;
    size_t          size, at;
    bool            good;
} tReader;

static void put(tWriter * w, const void * what, size_t n) {
    if ((w->to != NULL) && ((w->at + n) <= w->size)) {
        memcpy(w->to + w->at, what, n);
    }
    w->at += n;
}

static void put_u32(tWriter * w, uint32_t v) {
    put(w, &v, sizeof(v));
}

static void put_text(tWriter * w, const char * text) {
    uint32_t n = (uint32_t)strlen(text);

    put_u32(w, n);
    put(w, text, n);
}

static void get(tReader * r, void * out, size_t n) {
    r->good = r->good && (n <= (r->size - r->at));

    if (r->good) {
        memcpy(out, r->from + r->at, n);
        r->at += n;
    } else {
        memset(out, 0, n);
    }
}

static uint32_t get_u32(tReader * r) {
    uint32_t v;

    get(r, &v, sizeof(v));
    return v;
}

static void get_text(tReader * r, char * out, size_t len) {
    uint32_t n = get_u32(r);

    r->good              = r->good && (n < len);
    get(r, out, r->good ? n : 0);
    out[r->good ? n : 0] = '\0';
}

static void put_sound(tWriter * w, tSlot * s) {
    const tRsModel * m = atomic_load(&s->model);

    put_u32(w, (m != NULL) ? (uint32_t)s->kind : eRsNone);

    if (m == NULL) {
        return;
    }
    put_text(w, m->name);

    if (s->kind == eRsLearned) {
        put(w, &s->off, sizeof(s->off));
        put_text(w, s->path);
        put_u32(w, (uint32_t)sizeof(tRsModel));
        put(w, m, sizeof(tRsModel));
    }
}

static void get_sound(tRestrike * t, tReader * r, int pad, int side) {
    char       name[RS_NAME], path[RS_PATH];
    uint32_t   kind = get_u32(r);

    if (!r->good || (kind == eRsNone)) {
        put_slot(t, pad, side, NULL, eRsNone, 0.0f, NULL);
        return;
    }
    get_text(r, name, sizeof(name));

    if (kind == eRsFactory) {
        put_factory(t, pad, side, r->good ? rs_sound_find(name) : -1);
        return;
    }
    float      off;
    tRsModel * m    = malloc(sizeof(tRsModel));

    get(r, &off, sizeof(off));
    get_text(r, path, sizeof(path));
    r->good = r->good && (get_u32(r) == sizeof(tRsModel)) && (m != NULL);

    if (r->good) {
        get(r, m, sizeof(tRsModel));
        m->name[RS_NAME - 1] = '\0';
    }

    if (r->good && rs_model_sound(m)) {
        put_slot(t, pad, side, m, eRsLearned, isfinite(off) ? off : 0.0f, path);
    } else {
        free(m);
        put_slot(t, pad, side, NULL, eRsNone, 0.0f, NULL);
    }
}

static void put_sounds(tRestrike * t, tWriter * w) {
    for (int pad = 0; pad < RS_PADS; pad++) {
        for (int side = 0; side < 2; side++) {
            put_sound(w, &t->slot[pad][side]);
        }
    }
}

static void get_sounds(tRestrike * t, tReader * r) {
    for (int pad = 0; pad < RS_PADS; pad++) {
        for (int side = 0; side < 2; side++) {
            get_sound(t, r, pad, side);
        }
    }
}

static size_t rs_get_state(void * inst, void * out, size_t len) {
    tRestrike * t = (tRestrike *)inst;
    tWriter     w = {out, (out != NULL) ? len : 0, 0};

    put(&w, STATE_MAGIC, 4);
    put_u32(&w, (uint32_t)t->shown);
    pthread_mutex_lock(&t->lock);
    put_text(&w, t->kitName);
    put_sounds(t, &w);
    pthread_mutex_unlock(&t->lock);
    return w.at;
}

static void rs_set_state(void * inst, const void * data, size_t len) {
    tRestrike * t        = (tRestrike *)inst;
    tReader     r        = {data, len, 0, true};
    char        magic[4] = "";

    get(&r, magic, 4);

    if (!r.good || (memcmp(magic, STATE_MAGIC, 4) != 0)) {
        return;
    }
    t->shown = (int)(get_u32(&r) % RS_PADS);
    pthread_mutex_lock(&t->lock);
    get_text(&r, t->kitName, sizeof(t->kitName));
    get_sounds(t, &r);
    pthread_mutex_unlock(&t->lock);
}

// ---- Its life ----------------------------------------------------------------------------------------------------

static void name_kit(tRestrike * t, const char * name) {
    pthread_mutex_lock(&t->lock);
    snprintf(t->kitName, sizeof(t->kitName), "%s", name);
    pthread_mutex_unlock(&t->lock);
}

static void kit_sounds(tRestrike * t, const tRsKit * k) {
    pthread_mutex_lock(&t->lock);

    for (int pad = 0; pad < RS_PADS; pad++) {
        put_factory(t, pad, 0, rs_sound_find(k->pad[pad].sound));
        put_factory(t, pad, 1, (k->pad[pad].other != NULL) ? rs_sound_find(k->pad[pad].other) : -1);
    }

    pthread_mutex_unlock(&t->lock);
    name_kit(t, k->name);
}

static void * rs_create(const tSynthLibPluginDesc * desc) {
    tRestrike * t = calloc(1, sizeof(tRestrike));

    (void)desc;

    if (t == NULL) {
        return NULL;
    }

    for (uint32_t i = 0; i < RS_PARAMS; i++) {
        uint32_t id = rs_params()[i].id;

        atomic_store((id >= RS_GLOBAL_BASE) ? &t->global[id - RS_GLOBAL_BASE] : &t->pad[id / RS_STRIDE][id % RS_STRIDE], rs_params()[i].defaultNormalized);
    }

    pthread_mutex_init(&t->lock, NULL);
    pthread_cond_init(&t->wake, NULL);
    atomic_store(&t->rate, 48000.0);
    rs_engine_init(&t->engine, 48000.0);
    sllv_init(&t->levels, 48000.0);
    kit_sounds(t, rs_kit(0));
    synthlib_panel_ui_prefs_init("Restrike");
    t->workerRuns = (pthread_create(&t->worker, NULL, worker_main, t) == 0);
    synthlib_undo_state_ignore(t, 4, 4);               // the pad shown is no edit
    return t;
}

static void rs_destroy(void * inst) {
    tRestrike * t = (tRestrike *)inst;

    pthread_mutex_lock(&t->lock);
    atomic_store(&t->quit, true);
    atomic_store(&t->stop, true);
    pthread_cond_signal(&t->wake);
    pthread_mutex_unlock(&t->lock);

    if (t->workerRuns) {
        pthread_join(t->worker, NULL);
    }

    for (int i = 0; i < t->retiredCount; i++) {
        free(t->retired[i].what);
    }

    for (int pad = 0; pad < RS_PADS; pad++) {
        free(atomic_load(&t->slot[pad][0].model));
        free(atomic_load(&t->slot[pad][1].model));
    }

    free_clip(atomic_load(&t->clip));
    pthread_cond_destroy(&t->wake);
    pthread_mutex_destroy(&t->lock);
    free(t);
}

static void rs_prepare(void * inst, const tSynthLibSetup * setup) {
    tRestrike * t = (tRestrike *)inst;

    if (setup->sampleRate != atomic_load(&t->rate)) {
        atomic_store(&t->rate, setup->sampleRate);
        rs_engine_init(&t->engine, setup->sampleRate);
    }
    sllv_init(&t->levels, setup->sampleRate);
}

static void rs_reset(void * inst) {
    atomic_store(&((tRestrike *)inst)->silence, true);
}

// ---- Playing -----------------------------------------------------------------------------------------------------

static void rs_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t at) {
    tRestrike * t = (tRestrike *)inst;

    (void)channel;

    if (t->events < MAX_EVENTS) {
        t->event[t->events++] = (tEvent){
            at, note, velocity
        };
    }
}

static void rs_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t at) {     // a hit rings out
    (void)inst;
    (void)channel;
    (void)note;
    (void)velocity;
    (void)at;
}

static void hit_pad(tRestrike * t, int pad, float semitones, float velocity, uint32_t at) {
    double values[kRsPadCount];
    tRsHit h = {.model = atomic_load(&t->slot[pad][0].model), .other = atomic_load(&t->slot[pad][1].model)};

    if (h.model == NULL) {                                 // only a B: it is the sound
        h.model = h.other;
        h.other = NULL;
    }

    if (h.model == NULL) {
        return;
    }

    for (int i = 0; i < kRsPadCount; i++) {
        values[i] = atomic_load(&t->pad[pad][i]);
    }

    rs_param_hit(values, &h);
    h.tune    += semitones;
    h.velocity = velocity;
    h.pad      = (uint8_t)(pad + 1);
    h.wait     = at;
    rs_engine_hit(&t->engine, &h);
    atomic_fetch_add(&t->hits[pad], 1u);
}

// notes §2
static void play_note(tRestrike * t, const tEvent * e) {
    int keys = (int)rs_param_plain(RS_GLOBAL_BASE + kRsKeysPad, atomic_load(&t->global[kRsKeysPad]));

    if ((keys > 0) && (e->note >= FIRST_KEY)) {
        hit_pad(t, keys - 1, (float)e->note - (float)MIDDLE_KEY, e->velocity, e->at);
    } else if ((e->note >= FIRST_NOTE) && (e->note < (FIRST_NOTE + RS_PADS))) {
        hit_pad(t, e->note - FIRST_NOTE, 0.0f, e->velocity, e->at);
    }
}

static void add_clip(tRestrike * t, float * left, float * right, uint32_t frames) {
    tClip * c = atomic_load(&t->clip);

    if (c == NULL) {
        return;
    }

    for (uint32_t i = 0; (i < frames) && (c->at < c->frames); i++, c->at++) {
        left[i]  += CLIP_LEVEL * c->left[c->at];
        right[i] += CLIP_LEVEL * ((c->right != NULL) ? c->right : c->left)[c->at];
    }
}

static void rs_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut, uint32_t frames,
                       const tSynthLibTransport * transport) {
    tRestrike * t    = (tRestrike *)inst;
    float       mono[1024];

    (void)in;
    (void)numIn;
    (void)transport;
    atomic_fetch_add(&t->blocks, 1u);                      // notes §1

    if (atomic_exchange(&t->silence, false)) {
        rs_engine_silence(&t->engine);
    }
    uint32_t    hits = atomic_exchange(&t->strike, 0u);

    for (int pad = 0; pad < RS_PADS; pad++) {
        if ((hits & (1u << pad)) != 0u) {
            hit_pad(t, pad, 0.0f, STRIKE, 0);
        }
    }

    for (int i = 0; i < t->events; i++) {
        play_note(t, &t->event[i]);
    }

    t->events = 0;

    float       db   = (float)rs_param_plain(RS_GLOBAL_BASE + kRsVolume, atomic_load(&t->global[kRsVolume]));
    float       want = (db <= -39.99f) ? 0.0f : powf(10.0f, 0.05f * db);
    float       step = (frames > 0) ? ((want - t->volume) / (float)frames) : 0.0f;

    for (uint32_t done = 0; (numOut > 0) && (out[0] != NULL) && (done < frames);) {
        uint32_t n     = ((frames - done) < 1024u) ? (frames - done) : 1024u;
        float *  left  = out[0] + done;
        float *  right = ((numOut > 1) && (out[1] != NULL)) ? (out[1] + done) : mono;

        memset(left, 0, n * sizeof(float));
        memset(right, 0, n * sizeof(float));
        (void)rs_engine_render(&t->engine, left, right, n);
        add_clip(t, left, right, n);

        for (uint32_t i = 0; i < n; i++) {
            t->volume += step;
            left[i]   *= t->volume;
            right[i]  *= t->volume;
        }

        if (right == mono) {
            for (uint32_t i = 0; i < n; i++) {
                left[i] = 0.5f * (left[i] + right[i]);
            }
        }
        sllv_write(&t->levels, left, right, n);
        done += n;
    }

    t->volume = want;
    atomic_fetch_add(&t->blocks, 1u);
}

// ---- Parameters --------------------------------------------------------------------------------------------------

static void rs_set_param(void * inst, uint32_t id, double normalized) {
    tRestrike * t = (tRestrike *)inst;
    double      n = fmin(fmax(normalized, 0.0), 1.0);

    if (!rs_param_known(id)) {
        return;
    }
    atomic_store((id >= RS_GLOBAL_BASE) ? &t->global[id - RS_GLOBAL_BASE] : &t->pad[id / RS_STRIDE][id % RS_STRIDE], n);
}

static double rs_get_param(void * inst, uint32_t id) {
    tRestrike * t = (tRestrike *)inst;

    if (!rs_param_known(id)) {
        return 0.0;
    }
    return atomic_load((id >= RS_GLOBAL_BASE) ? &t->global[id - RS_GLOBAL_BASE] : &t->pad[id / RS_STRIDE][id % RS_STRIDE]);
}

static bool rs_text(const tSynthLibPluginDesc * desc, void * inst, uint32_t id, double normalized, char * out, size_t len) {
    (void)desc;
    (void)inst;

    if (!rs_param_known(id)) {
        return false;
    }
    rs_param_text(id, normalized, out, len);
    return true;
}

// ---- What the panel asks -----------------------------------------------------------------------------------------

void rs_inst_strike(void * inst, int pad) {
    atomic_fetch_or(&((tRestrike *)inst)->strike, 1u << pad);
}

uint32_t rs_inst_hits(void * inst, int pad) {
    return atomic_load(&((tRestrike *)inst)->hits[pad]);
}

void rs_inst_view(void * inst, int pad, int side, tRsSlotView * out) {
    tRestrike *      t = (tRestrike *)inst;
    tSlot *          s = &t->slot[pad][side];

    pthread_mutex_lock(&t->lock);
    const tRsModel * m = atomic_load(&s->model);

    out->kind = (m != NULL) ? s->kind : eRsNone;
    out->off  = s->off;
    snprintf(out->path, sizeof(out->path), "%s", s->path);

    if (m != NULL) {
        out->model = *m;
    } else {
        rs_model_clear(&out->model, "");
    }
    pthread_mutex_unlock(&t->lock);
}

void rs_inst_factory(void * inst, int pad, int side, int sound) {
    tRestrike * t = (tRestrike *)inst;

    synthlib_undo_label_current("Sound");
    pthread_mutex_lock(&t->lock);
    put_factory(t, pad, side, sound);
    pthread_mutex_unlock(&t->lock);
}

void rs_inst_learn(void * inst, int pad, int side, const char * path) {
    add_job((tRestrike *)inst, pad, side, path);
}

void rs_inst_original(void * inst, const char * path) {
    add_job((tRestrike *)inst, -1, 0, path);
}

void rs_inst_learning(void * inst, tRsLearning * out) {
    tRestrike * t = (tRestrike *)inst;

    pthread_mutex_lock(&t->lock);
    out->on      = t->busy && (t->now.pad >= 0);
    out->pad     = t->now.pad;
    out->side    = t->now.side;
    out->waiting = t->jobs;
    name_of(t->now.path, out->name, sizeof(out->name));
    pthread_mutex_unlock(&t->lock);
    out->done    = atomic_load(&t->done);
}

void rs_inst_stop_learning(void * inst) {
    tRestrike * t = (tRestrike *)inst;

    pthread_mutex_lock(&t->lock);
    t->jobs = 0;
    atomic_store(&t->stop, true);
    pthread_mutex_unlock(&t->lock);
}

bool rs_inst_failure(void * inst, char * out, size_t len) {
    tRestrike * t   = (tRestrike *)inst;

    pthread_mutex_lock(&t->lock);
    bool        any = t->failure[0] != '\0';

    snprintf(out, len, "%s", t->failure);
    t->failure[0] = '\0';
    pthread_mutex_unlock(&t->lock);
    return any;
}

void rs_inst_kit(void * inst, int kit) {
    const tRsKit * k = rs_kit(kit);

    synthlib_undo_label_current("Kit");

    for (uint32_t pad = 0; pad < RS_PADS; pad++) {
        for (uint32_t i = 0; i < kRsPadCount; i++) {
            uint32_t id     = (pad * RS_STRIDE) + i;
            double   normal = (i == kRsPan) ? rs_param_normal(id, 100.0 * k->pad[pad].pan) : ((i == kRsTune) ? rs_param_normal(id, k->pad[pad].tune)
                            : ((i == kRsChoke) ? rs_param_normal(id, k->pad[pad].choke) : rs_param_default(id)));

            synthlib_plugin_param_edited(inst, id, normal);
        }
    }

    kit_sounds((tRestrike *)inst, k);
}

int rs_inst_shown(void * inst) {
    return ((tRestrike *)inst)->shown;
}

void rs_inst_show(void * inst, int pad) {
    ((tRestrike *)inst)->shown = pad;
}

const char * rs_inst_kit_name(void * inst) {
    return ((tRestrike *)inst)->kitName;
}

tSlLevels * rs_inst_levels(void * inst) {
    return &((tRestrike *)inst)->levels;
}

// ---- Files - notes §5 --------------------------------------------------------------------------------------------

static bool write_file(const char * path, const void * data, size_t n) {
    FILE * f    = fopen(path, "wb");
    bool   good = (f != NULL) && (fwrite(data, 1, n, f) == n);

    if (f != NULL) {
        good = (fclose(f) == 0) && good;
    }
    return good;
}

static uint8_t * read_file(const char * path, size_t * n) {
    FILE *    f    = fopen(path, "rb");
    uint8_t * data = NULL;
    long      size = -1;

    if (f == NULL) {
        return NULL;
    }

    if (fseek(f, 0, SEEK_END) == 0) {
        size = ftell(f);
    }

    if ((size > 0) && (size < (16L << 20)) && (fseek(f, 0, SEEK_SET) == 0)) {
        data = malloc((size_t)size);

        if ((data != NULL) && (fread(data, 1, (size_t)size, f) != (size_t)size)) {
            free(data);
            data = NULL;
        }
    }
    fclose(f);
    *n = (data != NULL) ? (size_t)size : 0;
    return data;
}

static void put_kit(tRestrike * t, tWriter * w) {
    put(w, KIT_MAGIC, 7);
    put_u32(w, RS_PADS * kRsPadCount);

    for (uint32_t pad = 0; pad < RS_PADS; pad++) {
        for (uint32_t i = 0; i < kRsPadCount; i++) {
            double v = atomic_load(&t->pad[pad][i]);

            put_u32(w, (pad * RS_STRIDE) + i);
            put(w, &v, sizeof(v));
        }
    }

    pthread_mutex_lock(&t->lock);
    put_sounds(t, w);
    pthread_mutex_unlock(&t->lock);
}

bool rs_inst_save_kit(void * inst, const char * path) {
    tRestrike * t       = (tRestrike *)inst;
    tWriter     counted = {0};
    char        name[RS_NAME];

    put_kit(t, &counted);

    tWriter     w       = {malloc(counted.at), counted.at, 0};

    if (w.to == NULL) {
        return false;
    }
    put_kit(t, &w);

    bool        good    = (w.at <= w.size) && write_file(path, w.to, w.at);

    free(w.to);

    if (good) {
        name_of(path, name, sizeof(name));
        name_kit(t, name);
    }
    return good;
}

bool rs_inst_open_kit(void * inst, const char * path, char * error, size_t len) {
    tRestrike * t    = (tRestrike *)inst;
    size_t      n    = 0;
    uint8_t *   data = read_file(path, &n);
    tReader     r    = {data, n, 0, data != NULL};
    char        magic[7] = "", name[RS_NAME];

    get(&r, magic, 7);

    if (!r.good || (memcmp(magic, KIT_MAGIC, 7) != 0)) {
        snprintf(error, len, (data == NULL) ? "The file could not be read." : "That is not a Restrike kit.");
        free(data);
        return false;
    }
    synthlib_undo_label_current("Open Kit");

    for (uint32_t left = get_u32(&r); r.good && (left > 0); left--) {
        double   v;
        uint32_t id = get_u32(&r);

        get(&r, &v, sizeof(v));

        if (r.good && (id < RS_GLOBAL_BASE) && rs_param_known(id) && isfinite(v)) {
            synthlib_plugin_param_edited(inst, id, fmin(fmax(v, 0.0), 1.0));
        }
    }

    pthread_mutex_lock(&t->lock);
    get_sounds(t, &r);
    pthread_mutex_unlock(&t->lock);
    free(data);
    name_of(path, name, sizeof(name));
    name_kit(t, name);
    return true;
}

bool rs_inst_save_sound(void * inst, int pad, int side, const char * path) {
    tRestrike *      t    = (tRestrike *)inst;
    uint8_t          data[sizeof(tRsModel) + RS_PATH + 256];
    tWriter          w    = {data, sizeof(data), 0};
    tSlot            s    = {0};
    tRsModel         m;
    char             name[RS_NAME];

    pthread_mutex_lock(&t->lock);

    const tRsModel * from = atomic_load(&t->slot[pad][side].model);
    bool             any  = from != NULL;

    if (any) {
        m     = *from;
        s.off = t->slot[pad][side].off;
        snprintf(s.path, sizeof(s.path), "%s", t->slot[pad][side].path);
    }
    pthread_mutex_unlock(&t->lock);

    if (!any) {
        return false;
    }
    name_of(path, name, sizeof(name));
    snprintf(m.name, sizeof(m.name), "%s", name);
    s.kind = eRsLearned;                                   // whole, whatever it was: notes §5
    atomic_store(&s.model, &m);
    put(&w, SOUND_MAGIC, 7);
    put_sound(&w, &s);
    return (w.at <= w.size) && write_file(path, data, w.at);
}

bool rs_inst_open_sound(void * inst, int pad, int side, const char * path, char * error, size_t len) {
    tRestrike * t        = (tRestrike *)inst;
    size_t      n        = 0;
    uint8_t *   data     = read_file(path, &n);
    tReader     r        = {data, n, 0, data != NULL};
    char        magic[7] = "";

    get(&r, magic, 7);

    bool        good     = r.good && (memcmp(magic, SOUND_MAGIC, 7) == 0);

    if (good) {
        synthlib_undo_label_current("Open Sound");
        pthread_mutex_lock(&t->lock);
        get_sound(t, &r, pad, side);
        good = r.good;
        pthread_mutex_unlock(&t->lock);
    }

    if (!good) {
        snprintf(error, len, (data == NULL) ? "The file could not be read." : "That is not a Restrike sound.");
    }
    free(data);
    return good;
}

// ---- The plug-in -------------------------------------------------------------------------------------------------

static const tSynthLibBus  gOutputs[1] = {{"Out", 2, false, true}};

static tSynthLibPluginDesc gDescriptor = {
    .name               = "Restrike",
    .vendor             = "Chris Purusha",
    .url                = "https://github.com/chrispurusha/AllAlike",
    .email              = "",
    .version            = RS_VERSION_STRING,

    .isInstrument       = true,
    .wantsBypass        = true,
    .vst3SubCategory    = "Instrument|Drum",
    .outputs            = gOutputs,
    .numOutputs         =                                          1,
    .wantsMidiIn        = true,

    .vst3ProcessorUid   = gProcessorUid,
    .vst3ControllerUid  = gControllerUid,
    .auType             = 'aumu',
    .auSubType          = 'Rstk',
    .auManufacturer     = 'CPur',
    .auVersion          = RS_AU_VERSION,
    .auBundleId         = "com.chrispurusha.restrike.au",

    .numParams          = RS_PARAMS,

    .editorDefaultWidth = RS_CANVAS_W,
    .editorMinWidth     = RS_CANVAS_W * 0.75,
    .editorMaxWidth     = RS_CANVAS_W * 2.0,
    .editorAspect       = RS_CANVAS_W / RS_CANVAS_H,

    .cb                 = {
        .create     = rs_create,
        .destroy    = rs_destroy,
        .prepare    = rs_prepare,
        .reset      = rs_reset,
        .process    = rs_process,
        .noteOn     = rs_note_on,
        .noteOff    = rs_note_off,
        .setParam   = rs_set_param,
        .getParam   = rs_get_param,
        .paramText  = rs_text,
        .getState   = rs_get_state,
        .setState   = rs_set_state,
        .createView = rs_create_view,
    }
};

static const tSynthLibPluginSet * plugin_variants(void) {
    static const tSynthLibPluginSet set = {&gDescriptor, 1};

    gDescriptor.params = rs_params();
    return &set;
}

SYNTHLIB_PLUGIN_REGISTER(plugin_variants, "restrike")
