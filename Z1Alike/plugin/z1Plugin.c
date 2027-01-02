/*
 * Z1Alike - a placeholder inspired by the Korg Z1, as a VST3 and Audio Unit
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
// Notes: Docs/code-notes/z1Plugin.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "synthlibHeadroom.h"
#include "synthlibHardwareNotes.h"
#include "synthlibThrough.h"
#include "synthlibIdle.h"
#include "synthlibKeyRing.h"
#include "synthlibUndo.h"
#include "synthlibPlugin.h"
#include "synthlibBackdoor.h"
#include "synthlibResample.h"
#include "synthlibLog.h"
#include "synthlibSwapFade.h"
#include "synthlibPanelView.h"
#include "synthlibTypes.h"
#include "inputState.h"
#include "z1Draw.h"
#include "z1FrontPanel.h"
#include "z1Params.h"
#include "z1Patch.h"
#include "z1Effect.h"
#include "z1Arp.h"
#include "z1Hardware.h"
#include "hardwareLinkMenu.h"
#include "synthlibPanelUi.h"
#include "synthlibCtlPoints.h"
#include "pzEffects.h"
#include "z1Voices.h"
#include "synthlibTap.h"
#include "synthlibSynthParts.h"

// touch /tmp/z1alike-log, read /tmp/z1alike.log - see SynthLib's plugin/synthlibLog.h.

#ifndef Z1_VERSION_STRING
#define Z1_VERSION_STRING    "0.1.0"
#endif

#ifndef Z1_AU_VERSION
#define Z1_AU_VERSION    (0x00000100)
#endif

// THESE MAY NEVER CHANGE: a saved project finds the plug-in by them.
static const uint8_t gProcessorUid[16]    = {0x0E, 0xAC, 0xB6, 0xEA, 0xB6, 0xE8, 0x4E, 0x2E, 0xAE, 0x12, 0xA8, 0xDA, 0xE7, 0xA0, 0xFF, 0xD8};
static const uint8_t gControllerUid[16]   = {0xF9, 0x59, 0x81, 0x88, 0x0B, 0xC6, 0x44, 0x58, 0xB2, 0x0B, 0x3D, 0x99, 0xC8, 0xA6, 0x8A, 0x19};
static const uint8_t gFxProcessorUid[16]  = {0xBF, 0xDB, 0x0A, 0xC7, 0x35, 0x6E, 0x44, 0xB5, 0x98, 0xF6, 0xEA, 0x8A, 0xC2, 0xCC, 0x9C, 0x3F};  // the effect: SynthLib's synthlibThrough
static const uint8_t gFxControllerUid[16] = {0x88, 0xC5, 0xD4, 0xE2, 0x03, 0x0C, 0x48, 0xD4, 0x83, 0x28, 0x1A, 0x35, 0xF9, 0x8C, 0x79, 0x1E};

// THESE MUST MATCH do-plugin - the bundle identifier especially
#define FOUR_CC(a, b, c, d)    (((uint32_t)(a) << 24) | ((uint32_t)(b) << 16) | ((uint32_t)(c) << 8) | (uint32_t)(d))
#define Z1_AU_TYPE            FOUR_CC('a', 'u', 'm', 'u')
#define Z1_AU_SUBTYPE         FOUR_CC('Z', '1', 'a', 'l')
#define Z1_AU_FX_SUBTYPE      FOUR_CC('Z', '1', 'a', 'x')
#define Z1_AU_MANUFACTURER    FOUR_CC('C', 'P', 'u', 'r')
#define Z1_AU_BUNDLE_ID       "com.chrispurusha.z1alike.au"

// notes §2: a block's notes, played at their own sample when the block renders
#define MAX_EVENTS            (256)
#define KEYS_LET_GO           (64)      // places of the arpeggiator's only a key let go may use

#define DEFAULT_TEMPO         (120.0)   // notes §13: until the host gives one
#define CLIP_HOLD_S           (1.5)
#define HOST_CEILING          (1.9535f) // notes §33
#define TAIL_DROP_FRAMES      (240u)    // notes §18: 5 ms at the engine's rate
#define HOST_CHUNK            (256u)
#define TAIL_FLOOR            (1.0e-5f) // notes §18: -100 dB
#define TAIL_HOLD_SECONDS     (3.0)     // notes §18: that quiet for this long, delay gaps included
#define SLEEP_SECONDS         (3.0)     // notes §21: silent this long with no voice sounding, the engine is not run
#define TAIL_WAIT_MS          (100)     // notes §18: a load gives the audio thread this long to take the tail
#define PEDAL_SMOOTH          (0.004)   // z1Params notes §35: a one-pole step a sample, 5 ms at 48 kHz
#define ENGINE_FRAMES         (4096u)   // notes §12: HOST_CHUNK at a host rate down to 2.5 kHz

typedef struct {
    uint32_t offset;
    uint8_t  note;
    bool     on;
    float    velocity;
} tZ1Event;

typedef struct {
    tSynthLibTap           tapVoices; // notes §20: the voices before the effects, and what leaves the plug-in, for the panel
    tSynthLibTap           tapOutput;
    tSynthLibHeldNotes     held;
    tZ1Voices              voiceSets[2]; // notes §18: the live set and the tail's, swapped at a change of sound
    tZ1Voices *            voices;
    tSynthLibResampler     resampler;    // notes §12
    tSynthLibResampler     resamplerR;
    tPzEffects             effects;
    tZ1Effect              fxSets[2]; // effect notes §18: the program's own effects, the live set and the tail's
    tZ1Effect *            fx;
    double                 hostRate;
    double                 tempo;
    float                  engine[ENGINE_FRAMES];
    float                  engineL[ENGINE_FRAMES], engineR[ENGINE_FRAMES];
    tZ1Event               events[MAX_EVENTS];
    uint32_t               eventCount;
    // z1Params notes §35: what each key played, for the octave switches and the sostenuto
    uint8_t                sounding[128];
    bool                   keyDown[128], sostHeld[128], sostDeferred[128], sostOn;
    bool                   momentary[3];             // SW1, SW2 or Foot SW held down by the pointer in Unlatch mode
    double                 pedalGain;                // z1Params notes §35: the pedal's volume, smoothed a sample at a time
    double                 values[kZ1ParamCount];    // normalized
    double                 soundFrom[kZ1ParamCount]; // notes §34: the values soundKept was built from
    tZ1Sound               soundKept;
    bool                   soundKnown;
    // notes §5: the sound, beyond its parameters - main thread, and the host's state calls
    char                   soundName[Z1_SINGLE_NAME_LENGTH + 1];
    bool                   haveBase;
    uint8_t                base[Z1_SINGLE_LENGTH]; // the Single it came from, whose bytes a save keeps
    char                   patchPath[1024];
    int                    patchIndex;             // its place in that file
    int                    preset;                 // from 1, 0 none
    double                 presetsChecked;
    // z1FrontPanel notes §4: the window's two layouts, main thread
    bool                   whole;     // the whole panel, not the tabs
    bool                   resize;    // the layout has just changed: ask the host for its size
    double                 widths[2]; // each layout's window as last seen, 0 before
    tSynthLibSwapFade      fade;
    _Atomic bool           clipped;   // the audio thread saw the ceiling; the panel holds the lamp
    double                 clipUntil;
    // notes §14: the link to the instrument
    tHardwareSender        hw;           // the link to the instrument, hardwareLink notes §3
    bool                   hwBusy;       // Link on, but another instance has the instrument
    tSynthLibHardwareNotes hwNotes;      // Notes on: what the host plays, to the instrument
    tSynthLibThrough       through;      // the effect: the instrument's own sound, unchanged
    _Atomic bool           startPreset;  // notes: a new instance plays A000
    _Atomic int            wantPreset;   // a program change waiting for the fade
    _Atomic uint32_t       edits;        // notes §29: a setting of the voices' own changed, for the audio thread to take
    _Atomic bool           clearEffects; // notes §15: a new sound starts with empty effects, the old one's echoes gone
    tZ1Voices *            tailVoices;   // notes §18: the last sound, playing out beside the new one
    tPzEffects             tailEffects;
    tZ1Sound               tailSound, lastSound;
    tPzEffectsSound        tailFx, lastFx;
    tZ1Effect *            tailFxState; // notes §18: the old sound's effects, playing out with the tail
    tZ1EffectSound         tailFxSound, lastFxSound;
    double                 tailGain, lastGain;
    float                  dropL[TAIL_DROP_FRAMES], dropR[TAIL_DROP_FRAMES]; // notes §18: a replaced tail's last 5 ms
    uint32_t               dropAt, dropCount;
    bool                   tailOn, haveLast;
    uint32_t               tailQuiet;  // engine frames below TAIL_FLOOR
    uint32_t               outQuiet;   // notes §21: host frames the output has been silent
    _Atomic bool           tailWanted; // a load from the main thread waits for the audio thread to take the tail
    float                  tailEngine[ENGINE_FRAMES], tailL[ENGINE_FRAMES], tailR[ENGINE_FRAMES];
    tSynthLibCtlPoints     ctl;        // notes §17: this block's wheel and bend, each at its frame
    // notes §23: the arpeggiator
    tZ1Arp                 arp;
    uint8_t                arpPatterns[Z1_ARP_PATTERNS][Z1_ARP_RECORD];
    bool                   arpTaken[128];  // keys it took, whose release is its too
    tSynthLibKeyRing       panelKeys;      // notes §28: the front panel's
    bool                   arpPassed[128]; // and those of them the voices play as well (Keyboard)
    bool                   arpWasOn;
    double                 arpTick;        // its clock, in MIDI clocks: the host's song position while it plays
    tZ1Event               arpEvents[MAX_EVENTS];
    uint32_t               arpEventCount;
    double                 arpBlockTick, arpSamplesPerTick;
    uint32_t               arpFrames;
    bool                   hostPlays; // for synthlib_transport_stopped()
} tZ1Plugin;

static uint32_t voice_limit(const tZ1Plugin * t) {
    return 1u + (uint32_t)lround(t->values[kZ1ParamVoiceLimit] * (Z1_MAX_VOICES - 1));
}

static void arp_refresh(tZ1Plugin * t, bool tellHost);
static void keys_reset(tZ1Plugin * t);

static void link_tick(void * inst);

static void * z1_create(const tSynthLibPluginDesc * desc) {
    tZ1Plugin * t = (tZ1Plugin *)calloc(1, sizeof(tZ1Plugin));

    if (t == NULL) {
        return NULL;
    }
    t->through.on  = !desc->isInstrument;
    keys_reset(t);
    t->pedalGain   = 1.0;

    for (uint32_t i = 0; i < kZ1ParamCount; i++) {
        t->values[i] = gZ1Params[i].defaultNormalized;
    }

    t->hw.lock     = -1;
    synthlib_swap_fade_init(&t->fade);
    preset_banks_refresh(z1_presets());
    t->startPreset = true;

    snprintf(t->soundName, sizeof(t->soundName), "Init");
    t->voices      = &t->voiceSets[0];
    t->tailVoices  = &t->voiceSets[1];
    z1_voices_init(t->voices);
    z1_voices_set_clean(t->voices, t->values[kZ1ParamAntiAlias] >= 0.5);   // voices notes §17: On unless the host says otherwise
    pz_effects_reset(&t->effects);
    t->fx          = &t->fxSets[0];
    t->tailFxState = &t->fxSets[1];
    z1_effect_reset(t->fx);
    z1_effect_reset(t->tailFxState);
    z1_voices_init(t->tailVoices);
    t->hostRate    = 48000.0;
    t->tempo       = DEFAULT_TEMPO;
    synthlib_resample_init(&t->resampler, Z1_ENGINE_HZ, t->hostRate);
    synthlib_resample_init(&t->resamplerR, Z1_ENGINE_HZ, t->hostRate);
    synthlib_tap_init(&t->tapVoices, Z1_ENGINE_HZ);
    synthlib_tap_init(&t->tapOutput, t->hostRate);
    z1_voices_set_limit(t->voices, voice_limit(t));
    z1_arp_factory(t->arpPatterns);
    z1_arp_reset(&t->arp, 0.0);
    arp_refresh(t, false);
#ifndef SYNTHLIB_NO_EDITOR
    z1_hardware_init();
    synthlib_panel_ui_prefs_init("Z1Alike");   // the prefs file, the dial mode and the look
    hardware_link_menu_init("hardwarePort", NULL);
    synthlib_idle_add(t, link_tick);
#endif
    synthlib_log_line("created - Z1Alike %s", Z1_VERSION_STRING);
    return t;
}

static void z1_destroy(void * inst) {
    synthlib_idle_remove(inst);
    synthlib_hardware_notes_stop(&((tZ1Plugin *)inst)->hwNotes);
    synthlib_through_free(&((tZ1Plugin *)inst)->through);
    hardware_link_release(&((tZ1Plugin *)inst)->hw.lock);
    synthlib_resample_free(&((tZ1Plugin *)inst)->resampler);
    synthlib_resample_free(&((tZ1Plugin *)inst)->resamplerR);
    free(inst);
}

// notes §5: the plug-in's own state, after the parameters
#define STATE_MAGIC       "TIS1"
#define STATE_LENGTH      (4 + (Z1_SINGLE_NAME_LENGTH + 1) + 1 + Z1_SINGLE_LENGTH + 1024 + 2 + 2)
#define STATE_WITH_ARP    (STATE_LENGTH + (Z1_ARP_PATTERNS * Z1_ARP_RECORD)) // notes §23: the patterns after, so an older state still reads
#define STATE_SAVED       (STATE_WITH_ARP + 1)                               // notes §32: and a byte that says the lists are as they are now

static size_t z1_get_state(void * inst, void * out, size_t len) {
    tZ1Plugin * t = (tZ1Plugin *)inst;
    uint8_t *   o = (uint8_t *)out;

    if ((out == NULL) || (len < STATE_SAVED)) {
        return STATE_SAVED;
    }
    memcpy(o, STATE_MAGIC, 4);
    o   += 4;
    memcpy(o, t->soundName, Z1_SINGLE_NAME_LENGTH + 1);
    o   += Z1_SINGLE_NAME_LENGTH + 1;
    *o++ = t->haveBase ? 1 : 0;
    memcpy(o, t->base, Z1_SINGLE_LENGTH);
    o   += Z1_SINGLE_LENGTH;
    memcpy(o, t->patchPath, 1024);
    o   += 1024;
    *o++ = (uint8_t)(t->patchIndex >> 8);
    *o++ = (uint8_t)(t->patchIndex & 0xFF);
    *o++ = (uint8_t)(t->preset >> 8);
    *o++ = (uint8_t)(t->preset & 0xFF);
    memcpy(o, t->arpPatterns, sizeof(t->arpPatterns));
    o   += sizeof(t->arpPatterns);
    *o   = 1;
    return STATE_SAVED;
}

static void z1_set_state(void * inst, const void * data, size_t len) {
    tZ1Plugin *     t = (tZ1Plugin *)inst;
    const uint8_t * d = (const uint8_t *)data;

    if ((data == NULL) || (len < STATE_LENGTH) || (memcmp(d, STATE_MAGIC, 4) != 0)) {
        return;
    }
    atomic_store(&t->startPreset, false); // a project's sound, not A001
    atomic_store(&t->wantPreset, 0);      // nor a program change still waiting for its fade, which would land on this sound
    synthlib_swap_fade_end(&t->fade);
    atomic_store(&t->clearEffects, true); // notes §15
    d                                  += 4;
    memcpy(t->soundName, d, Z1_SINGLE_NAME_LENGTH + 1);
    t->soundName[Z1_SINGLE_NAME_LENGTH] = '\0';
    d                                  += Z1_SINGLE_NAME_LENGTH + 1;
    t->haveBase                         = (*d++ != 0);
    memcpy(t->base, d, Z1_SINGLE_LENGTH);
    d                                  += Z1_SINGLE_LENGTH;
    memcpy(t->patchPath, d, 1024);
    t->patchPath[1023]                  = '\0';
    d                                  += 1024;
    t->patchIndex                       = (d[0] << 8) | d[1];
    t->preset                           = (d[2] << 8) | d[3];
    t->preset                           = ((t->preset >= 1) && (t->preset <= Z1_MAX_PRESETS)) ? t->preset : 0;
    d                                  += 4;

    if (len >= STATE_WITH_ARP) {
        memcpy(t->arpPatterns, d, sizeof(t->arpPatterns));
    } else {
        z1_arp_factory(t->arpPatterns);
    }
#ifdef SYNTHLIB_NO_EDITOR
    t->values[kZ1ParamArpStep]          = 0.0; // the step being edited is not saved, and the MPC restores over a playing copy
#endif
    arp_refresh(t, true);

    if (len < STATE_SAVED) {   // notes §32: a project from 1.1.1 or before, whose Scale list had sixteen places; it has eleven now
        t->values[kZ1PScaleType] = fmin(10.0, (double)lround(t->values[kZ1PScaleType] * 15.0)) / 10.0;
    }
}

static bool tails(const tZ1Plugin * t) {
    return t->values[kZ1ParamTails] >= 0.5;
}

static void fx_modulate(tZ1EffectSound * fx, const tZ1Voices * v, const tZ1Sound * sound);

// notes §18: the tail alone, into tailL and tailR
static void tail_voice(tZ1Plugin * t, uint32_t need) {
    memset(t->tailEngine, 0, (size_t)need * sizeof(float));
    z1_voices_render(t->tailVoices, &t->tailSound, t->tailEngine, need, t->tailGain);

    tZ1EffectSound fx = t->tailFxSound; // notes §18: the old sound's effects, moved by the old sound's modulators

    fx_modulate(&fx, t->tailVoices, &t->tailSound);
    z1_effect_process(t->tailFxState, &fx, t->tailEngine, t->tailL, t->tailR, need);
    pz_effects_clamp(&t->tailEffects, t->tailL, t->tailR, need, HOST_CEILING);
}

// notes §18: into the engine-rate output, until it has been quiet long enough to be let go
static void tail_render(tZ1Plugin * t, uint32_t need) {
    float peak = 0.0f;

    tail_voice(t, need);

    for (uint32_t k = 0; k < need; k++) {
        t->engineL[k] += t->tailL[k];
        t->engineR[k] += t->tailR[k];
        peak           = fmaxf(peak, fmaxf(fabsf(t->tailL[k]), fabsf(t->tailR[k])));
    }

    t->tailQuiet = (peak < TAIL_FLOOR) ? (t->tailQuiet + need) : 0u;
    t->tailOn    = (t->tailQuiet < (uint32_t)(TAIL_HOLD_SECONDS * Z1_ENGINE_HZ));
}

// notes §18: a tail another is about to replace - its next 5 ms, fading, kept to be played under the new sound
static void tail_drop(tZ1Plugin * t) {
    if (!t->tailOn) {
        return;
    }
    uint32_t left = t->dropCount - t->dropAt;

    memmove(t->dropL, t->dropL + t->dropAt, left * sizeof(float));   // one dropped less than 5 ms ago plays out too
    memmove(t->dropR, t->dropR + t->dropAt, left * sizeof(float));
    memset(t->dropL + left, 0, (TAIL_DROP_FRAMES - left) * sizeof(float));
    memset(t->dropR + left, 0, (TAIL_DROP_FRAMES - left) * sizeof(float));
    tail_voice(t, TAIL_DROP_FRAMES);

    for (uint32_t k = 0; k < TAIL_DROP_FRAMES; k++) {
        float g = 1.0f - ((float)(k + 1) / (float)TAIL_DROP_FRAMES);

        t->dropL[k] += g * t->tailL[k];
        t->dropR[k] += g * t->tailR[k];
    }

    t->dropAt    = 0u;
    t->dropCount = TAIL_DROP_FRAMES;
}

static void tail_drop_render(tZ1Plugin * t, uint32_t need) {
    for (uint32_t k = 0; (k < need) && (t->dropAt < t->dropCount); k++, t->dropAt++) {
        t->engineL[k] += t->dropL[t->dropAt];
        t->engineR[k] += t->dropR[t->dropAt];
    }
}

// notes §18: the sounding voices and their effects carry on with the sound they had, every note let go
static void tail_take(tZ1Plugin * t) {
    if (!t->haveLast) {
        return;
    }
    tail_drop(t);

    tZ1Voices * old   = t->voices; // notes §18: handed over, not copied - the voices are too big to copy in one audio block

    t->voices      = t->tailVoices;
    t->tailVoices  = old;
    z1_voices_all_off(t->voices);
    z1_voices_carry(t->voices, old);
    t->tailEffects = t->effects;
    t->tailSound   = t->lastSound;
    t->tailFx      = t->lastFx;
    t->tailGain    = t->lastGain;
    tZ1Effect * oldFx = t->fx;     // notes §18: moved, not copied - the new sound starts with empty effects

    t->fx          = t->tailFxState;
    t->tailFxState = oldFx;
    t->tailFxSound = t->lastFxSound;
    z1_effect_reset(t->fx);
    z1_voices_release_all(t->tailVoices, &t->tailSound);
    t->tailOn      = true;
    t->tailQuiet   = 0u;
}

// notes §12: voices at their own rate, converted to the host's
// notes §21: nothing sounding, no tail, and the output silent long enough for any echo to have died
static bool asleep(const tZ1Plugin * t) {
    for (size_t i = 0; i < (sizeof(t->voices->voice) / sizeof(t->voices->voice[0])); i++) {
        if (t->voices->voice[i].active) {
            return false;
        }
    }

    return !t->tailOn && (t->dropAt >= t->dropCount) && (t->outQuiet >= (uint32_t)(SLEEP_SECONDS * t->hostRate));
}

static tZ1EffectSound fx_sound(const tZ1Plugin * t, const tZ1Sound * sound);

static void render_host(tZ1Plugin * t, const tZ1Sound * sound, float * outL, float * outR, uint32_t frames, double gain) {
    tPzEffectsSound effects = z1_effects_sound(t->values, t->tempo);

    t->lastSound = *sound;   // notes §18: what a tail taken at the next change keeps
    t->lastFx    = effects;
    t->lastGain  = gain;
    t->haveLast  = true;

    while (frames > 0) {
        uint32_t       chunk = (frames < HOST_CHUNK) ? frames : HOST_CHUNK;

        if (asleep(t)) {                                                    // notes §21
            z1_voices_idle(t->voices, sound, 1000.0 * chunk / t->hostRate); // voices notes §58
            memset(outL, 0, chunk * sizeof(float));
            synthlib_tap_write(&t->tapVoices, outL, NULL, chunk);           // notes §21: the scope empties rather than holding its last trace
            synthlib_tap_write(&t->tapOutput, outL, NULL, chunk);

            if (outR != NULL) {
                memset(outR, 0, chunk * sizeof(float));
            }
            outL   += chunk;
            outR    = (outR != NULL) ? (outR + chunk) : NULL;
            frames -= chunk;
            continue;
        }
        uint32_t       need  = synthlib_resample_needed(&t->resampler, chunk);

        memset(t->engine, 0, (size_t)need * sizeof(float));
        z1_voices_render(t->voices, sound, t->engine, need, gain);

        // z1Params notes §35: the pedal as volume or expression follows its value within the block, so a step cannot zipper
        double         pedal = z1_pedal_level(t->values);

        for (uint32_t i = 0; i < need; i++) {
            t->pedalGain += (pedal - t->pedalGain) * PEDAL_SMOOTH;
            t->engine[i] *= (float)t->pedalGain;
        }

        synthlib_tap_write(&t->tapVoices, t->engine, NULL, need); // notes §20

        tZ1EffectSound fx    = fx_sound(t, sound);                // effect notes §18: the program's own effects, always

        t->lastFxSound = fx;                                      // notes §18: what a tail taken at the next change plays through
        z1_effect_process(t->fx, &fx, t->engine, t->engineL, t->engineR, need);

        pz_effects_clamp(&t->effects, t->engineL, t->engineR, need, HOST_CEILING);

        if (t->tailOn) {
            tail_render(t, need);
        }
        tail_drop_render(t, need);

        if (t->effects.clipped) {
            t->effects.clipped = false;

            if (!atomic_load(&t->fade.holding) && (t->fade.gain >= 1.0f)) {   // notes §15: what leaves the plug-in, not a block the swap fade holds down
                atomic_store(&t->clipped, true);
            }
        }
        synthlib_resample_process(&t->resampler, t->engineL, outL, chunk);
        float          discard[HOST_CHUNK];

        synthlib_resample_process(&t->resamplerR, t->engineR, (outR != NULL) ? outR : discard, chunk);

        // the resampler rounds the ceiling's corners a little past it
        float          headroom = synthlib_headroom_gain(synthlib_headroom_step(t->values[kZ1ParamHeadroom])); // the GLOBAL page's Headroom: 0 dB is the instrument's level

        for (uint32_t i = 0; i < chunk; i++) {
            outL[i] = headroom * fminf(HOST_CEILING, fmaxf(-HOST_CEILING, outL[i]));

            if (outR != NULL) {
                outR[i] = headroom * fminf(HOST_CEILING, fmaxf(-HOST_CEILING, outR[i]));
            }
        }

        synthlib_tap_write(&t->tapOutput, outL, outR, chunk);
        t->outQuiet = synthlib_count_quiet(t->outQuiet, TAIL_FLOOR, outL, outR, chunk);   // notes §21
        outL       += chunk;
        outR        = (outR != NULL) ? (outR + chunk) : NULL;
        frames     -= chunk;
    }
}

static uint32_t z1_latency_samples(void * inst) {
    return ((tZ1Plugin *)inst)->resampler.latency;
}

static void z1_prepare(void * inst, const tSynthLibSetup * setup) {
    tZ1Plugin * t = (tZ1Plugin *)inst;

    t->hostRate = setup->sampleRate;
    t->outQuiet = (uint32_t)(SLEEP_SECONDS * t->hostRate);   // notes §21: a plug-in that has played nothing starts asleep
    synthlib_resample_init(&t->resampler, Z1_ENGINE_HZ, t->hostRate);
    synthlib_resample_init(&t->resamplerR, Z1_ENGINE_HZ, t->hostRate);
    synthlib_tap_init(&t->tapOutput, t->hostRate);

    if (setup->offline) {
        atomic_store(&t->startPreset, false);   // an offline render plays what it is given
    }
    synthlib_hardware_notes_prepare(&t->hwNotes, setup);
    synthlib_through_prepare(&t->through, setup);
}

static void z1_set_active(void * inst, bool active) {
    (void)active;
    ((tZ1Plugin *)inst)->eventCount = 0;
    keys_reset((tZ1Plugin *)inst);
    z1_voices_all_off(((tZ1Plugin *)inst)->voices);
    synthlib_hardware_notes_stop(&((tZ1Plugin *)inst)->hwNotes);
}

// a host may stop without switching off, or ask for silence: no key stays down here or on the linked instrument
static void z1_let_go(void * inst) {
    z1_set_active(inst, false);
}

static void z1_set_processing(void * inst, bool running) {
    (void)running;
    z1_let_go(inst);
}

static void z1_set_param(void * inst, uint32_t id, double normalized);

static double plain(const tZ1Plugin * t, int id) {   // a parameter in its panel units
    return gZ1Params[id].plainMin + (t->values[id] * (gZ1Params[id].plainMax - gZ1Params[id].plainMin));
}

static int chosen(const tZ1Plugin * t, int id) {
    return (int)lround(plain(t, id));
}

// effect notes §18: the effects' settings that move, from the voices that move them
static void fx_modulate(tZ1EffectSound * fx, const tZ1Voices * v, const tZ1Sound * sound) {
    for (int k = 0; k < Z1_EFFECT_SLOTS; k++) {
        for (int i = 0; i < Z1_EFFECT_SETTINGS; i++) {
            fx->source[k][i] = (fx->route[k][i] != 0) ? z1_voices_mod_source(v, sound, fx->route[k][i]) : 0.0;
        }
    }

    double send = fx->sendSetting + (fx->sendIntensity * z1_voices_mod_source(v, sound, fx->sendRoute));

    fx->send   = fmin(100.0, fmax(0.0, send));
    fx->panMod = fx->panIntensity * z1_voices_mod_source(v, sound, fx->panRoute);
}

// effect notes §18: the program's effects, from its own parameters; the GLOBAL page's Effects Bypass turns the three off
static tZ1EffectSound fx_sound(const tZ1Plugin * t, const tZ1Sound * sound) {
    static const uint32_t kTypes[Z1_EFFECT_SLOTS] = {kZ1ParamFx1Type, kZ1ParamFx2Type, kZ1ParamMasterFxType};
    bool                  on                      = t->values[kZ1ParamEffectsBypass] < 0.5;
    tZ1EffectSound        fx                      = (tZ1EffectSound){
        .eqHighFreq    = plain(t, kZ1PZEQHighFreq),   // fx notes §6: the program's EQ bytes
        .eqHighGain    = plain(t, kZ1PZEQHighGain),
        .eqLowFreq     = plain(t, kZ1PZEQLowFreq),
        .eqLowGain     = plain(t, kZ1PZEQLowGain),
        .pan           = plain(t, kZ1POutputPanpot),
        .panRoute      = chosen(t, kZ1POutputPanpotModSource),
        .panIntensity  = plain(t, kZ1POutputPanpotModIntensity) / 99.0,
        .sendSetting   = plain(t, kZ1ParamFxSend),
        .sendRoute     = z1_engine_source(chosen(t, kZ1ParamFxSendModSource)),
        .sendIntensity = plain(t, kZ1ParamFxSendModIntensity) * (100.0 / 99.0),
        .tempo         = t->tempo,
    };

    for (int k = 0; k < Z1_EFFECT_SLOTS; k++) {
        fx.type[k] = chosen(t, kTypes[k]);
        fx.on[k]   = on && z1_effect_on(t->values, k);   // z1Params notes §35: the switches and CC#92/94/95
    }

    double                pedalPan;

    if (z1_pedal_pan(t->values, &pedalPan)) {
        fx.pan = pedalPan;   // z1Params notes §35: the pedal as panpot
    }

    for (uint32_t i = 0; i < gZ1BlockFieldCount; i++) {
        const tZ1BlockField *  b = &gZ1BlockFields[i];
        int                    k = b->slot - 3;

        if ((k < 0) || (k >= Z1_EFFECT_SLOTS) || (b->model != fx.type[k]) || (b->index >= Z1_EFFECT_SETTINGS)) {
            continue;
        }
        const tSynthLibParam * p = &gZ1Params[b->paramId];

        fx.setting[k][b->index] = z1_block_plain(t->values, b->paramId);

        if ((p->flags & SYNTHLIB_PARAM_LIST) && (p->stepCount >= 45)) {   // effect notes §3: a Mod Source, from the same list as the voices'
            fx.route[k][b->index] = z1_engine_source((int)fx.setting[k][b->index]);
        }
    }

    fx_modulate(&fx, t->voices, sound);
    return fx;
}

// modulators notes §11: MIDI Sync - Time times Base, at the host's tempo
static double lfo_sync_hz(const tZ1Plugin * t, uint32_t on, uint32_t base, uint32_t times) {
    static const double kBeats[8] = {0.25, 1.0 / 3.0, 0.5, 2.0 / 3.0, 1.0, 4.0 / 3.0, 2.0, 4.0};

    return chosen(t, on) ? (t->tempo / 60.0) / (kBeats[chosen(t, base) & 7] * (chosen(t, times) + 1)) : 0.0;
}

// modulators notes: EG n and LFO n; voices notes §22: OSC n's pitch modulation
#define ROUTE(t, src_, int_)    {chosen(t, src_), plain(t, int_)}   // modulators notes §9

#define EG_MODS(t, n)                                                                                               \
      .levelMod   = ROUTE(t, kZ1PZ ## n ## LevelModSource, kZ1PZ ## n ## LevelModIntensity),                        \
   .timeMod       = ROUTE(t, kZ1PZ ## n ## TimeModSource, kZ1PZ ## n ## TimeModIntensity),                          \
   .nodeSource    = chosen(t, kZ1PZ ## n ## NodeTimeModSource),                                                     \
   .nodeIntensity = {plain(t, kZ1PZ ## n ## AttackTimeModIntensity), plain(t, kZ1PZ ## n ## DecayTimeModIntensity), \
                     plain(t, kZ1PZ ## n ## SlopeTimeModIntensity),  plain(t, kZ1PZ ## n ## ReleaseTimeModIntensity)}

#define EG_SOUND(t, n)     {                                                                                                        \
       .start         = plain(t, kZ1PEG ## n ## StartLevel) / 99.0, .attackLevel = plain(t, kZ1PEG ## n ## AttackLevel) / 99.0,     \
       .breakPoint    = plain(t, kZ1PEG ## n ## BreakPoint) / 99.0, .sustain = plain(t, kZ1PEG ## n ## SustainLevel) / 99.0,        \
       .releaseLevel  = plain(t, kZ1PEG ## n ## ReleaseLevel) / 99.0,                                                               \
       .attack        = (uint32_t)chosen(t, kZ1PEG ## n ## AttackTime), .decay = (uint32_t)chosen(t, kZ1PEG ## n ## DecayTime),     \
       .slope         = (uint32_t)chosen(t, kZ1PEG ## n ## SlopeTime), .release = (uint32_t)chosen(t, kZ1PEG ## n ## ReleaseTime),  \
       .velocityLevel = plain(t, kZ1PEG ## n ## VelocityControlLevel),                                                              \
       .velocityTime  = {plain(t, kZ1PEG ## n ## VelocityControlAttackTime), plain(t, kZ1PEG ## n ## VelocityControlDecayTime),     \
                         plain(t,  kZ1PEG ## n ## VelocityControlSlopeTime),  plain(t, kZ1PEG ## n ## VelocityControlReleaseTime)}, \
       .keyTime       = {plain(t, kZ1PEG ## n ## TimeKBDTRKAttackTime), plain(t, kZ1PEG ## n ## TimeKBDTRKDecayTime),               \
                         plain(t,       kZ1PEG ## n ## TimeKBDTRKSlopeTime),  plain(t, kZ1PEG ## n ## TimeKBDTRKReleaseTime)},      \
       EG_MODS(t, EG ## n),                                                                                                         \
}
#define LFO_SOUND(t, n)    {                                                                                                                \
       .wave       = (uint32_t)chosen(t, kZ1PLFO ## n ## WaveForm), .keySync = (uint32_t)chosen(t, kZ1PLFO ## n ## KeySyncSW),              \
       .mode       = (uint32_t)chosen(t, kZ1PLFO ## n ## Mode), .frequency = (uint32_t)chosen(t, kZ1PLFO ## n ## Frequency),                \
       .offset     = plain(t, kZ1PLFO ## n ## Offset) / 99.0, .delay = (uint32_t)chosen(t, kZ1PLFO ## n ## Delay),                          \
       .fade       = chosen(t, kZ1PLFO ## n ## FadeIn),                                                                                     \
       .ampSource  = chosen(t, kZ1PLFO ## n ## AmplitudeModSource), .ampIntensity = plain(t, kZ1PLFO ## n ## AmplitudeModIntensity),        \
       .keyTrack   = (int32_t)lround(plain(t, kZ1PLFO ## n ## FrequencyKBDTRK)), .freqCc1 = plain(t, kZ1PLFO ## n ## FrequencyCCn1Control), \
       .freqSource = chosen(t, kZ1PLFO ## n ## FrequencyModSource), .freqIntensity = plain(t, kZ1PLFO ## n ## FrequencyModIntensity),       \
       .freqMod2   = ROUTE(t, kZ1PZLFO ## n ## FrequencyMod2Source, kZ1PZLFO ## n ## FrequencyMod2Intensity),                               \
       .syncHz     = lfo_sync_hz(t, kZ1PZLFO ## n ## MIDISync, kZ1PZLFO ## n ## MIDISyncBase, kZ1PZLFO ## n ## MIDISyncTime),               \
}
#define PITCH_MOD(t, n)    {                                                                                                        \
       .lfo     = (uint32_t)chosen(t, kZ1POSC ## n ## PitchModLFO), .lfoIntensity = plain(t, kZ1POSC ## n ## PitchModLFOIntensity), \
       .lfoCc1  = plain(t, kZ1POSC ## n ## PitchModLFOIntCCn1Control), .lfoAt = plain(t, kZ1POSC ## n ## PitchModLFOIntATControl),  \
       .source  = (uint32_t)chosen(t, kZ1POSC ## n ## PitchModSrource), .intensity = plain(t, kZ1POSC ## n ## PitchModIntensity),   \
       .control = ROUTE(t, kZ1PZOSC ## n ## PitchMod1Controller, kZ1PZOSC ## n ## PitchMod1ControllerIntensity),                    \
       .mod2    = ROUTE(t, kZ1PZOSC ## n ## PitchMod2Source, kZ1PZOSC ## n ## PitchMod2Intensity),                                  \
}

// vpmOsc notes §4: the VPM's controls for OSC n; a selector becomes its mod source number
#define VPM_SOUND(t, n)    {                                                                    \
       .carrierWave         = chosen(t, kZ1POsc ## n ## VPMOSCCarrierWave),                     \
       .carrierLevel        = plain(t, kZ1POsc ## n ## VPMOSCCarrierLevel),                     \
       .carrierEg           = chosen(t, kZ1POsc ## n ## VPMOSCCarrierLevelModEG) + 1,           \
       .carrierEgAmount     = plain(t, kZ1POsc ## n ## VPMOSCCarrierLevelModEGIntensity),       \
       .carrierSource       = chosen(t, kZ1POsc ## n ## VPMOSCCarrierLevelModSource),           \
       .carrierAmount       = plain(t, kZ1POsc ## n ## VPMOSCCarrierLevelModIntensity),         \
       .tableShape          = plain(t, kZ1POsc ## n ## VPMOSCCarrierTableShape),                \
       .shapeType           = chosen(t, kZ1POsc ## n ## VPMOSCCarrierShapeType),                \
       .shapeLfo            = chosen(t, kZ1POsc ## n ## VPMOSCCarrierTableShapeModLFO) + 7,     \
       .shapeLfoAmount      = plain(t, kZ1POsc ## n ## VPMOSCCarrierTableShapeModLFOIntensity), \
       .shapeSource         = chosen(t, kZ1POsc ## n ## VPMOSCCarrierTableShapeModSource),      \
       .shapeAmount         = plain(t, kZ1POsc ## n ## VPMOSCCarrierTableShapeModIntensity),    \
       .feedback            = plain(t, kZ1POsc ## n ## VPMOSCCarrierFeedbackGain),              \
       .semitone            = plain(t, kZ1POsc ## n ## VPMOSCModulatorFrequencySemiTone),       \
       .fine                = plain(t, kZ1POsc ## n ## VPMOSCModulatorFrequencyFineTune),       \
       .keyTrack            = plain(t, kZ1POsc ## n ## VPMOSCModulatorPitchKeyboardTrack),      \
       .pitchSource         = chosen(t, kZ1POsc ## n ## VPMOSCModulatorPitchModSource),         \
       .pitchAmount         = plain(t, kZ1POsc ## n ## VPMOSCModulatorPitchModIntensity),       \
       .modulatorWave       = chosen(t, kZ1POsc ## n ## VPMOSCModulatorWave),                   \
       .modulatorLevel      = plain(t, kZ1POsc ## n ## VPMOSCModulatorLevel),                   \
       .modulatorEg         = chosen(t, kZ1POsc ## n ## VPMOSCModulatorLevelModEG) + 1,         \
       .modulatorEgAmount   = plain(t, kZ1POsc ## n ## VPMOSCModulatorLevelModEGInt),           \
       .modulatorEgKeyTrack = plain(t, kZ1POsc ## n ## VPMOSCModulatorLevelModEGIntKTrk),       \
       .modulatorSource     = chosen(t, kZ1POsc ## n ## VPMOSCModulatorLevelModSource),         \
       .modulatorAmount     = plain(t, kZ1POsc ## n ## VPMOSCModulatorLevelModIntensity),       \
       .carrierSource2      = chosen(t, kZ1POsc ## n ## VPMOSCCarrierLevelMod2Source),          \
       .carrierAmount2      = plain(t, kZ1POsc ## n ## VPMOSCCarrierLevelMod2Intensity),        \
       .shapeSource2        = chosen(t, kZ1POsc ## n ## VPMOSCCarrierTableShapeMod2Source),     \
       .shapeAmount2        = plain(t, kZ1POsc ## n ## VPMOSCCarrierTableShapeMod2Intensity),   \
       .pitchSource2        = chosen(t, kZ1POsc ## n ## VPMOSCModulatorPitchMod2Source),        \
       .pitchAmount2        = plain(t, kZ1POsc ## n ## VPMOSCModulatorPitchMod2Intensity),      \
       .modulatorSource2    = chosen(t, kZ1POsc ## n ## VPMOSCModulatorLevelMod2Source),        \
       .modulatorAmount2    = plain(t, kZ1POsc ## n ## VPMOSCModulatorLevelMod2Intensity),      \
}

// z1Params notes §23: a slot's block setting by its place among the type's settings
static double block_setting(const tZ1Plugin * t, int slot, tZ1Model model, int index) {
    for (uint32_t i = 0; i < gZ1BlockFieldCount; i++) {
        const tZ1BlockField * b = &gZ1BlockFields[i];

        if ((b->slot == slot) && (b->model == model) && (b->index == index)) {
            return z1_block_plain(t->values, b->paramId);
        }
    }

    return 0.0;
}

// modOsc notes §4, z1Params notes §24: Ring, Cross or Sync in a slot, its Z1 settings in the MOD oscillator's terms
static tZ1ModOscSound mod_sound(const tZ1Plugin * t, int slot) {
    static const int kInput[5]   = {0, 3, 2, 1, 1};   // OSC (the other), Sub, Noise, Filter 1, Filter 2 (both as the filtered F.B.)
    static const int kCarrier[4] = {1, 2, 3, 0};      // Saw, Square, Triangle, Sine
    static const int kSlave[4]   = {0, 2, 1, 3};      // Saw, Square, Triangle, Sine
    tZ1Model         model       = z1_slot_model(t->values, slot);
    tZ1ModOscSound   s           = {0};
    int              in          = (int)block_setting(t, slot, model, 0);

    s.input         = kInput[(in >= 0) && (in < 5) ? in : 0];

    if (model == kZ1ModelSync) {
        int wave = (int)block_setting(t, slot, model, 1);

        s.type      = 2;
        s.slaveWave = kSlave[(wave >= 0) && (wave < 4) ? wave : 0];
        s.syncShape = block_setting(t, slot, model, 2);   // z1ModOsc notes §8: Wave Edge
        return s;
    }
    int              carrier     = (int)block_setting(t, slot, model, 1);

    s.type          = (model == kZ1ModelCross) ? 1 : 0;
    s.ringCarrier   = s.crossCarrier = kCarrier[(carrier >= 0) && (carrier < 4) ? carrier : 0];
    s.depth         = block_setting(t, slot, model, 2);
    s.depthEg       = z1_engine_source((int)block_setting(t, slot, model, 3));
    s.depthEgAmount = block_setting(t, slot, model, 4);
    s.depthSource   = z1_engine_source((int)block_setting(t, slot, model, 5));
    s.depthAmount   = block_setting(t, slot, model, 6);

    if (model == kZ1ModelMod) {   // z1ModOsc notes §7
        s.ringType = (int)block_setting(t, slot, model, 7);
        s.sawEdge  = block_setting(t, slot, model, 8);
    } else {   // z1ModOsc notes §8: Cross
        s.sawEdge = block_setting(t, slot, model, 7);
    }
    return s;
}

// z1ResonOsc notes §1: a slot's Resonance settings, from its block (z1Params notes §23)
// combOsc notes §11, z1Params notes §26: the Comb in a slot, from its Z1 settings
static tZ1CombOscSound comb_sound(const tZ1Plugin * t, int slot) {
    tZ1CombOscSound s = {0};

    s.input             = (int)block_setting(t, slot, kZ1ModelComb, 0);
    s.waveLevel         = block_setting(t, slot, kZ1ModelComb, 1);
    s.noiseLevel        = block_setting(t, slot, kZ1ModelComb, 2);
    s.width             = block_setting(t, slot, kZ1ModelComb, 3);
    s.levelSource       = z1_engine_source((int)block_setting(t, slot, kZ1ModelComb, 4));
    s.levelAmount       = block_setting(t, slot, kZ1ModelComb, 5);
    s.feedback          = block_setting(t, slot, kZ1ModelComb, 6);
    s.feedbackSource[0] = z1_engine_source((int)block_setting(t, slot, kZ1ModelComb, 7));
    s.feedbackAmount[0] = block_setting(t, slot, kZ1ModelComb, 8);
    s.feedbackSource[1] = z1_engine_source((int)block_setting(t, slot, kZ1ModelComb, 9));
    s.feedbackAmount[1] = block_setting(t, slot, kZ1ModelComb, 10);
    s.highDamp          = block_setting(t, slot, kZ1ModelComb, 11);
    s.highDampSource    = z1_engine_source((int)block_setting(t, slot, kZ1ModelComb, 12));
    s.highDampAmount    = block_setting(t, slot, kZ1ModelComb, 13);
    return s;
}

static tZ1ResonOscSound reson_sound(const tZ1Plugin * t, int slot) {
    tZ1ResonOscSound s = {0};

    s.input           = (int)block_setting(t, slot, kZ1ModelReson, 0);
    s.inputLevel      = block_setting(t, slot, kZ1ModelReson, 1);
    s.inputSource[0]  = z1_engine_source((int)block_setting(t, slot, kZ1ModelReson, 2));
    s.inputAmount[0]  = block_setting(t, slot, kZ1ModelReson, 3);
    s.inputSource[1]  = z1_engine_source((int)block_setting(t, slot, kZ1ModelReson, 4));
    s.inputAmount[1]  = block_setting(t, slot, kZ1ModelReson, 5);

    for (int b = 0; b < Z1_RESON_BANDS; b++) {
        tZ1ResonBand * d = &s.band[b];
        int            i = 6 + (6 * b);

        d->resonance       = block_setting(t, slot, kZ1ModelReson, i);
        d->harmonics       = block_setting(t, slot, kZ1ModelReson, i + 1);
        d->harmonicsSource = z1_engine_source((int)block_setting(t, slot, kZ1ModelReson, i + 2));
        d->harmonicsAmount = block_setting(t, slot, kZ1ModelReson, i + 3);
        d->fine            = block_setting(t, slot, kZ1ModelReson, i + 4);
        d->level           = block_setting(t, slot, kZ1ModelReson, i + 5);
    }

    s.resonanceSource = z1_engine_source((int)block_setting(t, slot, kZ1ModelReson, 30));
    s.resonanceAmount = block_setting(t, slot, kZ1ModelReson, 31);
    return s;
}

// z1EPianoOsc notes §1: a slot's E.Piano settings, from its block (z1Params notes §23)
static tZ1EPianoOscSound epiano_sound(const tZ1Plugin * t, int slot) {
    return (tZ1EPianoOscSound){
        .force         = block_setting(t, slot, kZ1ModelEPiano, 0), .velocityCurve = (int)block_setting(t, slot, kZ1ModelEPiano, 1),
        .width         = block_setting(t, slot, kZ1ModelEPiano, 2), .click = block_setting(t, slot, kZ1ModelEPiano, 3),
        .decay         = block_setting(t, slot, kZ1ModelEPiano, 4), .release = block_setting(t, slot, kZ1ModelEPiano, 5),
        .overtoneLevel = block_setting(t, slot, kZ1ModelEPiano, 6), .overtoneFreq = block_setting(t, slot, kZ1ModelEPiano, 7),
        .overtoneDecay = block_setting(t, slot, kZ1ModelEPiano, 8), .pickup = block_setting(t, slot, kZ1ModelEPiano, 9),
        .pickupSource  = z1_engine_source((int)block_setting(t, slot, kZ1ModelEPiano, 10)), .pickupAmount = block_setting(t, slot, kZ1ModelEPiano, 11),
        .lowFreq       = block_setting(t, slot, kZ1ModelEPiano, 12), .lowGain = block_setting(t, slot, kZ1ModelEPiano, 13),
    };
}

// z1OrganOsc notes §1: a slot's Organ settings, from its block (z1Params notes §23)
static tZ1OrganOscSound organ_sound(const tZ1Plugin * t, int slot) {
    tZ1OrganOscSound s = {0};

    for (int b = 0; b < Z1_ORGAN_BARS; b++) {
        tZ1OrganBar * d = &s.bar[b];
        int           i = 7 * b;

        d->wave        = (int)block_setting(t, slot, kZ1ModelOrgan, i);
        d->harmonics   = block_setting(t, slot, kZ1ModelOrgan, i + 1);
        d->fine        = block_setting(t, slot, kZ1ModelOrgan, i + 2);
        d->level       = block_setting(t, slot, kZ1ModelOrgan, i + 3);
        d->levelSource = z1_engine_source((int)block_setting(t, slot, kZ1ModelOrgan, i + 4));
        d->levelAmount = block_setting(t, slot, kZ1ModelOrgan, i + 5);
        d->percussion  = block_setting(t, slot, kZ1ModelOrgan, i + 6);
    }

    s.multi            = block_setting(t, slot, kZ1ModelOrgan, 21) >= 0.5;
    s.decay            = block_setting(t, slot, kZ1ModelOrgan, 22);
    s.percussionSource = z1_engine_source((int)block_setting(t, slot, kZ1ModelOrgan, 23));
    s.percussionAmount = block_setting(t, slot, kZ1ModelOrgan, 24);
    return s;
}

// z1BowedOsc notes §2: the Bowed String's settings, from OSC 1's block (z1Params notes §23); an EG list starts at EG1
static tZ1BowedOscSound bowed_sound(const tZ1Plugin * t) {
#define BOW(i)           block_setting(t, 1, kZ1ModelBowed, (i))
#define BOW_SOURCE(i)    z1_engine_source((int)BOW(i))
    return (tZ1BowedOscSound){
        .speedEg        = z1_engine_source((int)BOW(0) + 1), .speedEgAmount = BOW(1),
        .speedSource    = {BOW_SOURCE(2), BOW_SOURCE(4)}, .speedAmount = {BOW(3), BOW(5)},
        .differential   = BOW(6) >= 0.5,
        .pressureEg     = z1_engine_source((int)BOW(7) + 1), .pressureEgAmount = BOW(8),
        .pressureSource = BOW_SOURCE(9), .pressureAmount = BOW(10),
        .rosin          = BOW(11),
        .position       = BOW(12), .positionSource = BOW_SOURCE(13), .positionAmount = BOW(14),
        .damping        = BOW(15), .dampingKey = (int)BOW(16), .dampingLow = BOW(17), .dampingHigh = BOW(18),
        .dampingSource  = BOW_SOURCE(19), .dampingAmount = BOW(20),
        .dispersion     = BOW(21), .dispersionSource = BOW_SOURCE(22), .dispersionAmount = BOW(23),
        .reflection     = BOW(24), .reflectionSource = BOW_SOURCE(25), .reflectionAmount = BOW(26),
        .peqFreq        = BOW(27), .peqQ = BOW(28), .peqGain = BOW(29),     // z1BowedOsc notes §10: the model's own band
    };

#undef BOW_SOURCE
#undef BOW
}

static bool is_mod(tZ1Model m) {
    return (m == kZ1ModelMod) || (m == kZ1ModelCross) || (m == kZ1ModelSync);
}

// reedOsc notes §3: the Reed's controls
static tZ1ReedOscSound reed_sound(const tZ1Plugin * t) {
    return (tZ1ReedOscSound){
        .instrumentType      = (int)lround(plain(t, kZ1POsc1ReedOSCInstrumentType)),
        .pressureEg          = z1_engine_source(chosen(t, kZ1POsc1ReedOSCPressureEG)),   // patch notes §11: 5 is the Amp EG
        .pressureEgAmount    = plain(t, kZ1POsc1ReedOSCPressureEGIntensity),
        .pressureEgModSource = chosen(t, kZ1POsc1ReedOSCPressureEGIntModSource),
        .pressureEgModAmount = plain(t, kZ1POsc1ReedOSCPressureEGIntModIntensity),
        .pressureLfo         = (int)lround(plain(t, kZ1POsc1ReedOSCPressureLFO)),
        .pressureLfoAmount   = plain(t, kZ1POsc1ReedOSCPressureLFOIntensity),
        .pressureSource      = chosen(t, kZ1POsc1ReedOSCPressureModSource),
        .pressureAmount      = plain(t, kZ1POsc1ReedOSCPressureModIntensity),
        .pressureSource2     = chosen(t, kZ1POsc1ReedOSCPressureMod2Source),
        .pressureAmount2     = plain(t, kZ1POsc1ReedOSCPressureMod2Intensity),
        .reedSource          = chosen(t, kZ1POsc1ReedOSCReedModSource),
        .reedAmount          = plain(t, kZ1POsc1ReedOSCReedModIntensity),
        .noiseLevel          = plain(t, kZ1POsc1ReedOSCNoiseLevel),
    };
}

// z1Voices notes §60, z1Params notes §29: the Reed's or Brass's own stages after the model
static tZ1ModelStage stage_sound(const tZ1Plugin * t, tZ1Model model) {
    tZ1ModelStage s = {0};

    if (model == kZ1ModelReed) {
        s.hpfFc          = block_setting(t, 1, model, 28);
        s.hpfRes         = block_setting(t, 1, model, 29);
        s.peqFreq        = block_setting(t, 1, model, 30);
        s.peqQ           = block_setting(t, 1, model, 31);
        s.peqGain        = block_setting(t, 1, model, 32);
        s.offset         = block_setting(t, 1, model, 34);
        s.shape          = block_setting(t, 1, model, 35);
        s.shapeSource    = z1_engine_source((int)block_setting(t, 1, model, 36));
        s.shapeIntensity = block_setting(t, 1, model, 37);
        s.table          = (int)block_setting(t, 1, model, 40);
    } else if (model == kZ1ModelPluck) {
        s.pickup        = block_setting(t, 1, model, 24) != 0.0;
        s.pickPos       = block_setting(t, 1, model, 25);
        s.pickSource    = z1_engine_source((int)block_setting(t, 1, model, 26));
        s.pickIntensity = block_setting(t, 1, model, 27);
        s.lowFreq       = block_setting(t, 1, model, 28);
        s.lowGain       = block_setting(t, 1, model, 29);
        s.boost         = block_setting(t, 1, model, 30);
    } else if (model == kZ1ModelBrass) {
        s.peqFreq  = block_setting(t, 1, model, 28);
        s.peqQ     = block_setting(t, 1, model, 29);
        s.peqGain  = block_setting(t, 1, model, 30);
        s.strength = block_setting(t, 1, model, 31);
    }
    return s;
}

// brassOsc notes §4: the Brass's controls
static tZ1BrassOscSound brass_sound(const tZ1Plugin * t) {
    return (tZ1BrassOscSound){
        .instrumentType      = (int)lround(plain(t, kZ1POsc1BrassOSCInstrumentType)),
        .pressureEg          = z1_engine_source(chosen(t, kZ1POsc1BrassOSCPressureEG)),   // patch notes §11: 5 is the Amp EG
        .pressureEgAmount    = plain(t, kZ1POsc1BrassOSCPressureEGIntensity),
        .pressureEgModSource = chosen(t, kZ1POsc1BrassOSCPressureEGIntModSource),
        .pressureEgModAmount = plain(t, kZ1POsc1BrassOSCPressureEGIntModIntensity),
        .pressureLfo         = (int)lround(plain(t, kZ1POsc1BrassOSCPressureLFO)),
        .pressureLfoAmount   = plain(t, kZ1POsc1BrassOSCPressureLFOIntensity),
        .pressureSource      = chosen(t, kZ1POsc1BrassOSCPressureModSource),
        .pressureAmount      = plain(t, kZ1POsc1BrassOSCPressureModIntensity),
        .pressureSource2     = chosen(t, kZ1POsc1BrassOSCPressureMod2Source),
        .pressureAmount2     = plain(t, kZ1POsc1BrassOSCPressureMod2Intensity),
        .lip                 = plain(t, kZ1POsc1BrassOSCLipCharactor),
        .lipSource           = chosen(t, kZ1POsc1BrassOSCLipCharactorModSource),
        .lipAmount           = plain(t, kZ1POsc1BrassOSCLipCharactorModIntensity),
        .bellType            = chosen(t, kZ1POsc1BrassOSCBellType),
        .bellTone            = plain(t, kZ1POsc1BrassOSCBellTone),
        .bellResonance       = plain(t, kZ1POsc1BrassOSCBellResonance),
        .noiseLevel          = plain(t, kZ1POsc1BrassOSCNoiseLevel),
    };
}

// pluckOsc notes §2: the Pluck's controls
static tZ1PluckOscSound pluck_sound(const tZ1Plugin * t) {
    return (tZ1PluckOscSound){
        .attackLevel         = plain(t, kZ1POsc1PluckOSCAttackLevel), .attackLevelVelocity = plain(t, kZ1POsc1PluckOSCAttackLevelVelocityControl),
        .noiseLevel          = plain(t, kZ1POsc1PluckOSCAttackNoiseLevel), .noiseLevelVelocity = plain(t, kZ1POsc1PluckOSCAttackNoiseLevelVelControl),
        .noiseFilterType     = chosen(t, kZ1POsc1PluckOSCAttackNoiseFilterType),
        .noiseFc             = plain(t, kZ1POsc1PluckOSCAttackNoiseFilterFc), .noiseFcVelocity = plain(t, kZ1POsc1PluckOSCAttackNoiseFilterFcVelCtl),
        .noiseResonance      = plain(t, kZ1POsc1PluckOSCAttackNoiseFilterResonance),
        .curveUp             = plain(t, kZ1POsc1PluckOSCAttackCurveUp), .curveUpVelocity = plain(t, kZ1POsc1PluckOSCAttackCurveUpVelocityCtl),
        .curveDown           = plain(t, kZ1POsc1PluckOSCAttackCurveDown), .curveDownVelocity = plain(t, kZ1POsc1PluckOSCAttackCurveDownVelocityCtl),
        .edge                = 99.0, // pluckOsc notes §13: the Z1 has no Attack Edge
        .position            = plain(t, kZ1POsc1PluckOSCStringPosition), .positionVelocity = plain(t, kZ1POsc1PluckOSCStringPositionVelocityCtl),
        .positionSource      = chosen(t, kZ1POsc1PluckOSCStringPositionModSource),
        .positionAmount      = plain(t, kZ1POsc1PluckOSCStringPositionModIntensity),
        .loss                = plain(t, kZ1POsc1PluckOSCStringLoss), .lossTrack = plain(t, kZ1POsc1PluckOSCStringLossKeyboardTrack),
        .lossSource          = chosen(t, kZ1POsc1PluckOSCStringLossModSource),
        .lossAmount          = plain(t, kZ1POsc1PluckOSCStringLossModIntensity),
        .inharmonicity       = plain(t, kZ1POsc1PluckOSCInharmonicityAmount), .inharmonicityTrack = plain(t, kZ1POsc1PluckOSCInharmonicityKeyboardTrack),
        .inharmonicitySource = z1_engine_source((int)block_setting(t, 1, kZ1ModelPluck, 12)), // pluckOsc notes §18
        .inharmonicityAmount = block_setting(t, 1, kZ1ModelPluck, 13),
        .pickup              = block_setting(t, 1, kZ1ModelPluck, 24) != 0.0,                   // pluckOsc notes §5b
        .harmonicsPosition   = block_setting(t, 1, kZ1ModelPluck, 21),                        // pluckOsc notes §15
        .harmonicsSource     = z1_engine_source((int)block_setting(t, 1, kZ1ModelPluck, 22)),
        .harmonicsAmount     = block_setting(t, 1, kZ1ModelPluck, 23),
        .decay               = plain(t, kZ1POsc1PluckOSCDecay), .decayTrack = plain(t, kZ1POsc1PluckOSCDecayKeyboardTrack),
        .release             = plain(t, kZ1POsc1PluckOSCRelease), .releaseTrack = plain(t, kZ1POsc1PluckOSCReleaseKeyboardTrack),
    };
}

// voices notes §29: OSC n's wave shaper
#define SHAPER_SOUND(t, n)                 {                                         \
       .inputGain        = plain(t, kZ1POSC ## n ## WaveShapeInputGain),             \
       .offset           = plain(t, kZ1POSC ## n ## WaveShapeInputOffset),           \
       .feedback         = plain(t, kZ1POSC ## n ## WaveShapeFeedbackLevel),         \
       .crossLoop        = plain(t, kZ1POSC ## n ## WaveShapeCrossLoopLevel),        \
       .shape            = plain(t, kZ1POSC ## n ## WaveShape),                      \
       .outputGain       = plain(t, kZ1POSC ## n ## WaveShapeOutputGain),            \
       .thruGain         = plain(t, kZ1POSC ## n ## WaveShapeThruGain),              \
       .gainIntensity    = plain(t, kZ1POSC ## n ## WaveShapeInputGainModIntensity), \
       .shapeIntensity   = plain(t, kZ1POSC ## n ## WaveShapeModIntensity),          \
       .gainSource       = chosen(t, kZ1POSC ## n ## WaveShapeInputGainModSource),   \
       .shapeSource      = chosen(t, kZ1POSC ## n ## WaveShapeModSource),            \
       .balanceIntensity = plain(t, kZ1POSC ## n ## WaveShapeBalanceModIntensity),   \
       .balanceSource    = chosen(t, kZ1POSC ## n ## WaveShapeBalanceModSource),     \
       .table            = chosen(t, kZ1POSC ## n ## WaveShapeTableSelect),          \
}

#define MIX_LEVEL(t, level_, name, out)    {                                           \
       .level     = (level_),                                                          \
       .intensity = plain(t, kZ1P ## name ## MixerOutput ## out ## LevelModIntensity), \
       .source    = chosen(t, kZ1P ## name ## MixerOutput ## out ## LevelModSource),   \
}

// voices notes §50
#define FILTER_BAND(t, n)                  {                                                                                                           \
       .trim           = plain(t, kZ1PZFilter ## n ## BInputTrim), .cutoff = plain(t, kZ1PZFilter ## n ## BCutoff),                                    \
       .resonance      = plain(t, kZ1PZFilter ## n ## BResonance), .resIntensity = plain(t, kZ1PZFilter ## n ## BResonanceModIntensity),               \
       .lowKey         = (uint32_t)chosen(t, kZ1PZFilter ## n ## BKBDTRKLowKey), .highKey = (uint32_t)chosen(t, kZ1PZFilter ## n ## BKBDTRKHighKey),   \
       .lowerIntensity = plain(t, kZ1PZFilter ## n ## BKBDTRKLowerIntensity), .higherIntensity = plain(t, kZ1PZFilter ## n ## BKBDTRKHigherIntensity), \
       .egIntensity    = plain(t, kZ1PZFilter ## n ## BCutoffModEGIntensity), .intensity = plain(t, kZ1PZFilter ## n ## BCutoffMod1Intensity),         \
       .intensity2     = plain(t, kZ1PZFilter ## n ## BCutoffMod2Intensity),                                                                           \
}

static const uint32_t kUnisonVoices[4] = {1, 2, 3, 6};   // voices notes §54

static tZ1Sound build_sound(const tZ1Plugin * t) {
    tZ1Model m1    = z1_slot_model(t->values, 1);
    tZ1Model m2    = z1_slot_model(t->values, 2);
    bool     brass = m1 == kZ1ModelBrass;
    bool     reed  = m1 == kZ1ModelReed;
    tZ1Sound sound = (tZ1Sound){
        .std               = {
            .pulse      = t->values[kZ1ParamStdWave] >= 0.5,
            .edge       = t->values[kZ1ParamStdEdge] * 99.0,
            .waveLevel  = t->values[kZ1ParamStdWaveLevel] * 99.0,
            .rampLevel  = t->values[kZ1ParamStdRampLevel] * 99.0,
            .sineLevel  = plain(t,                                        kZ1ParamStdSineLevel),
            .phaseShift = plain(t,                                        kZ1ParamStdTriPhase),
            .waveForm   = (t->values[kZ1ParamStdWaveForm] * 198.0) - 99.0,
        },
        .std2              = {  // voices notes §33
            .pulse      = chosen(t, kZ1POsc2StdOSCWaveSelect) != 0,
            .edge       = plain(t,  kZ1POsc2StdOSCWaveEdge),
            .waveLevel  = plain(t,  kZ1POsc2StdOSCWaveLevel),
            .rampLevel  = plain(t,  kZ1POsc2StdOSCRampWaveLevel),
            .sineLevel  = plain(t,  kZ1ParamStd2SineLevel),
            .phaseShift = plain(t,  kZ1ParamStd2TriPhase),
            .waveForm   = plain(t,  kZ1POsc2StdOSCWaveForm),
        },
        .std2On            = (m2 == kZ1ModelStd) || !z1_model_built(m2),
        .comb              = {comb_sound(t, 1), comb_sound(t, 2)},
        .mod               = {mod_sound(t, 1), mod_sound(t, 2)},
        .reson             = {reson_sound(t, 1), reson_sound(t, 2)},
        .resonOn           = {m1 == kZ1ModelReson, m2 == kZ1ModelReson},
        .organ             = {organ_sound(t, 1), organ_sound(t, 2)},
        .organOn           = {m1 == kZ1ModelOrgan, m2 == kZ1ModelOrgan},
        .epiano            = {epiano_sound(t, 1), epiano_sound(t, 2)},
        .epianoOn          = {m1 == kZ1ModelEPiano, m2 == kZ1ModelEPiano},
        .bowed             = bowed_sound(t),
        .bowedOn           = m1 == kZ1ModelBowed,
        .sub               = {
            .source   = chosen(t, kZ1PSubOSCPitchSource),
            .semitone =      0.0, // z1Voices notes §57: the Sub has its own pitch
            .fine     =      0.0,
            .wave     = chosen(t, kZ1PSubOSCWaveForm),
        },
        .subPitch          = {   // z1Voices notes §57; octave 0-3 is 32' to 4'
            .octaves    = chosen(t, kZ1PZSubOctave) - 2.0,          .semitones = plain(t,           kZ1PZSubSemitone),           .cents = plain(t, kZ1PZSubFineTune),
            .freqOffset = plain(t,  kZ1PZSubFrequencyOffset) * 0.1, .key       = (uint32_t)plain(t, kZ1PZSubCenterKey),
            .lower      = plain(t,  kZ1PZSubLowerSlope),            .higher    = plain(t,           kZ1PZSubHigherSlope),
            .mod1       = ROUTE(t,  kZ1PZSubPitchMod1Source,        kZ1PZSubPitchMod1Intensity), .control= ROUTE(t, kZ1PZSubPitchMod1Controller, kZ1PZSubPitchMod1ControllerIntensity),
            .mod2       = ROUTE(t,  kZ1PZSubPitchMod2Source,        kZ1PZSubPitchMod2Intensity),
        },
        .shaper            = {SHAPER_SOUND(t, 1), SHAPER_SOUND(t, 2)},
        .feedbackOut1      = plain(t, kZ1PFeedbackMixerOutput1Level),
        .feedbackOut2      = plain(t, kZ1PFeedbackMixerOutput2Level),
        .mix               = {  // z1Voices notes §31
            {MIX_LEVEL(t, t->values[kZ1ParamOsc1Mix] * 99.0, OSC1,                                 1), MIX_LEVEL(t, plain(t,     kZ1POSC1MixerOutput2Level), OSC1,                           2)},
            {MIX_LEVEL(t, plain(t,                           kZ1POSC2MixerOutput1Level),     OSC2,              1), MIX_LEVEL(t, plain(t,                    kZ1POSC2MixerOutput2Level),     OSC2, 2)},
            {MIX_LEVEL(t, plain(t,                           kZ1PSubOSCMixerOutput1Level),   SubOSC,            1), MIX_LEVEL(t, plain(t,                    kZ1PSubOSCMixerOutput2Level),   SubOSC, 2)},
            {MIX_LEVEL(t, plain(t,                           kZ1PNoiseMixerOutput1Level),    Noise,             1), MIX_LEVEL(t, plain(t,                    kZ1PNoiseMixerOutput2Level),    Noise, 2)},
            {MIX_LEVEL(t, plain(t,                           kZ1PFeedbackMixerOutput1Level), Feedback,          1), MIX_LEVEL(t, plain(t,                    kZ1PFeedbackMixerOutput2Level), Feedback, 2)},
        },
        .noiseLpf          = plain(t, kZ1PNoiseLPFFrequency),
        .noiseLpfTrack     = plain(t, kZ1PNoiseLPFFrequencyKBDTRK),
        .noiseFilter       = {
            .type = (uint32_t)chosen(t, kZ1PZNoiseFilterType), .trim = plain(t, kZ1PZNoiseFilterInputTrim), .resonance = plain(t, kZ1PZNoiseFilterResonance),
            .mod  = {
                ROUTE(t, kZ1PZNoiseFilterCutoffMod1Source, kZ1PZNoiseFilterCutoffMod1Intensity),
                ROUTE(t, kZ1PZNoiseFilterCutoffMod2Source, kZ1PZNoiseFilterCutoffMod2Intensity)
            },
        },
        .band2             = {FILTER_BAND(t, 1), FILTER_BAND(t, 2)},
        .commonPitch       = ROUTE(t, kZ1PZCommonPitchModSource, kZ1PZCommonPitchModIntensity),
        .portaMod          = ROUTE(t, kZ1PZPortamentoTimeModSource, kZ1PZPortamentoTimeModIntensity),
        .mixOn             = {
            chosen(t, kZ1PZMixerSwitchOSC1) != 0, chosen(t, kZ1PZMixerSwitchOSC2) != 0,
            chosen(t, kZ1PZMixerSwitchSub) != 0,  chosen(t, kZ1PZMixerSwitchNoise) != 0
        },
        .unison            = (chosen(t, kZ1PZUnisonSwitch) || z1_function_on(t->values, eZ1FnUnison)) ? kUnisonVoices[chosen(t, kZ1PZUnisonType) & 3] : 1,
        .unisonDynamic     = chosen(t, kZ1PZUnisonMode) != 0,
        .unisonDetune      = plain(t, kZ1PZUnisonDetune),
        .osc2Out1          = plain(t, kZ1POSC2MixerOutput1Level),
        .subOut1           = plain(t, kZ1PSubOSCMixerOutput1Level),
        .eg                = {EG_SOUND(t, 1), EG_SOUND(t, 2), EG_SOUND(t, 3), EG_SOUND(t, 4)},
        .modLfo            = {LFO_SOUND(t, 1), LFO_SOUND(t, 2), LFO_SOUND(t, 3), LFO_SOUND(t, 4)},
        .pitchMod          = {PITCH_MOD(t, 1), PITCH_MOD(t, 2)},
        .formMod           = {
            .lfo    = (uint32_t)chosen(t, kZ1POsc1StdOSCWaveFormModLFO),    .lfoIntensity = plain(t, kZ1POsc1StdOSCWaveFormModLFOIntensity),
            .source = (uint32_t)chosen(t, kZ1POsc1StdOSCWaveFormModSource), .intensity    = plain(t, kZ1POsc1StdOSCWaveFormModIntensity),
        },
        .formMod2          = {
            .lfo    = (uint32_t)chosen(t, kZ1POsc2StdOSCWaveFormModLFO),    .lfoIntensity = plain(t, kZ1POsc2StdOSCWaveFormModLFOIntensity),
            .source = (uint32_t)chosen(t, kZ1POsc2StdOSCWaveFormModSource), .intensity    = plain(t, kZ1POsc2StdOSCWaveFormModIntensity),
        },
        .pitchEg           = {  // voices notes §34: EG 1-4's law, its sustain at 0
            .start         = plain(t,            kZ1PPitchEGStartLevel) / 99.0,    .attackLevel  = plain(t,            kZ1PPitchEGAttackLevel) / 99.0,
            .breakPoint    = plain(t,            kZ1PPitchEGBreakPoint) / 99.0,    .releaseLevel = plain(t,            kZ1PPitchEGReleaseLevel) / 99.0,
            .attack        = (uint32_t)chosen(t, kZ1PPitchEGAttackTime),           .decay        = (uint32_t)chosen(t, kZ1PPitchEGDecayTime),
            .slope         = (uint32_t)chosen(t, kZ1PPitchEGSlopeTime),            .release      = (uint32_t)chosen(t, kZ1PPitchEGReleaseTime),
            .velocityLevel = plain(t,            kZ1PPitchEGVelocityControlLevel),
            .velocityTime  = {
                plain(t, kZ1PPitchEGVelocityControlTime), plain(t, kZ1PPitchEGVelocityControlTime),
                plain(t, kZ1PPitchEGVelocityControlTime), plain(t, kZ1PPitchEGVelocityControlTime)
            },
            .keyTime       = {
                plain(t, kZ1PPitchEGKBDTRKTime), plain(t, kZ1PPitchEGKBDTRKTime),
                plain(t, kZ1PPitchEGKBDTRKTime), plain(t, kZ1PPitchEGKBDTRKTime)
            },
        },
        .pitchEgKeyLevel   = plain(t, kZ1PPitchEGKBDTRKLevel),
        .bendUp            = plain(t, kZ1PPitchBenderIntensityPlusX),  // voices notes §36
        .bendDown          = plain(t, kZ1PPitchBenderIntensityMinusX),
        .bendStepUp        = (uint32_t)chosen(t, kZ1PPitchBenderStepPlusX),
        .bendStepDown      = (uint32_t)chosen(t, kZ1PPitchBenderStepMinusX),
        .atBend            = plain(t, kZ1PAfterTouchBending),
        .freqOffset        = {plain(t, kZ1POSC1FrequencyOffset) * 0.1, plain(t, kZ1POSC2FrequencyOffset) * 0.1},  // voices notes §37
        .slopeLowKey       = {(uint32_t)chosen(t, kZ1POSC1PitchSlopeLowKey), (uint32_t)chosen(t, kZ1POSC2PitchSlopeLowKey)},
        .slopeHighKey      = {(uint32_t)chosen(t, kZ1POSC1PitchSlopeHighKey), (uint32_t)chosen(t, kZ1POSC2PitchSlopeHighKey)},
        .slopeLower        = {plain(t, kZ1POSC1PitchSlopeLowerSlope), plain(t, kZ1POSC2PitchSlopeLowerSlope)},
        .slopeHigher       = {plain(t, kZ1POSC1PitchSlopeHigherSlope), plain(t, kZ1POSC2PitchSlopeHigherSlope)},
        .scaleType         = (uint32_t)chosen(t, kZ1PScaleType),  // voices notes §39
        .scaleKey          = (uint32_t)chosen(t, kZ1PScaleKey),
        .filter1Mod        = {
            .eg             = (uint32_t)chosen(t, kZ1PFilter1CutoffFrequencyModEG),                .egIntensity     = plain(t,            kZ1PFilter1CutoffFrequencyModEGInt),
            .lfo            = (uint32_t)chosen(t, kZ1PFilter1CutoffFrequencyModLFO),               .lfoIntensity    = plain(t,            kZ1PFilter1CutoffFrequencyModLFOInt),
            .source         = (uint32_t)chosen(t, kZ1PFilter1CutoffFrequencyModSource),            .intensity       = plain(t,            kZ1PFilter1CutoffFrequencyModIntensity),
            .lowKey         = (uint32_t)chosen(t, kZ1PFilter1CutoffFrequencyKBDTRKLowKey),         .highKey         = (uint32_t)chosen(t, kZ1PFilter1CutoffFrequencyKBDTRKHighKey),
            .lowerIntensity = plain(t,            kZ1PFilter1CutoffFrequencyKBDTRKLowerIntensity), .higherIntensity = plain(t,            kZ1PFilter1CutoffFrequencyKBDTRKHigherIntensity),
            .resSource      = (uint32_t)chosen(t, kZ1PFilter1ResonanceModSource),                  .resIntensity    = plain(t,            kZ1PFilter1ResonanceModIntensity),
            .mod2           = ROUTE(t,            kZ1PZFilter1CutoffMod2Source,                    kZ1PZFilter1CutoffMod2Intensity),
        },
        .filter2Mod        = {
            .eg             = (uint32_t)chosen(t, kZ1PFilter2CutoffFrequencyModEG),                .egIntensity     = plain(t,            kZ1PFilter2CutoffFrequencyModEGInt),
            .lfo            = (uint32_t)chosen(t, kZ1PFilter2CutoffFrequencyModLFO),               .lfoIntensity    = plain(t,            kZ1PFilter2CutoffFrequencyModLFOInt),
            .source         = (uint32_t)chosen(t, kZ1PFilter2CutoffFrequencyModSource),            .intensity       = plain(t,            kZ1PFilter2CutoffFrequencyModIntensity),
            .lowKey         = (uint32_t)chosen(t, kZ1PFilter2CutoffFrequencyKBDTRKLowKey),         .highKey         = (uint32_t)chosen(t, kZ1PFilter2CutoffFrequencyKBDTRKHighKey),
            .lowerIntensity = plain(t,            kZ1PFilter2CutoffFrequencyKBDTRKLowerIntensity), .higherIntensity = plain(t,            kZ1PFilter2CutoffFrequencyKBDTRKHigherIntensity),
            .resSource      = (uint32_t)chosen(t, kZ1PFilter2ResonanceModSource),                  .resIntensity    = plain(t,            kZ1PFilter2ResonanceModIntensity),
            .mod2           = ROUTE(t,            kZ1PZFilter2CutoffMod2Source,                    kZ1PZFilter2CutoffMod2Intensity),
        },
        .routing           = (uint32_t)chosen(t, kZ1PFilterRouting),
        .filter2Type       = (uint32_t)chosen(t, kZ1PFilter2FilterType),
        .filter2Trim       = plain(t, kZ1PFilter2InputTrim),
        .filter2Cutoff     = plain(t, kZ1PFilter2CutoffFrequency),
        .filter2Resonance  = plain(t, kZ1PFilter2Resonance),
        .osc1Out2          = plain(t, kZ1POSC1MixerOutput2Level),
        .osc2Out2          = plain(t, kZ1POSC2MixerOutput2Level),
        .subOut2           = plain(t, kZ1PSubOSCMixerOutput2Level),
        .amp               = {{
                                  .amplitude      = plain(t, kZ1PAmp1Amplitude),
                                  .lowKey         = (uint32_t)chosen(t, kZ1PAmp1AmplitudeKBDTRKLowKey), .highKey = (uint32_t)chosen(t, kZ1PAmp1AmplitudeKBDTRKHighKey),
                                  .lowerIntensity = plain(t, kZ1PAmp1AmplitudeKBDTRKLowerIntensity), .higherIntensity = plain(t, kZ1PAmp1AmplitudeKBDTRKHigherIntensity),
                                  .eg             = (uint32_t)chosen(t, kZ1PAmp1AmplitudeModEG), .egIntensity = plain(t, kZ1PAmp1AmplitudeModEGIntensity),
                                  .source         = (uint32_t)chosen(t, kZ1PAmp1AmplitudeModSource), .intensity = plain(t, kZ1PAmp1AmplitudeModIntensity),
                              },            {
                                  .amplitude      = plain(t, kZ1PAmp2Amplitude),
                                  .lowKey         = (uint32_t)chosen(t, kZ1PAmp2AmplitudeKBDTRKLowKey), .highKey = (uint32_t)chosen(t, kZ1PAmp2AmplitudeKBDTRKHighKey),
                                  .lowerIntensity = plain(t, kZ1PAmp2AmplitudeKBDTRKLowerIntensity), .higherIntensity = plain(t, kZ1PAmp2AmplitudeKBDTRKHigherIntensity),
                                  .eg             = (uint32_t)chosen(t, kZ1PAmp2AmplitudeModEG), .egIntensity = plain(t, kZ1PAmp2AmplitudeModEGIntensity),
                                  .source         = (uint32_t)chosen(t, kZ1PAmp2AmplitudeModSource), .intensity = plain(t, kZ1PAmp2AmplitudeModIntensity),
                              }},
        .ampEg             = { // the Amp EG's own settings are the skeleton's parameters
            .start         = t->values[kZ1ParamAmpStart],                           .attackLevel = t->values[kZ1ParamAmpAttackLevel],
            .breakPoint    = t->values[kZ1ParamAmpBreak],                           .sustain     = t->values[kZ1ParamAmpSustain],                         .releaseLevel= 0.0,
            .attack        = (uint32_t)lround(t->values[kZ1ParamAmpAttack] * 99.0), .decay       = (uint32_t)lround(t->values[kZ1ParamAmpDecay] * 99.0),
            .slope         = (uint32_t)lround(t->values[kZ1ParamAmpSlope] * 99.0),  .release     = (uint32_t)lround(t->values[kZ1ParamAmpRelease] * 99.0),
            .velocityLevel = plain(t,                                               kZ1PAmpEGVelocityControlLevel),
            .velocityTime  = {
                plain(t, kZ1PAmpEGVelocityControlAttackTime), plain(t, kZ1PAmpEGVelocityControlDecayTime),
                plain(t, kZ1PAmpEGVelocityControlSlopeTime),  plain(t, kZ1PAmpEGVelocityControlReleaseTime)
            },
            .keyTime       = {
                plain(t, kZ1PAmpEGKBDTRKAttackTime), plain(t, kZ1PAmpEGKBDTRKDecayTime),
                plain(t, kZ1PAmpEGKBDTRKSlopeTime),  plain(t, kZ1PAmpEGKBDTRKReleaseTime)
            },
            EG_MODS(t, AmpEG),
        },
        .modOn             = {is_mod(m1), is_mod(m2)},
        .vpm               = {VPM_SOUND(t, 1), VPM_SOUND(t, 2)},
        .vpmOn             = {m1 == kZ1ModelVpm, m2 == kZ1ModelVpm},
        .combOn            = {m1 == kZ1ModelComb, m2 == kZ1ModelComb},
        .reed              = reed_sound(t),
        .reedOn            = reed,
        .brass             = brass_sound(t),
        .stage             = stage_sound(t, m1),
        .brassOn           = brass,
        .pluck             = pluck_sound(t),
        .pluckOn           = m1 == kZ1ModelPluck,
        .osc1Mix           = t->values[kZ1ParamOsc1Mix] * 99.0,
        .filterTrim        = t->values[kZ1ParamFilterTrim] * 99.0,
        .osc               = {
            OSC_SOUND(t->values, kZ1ParamOscShape,  kZ1ParamPulseWidth, kZ1ParamOscSoften,  kZ1ParamOscLevel,  kZ1ParamOsc1Octave, kZ1ParamOsc1Semitone, kZ1ParamOsc1Fine),
            OSC_SOUND(t->values, kZ1ParamOsc2Shape, kZ1ParamOsc2Width,  kZ1ParamOsc2Soften, kZ1ParamOsc2Level, kZ1ParamOsc2Octave, kZ1ParamOsc2Semitone, kZ1ParamOsc2Fine),
            OSC_SOUND(t->values, kZ1ParamOsc3Shape, kZ1ParamOsc3Width,  kZ1ParamOsc3Soften, kZ1ParamOsc3Level, kZ1ParamOsc3Octave, kZ1ParamOsc3Semitone, kZ1ParamOsc3Fine),
        },
        .cutoff            = t->values[kZ1ParamCutoff] * 99.0,
        .resonance         = t->values[kZ1ParamResonance] * 99.0,
        .overdrive         = t->values[kZ1ParamFilterDrive] * 127.0,
        .normalise         = t->values[kZ1ParamFilterQ] * 127.0,
        .glideTime         = t->values[kZ1ParamGlideTime] * 127.0,
        .glideStyle        = (int)lround(t->values[kZ1ParamGlideStyle]),
        .glideCurve        = (int)lround(t->values[kZ1ParamGlideCurve]),
        .glideType         = (int)lround(t->values[kZ1ParamGlideType] * 9.0),
        .portaOn           = chosen(t, kZ1PPortamentoSW) != 0,  // voices notes §40
        .portaFingered     = chosen(t, kZ1PPortamentoFingeredMode) != 0,
        .portaTime         = plain(t, kZ1PPortamentoTime),
        .portaVelocity     = plain(t, kZ1PPortamentoTimeVelocityControl),
        .keyPriority       = (uint32_t)chosen(t, kZ1PKeyPriority),   // voices notes §41-§42
        .triggerMode       = (uint32_t)chosen(t, kZ1PTriggerModeRetriggerVelocityControl),
        .thresholdVelocity = (uint32_t)chosen(t, kZ1PThresholdVelocity),
        .retrigSource      = (uint32_t)chosen(t, kZ1ParamRetriggerController),
        .retrigThreshold   = plain(t, kZ1ParamRetriggerThreshold),
        .thresholdBelow    = chosen(t, kZ1PAboveBelow) != 0,
        .hold              = chosen(t, kZ1PHold) != 0,
        .randomPitch       = plain(t, kZ1PRandomPitchIntensity),
        .smoothSource      = (uint32_t)chosen(t, brass ? kZ1POsc1BrassOSCSmoothBendingController : kZ1POsc1ReedOSCSmoothBendingController),   // voices notes §43
        .smoothIntensity   = (brass || reed) ? plain(t, brass ? kZ1POsc1BrassOSCSmoothBendingIntensity : kZ1POsc1ReedOSCSmoothBendingIntensity) : 0.0,
        .smoothDirection   = (uint32_t)chosen(t, brass ? kZ1POsc1BrassOSCSmoothBendingDirection : kZ1POsc1ReedOSCSmoothBendingDirection),
        .ampVelocity       = t->values[kZ1ParamAmpVelocity] * 127.0,
        .filterType        = (uint32_t)chosen(t, kZ1ParamFilterType),
        .filterSlope       = (uint32_t)lround(t->values[kZ1ParamFilterSlope] * 2.0),
        .ampAttack         = t->values[kZ1ParamAmpAttack] * 99.0,
        .ampDecay          = t->values[kZ1ParamAmpDecay] * 99.0,
        .ampSustain        = t->values[kZ1ParamAmpSustain] * 99.0,
        .ampRelease        = t->values[kZ1ParamAmpRelease] * 99.0,
        .ampStart          = t->values[kZ1ParamAmpStart] * 99.0,
        .ampAttackLevel    = t->values[kZ1ParamAmpAttackLevel] * 99.0,
        .ampBreak          = t->values[kZ1ParamAmpBreak] * 99.0,
        .ampSlope          = t->values[kZ1ParamAmpSlope] * 99.0,
        .ampSustainTime    = t->values[kZ1ParamAmpSustainTime] * 127.0,
        .ampSustainRate    = t->values[kZ1ParamAmpSustainRate] * 127.0,
        .noiseLevel        = t->values[kZ1ParamNoiseLevel] * 127.0 / 128.0,
        .noiseSoften       = t->values[kZ1ParamNoiseSoften] * 127.0,
        .ring13            = t->values[kZ1ParamRing13] * 127.0 / 128.0,
        .ring23            = t->values[kZ1ParamRing23] * 127.0 / 128.0,
        .env               = {MOD_ENV_SOUND(t->values, kZ1ParamEnv2Attack, kZ1ParamEnv2Decay, kZ1ParamEnv2Sustain, kZ1ParamEnv2Release, kZ1ParamEnv2Velocity, kZ1ParamEnv2Cutoff, kZ1ParamEnv2SustainTime, kZ1ParamEnv2SustainRate), MOD_ENV_SOUND(t->values, kZ1ParamEnv3Attack, kZ1ParamEnv3Decay, kZ1ParamEnv3Sustain, kZ1ParamEnv3Release, kZ1ParamEnv3Velocity, kZ1ParamEnv3Cutoff, kZ1ParamEnv3SustainTime, kZ1ParamEnv3SustainRate)},
    };

    if ((t->values[kZ1ParamFilterLink] >= 0.5) && (sound.filterType <= 4)) {   // z1Params notes §34
        sound.filter2Mod       = sound.filter1Mod;
        sound.filter2Type      = sound.filterType;
        sound.filter2Trim      = sound.filterTrim;
        sound.filter2Cutoff    = sound.cutoff;
        sound.filter2Resonance = sound.resonance;
    }
    z1_controls_sound(t->values, &sound);
    return sound;
}

static const tZ1Sound * kept_sound(tZ1Plugin * t) {   // notes §34: audio thread
    if (!t->soundKnown || (memcmp(t->soundFrom, t->values, sizeof(t->values)) != 0)) {
        memcpy(t->soundFrom, t->values, sizeof(t->values));
        t->soundKept  = build_sound(t);
        t->soundKnown = true;
    }
    return &t->soundKept;
}

// z1Params notes §35: a key plays the note an octave switch moved it to, and lets go of that same one
static void keys_reset(tZ1Plugin * t) {
    memset(t->keyDown, 0, sizeof(t->keyDown));
    memset(t->sostHeld, 0, sizeof(t->sostHeld));
    memset(t->sostDeferred, 0, sizeof(t->sostDeferred));
    t->sostOn = false;

    for (int k = 0; k < 128; k++) {
        t->sounding[k] = (uint8_t)k;
    }
}

static void play(tZ1Plugin * t, const tZ1Sound * sound, const tZ1Event * e) {
    uint8_t k = e->note & 0x7F;

    if (e->on) {
        int n = k + z1_octave_shift(t->values);

        n                  = (n < 0) ? 0 : ((n > 127) ? 127 : n);
        t->sounding[k]     = (uint8_t)n;
        t->keyDown[k]      = true;
        t->sostDeferred[k] = false;
        z1_voices_note_on(t->voices, sound, (uint8_t)n, e->velocity);
    } else {
        t->keyDown[k] = false;

        if (t->sostOn && t->sostHeld[k]) {   // the sostenuto holds the keys that were down as it went on
            t->sostDeferred[k] = true;
            return;
        }
        z1_voices_note_off(t->voices, sound, t->sounding[k]);
    }
}

// z1Params notes §35: the sostenuto going on takes the keys now down; coming off lets go of those that were let go meanwhile
static void sostenuto_update(tZ1Plugin * t, const tZ1Sound * sound) {
    bool on = z1_function_on(t->values, eZ1FnSostenuto);

    if (on == t->sostOn) {
        return;
    }
    t->sostOn = on;

    for (int k = 0; k < 128; k++) {
        if (on) {
            t->sostHeld[k] = t->keyDown[k];
        } else if (t->sostHeld[k]) {
            if (t->sostDeferred[k]) {
                z1_voices_note_off(t->voices, sound, t->sounding[k]);
            }
            t->sostHeld[k]     = false;
            t->sostDeferred[k] = false;
        }
    }
}

// notes §2: a full queue plays the note at once rather than lose it
static void queue(tZ1Plugin * t, tZ1Event e) {
    if (t->eventCount < MAX_EVENTS) {
        t->events[t->eventCount++] = e;
    } else {
        tZ1Sound sound = build_sound(t);

        play(t, &sound, &e);
    }
}

// notes §20: the oscilloscope steadies on the lowest key held
static void note_heard(tZ1Plugin * t, uint8_t note, bool on) {
    int lowest = synthlib_held_notes_change(&t->held, note, on);

    if (lowest >= 0) {
        synthlib_tap_note(&t->tapVoices, 440.0 * pow(2.0, (lowest - 69) / 12.0));
    }
}

// The linked instrument plays alone
static bool engine_off(const void * inst) {
    const tZ1Plugin * t = (const tZ1Plugin *)inst;

    return t->through.on || ((t->values[kZ1ParamHwLink] >= 0.5) && !(t->values[kZ1ParamHwEngine] >= 0.5));
}

static void z1_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    tZ1Plugin * t = (tZ1Plugin *)inst;

    (void)t;   // notes §14: the instrument takes its notes from the host, not from Link
    (void)channel;
    note_heard((tZ1Plugin *)inst, note, true);

    if (engine_off(inst)) {
        return;
    }
    queue((tZ1Plugin *)inst, (tZ1Event){sampleOffset, note, true, velocity});
}

static void z1_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    tZ1Plugin * t = (tZ1Plugin *)inst;

    (void)t;
    (void)channel;
    (void)velocity;
    note_heard((tZ1Plugin *)inst, note, false);
    queue((tZ1Plugin *)inst, (tZ1Event){sampleOffset, note, false, 0.0f});
}

static void z1_host_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset);
static void z1_host_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset);

// notes §28: notes played on the front panel, at the block's start
static void take_panel_keys(tZ1Plugin * t) {
    uint8_t note;
    float   velocity;

    while (synthlib_key_ring_take(&t->panelKeys, &note, &velocity)) {
        if (velocity > 0.0f) {
            z1_host_note_on(t, 0, note, velocity, 0);
        } else {
            z1_host_note_off(t, 0, note, 0.0f, 0);
        }
    }
}

static void z1_play_key(void * user, int note, double velocity) {
    synthlib_key_ring_put(&((tZ1Plugin *)user)->panelKeys, note, velocity);
}

static double z1_tempo(void * user) {
    return ((tZ1Plugin *)user)->tempo;
}

static void z1_load_single(void * user, const uint8_t * single, const char * path, int index, int preset);

// A new instance plays A000, first audio block or first editor frame; with no presets it stays on Init
static void take_start_preset(tZ1Plugin * t) {
    uint8_t single[Z1_SINGLE_LENGTH];

    if (atomic_exchange(&t->startPreset, false) && preset_banks_copy(z1_presets(), 1, single)) {
        z1_load_single(t, single, "", 0, 1);
    }
}

static void take_program_change(tZ1Plugin * t) {
    uint8_t single[Z1_SINGLE_LENGTH];
    int     number = atomic_load(&t->wantPreset);

    if ((number != 0) && (tails(t) || synthlib_swap_fade_silent(&t->fade))) {
        atomic_store(&t->wantPreset, 0);

        if (tails(t)) {
            tail_take(t);   // notes §18: this is the audio thread, so at once
        }

        if (preset_banks_copy(z1_presets(), number, single)) {
            z1_load_single(t, single, "", 0, number);
        }
        synthlib_swap_fade_end(&t->fade);
    }
}

// notes §23: where each edit of the selected pattern lives in its record - a setting, or a field of the selected step
typedef struct {
    uint32_t id;
    int      at;     // the byte; for a step, its field
    bool     step;
    int      low, high;
    bool     sign;
    int      bit;    // a tone's bit in its byte, or -1 for the whole byte
} tArpEdit;

static const tArpEdit kArpEdits[] = {
    {kZ1ParamArpSort,         kZ1ArpSort,          false,   0,   1, false, -1},
    {kZ1ParamArpScanBottom,   kZ1ArpBottom,        false,   0, 127, false, -1},
    {kZ1ParamArpScanTop,      kZ1ArpTop,           false,   0, 127, false, -1},
    {kZ1ParamArpVelocity,     kZ1ArpVelocity,      false,   1, 129, false, -1},
    {kZ1ParamArpSwing,        kZ1ArpSwing,         false, -50,  50, true,  -1},
    {kZ1ParamArpGate,         kZ1ArpGate,          false,   0, 101, false, -1},
    {kZ1ParamArpLength,       kZ1ArpLength,        false,   1,  36, false, -1},
    {kZ1ParamArpType,         kZ1ArpType,          false,   0,   3, false, -1},
    {kZ1ParamArpOctMotion,    kZ1ArpOctMotion,     false,   0,   3, false, -1},
    {kZ1ParamArpStepPitch,    kZ1ArpStepPitch,     true,  -48,  48, true,  -1},
    {kZ1ParamArpStepFlam,     kZ1ArpStepFlam,      true,  -99,  99, true,  -1},
    {kZ1ParamArpStepVelocity, kZ1ArpStepVelocity,  true,    1, 128, false, -1},
    {kZ1ParamArpStepGate,     kZ1ArpStepGate,      true,    0, 101, false, -1},
    {kZ1ParamArpTone0 + 0,    kZ1ArpStepTonesLow,  true,    0,   1, false,  0},
    {kZ1ParamArpTone0 + 1,    kZ1ArpStepTonesLow,  true,    0,   1, false,  1},
    {kZ1ParamArpTone0 + 2,    kZ1ArpStepTonesLow,  true,    0,   1, false,  2},
    {kZ1ParamArpTone0 + 3,    kZ1ArpStepTonesLow,  true,    0,   1, false,  3},
    {kZ1ParamArpTone0 + 4,    kZ1ArpStepTonesLow,  true,    0,   1, false,  4},
    {kZ1ParamArpTone0 + 5,    kZ1ArpStepTonesLow,  true,    0,   1, false,  5},
    {kZ1ParamArpTone0 + 6,    kZ1ArpStepTonesLow,  true,    0,   1, false,  6},
    {kZ1ParamArpTone0 + 7,    kZ1ArpStepTonesLow,  true,    0,   1, false,  7},
    {kZ1ParamArpTone0 + 8,    kZ1ArpStepTonesHigh, true,    0,   1, false,  0},
    {kZ1ParamArpTone0 + 9,    kZ1ArpStepTonesHigh, true,    0,   1, false,  1},
};

static int arp_pattern(const tZ1Plugin * t) {
    return (int)lround(t->values[kZ1ParamArpPattern] * (Z1_ARP_PATTERNS - 1));
}

static uint8_t * arp_byte(tZ1Plugin * t, const tArpEdit * e) {
    uint8_t * record = t->arpPatterns[arp_pattern(t)];
    int       step   = (int)lround(t->values[kZ1ParamArpStep] * (Z1_ARP_STEPS - 1));

    return e->step ? (record + kZ1ArpSteps + (Z1_ARP_STEP_BYTES * step) + e->at) : (record + e->at);
}

static const tArpEdit * arp_edit(uint32_t id) {
    for (uint32_t i = 0; i < sizeof(kArpEdits) / sizeof(kArpEdits[0]); i++) {
        if (kArpEdits[i].id == id) {
            return &kArpEdits[i];
        }
    }

    return NULL;
}

// The edits show the selected pattern and step, and the host hears of it
static void arp_refresh(tZ1Plugin * t, bool tellHost) {
    for (uint32_t i = 0; i < sizeof(kArpEdits) / sizeof(kArpEdits[0]); i++) {
        const tArpEdit * e          = &kArpEdits[i];
        uint8_t          b          = *arp_byte(t, e);
        int              value      = (e->bit >= 0) ? ((b >> e->bit) & 1) : (e->sign ? (int)(int8_t)b : (int)b);

        value = (value < e->low) ? e->low : ((value > e->high) ? e->high : value);
        double           normalized = (double)(value - e->low) / (double)(e->high - e->low);
        int              shown      = e->low + (int)lround(t->values[e->id] * (e->high - e->low));

        if (shown != value) {   // a value between steps that stands for this byte is left as the host set it
            t->values[e->id] = normalized;

            if (tellHost) {
                synthlib_plugin_param_edited(t, e->id, normalized);
            }
        }
    }
}

static void arp_store(tZ1Plugin * t, const tArpEdit * e, double normalized) {
    int       value = e->low + (int)lround(normalized * (e->high - e->low));
    uint8_t * b     = arp_byte(t, e);

    if (e->bit >= 0) {
        *b = (uint8_t)((value != 0) ? (*b | (1u << e->bit)) : (*b & ~(1u << e->bit)));
    } else {
        *b = (uint8_t)value;
    }
}

static int arp_knob(const tZ1Plugin * t, uint32_t id) {
    return (int)lround(t->values[id] * 254.0) - 127;
}

static tZ1ArpSettings arp_settings(tZ1Plugin * t) {
    int pattern = arp_pattern(t);

    return (tZ1ArpSettings){
        .on           = (t->values[kZ1ParamArpOn] >= 0.5) || z1_function_on(t->values, eZ1FnArpeggio),
        .pattern      = pattern,
        .record       = t->arpPatterns[pattern],
        .octaves      = 1 + (int)lround(t->values[kZ1ParamArpOctave] * 3.0),
        .latch        = t->values[kZ1ParamArpLatch] >= 0.5,
        .keySync      = t->values[kZ1ParamArpKeySync] >= 0.5,
        .resolution   = (int)lround(t->values[kZ1ParamArpResolution] * (Z1_ARP_RESOLUTIONS - 1)),
        .velocityKnob = arp_knob(t, kZ1ParamArpVelKnob),
        .gateKnob     = arp_knob(t, kZ1ParamArpGateKnob),
        .timing       = (int)lround(t->values[kZ1ParamArpTiming] * 3.0),
        .ticksPerMs   = (t->tempo / 60.0) * Z1_ARP_TICKS_PER_QUARTER / 1000.0,
    };
}

static void arp_emit(void * user, double tick, int note, int velocity) {
    tZ1Plugin * t      = (tZ1Plugin *)user;
    double      at     = floor((tick - t->arpBlockTick) * t->arpSamplesPerTick);
    uint32_t    offset = (at <= 0.0) ? 0u : ((at >= t->arpFrames) ? (t->arpFrames - 1u) : (uint32_t)at);

    if (t->arpEventCount < ((velocity > 0) ? (MAX_EVENTS - KEYS_LET_GO) : MAX_EVENTS)) {
        t->arpEvents[t->arpEventCount++] = (tZ1Event){
            offset, (uint8_t)note, velocity > 0, (float)velocity / 127.0f
        };
    }
}

static void arp_pass(tZ1Plugin * t, tZ1Event e) {
    if (t->arpEventCount < (e.on ? (MAX_EVENTS - KEYS_LET_GO) : MAX_EVENTS)) {
        t->arpEvents[t->arpEventCount++] = e;
    }
}

// notes §23: the block's notes through the arpeggiator - the keys it takes become its notes, the rest pass
static void arp_block(tZ1Plugin * t, uint32_t frames, const tSynthLibTransport * transport) {
    tZ1ArpSettings s             = arp_settings(t);
    double         ticksPerFrame = (t->tempo / 60.0) * Z1_ARP_TICKS_PER_QUARTER / t->hostRate;
    bool           keyboard      = t->values[kZ1ParamArpKeyboard] >= 0.5;

    s.synced             = (transport != NULL) && transport->playing && transport->musicTimeValid;

    if (s.synced) {
        double host = transport->projectTimeMusic * Z1_ARP_TICKS_PER_QUARTER;

        if (fabs(host - t->arpTick) > 0.5) {
            z1_arp_shift(&t->arp, host - t->arpTick);
            t->arpTick = host;
        }
    }
    bool           stopped       = synthlib_transport_stopped(&t->hostPlays, transport);

    if (!s.on && !t->arpWasOn) {
        t->arpTick += frames * ticksPerFrame;
        return;
    }
    t->arpEventCount     = 0;
    t->arpBlockTick      = t->arpTick;
    t->arpSamplesPerTick = 1.0 / ticksPerFrame;
    t->arpFrames         = frames;

    if (!s.on) {
        z1_arp_stop(&t->arp, t->arpTick, arp_emit, t);
        memset(t->arpTaken, 0, sizeof(t->arpTaken));
        memset(t->arpPassed, 0, sizeof(t->arpPassed));
        t->arpWasOn = false;
    } else if (!t->arpWasOn) {
        z1_arp_reset(&t->arp, t->arpTick);   // notes §23: keys already down are not taken
        t->arpWasOn = true;
    }

    if (s.on && stopped) {   // notes §23: the host's Stop lets go of every key, Latch's included
        z1_arp_stop(&t->arp, t->arpTick, arp_emit, t);
        memset(t->arpTaken, 0, sizeof(t->arpTaken));
        memset(t->arpPassed, 0, sizeof(t->arpPassed));
    }

    if (s.on && !s.latch) {
        z1_arp_unlatch(&t->arp);
    }

    for (uint32_t i = 0; i < t->eventCount; i++) {
        tZ1Event e    = t->events[i];
        double   tick = t->arpTick + (((e.offset < frames) ? e.offset : frames) * ticksPerFrame);
        bool     zone = (e.note >= s.record[kZ1ArpBottom]) && (e.note <= s.record[kZ1ArpTop]);

        if (s.on && e.on && zone) {
            int velocity = (int)lround(e.velocity * 127.0f);

            t->arpTaken[e.note]  = true;
            t->arpPassed[e.note] = keyboard;   // notes §23: Keyboard - the key sounds as well
            z1_arp_key(&t->arp, &s, e.note, (velocity < 1) ? 1 : velocity, true, tick, arp_emit, t);

            if (keyboard) {
                arp_pass(t, e);
            }
        } else if (!e.on && t->arpTaken[e.note]) {
            t->arpTaken[e.note] = false;
            z1_arp_key(&t->arp, &s, e.note, 0, false, tick, arp_emit, t);

            if (t->arpPassed[e.note]) {
                t->arpPassed[e.note] = false;
                arp_pass(t, e);
            }
        } else {
            arp_pass(t, e);
        }
    }

    t->arpTick   += frames * ticksPerFrame;

    if (s.on) {
        z1_arp_advance(&t->arp, &s, t->arpTick, arp_emit, t);
    }

    // in time order, each instant's events as they came
    for (uint32_t i = 1; i < t->arpEventCount; i++) {
        for (uint32_t j = i; (j > 0) && (t->arpEvents[j - 1].offset > t->arpEvents[j].offset); j--) {
            tZ1Event x = t->arpEvents[j];

            t->arpEvents[j]     = t->arpEvents[j - 1];
            t->arpEvents[j - 1] = x;
        }
    }

    memcpy(t->events, t->arpEvents, t->arpEventCount * sizeof(tZ1Event));
    t->eventCount = t->arpEventCount;
}

// notes §15: before the block's own notes, so one arriving with the change is the new sound's first and not cut with the old
static void take_new_sound(tZ1Plugin * t, const tZ1Sound * sound) {
    if (atomic_exchange(&t->tailWanted, false)) {
        tail_take(t);
    }

    if (atomic_exchange(&t->clearEffects, false)) {
        pz_effects_reset(&t->effects);
        z1_voices_all_off(t->voices);                // the old sound's notes stop too, rather than playing on in the new one
        z1_voices_program_arrived(t->voices, sound); // voices notes §58, §67
    }
}

// notes §29
#define EDIT_LIMIT    (1u)
#define EDIT_CLEAN    (4u)

static void take_edits(tZ1Plugin * t) {
    uint32_t edits = atomic_exchange(&t->edits, 0u);

    if ((edits & EDIT_LIMIT) != 0u) {
        z1_voices_set_limit(t->voices, voice_limit(t));
    }

    if ((edits & EDIT_CLEAN) != 0u) {
        z1_voices_set_clean(t->voices, t->values[kZ1ParamAntiAlias] >= 0.5);   // voices notes §17
    }
}

static void z1_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                       uint32_t frames, const tSynthLibTransport * transport) {
    tZ1Plugin * t      = (tZ1Plugin *)inst;

    take_edits(t);
    take_start_preset(t);
    take_panel_keys(t);
    take_program_change(t);
    double      gain   = z1_volume_gain(t->values[kZ1ParamVolume]);
    double      master = t->values[kZ1ParamMaster];
    tZ1Sound    sound  = *kept_sound(t);

    (void)in;
    (void)numIn;
    take_new_sound(t, &sound);

    if ((transport != NULL) && transport->tempoValid && (transport->tempo > 0.0)) {
        t->tempo = transport->tempo;    // notes §13: otherwise the last the host gave
    }
    sostenuto_update(t, &sound);
    arp_block(t, frames, transport);

    if ((out == NULL) || (numOut == 0) || (out[0] == NULL)) {
        for (uint32_t k = 0; k < t->ctl.count; k++) {
            z1_set_param(t, t->ctl.point[k].id, t->ctl.point[k].value);
        }

        synthlib_ctl_points_clear(&t->ctl);

        for (uint32_t i = 0; i < t->eventCount; i++) {
            play(t, &sound, &t->events[i]);
        }

        t->eventCount = 0;
        return;
    }
    float *  left  = out[0];
    float *  right = (numOut > 1) ? out[1] : NULL;

    // notes §2: up to each note, then the note; the host sends them in time order
    uint32_t done  = 0;

    for (uint32_t i = 0; i <= t->eventCount; i++) {
        uint32_t          at = (i < t->eventCount) ? ((t->events[i].offset < frames) ? t->events[i].offset : frames) : frames;
        tSynthLibCtlPoint c;

        // notes §17: each wheel and bend value at its own frame
        while (synthlib_ctl_points_due(&t->ctl, at, &c)) {
            uint32_t w = (c.offset < frames) ? c.offset : frames;

            if (w > done) {
                render_host(t, &sound, left + done, (right != NULL) ? (right + done) : NULL, w - done, gain);
                done = w;
            }
            z1_set_param(t, c.id, c.value);
            sound = *kept_sound(t);
            gain  = z1_volume_gain(t->values[kZ1ParamVolume]);
            sostenuto_update(t, &sound);
        }

        if (i == t->eventCount) {
            break;
        }

        if (at > done) {
            render_host(t, &sound, left + done, (right != NULL) ? (right + done) : NULL, at - done, gain);
            done = at;
        }
        play(t, &sound, &t->events[i]);
    }

    t->eventCount = 0;
    synthlib_ctl_points_clear(&t->ctl);

    if (done < frames) {
        render_host(t, &sound, left + done, (right != NULL) ? (right + done) : NULL, frames - done, gain);
    }

    // after the ceiling: it turns the output down and never saves the sound from it
    for (uint32_t f = 0; f < frames; f++) {
        left[f] *= (float)master;

        if (right != NULL) {
            right[f] *= (float)master;
        }
    }

    synthlib_swap_fade_apply(&t->fade, left, right, frames, t->hostRate);

    for (uint32_t ch = 2; ch < numOut; ch++) {
        if (out[ch] != NULL) {
            memcpy(out[ch], left, (size_t)frames * sizeof(float));
        }
    }
}

static void z1_process_or_mute(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                               uint32_t frames, const tSynthLibTransport * transport) {
    tZ1Plugin * t = (tZ1Plugin *)inst;

    synthlib_hardware_notes_block(&t->hwNotes, frames);
    synthlib_through_process(&t->through, z1_process, engine_off, inst, in, numIn, out, numOut, frames, transport);
}

static void z1_set_param(void * inst, uint32_t id, double normalized) {
    tZ1Plugin * t = (tZ1Plugin *)inst;

    if (id >= kZ1ParamCount) {
        return;
    }
    t->values[id] = normalized;

    if (id == kZ1ParamProgram) {
        int bank   = (int)lround(t->values[kZ1ParamBank] * 127.0) % preset_banks_banks(z1_presets());
        int number = (bank * Z1_BANK_SIZE) + (int)lround(normalized * 127.0) + 1;

        // already on it, nothing happens, edits and all
        if (number != t->preset) {
            atomic_store(&t->wantPreset, number);

            if (!tails(t)) {   // notes §18: with Tails, no fade - the old sound plays out beside the new
                synthlib_swap_fade_start(&t->fade);
            }
        }
    } else if (id == kZ1ParamAntiAlias) {
        atomic_fetch_or(&t->edits, EDIT_CLEAN);
    } else if (id == kZ1ParamVoiceLimit) {
        atomic_fetch_or(&t->edits, EDIT_LIMIT);
    } else if ((id == kZ1ParamArpPattern) || (id == kZ1ParamArpStep)) {
        arp_refresh(t, true);   // notes §23
    } else if (arp_edit(id) != NULL) {
        arp_store(t, arp_edit(id), normalized);
    }
}

// notes §17: every value a block brings, at its frame - the performance controllers' kept for the block, the rest at once
static void z1_param_points(void * inst, uint32_t id, const tSynthLibParamPoint * points, uint32_t count) {
    tZ1Plugin * t = (tZ1Plugin *)inst;

    if ((count == 0u) || (id >= kZ1ParamCount)) {
        return;
    }

    if ((id == kZ1ParamModWheel) || (id == kZ1ParamPitchBend)) {
        synthlib_ctl_points_add(&t->ctl, id, points, count);
    } else {
        z1_set_param(inst, id, points[count - 1].value);
    }
}

static double z1_get_param(void * inst, uint32_t id) {
    return (id < kZ1ParamCount) ? ((tZ1Plugin *)inst)->values[id] : 0.0;
}

static bool z1_param_text(const tSynthLibPluginDesc * desc, void * inst, uint32_t id, double value, char * out, size_t len) {
    static const char *const shapes[]  = {"Saw", "Square", "Double Saw"};
    static const char *const filters[] = {"THRU", "LPF", "HPF", "BPF", "BRF", "2BPF"};   // z1Filter notes §3, voices notes §50
    static const char *const slopes[]  = {"12 dB", "18 dB", "24 dB"};

    (void)desc;
    (void)inst;

    if (id >= kZ1ParamCount) {
        return false;
    }
    long                     step      = lround(value * gZ1Params[id].stepCount);

    if (z1_arp_text(id, value, out, len)) {
        return true;
    }

    if (id == kZ1ParamMasterTune) {
        snprintf(out, len, "%ld Hz", 420 + step);
        return true;
    }

    if ((id >= kZ1ParamUserScale0) && (id <= kZ1ParamUserScale11)) {
        snprintf(out, len, "%+ld ct", step - 100);
        return true;
    }

    if ((id >= kZ1ParamFirstProgram) && z1_program_text(id, value, out, len)) {
        return true;
    }

    if ((id == kZ1ParamProgram) && (inst != NULL)) {   // the stored sound a program change would load (the MPC lists these)
        int bank = (int)lround(((tZ1Plugin *)inst)->values[kZ1ParamBank] * 127.0) % preset_banks_banks(z1_presets());

        snprintf(out, len, "%s", preset_banks_name(z1_presets(), (bank * Z1_BANK_SIZE) + (int)step + 1));
        return true;
    }

    if ((id == kZ1ParamOscShape) || (id == kZ1ParamOsc2Shape) || (id == kZ1ParamOsc3Shape)) {
        snprintf(out, len, "%s", shapes[(step < 0) ? 0 : ((step > 2) ? 2 : step)]);
    } else if (id == kZ1ParamStdWave) {
        snprintf(out, len, "%s", (step > 0) ? "PULSE" : "SAW");
    } else if (id == kZ1ParamStdWaveForm) {
        snprintf(out, len, "%+ld", step - 99);
    } else if (id == kZ1ParamFilterType) {
        snprintf(out, len, "%s", filters[(step < 0) ? 0 : ((step > 5) ? 5 : step)]);
    } else if (id == kZ1ParamChorusType) {
        static const char *const types[] = {"Quad Chorus", "Chorus/Flanger", "Phaser"};

        snprintf(out, len, "%s", types[(step < 0) ? 0 : ((step > 2) ? 2 : step)]);
    } else if (id == kZ1ParamGlideType) {
        static const char *const types[] = {"Normal", "Auto", "2 Semi Down", "2 Semi Up", "5 Semi Down", "5 Semi Up", "7 Semi Down", "7 Semi Up", "12 Semi Down", "12 Semi Up"};

        snprintf(out, len, "%s", types[(step < 0) ? 0 : ((step > 9) ? 9 : step)]);
    } else if (id == kZ1ParamGlideStyle) {
        snprintf(out, len, "%s", (step > 0) ? "Glissando" : "Portamento");
    } else if (id == kZ1ParamGlideCurve) {
        snprintf(out, len, "%s", (step > 0) ? "Exponential" : "Linear");
    } else if (id == kZ1ParamReverbType) {
        static const char *const types[] = {"Gated Reverse", "Gated Rising", "Gated Gentle", "Gated Falling", "Dry Chamber", "Echo Chamber", "Small Room", "Big Room", "Medium 1", "Medium 2", "Medium Plate 1", "Medium Plate 2", "Large 1", "Large 2", "Large Plate 1", "Large Plate 2"};

        snprintf(out, len, "%s", types[(step < 0) ? 0 : ((step > 15) ? 15 : step)]);
    } else if (id == kZ1ParamEffectsOrder) {
        static const char *const orders[] = {"D+R+C", "D>R>C", "D>C>R", "R>D>C", "R>C>D", "C>D>R", "C>R>D", "D+[R>C]", "D+[C>R]", "R+[D>C]", "R+[C>D]", "C+[D>R]", "C+[R>D]", "D>[R+C]", "R>[D+C]", "C>[D+R]", "[R+C]>D", "[D+C]>R", "[D+R]>C"};

        snprintf(out, len, "%s", orders[(step < 0) ? 0 : ((step > 18) ? 18 : step)]);
    } else if (id == kZ1ParamOscTrigger) {
        snprintf(out, len, "%s", (step > 0) ? "Ensemble" : "Percussive");
    } else if (id == kZ1ParamDelaySync) {
        static const char *const syncs[] = {"Off", "32nd T", "32nd", "16th T", "16th", "8th T", "16th .", "8th", "4th T", "8th .", "4th", "2nd T", "4th .", "2nd", "1 Bar T", "2nd .", "1 Bar", "2 Bar T", "1 Bar .", "2 Bars", "4 Bar T", "3 Bars", "5 Bar T", "4 Bars", "3 Bar .", "7 Bar T", "5 Bars", "8 Bar T", "6 Bars", "7 Bars", "5 Bar .", "8 Bars", "6 Bar .", "7 Bar .", "8 Bar ."};

        snprintf(out, len, "%s", syncs[(step < 0) ? 0 : ((step > 34) ? 34 : step)]);
    } else if (id == kZ1ParamDelayRatio) {
        static const char *const ratios[] = {"1:1", "1:0.75", "0.75:1", "1:0.66", "0.66:1", "1:0.5", "0.5:1", "1:0.33", "0.33:1", "1:0.25", "0.25:1", "1:Off", "Off:1"};

        snprintf(out, len, "%s", ratios[(step < 0) ? 0 : ((step > 12) ? 12 : step)]);
    } else if ((id == kZ1ParamDelayOn) || (id == kZ1ParamReverbOn)) {
        snprintf(out, len, "%s", (step > 0) ? "On" : "Off");
    } else if ((id == kZ1ParamLfo1Shape) || (id == kZ1ParamLfo2Shape)) {
        static const char *const shapes[] = {"Square", "Saw", "Triangle", "S+H"};

        snprintf(out, len, "%s", shapes[(step < 0) ? 0 : ((step > 3) ? 3 : step)]);
    } else if ((id == kZ1ParamLfo1Range) || (id == kZ1ParamLfo2Range)) {
        static const char *const ranges[] = {"x1", "x10", "x100"};

        snprintf(out, len, "%s", ranges[(step < 0) ? 0 : ((step > 2) ? 2 : step)]);
    } else if ((id == kZ1ParamLfo1Trigger) || (id == kZ1ParamLfo2Trigger)) {
        snprintf(out, len, "%s", (step > 0) ? "Key" : "Free");
    } else if ((id == kZ1ParamLfo1Fade) || (id == kZ1ParamLfo2Fade)) {
        snprintf(out, len, "%s", (step > 0) ? "Out" : "In");
    } else if ((id == kZ1ParamHwLink) || (id == kZ1ParamHwEngine) || (id == kZ1ParamHwNotes) || (id == kZ1ParamPanEffects)) {
        snprintf(out, len, "%s", (step > 0) ? "On" : "Off");
    } else if (id == kZ1ParamHwChannel) {
        snprintf(out, len, "%ld", step + 1);
    } else if (id == kZ1ParamEffectsBypass) {
        snprintf(out, len, "%s", (step > 0) ? "Bypass" : "On");
    } else if (id == kZ1ParamPolyMode) {
        snprintf(out, len, "%s", (step > 0) ? "Mono" : "Poly");
    } else if (id == kZ1ParamEnvTrigger) {
        snprintf(out, len, "%s", (step > 0) ? "Legato" : "Retrigger");
    } else if (id == kZ1ParamFilterSlope) {
        snprintf(out, len, "%s", slopes[(step < 0) ? 0 : ((step > 2) ? 2 : step)]);
    } else if (synthlib_panel_value_name(gZ1Pages, gZ1PageCount, id, value, out, len)) {
        return true;
    } else {
        snprintf(out, len, "%ld", lround(gZ1Params[id].plainMin) + step);
    }
    return true;
}

// ---- the editor - notes §3: Pulse2Alike's panel view, with this plug-in's pages --------------------------------

// ---- Singles and presets - notes §5 ------------------------------------------------------------------------

// What a sound carries: everything but the plug-in's own settings
static bool sound_param(uint32_t id) {
    return (id != kZ1ParamMasterTune) && ((id < kZ1ParamUserScale0) || (id > kZ1ParamUserScale11)) && (id != kZ1ParamVoiceLimit) && (id != kZ1ParamAntiAlias) && (id != kZ1ParamArithmetic) && (id != kZ1ParamSameNote) && (id != kZ1ParamHeadroom) && (id != kZ1ParamTails) && (id != kZ1ParamMaster) && (id != kZ1ParamEffectsBypass) && (id != kZ1ParamSustainPedal)
           && (id != kZ1ParamHwLink) && (id != kZ1ParamHwEngine) && (id != kZ1ParamHwNotes) && (id != kZ1ParamHwChannel) && (id != kZ1ParamHwDevice) && (id != kZ1ParamProgram) && (id != kZ1ParamBank)
           && (id != kZ1ParamPitchBend) && (id != kZ1ParamModWheel) && (id != kZ1ParamSw1) && (id != kZ1ParamSw2) && (id != kZ1ParamFootSw) && (id < kZ1ParamCcPortamento)
           && ((id < kZ1ParamArpOn) || (id == kZ1ParamStdSineLevel) || (id == kZ1ParamStd2SineLevel) || (id >= kZ1ParamFirstOwn)) // z1Params notes §22-§26: the Z1's own settings, types and later additions
           && ((id < kZ1ParamArpKeyboard) || (id > kZ1ParamArpTiming));                                                           // notes §23: the arpeggiator's, which a program brings by its own road
}

static void current_values(void * user, double values[kZ1ParamCount]) {
    for (uint32_t id = 0; id < kZ1ParamCount; id++) {
        values[id] = synthlib_plugin_param_value(user, id);
    }
}

// The sound as it is now, as a Single: the host's values over the Single it came from
static void current_single(void * user, uint8_t single[Z1_SINGLE_LENGTH]) {
    tZ1Plugin * t = (tZ1Plugin *)user;
    double      values[kZ1ParamCount];

    current_values(user, values);
    z1_patch_to_single(values, t->haveBase ? t->base : NULL, t->soundName, single);
    z1_patch_arp_to_single(values, single);   // notes §23: a program carries the arpeggiator's settings
}

// notes §6: every parameter the sound carries, through the host, so the change is one the host sees
static void z1_load_single(void * user, const uint8_t * single, const char * path, int index, int preset) {
    tZ1Plugin * t = (tZ1Plugin *)user;
    double      values[kZ1ParamCount];

    // the instance's own values, not the host's: asking the host takes a lock on VST3, and a program
    // change runs this on the audio thread
    memcpy(values, t->values, sizeof(values));
    z1_patch_from_single(single, values);
    atomic_store(&t->clearEffects, true);   // notes §15: before the new values, so the audio thread sees the change of sound first

    // The whole sound into the engine now, while the fade holds it silent. The host's copies come back
    // later - a block or more on VST3, and on an Audio Unit only once the main thread is free - so
    // waiting for them let the fade open on half the old sound and half the new.
    for (uint32_t id = 0; id < kZ1ParamCount; id++) {
        if (sound_param(id) && (values[id] != t->values[id])) {   // notes §6: only what changes - each one is an edit to the host
            t->values[id] = values[id];
            synthlib_plugin_param_edited(user, id, values[id]);
        }
    }

    if (t->values[kZ1ParamArpAuto] >= 0.5) {   // notes §23: the program's arpeggiator settings
        double arp[kZ1ParamCount];

        memcpy(arp, t->values, sizeof(arp));
        z1_patch_arp_from_single(single, arp);

        for (uint32_t id = kZ1ParamArpOn; id <= kZ1ParamArpResolution; id++) {
            if (arp[id] != t->values[id]) {
                t->values[id] = arp[id];
                synthlib_plugin_param_edited(user, id, arp[id]);
            }
        }

        if (arp[kZ1ParamArpKeyboard] != t->values[kZ1ParamArpKeyboard]) {
            t->values[kZ1ParamArpKeyboard] = arp[kZ1ParamArpKeyboard];
            synthlib_plugin_param_edited(user, kZ1ParamArpKeyboard, arp[kZ1ParamArpKeyboard]);
        }
        arp_refresh(t, true);
    }
    memcpy(t->base, single, Z1_SINGLE_LENGTH);
    t->haveBase   = true;
    z1_patch_name(single, t->soundName);
    snprintf(t->patchPath, sizeof(t->patchPath), "%s", path);
    t->patchIndex = index;
    t->preset     = preset;
}

static bool z1_save_patch(void * user, const char * path) {
    tZ1Plugin * t = (tZ1Plugin *)user;
    uint8_t     single[Z1_SINGLE_LENGTH];

    current_single(user, single);

    if (!z1_patch_save_file(path, single)) {
        synthlib_log_line("could not write %s", path);
        return false;
    }
    memcpy(t->base, single, Z1_SINGLE_LENGTH);
    t->haveBase   = true;
    snprintf(t->patchPath, sizeof(t->patchPath), "%s", path);
    t->patchIndex = 0;
    t->preset     = 0;
    return true;
}

// z1Params notes §21: a sound loads with the controllers at rest
static void controls_at_rest(void * user) {
    static const uint32_t kControls[] = {kZ1ParamModWheel, kZ1ParamWheel3Up, kZ1ParamWheel3Down, kZ1ParamPadX, kZ1ParamPadY, kZ1ParamFootPedal, kZ1ParamAftertouch, kZ1ParamSw1, kZ1ParamSw2, kZ1ParamFootSw};

    for (size_t k = 0; k < sizeof(kControls) / sizeof(kControls[0]); k++) {
        double rest = z1_control_rest(((tZ1Plugin *)user)->values, kControls[k]);   // z1Params notes §27, §35: the pad at its centre, an effect switch on, the rest at 0

        z1_set_param(user, kControls[k], rest);
        synthlib_plugin_param_edited(user, kControls[k], rest);
    }
}

static void z1_load_faded(void * user, const uint8_t * single, const char * path, int index, int preset) {
    synthlib_undo_label_current("Load Preset");   // SynthLib synthlibUndo notes §5

    tZ1Plugin * t = (tZ1Plugin *)user;

    if (tails(t)) {   // notes §18: the tail is taken before any value changes, and no fade
        const struct timespec tick = {0, 1000000};

        atomic_store(&t->tailWanted, true);

        for (int ms = 0; (ms < TAIL_WAIT_MS) && atomic_load(&t->tailWanted); ms++) {
            nanosleep(&tick, NULL);
        }

        atomic_store(&t->tailWanted, false);   // not playing: nothing to keep
        z1_load_single(user, single, path, index, preset);
        controls_at_rest(user);
    } else {
        synthlib_swap_fade_begin(&t->fade);
        z1_load_single(user, single, path, index, preset);
        controls_at_rest(user);
        synthlib_swap_fade_end(&t->fade);
    }
    synthlib_log_line("loaded \"%s\" (%s #%d, preset %d)", t->soundName, path, index, preset);
}

static bool z1_store_preset(void * user, int number) {
    tZ1Plugin * t = (tZ1Plugin *)user;
    uint8_t     single[Z1_SINGLE_LENGTH];

    current_single(user, single);

    if (!preset_banks_store(z1_presets(), number, single)) {
        return false;
    }
    memcpy(t->base, preset_banks_single(z1_presets(), number), Z1_SINGLE_LENGTH);
    t->haveBase     = true;
    t->patchPath[0] = '\0';
    t->patchIndex   = 0;
    t->preset       = number;
    return true;
}

// every sound parameter to its default; the next save has no Single to keep bytes from
static void z1_init_patch(void * user) {
    tZ1Plugin * t = (tZ1Plugin *)user;

    for (uint32_t id = 0; id < kZ1ParamCount; id++) {
        if (sound_param(id)) {
            synthlib_plugin_param_edited(user, id, gZ1Params[id].defaultNormalized);
        }
    }

    t->haveBase     = false;
    t->patchPath[0] = '\0';
    t->patchIndex   = 0;
    t->preset       = 0;
    snprintf(t->soundName, sizeof(t->soundName), "Init");
}

static const char * z1_sound_name(void * user) {
    return ((tZ1Plugin *)user)->soundName;
}

// notes §5: the name only - written to a Single at the next save or store
static void z1_rename(void * user, const char * name) {
    snprintf(((tZ1Plugin *)user)->soundName, Z1_SINGLE_NAME_LENGTH + 1, "%s", name);
}

// notes §7: edited, if a parameter it carries or its name differs from the stored preset
static bool preset_edited(tZ1Plugin * t, void * user) {
    double values[kZ1ParamCount], stored[kZ1ParamCount];
    char   name[Z1_SINGLE_NAME_LENGTH + 1];

    if (t->preset == 0) {
        return false;
    }
    current_values(user, values);
    memcpy(stored, values, sizeof(stored));
    z1_patch_from_single(preset_banks_single(z1_presets(), t->preset), stored);
    z1_patch_name(preset_banks_single(z1_presets(), t->preset), name);

    for (uint32_t id = 0; id < kZ1ParamCount; id++) {
        if (sound_param(id) && (fabs(stored[id] - values[id]) > 1e-6)) {
            return true;
        }
    }

    return strcmp(name, t->soundName) != 0;
}


#ifndef SYNTHLIB_NO_EDITOR   // an editor-less build (the MPC) leaves out the panel and the instrument link

// notes §14: the instrument follows the sound, whole; notes and controllers come from the host
static void hardware_link(tZ1Plugin * t, void * user) {
    tHardwareClaim  claim  = hardware_sender_claim(&t->hw, synthlib_plugin_param_value(user, kZ1ParamHwLink) >= 0.5);
    uint8_t         device = (uint8_t)lround(synthlib_plugin_param_value(user, kZ1ParamHwDevice) * 15.0);
    uint8_t         single[Z1_SINGLE_LENGTH];
    tHardwareResult result;

    t->hwBusy = (claim == eHardwareTaken);

    if (claim != eHardwareHeld) {
        return;
    }

    if (!hardware_sender_ready(&t->hw, device)) {
        return;
    }
    current_single(user, single);

    if (hardware_sender_send(&t->hw, single, device, &result)) {
        synthlib_log_line("Link: sound sent to \"%s\" (result %d)", hardware_link_port(), (int)result);
    }
    // notes §14: bend, wheel and pedal reach the instrument from the host with the notes, not from Link
}

// z1FrontPanel notes §4
static void z1_show_whole(void * user, bool whole) {
    tZ1Plugin * t = (tZ1Plugin *)user;

    t->resize = t->resize || (t->whole != whole);
    t->whole  = whole;
}

static const tZ1PatchHost gPatchHost = {
    .sound     = {
        .load = z1_load_faded, .save = z1_save_patch, .storePreset = z1_store_preset,
        .init = z1_init_patch, .name = z1_sound_name, .rename      = z1_rename,
    },
    .playKey   = z1_play_key,
    .tempo     = z1_tempo,
    .showWhole = z1_show_whole,
};

// In mono the voice limit means nothing: the dial says so
static bool limit_display(uint32_t paramId, const double * values, int32_t * step, char * text, size_t len) {
    static const uint32_t arpDials[] = {
        kZ1ParamArpVelKnob,   kZ1ParamArpGateKnob, kZ1ParamArpScanBottom, kZ1ParamArpScanTop, kZ1ParamArpVelocity,
        kZ1ParamArpSwing,     kZ1ParamArpGate,     kZ1ParamArpLength,     kZ1ParamArpStep,    kZ1ParamArpStepFlam,
        kZ1ParamArpStepPitch, kZ1ParamArpStepGate, kZ1ParamArpStepVelocity
    };
    bool                  arpDial    = false;

    for (uint32_t i = 0; i < sizeof(arpDials) / sizeof(arpDials[0]); i++) {
        arpDial = arpDial || (arpDials[i] == paramId);
    }

    if (arpDial) {
        *step = (int32_t)lround(values[paramId] * gZ1Params[paramId].stepCount);   // notes §23: the lists the dials step through
        return z1_arp_text(paramId, values[paramId], text, len);
    }

    if ((paramId != kZ1ParamVoiceLimit) || (values[kZ1ParamPolyMode] <= 0.5)) {
        return false;
    }
    *step = 0;
    snprintf(text, len, "Mono");
    return true;
}

static bool dial_units(uint32_t id, const double * values, char * out, size_t len) {
    if (id == kZ1ParamMasterTune) {
        snprintf(out, len, "%.0f Hz", 420.0 + (values[id] * 40.0));
        return true;
    }

    if ((id >= kZ1ParamUserScale0) && (id <= kZ1ParamUserScale11)) {
        snprintf(out, len, "%+.0f ct", (values[id] * 200.0) - 100.0);
        return true;
    }
    return false;
}

static void z1_panel_init(void) {
    z1_draw_init(gZ1Pages, gZ1PageCount, dial_units, limit_display);

    for (uint32_t i = 0; i < kZ1ParamCount; i++) {
        synthlib_panel_ui_set_default(gZ1Params[i].id, gZ1Params[i].defaultNormalized);
    }

    z1_draw_set_host(&gPatchHost);
}

// notes: a plain-text channel, off until /tmp/z1alike-backdoor exists
static double bd_get(void * user, uint32_t id) {
    return z1_get_param(user, id);
}

static void bd_set(void * user, uint32_t id, double normalized) {
    z1_set_param(user, id, normalized);
    synthlib_plugin_param_edited(user, id, normalized);
}

static bool bd_text(void * user, uint32_t id, double normalized, char * out, size_t len) {
    return z1_param_text(NULL, user, id, normalized, out, len);
}

static bool bd_preset(void * user, int number) {
    if ((number < 1) || (number > preset_banks_count(z1_presets()))) {
        return false;
    }
    (void)preset_banks_refresh(z1_presets());
    z1_load_faded(user, preset_banks_single(z1_presets(), number), "", 0, number);
    return true;
}

static const tSynthLibBackdoor gBackdoor = {
    .params = gZ1Params,     .count  = kZ1ParamCount,
    .get    = bd_get,        .set    = bd_set,       .text  = bd_text,
    .name   = z1_sound_name, .rename = z1_rename,
    .preset = bd_preset,     .save   = z1_save_patch,.init  = z1_init_patch,
};

// About 30 times a second, window or not, so a project's sound reaches the instrument as it opens
static void link_tick(void * inst) {
    tZ1Plugin * t = (tZ1Plugin *)inst;

    hardware_link(t, inst);
    synthlib_hardware_notes_tick(&t->hwNotes, (t->hw.lock >= 0) && (synthlib_plugin_param_value(inst, kZ1ParamHwNotes) >= 0.5),
                                 (int)lround(synthlib_plugin_param_value(inst, kZ1ParamHwDevice) * 15.0));
}

static void z1_panel_sync(void * user) {
    synthlib_backdoor_poll("z1alike", &gBackdoor, user);
    tZ1Plugin * t  = (tZ1Plugin *)user;

    preset_panel_set_user(user);
    z1_draw_set_whole(t->whole);

    if (atomic_exchange(&t->clipped, false)) {
        t->clipUntil = synthlib_now_seconds() + CLIP_HOLD_S;
    }
    z1_draw_set_clip(synthlib_now_seconds() < t->clipUntil);
    z1_draw_set_taps(&t->tapVoices, &t->tapOutput);
    z1_draw_set_link_busy(t->hwBusy);
    synthlib_panel_ui_set_effect(t->through.on, kZ1ParamHwEngine);
    preset_panel_read_tick();
    int         id = hardware_link_identified();    // hardware notes §4

    if (id >= 0) {
        z1_set_param(user, kZ1ParamHwDevice, (double)(id & 0x0F) / 15.0);   // hardware notes §4: the Z1's global channel
        synthlib_plugin_param_edited(user, kZ1ParamHwDevice, (double)(id & 0x0F) / 15.0);
    }

    // another instance's store shows within a second
    if ((synthlib_now_seconds() - t->presetsChecked) >= 1.0) {
        t->presetsChecked = synthlib_now_seconds();
        (void)preset_banks_refresh(z1_presets());
    }
    preset_panel_set_file(t->patchPath, t->patchIndex);   // this instance's, every sync
    preset_panel_set_preset(t->preset, preset_edited(t, user));

    take_start_preset((tZ1Plugin *)user);

    synthlib_panel_ui_sync(user);
}

// z1Params notes §27: a press on the X-Y pad is the pad's until released; anything else is the panel's
static bool panel_press(void * user, double x, double y) {
    if (!synthlib_panel_ui_menu_active() && z1_draw_pad_press(user, x, y)) {
        synthlib_undo_open(user);
        return true;
    }
    // z1Params notes §35: in Unlatch mode a switch is on only while it is held
    static const uint32_t kSwitch[3] = {kZ1ParamSw1, kZ1ParamSw2, kZ1ParamFootSw};
    static const uint32_t kMode[3]   = {kZ1ParamSw1Mode, kZ1ParamSw2Mode, kZ1ParamFootSwMode};
    tZ1Plugin *           t          = (tZ1Plugin *)user;
    double                before[3]  = {t->values[kSwitch[0]], t->values[kSwitch[1]], t->values[kSwitch[2]]};
    bool                  taken      = synthlib_panel_ui_press(user, x, y);

    for (int w = 0; w < 3; w++) {
        t->momentary[w] = taken && (before[w] < 0.5) && (t->values[kSwitch[w]] >= 0.5) && (t->values[kMode[w]] >= 0.5);
    }

    return taken;
}

// z1FrontPanel notes §4
static bool z1_editor_shape(void * inst, tSynthLibEditorShape * shape) {
    const tZ1Plugin * t = (const tZ1Plugin *)inst;

    if (!t->whole) {
        return false;
    }
    shape->defaultWidth = (t->widths[1] > 0.0) ? t->widths[1] : Z1_WHOLE_W;
    shape->minWidth     = Z1_WHOLE_W * 0.65;
    shape->maxWidth     = Z1_WHOLE_W * 2.0;
    shape->aspect       = Z1_WHOLE_W / Z1_WHOLE_H;
    return true;
}

static void z1_view_resized(void * inst, void * view, double width, double height) {
    tZ1Plugin * t = (tZ1Plugin *)inst;

    (void)view;
    (void)height;
    t->widths[t->whole ? 1 : 0] = width;
}

// At the end of a release, with nothing of the panel's still running. A host that refuses leaves its window, and the
// panel is drawn to its width
static void resize_for_layout(tZ1Plugin * t) {
    double width = t->widths[t->whole ? 1 : 0];

    if (t->resize) {
        t->resize = false;
        width     = (width > 0.0) ? width : (t->whole ? Z1_WHOLE_W : Z1_CANVAS_W);
        (void)synthlib_plugin_request_resize(t, width, t->whole ? (width * Z1_WHOLE_H / Z1_WHOLE_W) : (width * Z1_CANVAS_H / Z1_CANVAS_W));
    }
}

static double panel_canvas_width(void * user) {
    return ((const tZ1Plugin *)user)->whole ? Z1_WHOLE_W : Z1_CANVAS_W;
}

static bool panel_keeps_pointer(void * user) {
    return z1_draw_pad_held() || synthlib_panel_ui_keeps_pointer(user);
}

static void panel_drag_to(void * user, double x, double y) {
    if (z1_draw_pad_held()) {
        z1_draw_pad_drag(user, x, y);
    } else {
        synthlib_panel_ui_drag_to(user, x, y);
    }
}

static void panel_release(void * user, double x, double y) {
    if (z1_draw_pad_held()) {
        z1_draw_pad_drag(user, x, y);
        z1_draw_pad_release(user);
        synthlib_undo_commit(user);
    } else {
        static const uint32_t kSwitch[3] = {kZ1ParamSw1, kZ1ParamSw2, kZ1ParamFootSw};
        tZ1Plugin *           t          = (tZ1Plugin *)user;

        synthlib_panel_ui_release(user, x, y);

        for (int w = 0; w < 3; w++) {
            if (t->momentary[w]) {
                t->momentary[w] = false;
                synthlib_panel_ui_edit(user, kSwitch[w], 0.0);
            }
        }
    }
    resize_for_layout((tZ1Plugin *)user);
}

static const tSynthLibPanel gPanel = {
    .canvasWidth    = Z1_CANVAS_W,
    .canvasWidthNow = panel_canvas_width,
    .init           = z1_panel_init,
    .sync           = z1_panel_sync,
    .frame          = synthlib_panel_ui_frame,
    .press          = panel_press,
    .dragBy         = synthlib_panel_ui_drag_by,
    .keepsPointer   = panel_keeps_pointer,
    .dragTo         = panel_drag_to,
    .release        = panel_release,
    .scroll         = synthlib_panel_ui_scroll,
    .key            = synthlib_panel_ui_key,
    .pointer        = z1_draw_set_mouse,
    .menuActive     = synthlib_panel_ui_menu_active,
};

static void * z1_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height) {
    (void)desc;
    z1_view_resized(inst, NULL, width, height);
    return synthlib_panel_view_create(&gPanel, inst, width, height);
}
#endif // SYNTHLIB_NO_EDITOR

// notes §30: what the host plays, to the plug-in and to the linked instrument
static void z1_host_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    synthlib_hardware_notes_key(&((tZ1Plugin *)inst)->hwNotes, note, velocity, sampleOffset);
    z1_note_on(inst, channel, note, velocity, sampleOffset);
}

static void z1_host_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    synthlib_hardware_notes_key(&((tZ1Plugin *)inst)->hwNotes, note, 0.0f, sampleOffset);
    z1_note_off(inst, channel, note, velocity, sampleOffset);
}

static void z1_host_set_param(void * inst, uint32_t id, double normalized) {
    if (id < kZ1ParamCount) {
        synthlib_hardware_notes_control(&((tZ1Plugin *)inst)->hwNotes, &gZ1Params[id], normalized);
    }
    z1_set_param(inst, id, normalized);
}

static void z1_host_param_points(void * inst, uint32_t id, const tSynthLibParamPoint * points, uint32_t count) {
    if (id < kZ1ParamCount) {
        synthlib_hardware_notes_points(&((tZ1Plugin *)inst)->hwNotes, &gZ1Params[id], points, count);
    }
    z1_param_points(inst, id, points, count);
}

static const tSynthLibBus        gOutputs[1] = {{"Out", 2, false, true}};

static const tSynthLibPluginDesc gDescriptor = {
    .name               = "Z1Alike",
    .vendor             = "Chris Purusha",
    .url                = "https://github.com/chrispurusha/AllAlike",
    .email              = "",
    .version            = Z1_VERSION_STRING,

    .isInstrument       = true,
    .vst3SubCategory    = "Instrument|Synth",
    .outputs            = gOutputs,
    .numOutputs         =                                          1,
    .wantsMidiIn        = true,
    .wantsTransport     = true,   // notes §23: the tempo and song position, for the arpeggiator and the synced delay
    .wantsBypass        = true,

    .vst3ProcessorUid   = gProcessorUid,
    .vst3ControllerUid  = gControllerUid,
    .auType             = Z1_AU_TYPE,
    .auSubType          = Z1_AU_SUBTYPE,
    .auManufacturer     = Z1_AU_MANUFACTURER,
    .auVersion          = Z1_AU_VERSION,
    .auBundleId         = Z1_AU_BUNDLE_ID,

    .params             = gZ1Params,
    .numParams          = kZ1ParamCount,

    .editorDefaultWidth = Z1_CANVAS_W,
    .editorMinWidth     = Z1_CANVAS_W * 0.75,
    .editorMaxWidth     = Z1_CANVAS_W * 2.0,
    .editorAspect       = Z1_CANVAS_W / Z1_CANVAS_H,

    .cb                 = {
        .create         = z1_create,
        .destroy        = z1_destroy,
        .prepare        = z1_prepare,
        .latencySamples = z1_latency_samples,
        .setActive      = z1_set_active,
        .setProcessing  = z1_set_processing,
        .reset          = z1_let_go,
        .process        = z1_process_or_mute,
        .noteOn         = z1_host_note_on,
        .noteOff        = z1_host_note_off,
        .setParam       = z1_host_set_param,
        .paramPoints    = z1_host_param_points,
        .getParam       = z1_get_param,
        .paramText      = z1_param_text,
        .getState       = z1_get_state,
        .setState       = z1_set_state,
#ifndef SYNTHLIB_NO_EDITOR
        .createView     = z1_create_view,
        .viewResized    = z1_view_resized,
        .editorShape    = z1_editor_shape,
#endif
    }
};

SYNTHLIB_THROUGH_REGISTER(gDescriptor, "Z1Alike FX", gFxProcessorUid, gFxControllerUid, Z1_AU_FX_SUBTYPE, "z1alike")
