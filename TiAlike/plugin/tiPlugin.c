/*
 * TiAlike - a synthesizer inspired by the Access Virus TI, as a VST3 and Audio Unit
 * instrument.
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
// Notes: Docs/code-notes/tiPlugin.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "synthlibHeadroom.h"
#include "synthlibHardwareNotes.h"
#include "synthlibThrough.h"
#include "synthlibIdle.h"
#include "synthlibInput.h"
#include "synthlibUndo.h"
#include "synthlibResample.h"
#include "synthlibPlugin.h"
#include "synthlibBackdoor.h"
#include "synthlibLog.h"
#include "synthlibSwapFade.h"
#include "synthlibPanelView.h"
#include "synthlibTypes.h"
#include "inputState.h"
#include "tiDraw.h"
#include "tiParams.h"
#include "synthlibCcIn.h"
#include "tiHardware.h"
#include "hardwareLinkMenu.h"
#include "synthlibPanelUi.h"
#include "tiPatch.h"
#include "tiOsc.h"
#include "tiUserTable.h"
#include "tiArp.h"
#include "tiVoices.h"
#include "synthlibTap.h"
#include "synthlibCtlPoints.h"
#include "synthlibSynthParts.h"

// touch /tmp/tialike-log, read /tmp/tialike.log - see SynthLib's plugin/synthlibLog.h.

#ifndef TIA_VERSION_STRING
#define TIA_VERSION_STRING    "0.1.0"
#endif

#ifndef TIA_AU_VERSION
#define TIA_AU_VERSION    (0x00000100)
#endif

// THESE MAY NEVER CHANGE: a saved project finds the plug-in by them.
static const uint8_t gProcessorUid[16]    = {0x53, 0x8A, 0xA3, 0x55, 0x5C, 0x3A, 0x41, 0x46, 0x9F, 0xB9, 0x39, 0xEC, 0x9A, 0x23, 0x65, 0x91};
static const uint8_t gControllerUid[16]   = {0x30, 0x99, 0xDF, 0x1B, 0xE1, 0x40, 0x46, 0xCC, 0x81, 0xB5, 0xBF, 0x53, 0xDE, 0x05, 0xF8, 0x30};
static const uint8_t gFxProcessorUid[16]  = {0x0D, 0xA4, 0xC3, 0x45, 0xF3, 0x29, 0x42, 0x62, 0xB9, 0x5D, 0xE7, 0x5E, 0x4F, 0x71, 0xD4, 0x28};  // the effect: SynthLib's synthlibThrough
static const uint8_t gFxControllerUid[16] = {0x5C, 0x50, 0x86, 0xB5, 0x72, 0x53, 0x4C, 0x6A, 0x86, 0xBF, 0xD6, 0x16, 0x5E, 0x0C, 0xE0, 0xBF};

// THESE MUST MATCH do-plugin - the bundle identifier especially
#define FOUR_CC(a, b, c, d)    (((uint32_t)(a) << 24) | ((uint32_t)(b) << 16) | ((uint32_t)(c) << 8) | (uint32_t)(d))
#define TIA_AU_TYPE            FOUR_CC('a', 'u', 'm', 'u')
#define TIA_AU_SUBTYPE         FOUR_CC('T', 'I', 'a', 'l')
#define TIA_AU_FX_SUBTYPE      FOUR_CC('T', 'I', 'a', 'x')
#define TIA_AU_MANUFACTURER    FOUR_CC('C', 'P', 'u', 'r')
#define TIA_AU_BUNDLE_ID       "com.chrispurusha.tialike.au"

// notes §2: a block's notes, played at their own sample when the block renders
#define MAX_EVENTS             (256)
#define LINK_MAX_BYTES         (8)
#define LINK_SOUND_SECONDS     (1.0)   // what a whole Single takes on this port
#define MAX_MONO_FRAMES        (8192)
#define HOST_CHUNK             (256u)
#define ENGINE_FRAMES          (1024u)   // HOST_CHUNK at any host rate the voices fall back from
#define TAIL_FLOOR             (1.0e-5f) // notes §19: -100 dB
#define TAIL_HOLD_SECONDS      (3.0)     // notes §19: that quiet for this long, delay gaps included
#define SLEEP_SECONDS          (3.0)     // notes §22: silent this long with nothing to play, the engine is not run

#define RETIRED_TABLES         (16)

typedef struct {
    uint32_t offset;
    uint8_t  note;
    bool     on;
    float    velocity;    // a key's pressure, for a pressure event
    uint8_t  channel;     // notes §20: an MPE note's own channel
    bool     pressure;    // notes §20: the key's polyphonic pressure, in Poly
} tTiEvent;

typedef struct {
    tSynthLibTap           tapVoices;  // notes §21: the voices before the effects, and what leaves the plug-in, for the panel
    tSynthLibTap           tapOutput;
    tSynthLibHeldNotes     held;
    tTiVoices              voices;
    tTiEvent               events[MAX_EVENTS];
    float                  mono[MAX_MONO_FRAMES]; // notes §8: the right side, when the host gives one output
    uint32_t               eventCount;
    double                 values[kTiParamCount]; // normalized
    tTiSound               sound;                 // notes §8: the Single as the voices read it
    _Atomic bool           soundStale;            // set after clearEffects on a load, so the swap is seen first
    // notes §5: the sound, beyond its parameters - main thread, and the host's state calls
    char                   soundName[TI_SINGLE_NAME_LENGTH + 1];
    bool                   haveBase;
    uint8_t                base[TI_SINGLE_LENGTH]; // the Single it came from, whose bytes a save keeps
    char                   patchPath[1024];
    int                    patchIndex;             // its place in that file
    int                    preset;                 // from 1, 0 none
    double                 presetsChecked;
    // notes §9: Link, on the editor's frame
    int                    hwLock;
    bool                   hwBusy;  // Link on, but another instance has the instrument
    tSynthLibHardwareNotes hwNotes; // Notes on: what the host plays, to the instrument
    tSynthLibThrough       through; // the effect: the instrument's own sound, unchanged
    bool                   hwSent;
    double                 hwSentAt;
    uint8_t                hwLast[TI_SINGLE_LENGTH];
    tSynthLibSwapFade      fade;
    _Atomic bool           clipped;      // the audio thread saw full scale; the panel holds the lamp
    double                 clipUntil;
    _Atomic bool           startPreset;  // notes §11
    _Atomic int            wantPreset;   // a program change waiting for the fade
    _Atomic uint32_t       edits;        // notes §26: a setting of the voices' own changed, for the audio thread to take
    _Atomic bool           clearEffects; // notes §12: a new sound starts with empty effects, the old one's echoes gone
    tSynthLibResampler     resampler;    // notes §13: only when the host runs at a rate the instrument does not
    tSynthLibResampler     resamplerR;
    double                 hostRate;
    bool                   resampling;
    float                  engineL[ENGINE_FRAMES], engineR[ENGINE_FRAMES];
    // notes §25: the side-chain
    tSynthLibInput         input;
    float                  side[2][MAX_MONO_FRAMES]; // this block's, kept before the output is cleared
    const float *          hostIn[2];                // as far as it has been rendered; NULL with none
    float                  engineIn[2][ENGINE_FRAMES];
    tTiVoices              tail;                     // notes §19: the last sound, playing out
    tTiSound               tailSound;
    bool                   tailOn;
    uint32_t               tailQuiet;             // frames below TAIL_FLOOR
    uint32_t               outQuiet;              // notes §22: host frames the output has been silent
    _Atomic bool           tailWanted;            // set by a load with Tails on, before any value changes
    float                  tailL[MAX_MONO_FRAMES], tailR[MAX_MONO_FRAMES];
    // notes §15: the user wavetables, Wave 100 on Osc 1 and Osc 2 - swapped in by the main thread, read by the audio
    tTiUserTable * _Atomic userTable[2];
    tTiUserTable *         retired[RETIRED_TABLES];
    uint64_t               retiredAt[RETIRED_TABLES];
    _Atomic uint64_t       blocks;   // audio blocks begun, so a retired table is freed only once none can read it
    char                   userName[2][64];
    char                   userPath[2][1024];
    tSynthLibCtlPoints     ctl;       // notes §16: this block's controllers, each at its frame
    tSynthLibCcInState     ccState;   // notes §24
    bool                   hostPlays; // for synthlib_transport_stopped()
} tTiPlugin;

static void tap_dry(void * user, const float * left, const float * right, uint32_t frames);

static uint32_t voice_limit(const tTiPlugin * t) {
    return 1u + (uint32_t)lround(t->values[kTiParamVoiceLimit] * (TI_MAX_VOICES - 1));
}

static void link_tick(void * inst);

static void * ti_create(const tSynthLibPluginDesc * desc) {
    tTiPlugin * t = (tTiPlugin *)calloc(1, sizeof(tTiPlugin));

    if (t == NULL) {
        return NULL;
    }
    t->through.on        = !desc->isInstrument;
    synthlib_cc_in_reset(&t->ccState);

    for (uint32_t i = 0; i < kTiParamCount; i++) {
        t->values[i] = gTiParams[i].defaultNormalized;
    }

    synthlib_swap_fade_init(&t->fade);
    preset_banks_refresh(ti_presets());
    t->startPreset       = true;

    snprintf(t->soundName, sizeof(t->soundName), "Init");
    t->hwLock            = -1;
    atomic_store(&t->soundStale, true);
    ti_voices_init(&t->voices, 48000.0);
    synthlib_tap_init(&t->tapVoices, 48000.0);
    synthlib_tap_init(&t->tapOutput, 48000.0);
    t->voices.dryTap     = tap_dry;
    t->voices.dryTapUser = t;
    t->hostRate          = 48000.0;
    ti_voices_set_limit(&t->voices, voice_limit(t));
#ifndef SYNTHLIB_NO_EDITOR
    ti_hardware_init();
    synthlib_panel_ui_prefs_init("TiAlike");   // the prefs file, the dial mode and the look
    hardware_link_menu_init("hardwarePort", "Virus TI (its own USB port)");
    synthlib_idle_add(t, link_tick);
#endif
    synthlib_log_line("created - TiAlike %s", TIA_VERSION_STRING);
    return t;
}

static void ti_destroy(void * inst) {
    synthlib_idle_remove(inst);
    synthlib_hardware_notes_stop(&((tTiPlugin *)inst)->hwNotes);
    synthlib_through_free(&((tTiPlugin *)inst)->through);
    tTiPlugin * t = (tTiPlugin *)inst;

    for (int k = 0; k < 2; k++) {
        ti_osc_user_table_free(atomic_load(&t->userTable[k]));
    }

    for (int k = 0; k < RETIRED_TABLES; k++) {
        ti_osc_user_table_free(t->retired[k]);
    }

    hardware_link_release(&((tTiPlugin *)inst)->hwLock);
    synthlib_resample_free(&((tTiPlugin *)inst)->resampler);
    synthlib_resample_free(&((tTiPlugin *)inst)->resamplerR);
    synthlib_input_free(&((tTiPlugin *)inst)->input);
    free(inst);
}

// notes §5: the plug-in's own state, after the parameters
#define STATE_MAGIC     "TIS1"
#define STATE_LENGTH    (4 + (TI_SINGLE_NAME_LENGTH + 1) + 1 + TI_SINGLE_LENGTH + 1024 + 2 + 2)

// What a project keeps: the Single with the edits made since it was loaded
static void current_single_of(const tTiPlugin * t, uint8_t * single) {
    ti_patch_to_single(t->values, t->haveBase ? t->base : NULL, t->soundName, single);
}

// notes §15: each user table after it, as its cycles - the sound, not a file that may move
#define TABLE_MAGIC     "TIU1"
#define TABLE_HEADER    (4 + 1 + 64 + 1024 + 2 + 2)

static void install_table(tTiPlugin * t, int osc, tTiUserTable * u, const char * name, const char * path);

static size_t tables_length(tTiPlugin * t) {
    size_t n = 0;

    for (int k = 0; k < 2; k++) {
        const tTiUserTable * u = atomic_load(&t->userTable[k]);

        n += (u != NULL) ? (TABLE_HEADER + ((size_t)u->frames * (size_t)u->size * 2u)) : 0u;
    }

    return n;
}

static void put_tables(tTiPlugin * t, uint8_t * o) {
    for (int k = 0; k < 2; k++) {
        const tTiUserTable * u = atomic_load(&t->userTable[k]);

        if (u == NULL) {
            continue;
        }
        memcpy(o, TABLE_MAGIC, 4);
        o[4]    = (uint8_t)k;
        memcpy(o + 5, t->userName[k], 64);
        memcpy(o + 69, t->userPath[k], 1024);
        o[1093] = (uint8_t)(u->frames >> 8);
        o[1094] = (uint8_t)(u->frames & 0xFF);
        o[1095] = (uint8_t)(u->size >> 8);
        o[1096] = (uint8_t)(u->size & 0xFF);
        o      += TABLE_HEADER;

        for (int f = 0; f < u->frames; f++) {
            const float * c = ti_osc_user_table_cycle(u, f);

            for (int i = 0; i < u->size; i++) {
                long v = lround(fmax(-1.0, fmin(1.0, c[i])) * 32767.0);

                *o++ = (uint8_t)((v >> 8) & 0xFF);
                *o++ = (uint8_t)(v & 0xFF);
            }
        }
    }
}

static void take_tables(tTiPlugin * t, const uint8_t * d, size_t len) {
    bool found[2] = {false, false};

    while (len >= TABLE_HEADER && (memcmp(d, TABLE_MAGIC, 4) == 0)) {
        int     k      = d[4] & 1;
        int     frames = (d[1093] << 8) | d[1094];
        int     size   = (d[1095] << 8) | d[1096];
        size_t  body   = (size_t)frames * (size_t)size * 2u;

        if ((frames < 1) || (size < 8) || (len < TABLE_HEADER + body)) {
            break;
        }
        float * cycles = (float *)malloc(sizeof(float) * (size_t)frames * (size_t)size);

        if (cycles != NULL) {
            const uint8_t * b = d + TABLE_HEADER;
            char            name[64], path[1024];

            for (size_t i = 0; i < (size_t)frames * (size_t)size; i++) {
                cycles[i] = (float)(int16_t)((b[2 * i] << 8) | b[(2 * i) + 1]) / 32767.0f;
            }

            memcpy(name, d + 5, 64);
            memcpy(path, d + 69, 1024);
            name[63]   = '\0';
            path[1023] = '\0';
            install_table(t, k, ti_osc_user_table(cycles, frames, size), name, path);
            free(cycles);
            found[k]   = true;
        }
        d   += TABLE_HEADER + body;
        len -= TABLE_HEADER + body;
    }

    for (int k = 0; k < 2; k++) {
        if (!found[k]) {
            install_table(t, k, NULL, "", "");
        }
    }
}

static size_t ti_get_state(void * inst, void * out, size_t len) {
    tTiPlugin * t     = (tTiPlugin *)inst;
    uint8_t *   o     = (uint8_t *)out;
    size_t      total = STATE_LENGTH + tables_length(t);

    if ((out == NULL) || (len < total)) {
        return total;
    }
    put_tables(t, o + STATE_LENGTH);
    memcpy(o, STATE_MAGIC, 4);
    o   += 4;
    memcpy(o, t->soundName, TI_SINGLE_NAME_LENGTH + 1);
    o   += TI_SINGLE_NAME_LENGTH + 1;
    *o++ = t->haveBase ? 1 : 0;
    current_single_of(t, o);
    o   += TI_SINGLE_LENGTH;
    memcpy(o, t->patchPath, 1024);
    o   += 1024;
    *o++ = (uint8_t)(t->patchIndex >> 8);
    *o++ = (uint8_t)(t->patchIndex & 0xFF);
    *o++ = (uint8_t)(t->preset >> 8);
    *o   = (uint8_t)(t->preset & 0xFF);
    return total;
}

static void ti_set_state(void * inst, const void * data, size_t len) {
    tTiPlugin *     t = (tTiPlugin *)inst;
    const uint8_t * d = (const uint8_t *)data;

    if ((data == NULL) || (len < STATE_LENGTH) || (memcmp(d, STATE_MAGIC, 4) != 0)) {
        return;
    }
    take_tables(t, d + STATE_LENGTH, len - STATE_LENGTH);
    atomic_store(&t->startPreset, false);   // a project's sound, not A001
    atomic_store(&t->clearEffects, true);   // notes §12
    atomic_store(&t->wantPreset, 0);        // notes §10: nor a program change still waiting for its fade
    synthlib_swap_fade_end(&t->fade);       // nothing else would open it again
    d                                  += 4;
    memcpy(t->soundName, d, TI_SINGLE_NAME_LENGTH + 1);
    t->soundName[TI_SINGLE_NAME_LENGTH] = '\0';
    d                                  += TI_SINGLE_NAME_LENGTH + 1;
    t->haveBase                         = (*d++ != 0);
    memcpy(t->base, d, TI_SINGLE_LENGTH);
    ti_patch_upgrade(t->base);   // tiPatch notes §3a: a project saved before the upgrade existed
    d                                  += TI_SINGLE_LENGTH;
    memcpy(t->patchPath, d, 1024);
    t->patchPath[1023]                  = '\0';
    d                                  += 1024;
    t->patchIndex                       = (d[0] << 8) | d[1];
    t->preset                           = (d[2] << 8) | d[3];
    t->preset                           = ((t->preset >= 1) && (t->preset <= TI_MAX_PRESETS)) ? t->preset : 0;
    atomic_store(&t->soundStale, true);

    // notes §8: a project from before a parameter existed has no value for it; its Single does
    if (t->haveBase) {
        double fromSingle[kTiParamCount];

        memcpy(fromSingle, t->values, sizeof(fromSingle));
        ti_patch_from_single(t->base, fromSingle);

        for (uint32_t id = kTiParamSostenuto + 1u; id < kTiParamCount; id++) {
            t->values[id] = fromSingle[id];
        }
    }
}

static void ti_prepare(void * inst, const tSynthLibSetup * setup) {
    tTiPlugin * t      = (tTiPlugin *)inst;

    double      engine = ti_voices_engine_rate(setup->sampleRate); // notes §13

    t->hostRate   = setup->sampleRate;
    t->outQuiet   = (uint32_t)(SLEEP_SECONDS * t->hostRate);   // notes §22: a plug-in that has played nothing starts asleep
    t->resampling = (engine != setup->sampleRate);
    ti_voices_set_rate(&t->voices, engine);
    synthlib_tap_init(&t->tapVoices, engine);
    synthlib_tap_init(&t->tapOutput, t->hostRate);
    t->tailOn     = false;   // notes §19: a tail at the old rate is not worth converting
    synthlib_resample_free(&t->resampler);
    synthlib_resample_free(&t->resamplerR);
    synthlib_input_free(&t->input);

    if (t->resampling) {
        synthlib_input_init(&t->input, t->hostRate, engine);
        synthlib_resample_init(&t->resampler, engine, t->hostRate);
        synthlib_resample_init(&t->resamplerR, engine, t->hostRate);
    }

    if (setup->offline) {
        atomic_store(&t->startPreset, false);   // an offline render plays what it is given
        ti_osc_wavetables_wait();               // and every wavetable from its first sample
    }
    synthlib_hardware_notes_prepare(&t->hwNotes, setup);
    synthlib_through_prepare(&t->through, setup);
}

static void ti_set_active(void * inst, bool active) {
    (void)active;
    ((tTiPlugin *)inst)->eventCount = 0;
    ti_voices_all_off(&((tTiPlugin *)inst)->voices);
    synthlib_hardware_notes_stop(&((tTiPlugin *)inst)->hwNotes);
}

// a host may stop without switching off, or ask for silence: no key stays down here or on the linked instrument
static void ti_let_go(void * inst) {
    ti_set_active(inst, false);
}

static void ti_set_processing(void * inst, bool running) {
    (void)running;
    ti_let_go(inst);
}

static void play(tTiPlugin * t, const tTiEvent * e) {
    if (e->pressure) {
        ti_voices_key_pressure(&t->voices, e->note, e->velocity);
    } else if (e->on) {
        t->voices.noteChannel = e->channel;
        ti_voices_note_on(&t->voices, e->note, e->velocity);
    } else {
        ti_voices_note_off(&t->voices, e->note, e->velocity);
    }
}

// notes §2: a full queue plays the note at once rather than lose it
static void queue(tTiPlugin * t, tTiEvent e) {
    if (t->eventCount < MAX_EVENTS) {
        t->events[t->eventCount++] = e;
    } else {
        play(t, &e);
    }
}

// notes §21
static void tap_dry(void * user, const float * left, const float * right, uint32_t frames) {
    synthlib_tap_write(&((tTiPlugin *)user)->tapVoices, left, right, frames);
}

// notes §21: the oscilloscope steadies on the lowest key held
static void note_heard(tTiPlugin * t, uint8_t note, bool on) {
    int lowest = synthlib_held_notes_change(&t->held, note, on);

    if (lowest >= 0) {
        synthlib_tap_note(&t->tapVoices, 440.0 * pow(2.0, (lowest - 69) / 12.0));
    }
}

// The linked instrument plays alone
static bool engine_off(const void * inst) {
    const tTiPlugin * t = (const tTiPlugin *)inst;

    return t->through.on || ((t->values[kTiParamHwLink] >= 0.5) && !(t->values[kTiParamHwEngine] >= 0.5));
}

static void ti_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    // notes §9: the instrument takes its notes from the host, not from Link; notes §20: the channel for MPE
    note_heard((tTiPlugin *)inst, note, true);

    if (engine_off(inst)) {
        return;
    }
    queue((tTiPlugin *)inst, (tTiEvent){sampleOffset, note, true, velocity, (uint8_t)(channel & 0x0F), false});
}

static void ti_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    note_heard((tTiPlugin *)inst, note, false);
    queue((tTiPlugin *)inst, (tTiEvent){sampleOffset, note, false, velocity, (uint8_t)(channel & 0x0F), false});
}

// notes §8: the host's values written over the Single they came from, when anything changed
// notes §15: a table the audio thread may still be reading waits here until a block has begun since
static void retire_table(tTiPlugin * t, tTiUserTable * old) {
    uint64_t now    = atomic_load(&t->blocks);
    int      oldest = 0;

    for (int k = 0; k < RETIRED_TABLES; k++) {
        if ((t->retired[k] != NULL) && (now > t->retiredAt[k] + 1u)) {
            ti_osc_user_table_free(t->retired[k]);
            t->retired[k] = NULL;
        }
    }

    if (old == NULL) {
        return;
    }

    for (int k = 0; k < RETIRED_TABLES; k++) {
        if (t->retired[k] == NULL) {
            oldest = k;
            break;
        }
        oldest = (t->retiredAt[k] < t->retiredAt[oldest]) ? k : oldest;
    }

    ti_osc_user_table_free(t->retired[oldest]);   // full: the oldest is many loads behind the audio thread
    t->retired[oldest]   = old;
    t->retiredAt[oldest] = now;
}

static void install_table(tTiPlugin * t, int osc, tTiUserTable * u, const char * name, const char * path) {
    snprintf(t->userName[osc], sizeof(t->userName[osc]), "%s", (u != NULL) ? name : "");
    snprintf(t->userPath[osc], sizeof(t->userPath[osc]), "%s", (u != NULL) ? path : "");
    retire_table(t, atomic_exchange(&t->userTable[osc], u));
}

static bool ti_load_table(void * user, int osc, const char * path) {
    synthlib_undo_label_current("Load Wavetable");   // SynthLib synthlibUndo notes §5

    tTiPlugin *    t = (tTiPlugin *)user;
    tTiUserCycles  c;

    if ((t == NULL) || (osc < 0) || (osc > 1) || !ti_user_cycles_load(path, &c)) {
        return false;
    }
    tTiUserTable * u = ti_osc_user_table(c.samples, c.frames, c.cycle);

    if (u != NULL) {
        uint32_t model = (osc == 0) ? kTiParamOsc1Model : kTiParamOsc2Model;
        uint32_t wave  = (osc == 0) ? kTiParamOsc1Wave : kTiParamOsc2Wave;

        install_table(t, osc, u, c.name, path);

        // notes §15: heard at once - the oscillator reads a table, and Wave is its user table
        if (lround(t->values[model] * 7.0) < 2) {
            synthlib_plugin_param_edited(user, model, 2.0 / 7.0);
        }
        synthlib_plugin_param_edited(user, wave, (double)TI_WAVETABLE_USER / 127.0);
        atomic_store(&t->soundStale, true);
        synthlib_log_line("osc %d table %s: %d frames of %d", osc + 1, c.name, c.frames, c.cycle);
    }
    ti_user_cycles_free(&c);
    return u != NULL;
}

static const char * ti_table_name(void * user, int osc) {
    tTiPlugin * t = (tTiPlugin *)user;

    return ((t != NULL) && (osc >= 0) && (osc <= 1)) ? t->userName[osc] : "";
}

static const char * ti_table_path(void * user, int osc) {
    tTiPlugin * t = (tTiPlugin *)user;

    return ((t != NULL) && (osc >= 0) && (osc <= 1)) ? t->userPath[osc] : "";
}

static void refresh_sound(tTiPlugin * t) {
    uint8_t single[TI_SINGLE_LENGTH];

    if (atomic_exchange(&t->soundStale, false)) {
        ti_patch_to_single(t->values, t->haveBase ? t->base : NULL, t->soundName, single);
        ti_patch_sound(single, &t->sound);
        ti_voices_hear(&t->voices, &t->sound);   // tiVoices notes §5
    }
}

static void take_start_preset(tTiPlugin * t);
static void take_program_change(tTiPlugin * t);

// notes §13: the voices straight into the host's buffers, or at their own rate and converted
static void ti_set_param(void * inst, uint32_t id, double normalized);

// notes §24: the instrument's controllers are page A's bytes
static int cc_translate(void * inst, const double * values, int control, int value, uint32_t ids[], double normalized[]) {
    (void)inst;
    (void)values;
    return ti_patch_from_controller(control, value, ids, normalized, SYNTHLIB_CC_IN_MAX_MOVES);
}

static const tSynthLibCcIn gCcIn = {kTiParamCcIn, kTiParamReceiveCc, cc_translate, false};

// notes §19: the last sound beside the new one, until it has been quiet long enough to be let go
static void render_tail(tTiPlugin * t, float * left, float * right, uint32_t frames, double rate) {
    float peak = 0.0f;

    if (!t->tailOn) {
        return;
    }
    memset(t->tailL, 0, (size_t)frames * sizeof(float));
    memset(t->tailR, 0, (size_t)frames * sizeof(float));
    ti_voices_render(&t->tail, &t->tailSound, t->tailL, t->tailR, frames);

    for (uint32_t f = 0; f < frames; f++) {
        left[f]  += t->tailL[f];
        right[f] += t->tailR[f];
        peak      = fmaxf(peak, fmaxf(fabsf(t->tailL[f]), fabsf(t->tailR[f])));
    }

    t->tailQuiet = (peak < TAIL_FLOOR) ? (t->tailQuiet + frames) : 0u;
    t->tailOn    = (t->tailQuiet < (uint32_t)(TAIL_HOLD_SECONDS * rate));
}

// notes §22: no voice sounding, no arpeggiator, no tail, and the output silent long enough for any echo to have died
static bool asleep(const tTiPlugin * t) {
    int mode = ti_arp_mode(t->voices.sound.a, t->voices.sound.b);

    if (ti_sound_uses_input(&t->sound)) {   // notes §25: it may sound with no key down
        return false;
    }

    if (((mode >= 1) && (mode <= 6)) || (t->voices.arp.soundingCount > 0) || t->tailOn) {
        return false;
    }

    for (uint32_t i = 0; i < TI_MAX_VOICES; i++) {
        if (t->voices.voice[i].active) {
            return false;
        }
    }

    return t->outQuiet >= (uint32_t)(SLEEP_SECONDS * t->hostRate);
}

// notes §25: the side-chain's next frames to the voices, at the engine's rate, while a sound hears them
static void feed_input(tTiPlugin * t, uint32_t frames, uint32_t need) {
    const float * in[2] = {t->hostIn[0], t->hostIn[1]};

    if (in[0] == NULL) {
        if (t->resampling) {
            synthlib_input_reset(&t->input);
        }
    } else {
        if (t->resampling) {
            synthlib_input_convert(&t->input, in[0], in[1], frames, t->engineIn[0], t->engineIn[1], need);
            in[0] = t->engineIn[0];
            in[1] = t->engineIn[1];
        }

        for (int c = 0; c < 2; c++) {
            t->hostIn[c] += frames;
        }
    }
    ti_voices_set_input(&t->voices, in[0], in[1]);
    ti_voices_set_input(&t->tail, in[0], in[1]);
}

// notes §25: kept now, since a host may hand the same buffers in and out
static void take_side_chain(tTiPlugin * t, const float *const * in, uint32_t numIn, uint32_t frames) {
    bool heard = ti_sound_uses_input(&t->sound) || (t->tailOn && ti_sound_uses_input(&t->tailSound));
    bool live  = heard && (in != NULL) && (numIn > 0) && (in[0] != NULL);

    for (int c = 0; c < 2; c++) {
        t->hostIn[c] = live ? t->side[c] : NULL;

        if (live) {
            memcpy(t->side[c], ((c == 1) && (numIn > 1) && (in[1] != NULL)) ? in[1] : in[0], (size_t)frames * sizeof(float));
        }
    }
}

static void render_host(tTiPlugin * t, float * left, float * right, uint32_t frames) {
    if (asleep(t)) {   // notes §22
        ti_voices_idle(&t->voices, (uint32_t)lround(frames * t->voices.rate / t->hostRate));
        memset(left, 0, (size_t)frames * sizeof(float));
        memset(right, 0, (size_t)frames * sizeof(float));
        synthlib_tap_write(&t->tapVoices, left, NULL, frames);   // notes §22: the scope empties rather than holding its last trace
        return;
    }

    if (!t->resampling) {
        feed_input(t, frames, frames);
        ti_voices_render(&t->voices, &t->sound, left, right, frames);
        render_tail(t, left, right, frames, t->hostRate);
        t->outQuiet = synthlib_count_quiet(t->outQuiet, TAIL_FLOOR, left, right, frames);   // notes §22
        return;
    }

    while (frames > 0) {
        uint32_t chunk = (frames < HOST_CHUNK) ? frames : HOST_CHUNK;
        uint32_t need  = synthlib_resample_needed(&t->resampler, chunk);

        need        = (need > ENGINE_FRAMES) ? ENGINE_FRAMES : need;
        memset(t->engineL, 0, (size_t)need * sizeof(float));
        memset(t->engineR, 0, (size_t)need * sizeof(float));
        feed_input(t, chunk, need);
        ti_voices_render(&t->voices, &t->sound, t->engineL, t->engineR, need);
        render_tail(t, t->engineL, t->engineR, need, t->voices.rate);
        synthlib_resample_process(&t->resampler, t->engineL, left, chunk);
        synthlib_resample_process(&t->resamplerR, t->engineR, right, chunk);
        t->outQuiet = synthlib_count_quiet(t->outQuiet, TAIL_FLOOR, left, right, chunk);   // notes §22
        left       += chunk;
        right      += chunk;
        frames     -= chunk;
    }
}

// tiVoices notes §43
static double master_tune(double normalized) {
    return 12.0 * log2((420.0 + (normalized * 40.0)) / 440.0);
}

// notes §26
#define EDIT_LIMIT         (1u)
#define EDIT_ARITHMETIC    (2u)

static void take_edits(tTiPlugin * t) {
    uint32_t edits = atomic_exchange(&t->edits, 0u);

    if ((edits & EDIT_LIMIT) != 0u) {
        ti_voices_set_limit(&t->voices, voice_limit(t));
    }

    if ((edits & EDIT_ARITHMETIC) != 0u) {
        ti_voices_set_fixed(&t->voices, t->values[kTiParamArithmetic] >= 0.5);
    }
}

static void ti_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                       uint32_t frames, const tSynthLibTransport * transport) {
    tTiPlugin * t        = (tTiPlugin *)inst;

    atomic_fetch_add(&t->blocks, 1u);
    ti_osc_set_user_tables(atomic_load(&t->userTable[0]), atomic_load(&t->userTable[1]));   // notes §15
    take_edits(t);
    take_start_preset(t);
    take_program_change(t);

    // notes §19: before the new sound reaches the voices; §22: asleep, the old sound has nothing left to play out
    if (atomic_exchange(&t->tailWanted, false) && !asleep(t)) {
        // notes §25: the Atomizer's line is half of it, and is copied only for a sound that plays it
        memcpy(&t->tail, &t->voices, (t->sound.d[126] > 0) ? sizeof(t->tail) : offsetof(tTiVoices, atomizer));
        t->tail.dryTap = NULL;                    // notes §21: the panel shows the new sound
        t->tailSound   = t->sound;
        ti_voices_release_all(&t->tail);
        t->tailOn      = true;
        t->tailQuiet   = 0u;
    }
    bool        newSound = atomic_exchange(&t->clearEffects, false);

    if (newSound) {   // notes §12: the old sound's notes and echoes stop before anything of the new sound is heard
        ti_effects_reset(&t->voices.effects);
        ti_voices_silence(&t->voices);
    }
    refresh_sound(t);

    if (newSound) {
        ti_voices_new_sound(&t->voices, &t->sound); // tiVoices notes §5
    }
    ti_voices_set_effects(&t->voices, t->values[kTiParamDelayOn] >= 0.5, t->values[kTiParamReverbOn] >= 0.5);
    t->voices.antiAlias    = (t->values[kTiParamAntiAlias] >= 0.5);                          // tiOsc notes §9
    t->voices.piano        = (t->values[kTiParamSameNote] >= 0.5);                           // tiVoices notes §34
    t->voices.pressureMode = (tTiPressureMode)lround(t->values[kTiParamPressureMode] * 2.0); // notes §20
    t->voices.oscReset     = (t->values[kTiParamOscReset] >= 0.5);                           // tiVoices notes §47
    t->voices.pressureOff  = (t->values[kTiParamAftertouch] < 0.5);
    t->tail.antiAlias      = t->voices.antiAlias;
    t->voices.masterTune   = master_tune(t->values[kTiParamMasterTune]);
    t->tail.masterTune     = t->voices.masterTune;

    if ((transport != NULL) && transport->tempoValid) {
        ti_voices_set_tempo(&t->voices, transport->tempo);
    }

    if (synthlib_transport_stopped(&t->hostPlays, transport)) {   // tiArp notes §1
        t->voices.arpStop = true;
    }
    ti_voices_set_transport(&t->voices, (transport != NULL) && transport->playing && transport->musicTimeValid,
                            (transport != NULL) ? transport->projectTimeMusic : 0.0);

    if ((out == NULL) || (numOut == 0) || (out[0] == NULL)) {
        for (uint32_t k = 0; k < t->ctl.count; k++) {
            ti_set_param(t, t->ctl.point[k].id, t->ctl.point[k].value);
        }

        synthlib_ctl_points_clear(&t->ctl);

        for (uint32_t i = 0; i < t->eventCount; i++) {
            play(t, &t->events[i]);
        }

        t->eventCount = 0;
        return;
    }
    float *  left  = out[0];
    float *  right = ((numOut > 1) && (out[1] != NULL)) ? out[1] : t->mono;

    if (frames > MAX_MONO_FRAMES) {
        frames = MAX_MONO_FRAMES;
    }
    take_side_chain(t, in, numIn, frames);
    memset(left, 0, (size_t)frames * sizeof(float));
    memset(right, 0, (size_t)frames * sizeof(float));

    // notes §2: up to each note, then the note; the host sends them in time order
    uint32_t done  = 0;

    for (uint32_t i = 0; i <= t->eventCount; i++) {
        uint32_t          at = (i < t->eventCount) ? ((t->events[i].offset < frames) ? t->events[i].offset : frames) : frames;
        tSynthLibCtlPoint c;

        // notes §16: each controller value at its own frame
        while (synthlib_ctl_points_due(&t->ctl, at, &c)) {
            uint32_t w = (c.offset < frames) ? c.offset : frames;

            if (w > done) {
                render_host(t, left + done, right + done, w - done);
                done = w;
            }
            ti_set_param(t, c.id, c.value);
        }

        if (i == t->eventCount) {
            break;
        }

        if (at > done) {
            render_host(t, left + done, right + done, at - done);
            done = at;
        }
        play(t, &t->events[i]);
    }

    t->eventCount = 0;
    synthlib_ctl_points_clear(&t->ctl);

    if (done < frames) {
        render_host(t, left + done, right + done, frames - done);
    }

    // notes §12: the lamp reports what leaves the plug-in - not a block the swap fade is holding down
    if (t->voices.clipped) {
        t->voices.clipped = false;

        if (!atomic_load(&t->fade.holding) && (t->fade.gain >= 1.0f)) {
            atomic_store(&t->clipped, true);
        }
    }
    // after the ceiling: it turns the output down and never saves the sound from it
    float headroom = synthlib_headroom_gain(synthlib_headroom_step(t->values[kTiParamHeadroom]));   // notes §14

    for (uint32_t f = 0; f < frames; f++) {
        left[f]  *= headroom * (float)t->values[kTiParamMaster];
        right[f] *= headroom * (float)t->values[kTiParamMaster];
    }

    synthlib_swap_fade_apply(&t->fade, left, right, frames, t->hostRate);

    // notes §8: a mono output hears both sides
    if (right == t->mono) {
        for (uint32_t f = 0; f < frames; f++) {
            left[f] = 0.5f * (left[f] + right[f]);
        }
    }
    synthlib_tap_write(&t->tapOutput, left, (right == t->mono) ? NULL : right, frames);

    for (uint32_t ch = 2; ch < numOut; ch++) {
        if (out[ch] != NULL) {
            memset(out[ch], 0, (size_t)frames * sizeof(float));
        }
    }
}

static void ti_process_or_mute(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                               uint32_t frames, const tSynthLibTransport * transport) {
    tTiPlugin * t = (tTiPlugin *)inst;

    synthlib_hardware_notes_block(&t->hwNotes, frames);
    synthlib_through_process(&t->through, ti_process, engine_off, inst, in, numIn, out, numOut, frames, transport);
}

static void ti_load_single(void * user, const uint8_t * single, const char * path, int index, int preset);

static bool tails(const tTiPlugin * t) {
    return t->values[kTiParamTails] >= 0.5;
}

// notes §10: already on it, nothing happens, edits and all
static void program_change(tTiPlugin * t, int program) {
    int bank   = (int)lround(t->values[kTiParamBank] * 127.0) % preset_banks_banks(ti_presets());
    int number = (bank * TI_BANK_SIZE) + program + 1;

    if (number != t->preset) {
        atomic_store(&t->wantPreset, number);

        if (!tails(t)) {   // notes §19: with Tails, no fade - the old sound carries on beside the new
            synthlib_swap_fade_start(&t->fade);
        }
    }
}

// notes §11
static void take_start_preset(tTiPlugin * t) {
    uint8_t single[TI_SINGLE_LENGTH];

    if (atomic_exchange(&t->startPreset, false) && preset_banks_copy(ti_presets(), 1, single)) {
        ti_load_single(t, single, "", 0, 1);
    }
}

static void take_program_change(tTiPlugin * t) {
    uint8_t single[TI_SINGLE_LENGTH];
    int     number = atomic_load(&t->wantPreset);

    if ((number != 0) && (tails(t) || synthlib_swap_fade_silent(&t->fade))) {
        atomic_store(&t->wantPreset, 0);

        if (preset_banks_copy(ti_presets(), number, single)) {
            ti_load_single(t, single, "", 0, number);
        }
        synthlib_swap_fade_end(&t->fade);
    }
}

static void ti_set_param(void * inst, uint32_t id, double normalized) {
    tTiPlugin * t = (tTiPlugin *)inst;

    if (id >= kTiParamCount) {
        return;
    }

    if (synthlib_cc_in_set(&gCcIn, &t->ccState, t, t->values, id, normalized, ti_set_param)) {   // notes §24
        return;
    }
    t->values[id] = normalized;

    if (id == kTiParamVoiceLimit) {
        atomic_fetch_or(&t->edits, EDIT_LIMIT);
    } else if (id == kTiParamProgram) {
        program_change(t, (int)lround(normalized * 127.0));
    } else if (id == kTiParamBank) {
    } else if (id == kTiParamArithmetic) {
        atomic_fetch_or(&t->edits, EDIT_ARITHMETIC);
    } else if ((id >= kTiParamBend) && (id <= kTiParamSostenuto)) {
        ti_voices_control(&t->voices, (tTiControlId)(id - kTiParamBend), (id == kTiParamBend) ? ((2.0 * normalized) - 1.0) : normalized);
    } else if ((id >= kTiParamMpePressure) && (id <= kTiParamMpePressureLast)) {
        ti_voices_channel_control(&t->voices, (uint8_t)(1 + id - kTiParamMpePressure), eTiCtlPressure, normalized);   // notes §20
    } else if ((id >= kTiParamMpeBend) && (id <= kTiParamMpeBendLast)) {
        ti_voices_channel_control(&t->voices, (uint8_t)(1 + id - kTiParamMpeBend), eTiCtlBend, (2.0 * normalized) - 1.0);
    } else if (id == kTiParamPressureMode) {
        t->voices.pressureMode = (tTiPressureMode)lround(normalized * 2.0);
    } else if (id == kTiParamAftertouch) {
        t->voices.pressureOff = (normalized < 0.5);
    } else if (id == kTiParamMasterTune) {
        t->voices.masterTune = master_tune(normalized);
        t->tail.masterTune   = t->voices.masterTune;
    } else {
        atomic_store(&t->soundStale, true);
    }
}

// notes §16: every value a block brings, at its frame - the controllers' kept for the block, the rest at once
static void ti_param_points(void * inst, uint32_t id, const tSynthLibParamPoint * points, uint32_t count) {
    tTiPlugin * t = (tTiPlugin *)inst;

    if ((count == 0u) || (id >= kTiParamCount)) {
        return;
    }

    if (((id >= kTiParamBend) && (id <= kTiParamSostenuto)) || ((id >= kTiParamMpePressure) && (id <= kTiParamMpeBendLast))) {
        synthlib_ctl_points_add(&t->ctl, id, points, count);
    } else {
        ti_set_param(inst, id, points[count - 1].value);
    }
}

// notes §17: a keyboard sending polyphonic pressure (0xA0) reaches the plug-in as an event, never as the channel pressure
// parameter - the voice takes one pressure, so each key's pressure stands for it, at its own frame
static void ti_poly_pressure(void * inst, uint8_t channel, uint8_t note, float pressure, uint32_t sampleOffset) {
    tTiPlugin *         t        = (tTiPlugin *)inst;
    tSynthLibParamPoint point    = {sampleOffset, (double)pressure};
    bool                sounding = false;

    (void)channel;

    if (t->voices.pressureMode == eTiPressurePoly) {
        queue(t, (tTiEvent){sampleOffset, note, false, pressure, 0, true});   // notes §20: the key's own
        return;
    }

    // as G2Alike: only a key actually sounding moves it - in Mono a key held underneath would fight the one played
    for (uint32_t i = 0; i < TI_MAX_VOICES; i++) {
        sounding = sounding || (t->voices.voice[i].active && t->voices.voice[i].gate && (t->voices.voice[i].note == note));
    }

    if (sounding) {
        synthlib_ctl_points_add(&t->ctl, kTiParamPressure, &point, 1);
    }
}

// notes §20: channels 2-16's pressure and bend have their own parameters, so MPE can tell the notes apart; channel
// 1's, and every other control, map as the parameter table says. Fixed whatever the mode: a host asks once
static bool ti_midi_mapping(const tSynthLibPluginDesc * desc, void * inst, uint8_t channel, int16_t control, uint32_t * idOut) {
    (void)desc;
    (void)inst;

    if ((channel >= 1) && (channel <= TI_MPE_MEMBERS) && (control == SYNTHLIB_MIDI_AFTERTOUCH)) {
        *idOut = kTiParamMpePressure + (uint32_t)(channel - 1);
        return true;
    }

    if ((channel >= 1) && (channel <= TI_MPE_MEMBERS) && (control == SYNTHLIB_MIDI_PITCH_BEND)) {
        *idOut = kTiParamMpeBend + (uint32_t)(channel - 1);
        return true;
    }

    for (uint32_t i = 0; i < kTiParamCount; i++) {
        if ((gTiParams[i].midiControl == control) && (control != SYNTHLIB_MIDI_NONE)) {
            *idOut = gTiParams[i].id;
            return true;
        }
    }

    return synthlib_cc_in_mapping(&gCcIn, control, idOut);   // notes §24: every other controller
}

static double ti_get_param(void * inst, uint32_t id) {
    return (id < kTiParamCount) ? ((tTiPlugin *)inst)->values[id] : 0.0;
}

static bool ti_param_text(const tSynthLibPluginDesc * desc, void * inst, uint32_t id, double value, char * out, size_t len) {
    static const char *const filters[] = {"Low Pass", "High Pass", "Band Pass", "Band Stop", "Analog 1 Pole", "Analog 2 Pole", "Analog 3 Pole", "Analog 4 Pole"};
    static const char *const routes[]  = {"Serial 4", "Serial 6", "Parallel 4", "Split"};

    (void)desc;

    if (id >= kTiParamCount) {
        return false;
    }
    long                     step      = lround(value * gTiParams[id].stepCount);

    if (inst != NULL) {   // tiParams notes §4: in its unit, where the other settings say how
        double values[kTiParamCount];

        memcpy(values, ((tTiPlugin *)inst)->values, sizeof(values));
        values[id] = value;

        if (ti_param_units(id, values, out, len)) {
            return true;
        }
    }

    if (id == kTiParamFilterMode) {
        snprintf(out, len, "%s", filters[(step < 0) ? 0 : ((step > 7) ? 7 : step)]);
    } else if (id == kTiParamFilter2Mode) {
        snprintf(out, len, "%s", filters[(step < 0) ? 0 : ((step > 3) ? 3 : step)]);
    } else if (id == kTiParamRouting) {
        snprintf(out, len, "%s", routes[(step < 0) ? 0 : ((step > 3) ? 3 : step)]);
    } else if ((id == kTiParamFilterLink) || (id == kTiParamHwEngine) || (id == kTiParamHwNotes) || (id == kTiParamHwChannel) || (id == kTiParamOscReset)) {
        snprintf(out, len, "%s", (step != 0) ? "On" : "Off");
    } else if (id == kTiParamProgram) {   // notes §10: the stored sound the program change would load
        tTiPlugin * t    = (tTiPlugin *)inst;
        int         bank = (t != NULL) ? ((int)lround(t->values[kTiParamBank] * 127.0) % preset_banks_banks(ti_presets())) : 0;

        snprintf(out, len, "%s", preset_banks_name(ti_presets(), (bank * TI_BANK_SIZE) + (int)step + 1));
    } else if (synthlib_panel_value_name(gTiPages, gTiPageCount, id, value, out, len)) {
        return true;
    } else {
        snprintf(out, len, "%ld", lround(gTiParams[id].plainMin) + step);
    }
    return true;
}

// ---- the editor - notes §3: Pulse2Alike's panel view, with this plug-in's pages --------------------------------

// notes §4: with Link on, Filter 2's Cutoff dial shows where Filter 2's cutoff is, and its offset beside it
static bool ti_dial_display(uint32_t paramId, const double * values, int32_t * step, char * text, size_t len) {
    if ((paramId != kTiParamCutoff2) || (values[kTiParamFilterLink] < 0.5) || (values[kTiParamVocoderMode] > 0.0)) {
        return false;
    }
    double cutoff = values[kTiParamCutoff] * 127.0;
    double offset = values[kTiParamCutoff2] * 127.0;
    long   shown  = lround(fmin(ti_voices_cutoff2(cutoff, offset, true), 127.0));

    *step = (int32_t)shown;
    snprintf(text, len, "%ld (%+ld)", shown, lround(offset) - 64);
    return true;
}

// ---- Singles and presets - notes §5 ------------------------------------------------------------------------

// What a sound carries: everything but the plug-in's own settings
static bool sound_param(uint32_t id) {
    return (id != kTiParamProgram) && (id != kTiParamBank) && (id != kTiParamMaster) && (id != kTiParamVoiceLimit) && (id != kTiParamArithmetic) && (id != kTiParamHwLink) && (id != kTiParamHwEngine) && (id != kTiParamHwNotes) && (id != kTiParamHwChannel) && (id != kTiParamDelayOn) && (id != kTiParamReverbOn) && (id != kTiParamAntiAlias) && (id != kTiParamSameNote) && (id != kTiParamHeadroom) && (id != kTiParamTails) && (id != kTiParamOscReset) && ((id < kTiParamPressureMode) || (id >= kTiParamInputMode)) && ((id < kTiParamBend) || (id > kTiParamSostenuto));
}

static void current_values(void * user, double values[kTiParamCount]) {
    for (uint32_t id = 0; id < kTiParamCount; id++) {
        values[id] = synthlib_plugin_param_value(user, id);
    }
}

// The sound as it is now, as a Single: the host's values over the Single it came from
static void current_single(void * user, uint8_t single[TI_SINGLE_LENGTH]) {
    tTiPlugin * t = (tTiPlugin *)user;
    double      values[kTiParamCount];

    current_values(user, values);
    ti_patch_to_single(values, t->haveBase ? t->base : NULL, t->soundName, single);
}

// notes §6: every parameter the sound carries, through the host, so the change is one the host sees
static void ti_load_single(void * user, const uint8_t * given, const char * path, int index, int preset) {
    tTiPlugin * t = (tTiPlugin *)user;
    double      values[kTiParamCount];
    uint8_t     single[TI_SINGLE_LENGTH];

    memcpy(single, given, TI_SINGLE_LENGTH);
    ti_patch_upgrade(single);   // tiPatch notes §3a

    // the instance's own values, not the host's: asking the host takes a lock on VST3, and a program
    // change runs this on the audio thread
    if (tails(t)) {
        atomic_store(&t->tailWanted, true);   // notes §19: the old notes go on with the old sound, in the tail
    }
    atomic_store(&t->clearEffects, true);   // notes §12: before any value changes - the old notes stop before they
                                            // can be heard with any part of the new sound
    memcpy(values, t->values, sizeof(values));
    ti_patch_from_single(single, values);
    memcpy(t->base, single, TI_SINGLE_LENGTH);
    t->haveBase   = true;

    // The whole sound into the engine now, while the fade holds it silent. The host's copies come back
    // later - a block or more on VST3, and on an Audio Unit only once the main thread is free - so
    // waiting for them let the fade open on half the old sound and half the new.
    for (uint32_t id = 0; id < kTiParamCount; id++) {
        if (sound_param(id) && (values[id] != t->values[id])) {   // notes §6: only what changes - each one is an edit to the host
            t->values[id] = values[id];
            synthlib_plugin_param_edited(user, id, values[id]);
        }
    }

    atomic_store(&t->clearEffects, true);   // notes §12: the audio thread does it, at its next block - flagged first,
    atomic_store(&t->soundStale, true);     // so no block can play the old notes with the new sound
    ti_patch_name(single, t->soundName);
    snprintf(t->patchPath, sizeof(t->patchPath), "%s", path);
    t->patchIndex = index;
    t->preset     = preset;
}

static bool ti_save_patch(void * user, const char * path) {
    tTiPlugin * t = (tTiPlugin *)user;
    uint8_t     single[TI_SINGLE_LENGTH];

    current_single(user, single);

    if (!ti_patch_save_file(path, single)) {
        synthlib_log_line("could not write %s", path);
        return false;
    }
    memcpy(t->base, single, TI_SINGLE_LENGTH);
    t->haveBase   = true;
    snprintf(t->patchPath, sizeof(t->patchPath), "%s", path);
    t->patchIndex = 0;
    t->preset     = 0;
    return true;
}

static bool ti_store_preset(void * user, int number) {
    tTiPlugin * t = (tTiPlugin *)user;
    uint8_t     single[TI_SINGLE_LENGTH];

    current_single(user, single);

    if (!preset_banks_store(ti_presets(), number, single)) {
        return false;
    }
    memcpy(t->base, preset_banks_single(ti_presets(), number), TI_SINGLE_LENGTH);
    t->haveBase     = true;
    t->patchPath[0] = '\0';
    t->patchIndex   = 0;
    t->preset       = number;
    return true;
}

static void ti_load_faded(void * user, const uint8_t * single, const char * path, int index, int preset) {
    synthlib_undo_label_current("Load Preset");   // SynthLib synthlibUndo notes §5

    tTiPlugin * t    = (tTiPlugin *)user;

    bool        fade = !tails(t);   // notes §19

    if (fade) {
        synthlib_swap_fade_begin(&t->fade);
    }
    ti_load_single(user, single, path, index, preset);

    if (fade) {
        synthlib_swap_fade_end(&t->fade);
    }
    synthlib_log_line("loaded \"%s\" (%s #%d, preset %d)", t->soundName, path, index, preset);
}

// every sound parameter to its default; the next save has no Single to keep bytes from
static void ti_init_patch(void * user) {
    tTiPlugin * t = (tTiPlugin *)user;

    for (uint32_t id = 0; id < kTiParamCount; id++) {
        if (sound_param(id)) {
            synthlib_plugin_param_edited(user, id, gTiParams[id].defaultNormalized);
        }
    }

    t->haveBase     = false;
    atomic_store(&t->soundStale, true);
    t->patchPath[0] = '\0';
    t->patchIndex   = 0;
    t->preset       = 0;
    snprintf(t->soundName, sizeof(t->soundName), "Init");
}

static const char * ti_sound_name(void * user) {
    return ((tTiPlugin *)user)->soundName;
}

// notes §5: the name only - written to a Single at the next save or store
static void ti_rename(void * user, const char * name) {
    snprintf(((tTiPlugin *)user)->soundName, TI_SINGLE_NAME_LENGTH + 1, "%s", name);
}

// notes §7: edited, if a parameter it carries or its name differs from the stored preset
static bool preset_edited(tTiPlugin * t, void * user) {
    double values[kTiParamCount], stored[kTiParamCount];
    char   name[TI_SINGLE_NAME_LENGTH + 1];

    if (t->preset == 0) {
        return false;
    }
    current_values(user, values);
    memcpy(stored, values, sizeof(stored));
    ti_patch_from_single(preset_banks_single(ti_presets(), t->preset), stored);
    ti_patch_name(preset_banks_single(ti_presets(), t->preset), name);

    for (uint32_t id = 0; id < kTiParamCount; id++) {
        if (sound_param(id) && (fabs(stored[id] - values[id]) > 1e-6)) {
            return true;
        }
    }

    return strcmp(name, t->soundName) != 0;
}

#ifndef SYNTHLIB_NO_EDITOR   // notes §18: the MPC build has no editor and no instrument link
#define CLIP_HOLD_S    (1.5)

static const tTiPatchHost gPatchHost = {
    .sound     = {
        .load = ti_load_faded, .save = ti_save_patch, .storePreset = ti_store_preset,
        .init = ti_init_patch, .name = ti_sound_name, .rename      = ti_rename,
    },
    .loadTable = ti_load_table,
    .tableName = ti_table_name,
    .tablePath = ti_table_path,
};

static void ti_panel_init(void) {
    ti_draw_init(gTiPages, gTiPageCount, ti_param_units, ti_dial_display);

    for (uint32_t i = 0; i < kTiParamCount; i++) {
        synthlib_panel_ui_set_default(gTiParams[i].id, gTiParams[i].defaultNormalized);
    }

    ti_draw_set_host(&gPatchHost);
}

// notes §9: the instrument follows the sound; a few changed bytes go singly, anything more as the whole sound
static void hardware_link(tTiPlugin * t, void * user) {
    if (synthlib_plugin_param_value(user, kTiParamHwLink) < 0.5) {
        hardware_link_release(&t->hwLock);
        t->hwSent = false;
        t->hwBusy = false;
        return;
    }
    t->hwBusy = !hardware_link_claim(&t->hwLock);

    if (t->hwBusy) {
        return;
    }
    uint8_t single[TI_SINGLE_LENGTH];
    int     changed = 0;
    bool    sent    = true;

    current_single(user, single);

    for (int i = 9; (i < TI_SINGLE_LENGTH - 2) && t->hwSent; i++) {
        changed += ((i != 265) && (single[i] != t->hwLast[i]));
    }

    if (t->hwSent && (changed == 0)) {
        return;
    }

    if (t->hwSent && (changed <= LINK_MAX_BYTES)) {
        for (int i = 9; i < TI_SINGLE_LENGTH - 2; i++) {
            if ((i != 265) && (single[i] != t->hwLast[i])) {
                (void)ti_hardware_send_byte(i, single[i]);
            }
        }
    } else if ((synthlib_now_seconds() - t->hwSentAt) >= LINK_SOUND_SECONDS) {
        tHardwareResult r = ti_hardware_send_sound(single);

        t->hwSentAt = synthlib_now_seconds();
        synthlib_log_line("Link: sound sent (result %d)", (int)r);
        sent        = (r == eHardwareSent);   // else again, until it is there
    } else {
        return;
    }
    memcpy(t->hwLast, single, TI_SINGLE_LENGTH);
    t->hwSent = sent;
}

// notes: a plain-text channel, off until /tmp/tialike-backdoor exists
static double bd_get(void * user, uint32_t id) {
    return ti_get_param(user, id);
}

static void bd_set(void * user, uint32_t id, double normalized) {
    ti_set_param(user, id, normalized);
    synthlib_plugin_param_edited(user, id, normalized);
}

static bool bd_text(void * user, uint32_t id, double normalized, char * out, size_t len) {
    return ti_param_text(NULL, user, id, normalized, out, len);
}

static bool bd_preset(void * user, int number) {
    if ((number < 1) || (number > preset_banks_count(ti_presets()))) {
        return false;
    }
    (void)preset_banks_refresh(ti_presets());
    ti_load_faded(user, preset_banks_single(ti_presets(), number), "", 0, number);
    return true;
}

static const tSynthLibBackdoor gBackdoor = {
    .params = gTiParams,     .count  = kTiParamCount,
    .get    = bd_get,        .set    = bd_set,       .text  = bd_text,
    .name   = ti_sound_name, .rename = ti_rename,
    .preset = bd_preset,     .save   = ti_save_patch,.init  = ti_init_patch,
};

// About 30 times a second, window or not, so a project's sound reaches the instrument as it opens
static void link_tick(void * inst) {
    tTiPlugin * t = (tTiPlugin *)inst;

    hardware_link(t, inst);
    synthlib_hardware_notes_tick(&t->hwNotes, (t->hwLock >= 0) && (synthlib_plugin_param_value(inst, kTiParamHwNotes) >= 0.5),
                                 (int)lround(synthlib_plugin_param_value(inst, kTiParamHwChannel) * 15.0));
}

static void ti_panel_sync(void * user) {
    synthlib_backdoor_poll("tialike", &gBackdoor, user);
    tTiPlugin * t = (tTiPlugin *)user;

    preset_panel_set_user(user);

    if (atomic_exchange(&((tTiPlugin *)user)->clipped, false)) {
        ((tTiPlugin *)user)->clipUntil = synthlib_now_seconds() + CLIP_HOLD_S;
    }
    ti_draw_set_clip(synthlib_now_seconds() < ((tTiPlugin *)user)->clipUntil);
    ti_draw_set_taps(&t->tapVoices, &t->tapOutput);
    ti_draw_set_link_busy(t->hwBusy);
    synthlib_panel_ui_set_effect(t->through.on, kTiParamHwEngine);

    // another instance's store shows within a second
    if ((synthlib_now_seconds() - t->presetsChecked) >= 1.0) {
        t->presetsChecked = synthlib_now_seconds();
        (void)preset_banks_refresh(ti_presets());
    }
    preset_panel_set_file(t->patchPath, t->patchIndex);   // this instance's, every sync
    preset_panel_set_preset(t->preset, preset_edited(t, user));

    take_start_preset((tTiPlugin *)user);   // notes §11

    synthlib_panel_ui_sync(user);

    ti_draw_transfer_tick();
}

static const tSynthLibPanel gPanel = {
    .canvasWidth  = TI_CANVAS_W,
    .init         = ti_panel_init,
    .sync         = ti_panel_sync,
    .frame        = synthlib_panel_ui_frame,
    .press        = synthlib_panel_ui_press,
    .dragBy       = synthlib_panel_ui_drag_by,
    .keepsPointer = synthlib_panel_ui_keeps_pointer,
    .dragTo       = synthlib_panel_ui_drag_to,
    .release      = synthlib_panel_ui_release,
    .scroll       = synthlib_panel_ui_scroll,
    .key          = synthlib_panel_ui_key,
    .pointer      = ti_draw_set_mouse,
    .menuActive   = synthlib_panel_ui_menu_active,
};

static void * ti_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height) {
    (void)desc;
    return synthlib_panel_view_create(&gPanel, inst, width, height);
}
#endif // SYNTHLIB_NO_EDITOR

// notes §27: what the host plays, to the plug-in and to the linked instrument
static void ti_host_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    synthlib_hardware_notes_key(&((tTiPlugin *)inst)->hwNotes, note, velocity, sampleOffset);
    ti_note_on(inst, channel, note, velocity, sampleOffset);
}

static void ti_host_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    synthlib_hardware_notes_key(&((tTiPlugin *)inst)->hwNotes, note, 0.0f, sampleOffset);
    ti_note_off(inst, channel, note, velocity, sampleOffset);
}

static void ti_host_set_param(void * inst, uint32_t id, double normalized) {
    if (id < kTiParamCount) {
        synthlib_hardware_notes_control(&((tTiPlugin *)inst)->hwNotes, &gTiParams[id], normalized);
    }
    ti_set_param(inst, id, normalized);
}

static void ti_host_poly_pressure(void * inst, uint8_t channel, uint8_t note, float pressure, uint32_t sampleOffset) {
    synthlib_hardware_notes_pressure(&((tTiPlugin *)inst)->hwNotes, note, pressure, sampleOffset);
    ti_poly_pressure(inst, channel, note, pressure, sampleOffset);
}

static void ti_host_param_points(void * inst, uint32_t id, const tSynthLibParamPoint * points, uint32_t count) {
    if (id < kTiParamCount) {
        synthlib_hardware_notes_points(&((tTiPlugin *)inst)->hwNotes, &gTiParams[id], points, count);
    }
    ti_param_points(inst, id, points, count);
}

static const tSynthLibBus        gInputs[1]  = {{"Side-chain", 2, true, false}};   // notes §25
static const tSynthLibBus        gOutputs[1] = {{"Out", 2, false, true}};

static const tSynthLibPluginDesc gDescriptor = {
    .name               = "TiAlike",
    .vendor             = "Chris Purusha",
    .url                = "https://github.com/chrispurusha/AllAlike",
    .email              = "",
    .version            = TIA_VERSION_STRING,

    .isInstrument       = true,
    .vst3SubCategory    = "Instrument|Synth",
    .inputs             = gInputs,
    .numInputs          =                                          1,
    .outputs            = gOutputs,
    .numOutputs         =                                          1,
    .wantsMidiIn        = true,
    .wantsTransport     = true,   // notes §23: the host tempo and song position
    .wantsBypass        = true,

    .vst3ProcessorUid   = gProcessorUid,
    .vst3ControllerUid  = gControllerUid,
    .auType             = TIA_AU_TYPE,
    .auSubType          = TIA_AU_SUBTYPE,
    .auManufacturer     = TIA_AU_MANUFACTURER,
    .auVersion          = TIA_AU_VERSION,
    .auBundleId         = TIA_AU_BUNDLE_ID,

    .params             = gTiParams,
    .numParams          = kTiParamCount,

    .editorDefaultWidth = TI_CANVAS_W,
    .editorMinWidth     = TI_CANVAS_W * 0.75,
    .editorMaxWidth     = TI_CANVAS_W * 2.0,
    .editorAspect       = TI_CANVAS_W / TI_CANVAS_H,

    .cb                 = {
        .create        = ti_create,
        .destroy       = ti_destroy,
        .prepare       = ti_prepare,
        .setActive     = ti_set_active,
        .setProcessing = ti_set_processing,
        .reset         = ti_let_go,
        .process       = ti_process_or_mute,
        .noteOn        = ti_host_note_on,
        .noteOff       = ti_host_note_off,
        .polyPressure  = ti_host_poly_pressure,
        .midiMapping   = ti_midi_mapping,
        .setParam      = ti_host_set_param,
        .paramPoints   = ti_host_param_points,
        .getParam      = ti_get_param,
        .paramText     = ti_param_text,
        .getState      = ti_get_state,
        .setState      = ti_set_state,
#ifndef SYNTHLIB_NO_EDITOR
        .createView    = ti_create_view,
#endif
    }
};

SYNTHLIB_THROUGH_REGISTER(gDescriptor, "TiAlike FX", gFxProcessorUid, gFxControllerUid, TIA_AU_FX_SUBTYPE, "tialike")
