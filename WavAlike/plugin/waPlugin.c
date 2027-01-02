/*
 * WavAlike - the plug-in: its programs, its state and its audio.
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
// Notes: Docs/code-notes/waPlugin.md - "// notes §k" refers there.

#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "waEngine.h"
#include "waFactory.h"
#include "waLibrary.h"
#include "waPlugin.h"
#include "waSound.h"
#include "synthlibHeadroom.h"
#include "synthlibKeyRing.h"
#include "synthlibSwapFade.h"

#define PRODUCT       "WavAlike"
#define EVENTS        (512)
#define CHUNK         (256)               // host frames rendered at a time
#define TAIL_FADE     (0.005)             // seconds
#define TAIL_MOST     (1024)
#define TAIL_FLOOR    (1.0e-5f)           // -100 dB
#define TAIL_QUIET    (3.0)               // seconds under it: longer than the longest delay
#define TAIL_WAIT     (100)               // milliseconds
#define MAKEUP        (5.5f)              // one voice of the instrument is quiet: notes §2

typedef struct {
    uint32_t offset;
    uint8_t  note, velocity;
} tEvent;                                                             // velocity 0 lets it go

typedef struct {                          // a whole instrument: one plays, the other ends what the last program left
    tWaEngine * engine;
    tWaLibSeat  seat[WA_SLOTS];
    bool        blank[WA_SLOTS];          // the engine was given no sample yet
    int         table[WA_SLOTS];
} tPart;

typedef struct {
    _Atomic double    values[kParamCount];
    _Atomic uint32_t  changes;            // counts what set_param did
    uint32_t          seen;
    _Atomic int       bank, slot, focus, recall;
    _Atomic bool      panic;
    _Atomic uint32_t  latency;
    tSynthLibSwapFade fade;
    tSynthLibKeyRing  keys;               // the panel's
    tSlLevels         levels;
    tPart             parts[2];
    tPart *           part, * tail;       // notes §4
    bool              tailOn, tailTaken;
    _Atomic bool      tailWanted;         // a load on the main thread waits for the audio thread to take it
    float             drop[2][TAIL_MOST]; // the end of a tail another replaced
    int               dropAt, dropCount;
    uint32_t          tailQuiet;
    tEvent            events[EVENTS];
    int               eventCount;
    double            rate;
    float             gain;
    _Atomic float     lfo[WA_SLOTS][2];   // for the panel's lights
    _Atomic uint32_t  down[4];
} tWa;

// ---- Programs - notes §1 ---------------------------------------------------------------------------------------

static uint32_t        gIds[SLP_MAX_IDS]; // what a program holds
static tSynthLibParam  gOpening[kParamCount];
#define LIST(named, rows, many)    {.product = PRODUCT, .file = named, .noun = "Program", .params = gWaParams, .paramCount = kParamCount, .ids = gIds, .idCount = kVolume, .factory = rows, .factoryCount = many}
static tSlpDesc        gLists[WA_LIB_BANKS + 1]     = {LIST("Program Presets.txt", kWaPrograms, sizeof(kWaPrograms) / sizeof(kWaPrograms[0]))};
static const char *    gListNames[WA_LIB_BANKS + 1] = {"User"};
static int             gListCount                   = 1;
static bool            gStarted;
static int             gInstances;
static pthread_mutex_t gListLock                    = PTHREAD_MUTEX_INITIALIZER;

_Static_assert(kVolume <= SLP_MAX_IDS, "a program fits a preset");

static int opening_bank(void) {          // the library's first, or the user's own without one
    return (gListCount > 1) ? 1 : 0;
}

static void programs_start(void) {
    for (uint32_t i = 0; i < kVolume; i++) {
        gIds[i] = i;
    }

    memcpy(gOpening, gWaParams, sizeof(gOpening));
    (void)wa_bank(NULL, 0, NULL);
    slp_opening(&gLists[opening_bank()], gOpening, NULL);
}

static void programs_join(int by) {      // each instance holds every list; one that comes later is joined for all
    (void)wa_bank(NULL, 0, NULL);
    pthread_mutex_lock(&gListLock);
    gInstances += by;

    for (int i = 0; i < gListCount; i++) {
        if (by > 0) {
            slp_join(&gLists[i]);
        } else {
            slp_leave(&gLists[i]);
        }
    }

    pthread_mutex_unlock(&gListLock);
}

const tSlpDesc * wa_bank(void * user, int index, const char ** name) {   // notes §1: as shown, the user's own last
    (void)user;
    pthread_mutex_lock(&gListLock);

    for ( ; gListCount <= wa_lib_banks(); gListCount++) {
        const tWaLibBank * b = wa_lib_bank(gListCount - 1);

        gLists[gListCount]     = (tSlpDesc)LIST(b->file, b->preset, b->count);
        gListNames[gListCount] = b->name;

        for (int i = 0; i < gInstances; i++) {
            slp_join(&gLists[gListCount]);
        }
    }

    int count = gListCount;

    pthread_mutex_unlock(&gListLock);

    if ((index < 0) || (index >= count)) {
        return NULL;
    }
    index = (index + 1) % count;

    if (name != NULL) {
        *name = gListNames[index];
    }
    return &gLists[index];
}

const tSlpDesc * wa_programs(void * inst) {
    return &gLists[atomic_load(&((tWa *)inst)->bank)];
}

int wa_program_bank(void * inst) {   // as wa_bank() counts them
    int bank  = atomic_load(&((tWa *)inst)->bank);

    pthread_mutex_lock(&gListLock);
    int count = gListCount;

    pthread_mutex_unlock(&gListLock);
    return (bank + count - 1) % count;
}

int wa_program_slot(void * inst, const tSlpDesc * list) {
    return ((list == NULL) || (list == wa_programs(inst))) ? atomic_load(&((tWa *)inst)->slot) : 0;
}

void wa_set_program_slot(void * inst, const tSlpDesc * list, int slot) {
    atomic_store(&((tWa *)inst)->bank, (int)(list - gLists));
    atomic_store(&((tWa *)inst)->slot, slot);
}

// ---- The editor's side -----------------------------------------------------------------------------------------

tSlLevels * wa_levels(void * inst) {
    return &((tWa *)inst)->levels;
}

int wa_focus(void * inst) {
    return atomic_load(&((tWa *)inst)->focus);
}

void wa_set_focus(void * inst, int slot) {
    atomic_store(&((tWa *)inst)->focus, slot);
}

void wa_play_key(void * inst, int note, double velocity) {
    synthlib_key_ring_put(&((tWa *)inst)->keys, note, velocity);
}

bool wa_key_down(void * inst, int note) {
    return ((atomic_load(&((tWa *)inst)->down[note >> 5]) >> (note & 31)) & 1) != 0;
}

float wa_lfo_now(void * inst, int slot, int lfo) {
    return atomic_load(&((tWa *)inst)->lfo[slot][lfo]);
}

void wa_panic(void * inst) {
    atomic_store(&((tWa *)inst)->panic, true);
}

// ---- The instance ----------------------------------------------------------------------------------------------

static void set_sample_rate(void * inst, double rate) {
    tWa * s = (tWa *)inst;

    s->rate = rate;
    sllv_init(&s->levels, rate);

    for (int i = 0; i < 2; i++) {
        (void)wa_engine_rate(s->parts[i].engine, rate);
    }

    atomic_store(&s->latency, wa_engine_latency(s->part->engine));
}

static void destroy(void * inst) {
    tWa * s = (tWa *)inst;

    for (int i = 0; i < 2; i++) {
        tPart * part = &s->parts[i];

        for (int slot = 0; slot < WA_SLOTS; slot++) {
            wa_lib_leave(&part->seat[slot]);
        }

        wa_engine_free(part->engine);
    }

    programs_join(-1);
    free(s);
}

static void * create(const tSynthLibPluginDesc * desc) {
    tWa * s = calloc(1, sizeof(tWa));

    if (s == NULL) {
        return NULL;
    }
    s->part            = &s->parts[0];
    s->tail            = &s->parts[1];
    s->parts[0].engine = wa_engine_create();
    s->parts[1].engine = wa_engine_create();

    if ((s->parts[0].engine == NULL) || (s->parts[1].engine == NULL)) {
        wa_engine_free(s->parts[0].engine);
        wa_engine_free(s->parts[1].engine);
        free(s);
        return NULL;
    }

    for (int i = 0; i < kParamCount; i++) {
        atomic_store(&s->values[i], desc->params[i].defaultNormalized);
    }

    for (int i = 0; i < WA_SLOTS; i++) {
        wa_lib_sit(&s->parts[0].seat[i]);
        wa_lib_sit(&s->parts[1].seat[i]);
    }

    synthlib_swap_fade_init(&s->fade);
    programs_join(1);
    atomic_store(&s->bank, opening_bank());
    atomic_store(&s->slot, 1);
    atomic_store(&s->changes, 1);
    set_sample_rate(s, 48000.0);
    return s;
}

static void reset(void * inst) {
    tWa * s = (tWa *)inst;

    for (int i = 0; i < 2; i++) {
        wa_engine_silence(s->parts[i].engine);
    }

    s->tailOn = false;
    s->dropAt = s->dropCount = 0;
}

static void queue(tWa * s, uint8_t note, uint8_t velocity, uint32_t offset) {   // in the order of their time
    int at = s->eventCount;

    if (at >= EVENTS) {
        return;
    }

    for ( ; (at > 0) && (s->events[at - 1].offset > offset); at--) {
        s->events[at] = s->events[at - 1];
    }

    s->events[at] = (tEvent){
        offset, note, velocity
    };
    s->eventCount++;
}

static void note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t offset) {
    long v = lroundf(velocity * 127.0f);

    (void)channel;
    queue((tWa *)inst, note, (uint8_t)((v < 1) ? 1 : ((v > 127) ? 127 : v)), offset);
}

static void note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t offset) {
    (void)channel;
    (void)velocity;
    queue((tWa *)inst, note, 0, offset);
}

static bool tails(tWa * s) {
    return atomic_load(&s->values[kTails]) >= 0.5;
}

static uint32_t latency(void * inst) {
    return atomic_load(&((tWa *)inst)->latency);
}

static void latency_look(tWa * s) {   // Anti-alias has a few samples of its own
    uint32_t now = wa_engine_latency(s->part->engine);

    if (atomic_exchange(&s->latency, now) != now) {
        synthlib_plugin_latency_changed(s);
    }
}

static void set_param(void * inst, uint32_t id, double normalized) {
    tWa * s = (tWa *)inst;

    if (id >= kParamCount) {
        return;
    }
    normalized = !(normalized > 0.0) ? 0.0 : ((normalized > 1.0) ? 1.0 : normalized);

    if ((id == kProgram) && (normalized != atomic_load(&s->values[id]))) {   // a change, not a re-send
        atomic_store(&s->recall, (int)lround(normalized * 127.0) + 1);

        if (!tails(s)) {
            synthlib_swap_fade_start(&s->fade);
        }
    }
    atomic_store(&s->values[id], normalized);
    atomic_fetch_add(&s->changes, 1);
}

static double get_param(void * inst, uint32_t id) {
    return (id < kParamCount) ? atomic_load(&((tWa *)inst)->values[id]) : 0.0;
}

static bool param_text(const tSynthLibPluginDesc * desc, void * inst, uint32_t id, double n, char * out, size_t len) {
    double values[kParamCount];

    (void)desc;
    (void)inst;

    if (id >= kParamCount) {
        return false;
    }
    values[id] = n;
    return wa_text(id, values, out, len);
}

// ---- Sound -----------------------------------------------------------------------------------------------------

static void tail_take(tWa * s);

static void recall_param(void * inst, uint32_t id, double normalized) {
    tWa * s = (tWa *)inst;

    if (!s->tailTaken && tails(s)) {   // with the first value that differs: an empty slot stops nothing
        tail_take(s);
    }
    s->tailTaken = true;
    set_param(inst, id, normalized);
}

static void recall(tWa * s, double * now) {   // a program change: at once with Tails, else once the last one's sound has gone
    int slot = atomic_load(&s->recall);

    if ((slot == 0) || (!tails(s) && !synthlib_swap_fade_silent(&s->fade))) {
        return;
    }
    s->tailTaken = false;

    if (slp_recall(&gLists[atomic_load(&s->bank)], slot - 1, s, recall_param, now)) {
        if (!tails(s)) {
            wa_engine_silence(s->part->engine);
        }
        atomic_store(&s->slot, slot);
        atomic_store(&s->recall, 0);
        synthlib_swap_fade_end(&s->fade);
    }
}

static void sources(tWa * s, const tWaProgram * p) {
    for (int slot = 0; slot < WA_SLOTS; slot++) {
        const int16_t * v    = p->sound[slot].value;
        int             want = -1;

        if (p->plays[slot] && (v[eWaOsc2Wave] == eWaOscRead)) {
            want = WA_LIB_WANT(eWaLibSample, v[eWaOsc2Inst]);
        } else if (p->plays[slot] && (v[eWaOsc2Wave] == eWaOscOther)) {
            want = WA_LIB_WANT(eWaLibSwave, v[eWaOsc2Swave]);
        }
        atomic_store(&s->part->seat[slot].want, want);
        s->part->table[slot] = (p->plays[slot] && (v[eWaOsc1Wave] == eWaOscRead)) ? v[eWaOsc1Table] : -1;
    }
}

static void settings(tWa * s) {               // what was turned since the last block
    uint32_t   changes = atomic_load(&s->changes);
    double     now[kParamCount];
    tWaProgram p;

    if ((changes == s->seen) && (atomic_load(&s->recall) == 0)) {
        return;
    }
    s->seen = changes;

    for (int i = 0; i < kParamCount; i++) {
        now[i] = atomic_load(&s->values[i]);
    }

    recall(s, now);
    wa_sound_program(now, &p);
    sources(s, &p);
    wa_engine_program(s->part->engine, &p);
    wa_engine_clean(s->part->engine, wa_step(now, kAntiAlias) != 0);
    wa_engine_voices(s->part->engine, wa_step(now, kVoices) + 1);
    wa_engine_wheel(s->part->engine, wa_step(now, kWheel));
    wa_engine_pressure(s->part->engine, wa_step(now, kPressure));
    wa_engine_pedal(s->part->engine, wa_step(now, kSustain) != 0);
    double     bend = (wa_step(now, kBend) - 8192) / 8192.0;

    wa_engine_bend(s->part->engine, (bend * (wa_step(now, kBendRange) + 1)) + (wa_step(now, kTranspose) - 6) + ((wa_step(now, kTune) - 50) / 100.0));
}

static void samples(tWa * s) {                // whatever the library has brought
    for (int slot = 0; slot < WA_SLOTS; slot++) {
        tPart *         part = s->part;
        const tWaInst * inst = NULL;

        wa_engine_wave(part->engine, slot, (part->table[slot] >= 0) ? wa_lib_table(part->table[slot]) : NULL);

        if (wa_lib_take(&part->seat[slot], &inst) || (part->blank[slot] && ((inst = wa_lib_has(&part->seat[slot])) != NULL))) {
            wa_engine_sample(part->engine, slot, inst);
            part->blank[slot] = false;
        }
    }
}

static void render(tPart * part, float * left, float * right, uint32_t frames) {
    while (frames > 0) {
        uint32_t n = (frames < CHUNK) ? frames : CHUNK;

        wa_engine_run(part->engine, left, right, n);
        left   += n;
        right  += n;
        frames -= n;
    }
}

// ---- A change of program - notes §4 ----------------------------------------------------------------------------

static void tail_drop(tWa * s) {   // its next few milliseconds, fading, kept to be played under what follows
    float next[2][TAIL_MOST];
    int   count = (int)(TAIL_FADE * s->rate), left = s->dropCount - s->dropAt;

    if (!s->tailOn) {
        return;
    }
    count        = (count > TAIL_MOST) ? TAIL_MOST : count;
    render(s->tail, next[0], next[1], (uint32_t)count);

    for (int c = 0; c < 2; c++) {
        for (int i = 0; i < count; i++) {
            s->drop[c][i] = (next[c][i] * (1.0f - ((float)(i + 1) / (float)count))) + ((i < left) ? s->drop[c][s->dropAt + i] : 0.0f);
        }
    }

    s->dropAt    = 0;
    s->dropCount = count;
    s->tailOn    = false;
}

static void tail_take(tWa * s) {
    tPart * old = s->part;

    tail_drop(s);
    s->part      = s->tail;
    s->tail      = old;

    wa_engine_pedal(old->engine, false);

    for (int note = 0; note < 128; note++) {
        wa_engine_note_off(old->engine, note);
    }

    wa_engine_silence(s->part->engine);

    for (int slot = 0; slot < WA_SLOTS; slot++) {   // not the sample it had before, while the right one is on its way
        wa_engine_sample(s->part->engine, slot, NULL);
        s->part->blank[slot] = true;
    }

    s->tailOn    = true;
    s->tailQuiet = 0;
}

static void tail_render(tWa * s, float * left, float * right, uint32_t frames) {
    float part[2][CHUNK];

    for (uint32_t at = 0; s->tailOn && (at < frames); at += CHUNK) {
        uint32_t count = (frames - at < CHUNK) ? frames - at : CHUNK;

        render(s->tail, part[0], part[1], count);

        for (uint32_t i = 0; i < count; i++) {
            left[at + i]  += part[0][i];
            right[at + i] += part[1][i];
            s->tailQuiet   = ((fabsf(part[0][i]) + fabsf(part[1][i])) < TAIL_FLOOR) ? s->tailQuiet + 1 : 0;
        }
    }

    for (uint32_t i = 0; (i < frames) && (s->dropAt < s->dropCount); i++, s->dropAt++) {
        left[i]  += s->drop[0][s->dropAt];
        right[i] += s->drop[1][s->dropAt];
    }

    if (s->tailOn && (s->tailQuiet > TAIL_QUIET * s->rate)) {
        s->tailOn = false;
    }
}

void wa_before_load(void * inst) {
    const struct timespec tick = {0, 1000000};
    tWa *                 s    = (tWa *)inst;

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

void wa_after_load(void * inst) {
    tWa * s = (tWa *)inst;

    if (!tails(s)) {
        atomic_store(&s->panic, true);     // the notes were the last program's
    }
    synthlib_swap_fade_end(&s->fade);
}

// ---- A block ---------------------------------------------------------------------------------------------------

static void strike(tWa * s, const tEvent * e) {
    bool     on   = e->velocity > 0;
    uint32_t mask = 1u << (e->note & 31);

    if (on) {
        wa_engine_note_on(s->part->engine, e->note, e->velocity);
        atomic_fetch_or(&s->down[(e->note & 127) >> 5], mask);
    } else {
        wa_engine_note_off(s->part->engine, e->note);
        atomic_fetch_and(&s->down[(e->note & 127) >> 5], ~mask);
    }
    sllv_note(&s->levels, e->note, on);
}

static void finish(tWa * s, float * left, float * right, uint32_t frames) {
    float volume = (float)(atomic_load(&s->values[kVolume]));
    float to     = MAKEUP * volume * volume * synthlib_headroom_gain(synthlib_headroom_step(atomic_load(&s->values[kHeadroom])));

    for (uint32_t i = 0; i < frames; i++) {   // no step on a turned dial
        s->gain  += (to - s->gain) * 0.002f;
        left[i]  *= s->gain;
        right[i] *= s->gain;
    }

    synthlib_swap_fade_apply(&s->fade, left, right, frames, s->rate);
    sllv_write(&s->levels, left, right, frames);

    for (int slot = 0; slot < WA_SLOTS; slot++) {
        atomic_store(&s->lfo[slot][0], wa_engine_lfo(s->part->engine, slot, 0));
        atomic_store(&s->lfo[slot][1], wa_engine_lfo(s->part->engine, slot, 1));
    }
}

static void process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut, uint32_t frames, const tSynthLibTransport * transport) {
    tWa *    s  = (tWa *)inst;
    uint8_t  note;
    float    velocity;
    uint32_t at = 0;

    (void)in;
    (void)numIn;
    (void)transport;

    for (uint32_t c = 0; c < numOut; c++) {
        if (out[c] != NULL) {
            memset(out[c], 0, frames * sizeof(float));
        }
    }

    if ((numOut < 2) || (out[0] == NULL) || (out[1] == NULL)) {
        return;
    }

    while (synthlib_key_ring_take(&s->keys, &note, &velocity)) {
        if (velocity > 0.0f) {
            note_on(s, 0, note, velocity, 0);
        } else {
            note_off(s, 0, note, 0.0f, 0);
        }
    }

    if (atomic_exchange(&s->panic, false)) {
        wa_engine_silence(s->part->engine);
        s->tailOn = false;
    }

    if (atomic_exchange(&s->tailWanted, false)) {
        tail_take(s);
        atomic_fetch_add(&s->changes, 1);   // the other part knows nothing yet
    }
    settings(s);
    samples(s);
    latency_look(s);

    for (int i = 0; i < s->eventCount; i++) {
        uint32_t to = (s->events[i].offset < frames) ? s->events[i].offset : frames;

        render(s->part, out[0] + at, out[1] + at, to - at);
        at = to;
        strike(s, &s->events[i]);
    }

    s->eventCount = 0;
    render(s->part, out[0] + at, out[1] + at, frames - at);
    tail_render(s, out[0], out[1], frames);
    finish(s, out[0], out[1], frames);
}

// ---- The descriptor --------------------------------------------------------------------------------------------

// THESE MAY NEVER CHANGE: a saved project finds the plug-in by them.
static const uint8_t      gProcessorUid[16]  = {0x28, 0x5B, 0xF8, 0x4A, 0x4F, 0x05, 0x48, 0xCC, 0xB3, 0x24, 0xA4, 0x09, 0x60, 0x9F, 0x64, 0x4E};
static const uint8_t      gControllerUid[16] = {0x83, 0x8B, 0x9B, 0x81, 0xBB, 0x58, 0x4F, 0x2B, 0xA5, 0x13, 0xF2, 0x1D, 0x56, 0x16, 0x32, 0x20};
static const tSynthLibBus gOutputs[1]        = {{"Main", 2, false, true}};

#define STATE_MAGIC    "WAV1"                                  // the program shown; the wrapper saves the parameters

static size_t get_state(void * inst, void * out, size_t len) { // by the bank's name: banks come and go
    tWa * s = (tWa *)inst;
    char  text[128];
    int   n = snprintf(text, sizeof(text), "%s %d %.63s", STATE_MAGIC, atomic_load(&s->slot), gListNames[atomic_load(&s->bank)]);

    if ((out != NULL) && (len >= (size_t)n)) {
        memcpy(out, text, (size_t)n);
    }
    return (size_t)n;
}

static void set_state(void * inst, const void * data, size_t len) {   // a saved state may be anything
    char  text[128] = {0}, name[64] = {0};
    int   slot;
    tWa * s = (tWa *)inst;

    memcpy(text, data, (data == NULL) ? 0 : ((len < sizeof(text)) ? len : sizeof(text) - 1));
    atomic_store(&s->slot, 0);

    if ((sscanf(text, STATE_MAGIC " %d %63[^\n]", &slot, name) == 2) && (slot >= 0) && (slot <= SLP_SLOTS)) {
        for (int i = 0; i < gListCount; i++) {
            if (strncmp(name, gListNames[i], sizeof(name) - 1) == 0) {
                atomic_store(&s->bank, i);
                atomic_store(&s->slot, slot);
            }
        }
    }
}

static const tSynthLibPluginDesc gDescriptor = {
    .name               = PRODUCT,
    .vendor             = "Chris Purusha",
    .url                = "https://github.com/chrispurusha/AllAlike",
    .email              = "",
    .version            = WA_VERSION_STRING,
    .isInstrument       = true,
    .wantsMidiIn        = true,
    .vst3SubCategory    = "Instrument|Synth",
    .outputs            = gOutputs,
    .numOutputs         =                                          1,
    .vst3ProcessorUid   = gProcessorUid,
    .vst3ControllerUid  = gControllerUid,
    .auType             = 'aumu',
    .auSubType          = 'WaAl',
    .auManufacturer     = 'CPur',
    .auVersion          = WA_AU_VERSION,
    .auBundleId         = "com.chrispurusha.wavalike.au",
    .params             = gOpening,
    .numParams          = kParamCount,
    .wantsBypass        = true,
    .editorDefaultWidth = WA_CANVAS_W,
    .editorMinWidth     = WA_CANVAS_W * 0.6,
    .editorMaxWidth     = WA_CANVAS_W * 1.6,
    .editorAspect       = WA_CANVAS_W / WA_CANVAS_H,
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
        .getState       = get_state,
        .setState       = set_state,
#ifndef SYNTHLIB_NO_EDITOR   // the MPC
        .createView     = wa_editor_create_view,
#endif
    }
};

static const tSynthLibPluginSet  gSet = {.variants = &gDescriptor, .count = 1};

static const tSynthLibPluginSet * plugin_variants(void) {
    if (!gStarted) {
        gStarted = true;
        wa_params_init();
        wa_lib_start();
        programs_start();
    }
    return &gSet;
}

SYNTHLIB_PLUGIN_REGISTER(plugin_variants, "wavalike")
