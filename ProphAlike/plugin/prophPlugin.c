/*
 * ProphAlike - a placeholder inspired by the Korg Prophecy, as a VST3 and Audio Unit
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
// Notes: Docs/code-notes/prophPlugin.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "synthlibHeadroom.h"
#include "synthlibHardwareNotes.h"
#include "synthlibThrough.h"
#include "synthlibIdle.h"
#include "synthlibUndo.h"
#include "synthlibPlugin.h"
#include "synthlibKeyRing.h"
#include "synthlibBackdoor.h"
#include "synthlibResample.h"
#include "synthlibLog.h"
#include "synthlibSwapFade.h"
#include "synthlibPanelView.h"
#include "synthlibTypes.h"
#include "inputState.h"
#include "prophDraw.h"
#include "prophParams.h"
#include "prophPatch.h"
#include "prophFx.h"
#include "prophArp.h"
#include "prophHardware.h"
#include "hardwareLinkMenu.h"
#include "synthlibPanelUi.h"
#include "synthlibCtlPoints.h"
#include "pzEffects.h"
#include "prophVoices.h"
#include "synthlibTap.h"
#include "synthlibSynthParts.h"

// touch /tmp/prophalike-log, read /tmp/prophalike.log - see SynthLib's plugin/synthlibLog.h.

#ifndef PROPH_VERSION_STRING
#define PROPH_VERSION_STRING    "0.1.0"
#endif

#ifndef PROPH_AU_VERSION
#define PROPH_AU_VERSION    (0x00000100)
#endif

// THESE MAY NEVER CHANGE: a saved project finds the plug-in by them.
static const uint8_t gProcessorUid[16]    = {0x88, 0x5B, 0xB1, 0xF5, 0x0A, 0x59, 0x44, 0x6F, 0x9B, 0xFB, 0xA4, 0x2B, 0x9D, 0x02, 0xBB, 0xB4};
static const uint8_t gControllerUid[16]   = {0x1B, 0xA4, 0x4D, 0x94, 0xB8, 0x7D, 0x49, 0x39, 0xB0, 0xBB, 0x6F, 0x69, 0x51, 0x7B, 0xE9, 0x7E};
static const uint8_t gFxProcessorUid[16]  = {0x51, 0xF8, 0x49, 0x1F, 0xFB, 0x04, 0x44, 0xCF, 0x8A, 0xDE, 0x66, 0x91, 0x04, 0x4D, 0xBA, 0x87};  // the effect: SynthLib's synthlibThrough
static const uint8_t gFxControllerUid[16] = {0x21, 0x84, 0x32, 0x55, 0x40, 0x50, 0x43, 0xCA, 0x80, 0x2E, 0x58, 0x97, 0x51, 0x94, 0x49, 0x37};

// THESE MUST MATCH do-plugin - the bundle identifier especially
#define FOUR_CC(a, b, c, d)    (((uint32_t)(a) << 24) | ((uint32_t)(b) << 16) | ((uint32_t)(c) << 8) | (uint32_t)(d))
#define PROPH_AU_TYPE            FOUR_CC('a', 'u', 'm', 'u')
#define PROPH_AU_SUBTYPE         FOUR_CC('P', 'r', 'p', 'h')
#define PROPH_AU_FX_SUBTYPE      FOUR_CC('P', 'r', 'p', 'x')
#define PROPH_AU_MANUFACTURER    FOUR_CC('C', 'P', 'u', 'r')
#define PROPH_AU_BUNDLE_ID       "com.chrispurusha.prophalike.au"

// notes §2: a block's notes, played at their own sample when the block renders
#define MAX_EVENTS               (256)
#define KEYS_LET_GO              (64)    // places of the arpeggiator's only a key let go may use

#define DEFAULT_TEMPO            (120.0) // notes §13: until the host gives one
#define CLIP_HOLD_S              (1.5)
#define HOST_CEILING             (0.97675f)
#define TAIL_DROP_FRAMES         (240u)    // notes §18: 5 ms at the engine's rate
#define HOST_CHUNK               (256u)
#define TAIL_FLOOR               (1.0e-5f) // notes §18: -100 dB
#define TAIL_HOLD_SECONDS        (3.0)     // notes §18: that quiet for this long, delay gaps included
#define SLEEP_SECONDS            (3.0)     // notes §21: silent this long with no voice sounding, the engine is not run
#define TAIL_WAIT_MS             (100)     // notes §18: a load gives the audio thread this long to take the tail
#define ENGINE_FRAMES            (4096u)   // notes §12: HOST_CHUNK at a host rate down to 2.5 kHz

typedef struct {
    uint32_t offset;
    uint8_t  note;
    bool     on;
    float    velocity;
} tProphEvent;

// notes §18: what moves the effects - the wah sweep, the pan modulation, the chorus LFO - read from a voice engine
enum {
    kFxDist = 0,
    kFxWah,
    kFxChorus,
    kFxDelay,
    kFxReverb,
    kFxBalances
};

typedef struct {
    int      wahSource, panSource;
    uint32_t chorusLfo;
    double   panIntensity;
    int      balanceSource[kFxBalances], depthSource;      // notes §24a: each Effect Balance's and the Chorus Depth's Mod.Source
    double   balanceIntensity[kFxBalances], depthIntensity;
    double   balance[kFxBalances], depth;                  // the settings they move
} tProphFxSources;

typedef struct {
    tSynthLibTap           tapVoices; // notes §20: the voices before the effects, and what leaves the plug-in, for the panel
    tSynthLibTap           tapOutput;
    tSynthLibHeldNotes     held;
    tProphVoices           voiceSets[2]; // notes §18: the live set and the tail's, swapped at a change of sound
    tProphVoices *         voices;
    tSynthLibResampler     resampler;    // notes §12
    tSynthLibResampler     resamplerR;
    tPzEffects             effects;
    tProphFx               fx; // the program's own effects
    double                 hostRate;
    double                 tempo;
    tSynthLibKeyRing       keys;     // notes §27: the front panel's
    float                  engine[ENGINE_FRAMES];
    float                  engineL[ENGINE_FRAMES], engineR[ENGINE_FRAMES];
    tProphEvent            events[MAX_EVENTS];
    uint32_t               eventCount;
    double                 values[kProphParamCount]; // normalized
    // notes §5: the sound, beyond its parameters - main thread, and the host's state calls
    char                   soundName[PROPH_SINGLE_NAME_LENGTH + 1];
    bool                   haveBase;
    uint8_t                base[PROPH_SINGLE_LENGTH]; // the Single it came from, whose bytes a save keeps
    char                   patchPath[1024];
    int                    patchIndex;                // its place in that file
    int                    preset;                    // from 1, 0 none
    double                 presetsChecked;
    tSynthLibSwapFade      fade;
    _Atomic bool           clipped; // the audio thread saw the ceiling; the panel holds the lamp
    double                 clipUntil;
    // notes §14: the link to the instrument
    tHardwareSender        hw;                  // the link to the instrument, hardwareLink notes §3
    bool                   hwHeld;
    bool                   hwBusy;              // Link on, but another instance has the instrument
    tSynthLibHardwareNotes hwNotes;             // Notes on: what the host plays, to the instrument
    tSynthLibThrough       through;             // the effect: the instrument's own sound, unchanged
    double                 hwFollowedAt;        // hardware notes §5: when the instrument's own edit last came in
    uint8_t                knobAt[PROPH_KNOBS]; // notes §26: where each performance knob last acted, 0-127
    bool                   knobMoved[PROPH_KNOBS];
    _Atomic bool           startPreset;         // notes: a new instance plays A000
    _Atomic int            wantPreset;          // a program change waiting for the fade
    _Atomic uint32_t       edits;               // notes §28: a setting of the voices' own changed, for the audio thread to take
    _Atomic bool           clearEffects;        // notes §15: a new sound starts with empty effects, the old one's echoes gone
    tProphVoices *         tailVoices;          // notes §18: the last sound, playing out beside the new one
    tPzEffects             tailEffects;
    tProphSound            tailSound, lastSound;
    tPzEffectsSound        tailFx, lastFx;
    tProphFx               tailFxState; // notes §18: the old sound's effects, playing out with the tail
    tProphFxSound          tailFxSound, lastFxSound;
    tProphFxSources        tailFxSources, lastFxSources;
    double                 tailGain, lastGain;
    float                  tailChord, lastChord;                             // notes §22: the headroom it was heard with
    float                  dropL[TAIL_DROP_FRAMES], dropR[TAIL_DROP_FRAMES]; // notes §18: a replaced tail's last 5 ms
    uint32_t               dropAt, dropCount;
    bool                   tailOn, haveLast;
    uint32_t               tailQuiet;  // engine frames below TAIL_FLOOR
    uint32_t               outQuiet;   // notes §21: host frames the output has been silent
    _Atomic bool           tailWanted; // a load from the main thread waits for the audio thread to take the tail
    float                  tailEngine[ENGINE_FRAMES], tailL[ENGINE_FRAMES], tailR[ENGINE_FRAMES];
    tSynthLibCtlPoints     ctl;        // notes §17: this block's wheel and bend, each at its frame
    // notes §23: the arpeggiator
    tProphArp              arp;
    uint8_t                arpPatterns[PROPH_ARP_PATTERNS][PROPH_ARP_RECORD];
    bool                   arpTaken[128]; // keys it took, whose release is its too
    bool                   arpWasOn;
    double                 arpTick;       // its clock, in MIDI clocks: the host's song position while it plays
    tProphEvent            arpEvents[MAX_EVENTS];
    uint32_t               arpEventCount;
    double                 arpBlockTick, arpSamplesPerTick;
    uint32_t               arpFrames;
    bool                   hostPlays; // for synthlib_transport_stopped()
} tProphPlugin;

static uint32_t voice_limit(const tProphPlugin * t) {
    return 1u + (uint32_t)lround(t->values[kProphParamVoiceLimit] * (PROPH_MAX_VOICES - 1));
}

// notes §22: a chord's headroom - the mix scaled by Voices^-1/4 (none in mono or at one voice)
static float voices_headroom(const tProphPlugin * t) {
    uint32_t voices = (t->values[kProphParamPolyMode] > 0.5) ? 1u : voice_limit(t);

    return powf((float)voices, -0.25f);
}

static void arp_refresh(tProphPlugin * t, bool tellHost);

static uint8_t knob_position(const tProphPlugin * t, int knob) {
    return (uint8_t)lround(t->values[kProphPPENob1Value + knob] * 127.0);
}

// notes §26: the knobs taken as they stand, not as turned
static void knobs_settle(tProphPlugin * t) {
    for (int k = 0; k < PROPH_KNOBS; k++) {
        t->knobAt[k] = knob_position(t, k);
    }
}

static void link_tick(void * inst);

static void * proph_create(const tSynthLibPluginDesc * desc) {
    tProphPlugin * t = (tProphPlugin *)calloc(1, sizeof(tProphPlugin));

    if (t == NULL) {
        return NULL;
    }
    t->through.on  = !desc->isInstrument;

    for (uint32_t i = 0; i < kProphParamCount; i++) {
        t->values[i] = gProphParams[i].defaultNormalized;
    }

    knobs_settle(t);

    t->hw.lock     = -1;
    synthlib_swap_fade_init(&t->fade);
    preset_banks_refresh(proph_presets());
    t->startPreset = true;

    snprintf(t->soundName, sizeof(t->soundName), "Init");
    t->voices      = &t->voiceSets[0];
    t->tailVoices  = &t->voiceSets[1];
    proph_voices_init(t->voices);
    proph_voices_set_clean(t->voices, t->values[kProphParamAntiAlias] >= 0.5);   // voices notes §17: On unless the host says otherwise
    pz_effects_reset(&t->effects);
    proph_fx_reset(&t->fx);
    proph_voices_init(t->tailVoices);
    t->hostRate    = 48000.0;
    t->tempo       = DEFAULT_TEMPO;
    synthlib_resample_init(&t->resampler, PROPH_ENGINE_HZ, t->hostRate);
    synthlib_resample_init(&t->resamplerR, PROPH_ENGINE_HZ, t->hostRate);
    synthlib_tap_init(&t->tapVoices, PROPH_ENGINE_HZ);
    synthlib_tap_init(&t->tapOutput, t->hostRate);
    proph_voices_set_limit(t->voices, voice_limit(t));
    proph_arp_factory(t->arpPatterns);
    proph_arp_reset(&t->arp);
    arp_refresh(t, false);
#ifndef SYNTHLIB_NO_EDITOR
    proph_hardware_init();
    synthlib_panel_ui_prefs_init("ProphAlike");   // the prefs file, the dial mode and the look
    hardware_link_menu_init("hardwarePort", NULL);
    synthlib_idle_add(t, link_tick);
#endif
    synthlib_log_line("created - ProphAlike %s", PROPH_VERSION_STRING);
    return t;
}

static void proph_destroy(void * inst) {
    synthlib_idle_remove(inst);
    synthlib_hardware_notes_stop(&((tProphPlugin *)inst)->hwNotes);
    synthlib_through_free(&((tProphPlugin *)inst)->through);
    hardware_link_release(&((tProphPlugin *)inst)->hw.lock);
    synthlib_resample_free(&((tProphPlugin *)inst)->resampler);
    synthlib_resample_free(&((tProphPlugin *)inst)->resamplerR);
    free(inst);
}

// notes §5: the plug-in's own state, after the parameters
#define STATE_MAGIC         "TIS1"
#define STATE_LENGTH        (4 + (PROPH_SINGLE_NAME_LENGTH + 1) + 1 + PROPH_SINGLE_LENGTH + 1024 + 2 + 2)
#define STATE_WITH_ARP      (STATE_LENGTH + (PROPH_ARP_PATTERNS * PROPH_ARP_RECORD)) // notes §23: the patterns after, so an older state still reads
#define STATE_WITH_KNOBS    (STATE_WITH_ARP + PROPH_KNOBS)                           // notes §26

static size_t proph_get_state(void * inst, void * out, size_t len) {
    tProphPlugin * t = (tProphPlugin *)inst;
    uint8_t *      o = (uint8_t *)out;

    if ((out == NULL) || (len < STATE_WITH_KNOBS)) {
        return STATE_WITH_KNOBS;
    }
    memcpy(o, STATE_MAGIC, 4);
    o   += 4;
    memcpy(o, t->soundName, PROPH_SINGLE_NAME_LENGTH + 1);
    o   += PROPH_SINGLE_NAME_LENGTH + 1;
    *o++ = t->haveBase ? 1 : 0;
    memcpy(o, t->base, PROPH_SINGLE_LENGTH);
    o   += PROPH_SINGLE_LENGTH;
    memcpy(o, t->patchPath, 1024);
    o   += 1024;
    *o++ = (uint8_t)(t->patchIndex >> 8);
    *o++ = (uint8_t)(t->patchIndex & 0xFF);
    *o++ = (uint8_t)(t->preset >> 8);
    *o++ = (uint8_t)(t->preset & 0xFF);
    memcpy(o, t->arpPatterns, sizeof(t->arpPatterns));
    o   += sizeof(t->arpPatterns);
    memcpy(o, t->knobAt, sizeof(t->knobAt));
    return STATE_WITH_KNOBS;
}

static void proph_set_state(void * inst, const void * data, size_t len) {
    tProphPlugin *  t = (tProphPlugin *)inst;
    const uint8_t * d = (const uint8_t *)data;

    if ((data == NULL) || (len < STATE_LENGTH) || (memcmp(d, STATE_MAGIC, 4) != 0)) {
        return;
    }
    atomic_store(&t->startPreset, false); // a project's sound, not A001
    atomic_store(&t->wantPreset, 0);      // nor a program change still waiting for its fade, which would land on this sound
    synthlib_swap_fade_end(&t->fade);
    atomic_store(&t->clearEffects, true); // notes §15
    d                                     += 4;
    memcpy(t->soundName, d, PROPH_SINGLE_NAME_LENGTH + 1);
    t->soundName[PROPH_SINGLE_NAME_LENGTH] = '\0';
    d                                     += PROPH_SINGLE_NAME_LENGTH + 1;
    t->haveBase                            = (*d++ != 0);
    memcpy(t->base, d, PROPH_SINGLE_LENGTH);
    d                                     += PROPH_SINGLE_LENGTH;
    memcpy(t->patchPath, d, 1024);
    t->patchPath[1023]                     = '\0';
    d                                     += 1024;
    t->patchIndex                          = (d[0] << 8) | d[1];
    t->preset                              = (d[2] << 8) | d[3];
    t->preset                              = ((t->preset >= 1) && (t->preset <= PROPH_MAX_PRESETS)) ? t->preset : 0;
    d                                     += 4;

    if (len >= STATE_WITH_ARP) {
        memcpy(t->arpPatterns, d, sizeof(t->arpPatterns));
    } else {
        proph_arp_factory(t->arpPatterns);
    }
#ifdef SYNTHLIB_NO_EDITOR
    t->values[kProphParamArpStep]          = 0.0; // the step being edited is not saved, and the MPC restores over a playing copy
#endif
    arp_refresh(t, true);

    if (len >= STATE_WITH_KNOBS) {
        memcpy(t->knobAt, d + sizeof(t->arpPatterns), sizeof(t->knobAt));
    } else {   // notes §31: a project from 1.1.1 or before, whose Scale list had sixteen places; it has eleven now
        t->values[kProphPScaleType] = fmin(10.0, (double)lround(t->values[kProphPScaleType] * 15.0)) / 10.0;
        knobs_settle(t);
    }
}

static bool tails(const tProphPlugin * t) {
    return t->values[kProphParamTails] >= 0.5;
}

static void fx_modulate(tProphFxSound * fx, const tProphVoices * v, const tProphSound * sound, const tProphFxSources * src);
static tProphFxSources fx_sources(const tProphPlugin * t);

static void fx_bypass(const tProphPlugin * t, tProphFxSound * fx);

// notes §18: the tail alone, into tailL and tailR
static void tail_voice(tProphPlugin * t, uint32_t need) {
    memset(t->tailEngine, 0, (size_t)need * sizeof(float));
    proph_voices_render(t->tailVoices, &t->tailSound, t->tailEngine, need, t->tailGain);

    tProphFxSound fx = t->tailFxSound; // notes §18: the old sound's effects, moved by the old sound's modulators

    fx_modulate(&fx, t->tailVoices, &t->tailSound, &t->tailFxSources);
    fx_bypass(t, &fx);
    proph_fx_process(&t->tailFxState, &fx, t->tailEngine, t->tailL, t->tailR, need);

    for (uint32_t k = 0; k < need; k++) {
        t->tailL[k] *= t->tailChord;
        t->tailR[k] *= t->tailChord;
    }

    pz_effects_clamp(&t->tailEffects, t->tailL, t->tailR, need, HOST_CEILING);
}

// notes §18: into the engine-rate output, until it has been quiet long enough to be let go
static void tail_render(tProphPlugin * t, uint32_t need) {
    float peak = 0.0f;

    tail_voice(t, need);

    for (uint32_t k = 0; k < need; k++) {
        t->engineL[k] += t->tailL[k];
        t->engineR[k] += t->tailR[k];
        peak           = fmaxf(peak, fmaxf(fabsf(t->tailL[k]), fabsf(t->tailR[k])));
    }

    t->tailQuiet = (peak < TAIL_FLOOR) ? (t->tailQuiet + need) : 0u;
    t->tailOn    = (t->tailQuiet < (uint32_t)(TAIL_HOLD_SECONDS * PROPH_ENGINE_HZ));
}

// notes §18: a tail another is about to replace - its next 5 ms, fading, kept to be played under the new sound
static void tail_drop(tProphPlugin * t) {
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

static void tail_drop_render(tProphPlugin * t, uint32_t need) {
    for (uint32_t k = 0; (k < need) && (t->dropAt < t->dropCount); k++, t->dropAt++) {
        t->engineL[k] += t->dropL[t->dropAt];
        t->engineR[k] += t->dropR[t->dropAt];
    }
}

// notes §18: the sounding voices and their effects carry on with the sound they had, every note let go
static void tail_take(tProphPlugin * t) {
    if (!t->haveLast) {
        return;
    }
    tail_drop(t);

    tProphVoices * old = t->voices;   // notes §18: handed over, not copied - 19 MB is too much for one audio block

    t->voices        = t->tailVoices;
    t->tailVoices    = old;
    proph_voices_all_off(t->voices);
    proph_voices_carry(t->voices, old);
    t->tailEffects   = t->effects;
    t->tailSound     = t->lastSound;
    t->tailFx        = t->lastFx;
    t->tailGain      = t->lastGain;
    t->tailChord     = t->lastChord;
    t->tailFxState   = t->fx;   // notes §18: moved, not copied - the new sound starts with empty effects
    t->tailFxSound   = t->lastFxSound;
    t->tailFxSources = t->lastFxSources;
    proph_fx_reset(&t->fx);
    proph_voices_release_all(t->tailVoices, &t->tailSound);
    t->tailOn        = true;
    t->tailQuiet     = 0u;
}

// notes §12: voices at their own rate, converted to the host's
// notes §21: nothing sounding, no tail, and the output silent long enough for any echo to have died
static bool asleep(const tProphPlugin * t) {
    for (size_t i = 0; i < (sizeof(t->voices->voice) / sizeof(t->voices->voice[0])); i++) {
        if (t->voices->voice[i].active) {
            return false;
        }
    }

    return !t->tailOn && (t->dropAt >= t->dropCount) && (t->outQuiet >= (uint32_t)(SLEEP_SECONDS * t->hostRate));
}

static tProphFxSound fx_sound(const tProphPlugin * t, const tProphSound * sound);

static void render_host(tProphPlugin * t, const tProphSound * sound, float * outL, float * outR, uint32_t frames, double gain) {
    tPzEffectsSound effects = proph_effects_sound(t->values, t->tempo);

    t->lastSound = *sound;   // notes §18: what a tail taken at the next change keeps
    t->lastFx    = effects;
    t->lastGain  = gain;
    t->haveLast  = true;

    while (frames > 0) {
        uint32_t      chunk = (frames < HOST_CHUNK) ? frames : HOST_CHUNK;

        if (asleep(t)) {                                                       // notes §21
            proph_voices_idle(t->voices, sound, 1000.0 * chunk / t->hostRate); // voices notes §50
            memset(outL, 0, chunk * sizeof(float));
            synthlib_tap_write(&t->tapVoices, outL, NULL, chunk);              // notes §21: the scope empties rather than holding its last trace
            synthlib_tap_write(&t->tapOutput, outL, NULL, chunk);

            if (outR != NULL) {
                memset(outR, 0, chunk * sizeof(float));
            }
            outL   += chunk;
            outR    = (outR != NULL) ? (outR + chunk) : NULL;
            frames -= chunk;
            continue;
        }
        uint32_t      need  = synthlib_resample_needed(&t->resampler, chunk);

        memset(t->engine, 0, (size_t)need * sizeof(float));
        proph_voices_render(t->voices, sound, t->engine, need, gain);
        synthlib_tap_write(&t->tapVoices, t->engine, NULL, need); // notes §20

        tProphFxSound fx    = fx_sound(t, sound);                 // fx notes §4: the program's own effects, always

        t->lastFxSound   = fx;                                    // notes §18: what a tail taken at the next change plays through
        t->lastFxSources = fx_sources(t);

        proph_fx_process(&t->fx, &fx, t->engine, t->engineL, t->engineR, need);

        float         chord = voices_headroom(t);                // notes §22: after the effects, which run on the voices' sum

        for (uint32_t i = 0; i < need; i++) {
            t->engineL[i] *= chord;
            t->engineR[i] *= chord;
        }

        pz_effects_clamp(&t->effects, t->engineL, t->engineR, need, HOST_CEILING);

        t->lastChord     = chord;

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
        float discard[HOST_CHUNK];

        synthlib_resample_process(&t->resamplerR, t->engineR, (outR != NULL) ? outR : discard, chunk);

        // the resampler rounds the ceiling's corners a little past it
        float headroom = synthlib_headroom_gain(synthlib_headroom_step(t->values[kProphParamHeadroom]));         // the GLOBAL page's Headroom: 0 dB is the instrument's level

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

static uint32_t proph_latency_samples(void * inst) {
    return ((tProphPlugin *)inst)->resampler.latency;
}

static void proph_prepare(void * inst, const tSynthLibSetup * setup) {
    tProphPlugin * t = (tProphPlugin *)inst;

    t->hostRate = setup->sampleRate;
    t->outQuiet = (uint32_t)(SLEEP_SECONDS * t->hostRate);   // notes §21: a plug-in that has played nothing starts asleep
    synthlib_resample_init(&t->resampler, PROPH_ENGINE_HZ, t->hostRate);
    synthlib_resample_init(&t->resamplerR, PROPH_ENGINE_HZ, t->hostRate);
    synthlib_tap_init(&t->tapOutput, t->hostRate);

    if (setup->offline) {
        atomic_store(&t->startPreset, false);   // an offline render plays what it is given
    }
    synthlib_hardware_notes_prepare(&t->hwNotes, setup);
    synthlib_through_prepare(&t->through, setup);
}

static void proph_set_active(void * inst, bool active) {
    (void)active;
    ((tProphPlugin *)inst)->eventCount = 0;
    proph_voices_all_off(((tProphPlugin *)inst)->voices);
    synthlib_hardware_notes_stop(&((tProphPlugin *)inst)->hwNotes);
}

// a host may stop without switching off, or ask for silence: no key stays down here or on the linked instrument
static void proph_let_go(void * inst) {
    proph_set_active(inst, false);
}

static void proph_set_processing(void * inst, bool running) {
    (void)running;
    proph_let_go(inst);
}

static void proph_set_param(void * inst, uint32_t id, double normalized);

// combOsc notes §9: the Comb's controls for OSC n
#define COMB_SOUND(v, n)    {                                                                            \
       .inputForm        = (int)lround((v)[kProphPOsc ## n ## CombFilterOSCInputWaveForm] * 2.0),        \
       .noiseLevel       = (v)[kProphPOsc ## n ## CombFilterOSCNoiseLevel] * 99.0,                       \
       .inputLevel       = (v)[kProphPOsc ## n ## CombFilterOSCInputWaveLevel] * 99.0,                   \
       .inputGain        = (v)[kProphPOsc ## n ## CombFilterOSCInputGain] * 99.0,                        \
       .feedback         = (v)[kProphPOsc ## n ## CombFilterOSCCombFilterFeedback] * 99.0,               \
       .loopLpf          = (v)[kProphPOsc ## n ## CombFilterOSCLoopLPFFrequency] * 99.0,                 \
       .feedbackEg       = (int)lround((v)[kProphPOsc ## n ## CombFilterOSCFeedbackModEG] * 5.0),        \
       .feedbackEgAmount = ((v)[kProphPOsc ## n ## CombFilterOSCFeedbackModEGIntensity] * 198.0) - 99.0, \
       .feedbackSource   = (int)lround((v)[kProphPOsc ## n ## CombFilterOSCFeedbackModSource] * 111.0),  \
       .feedbackAmount   = ((v)[kProphPOsc ## n ## CombFilterOSCFeedbackModIntensity] * 198.0) - 99.0,   \
}

static double plain(const tProphPlugin * t, int id) {   // a parameter in its panel units
    return gProphParams[id].plainMin + (t->values[id] * (gProphParams[id].plainMax - gProphParams[id].plainMin));
}

static int chosen(const tProphPlugin * t, int id) {
    return (int)lround(plain(t, id));
}

// fx notes: the program's effects, from its own parameters
static tProphFxSources fx_sources(const tProphPlugin * t) {
    return (tProphFxSources){
        .wahSource        = chosen(t, kProphPWahSweepSource),
        .panSource        = chosen(t, kProphPOutputPanpotModSource),
        .chorusLfo        = (uint32_t)chosen(t, kProphPChorusFlangerLFOSelect),
        .panIntensity     = plain(t, kProphPOutputPanpotModIntensity) / 99.0,
        .balanceSource    = {
            chosen(t, kProphPDistortionEffectBalanceModSource),    chosen(t, kProphPWahEffectBalanceModSource),
            chosen(t, kProphPChorusFlangerEffectBalanceModSource), chosen(t, kProphPDelayEffectBalanceModSource),
            chosen(t, kProphPReverbEffectBalanceModSource)
        },
        .balanceIntensity = {
            plain(t, kProphPDistortionEffectBalanceModIntensity),    plain(t, kProphPWahEffectBalanceModIntensity),
            plain(t, kProphPChorusFlangerEffectBalanceModIntensity), plain(t, kProphPDelayEffectBalanceModIntensity),
            plain(t, kProphPReverbEffectBalanceModIntensity)
        },
        .balance          = {
            plain(t, kProphPDistortionEffectBalance), plain(t, kProphPWahEffectBalance), plain(t, kProphPChorusFlangerEffectBalance),
            plain(t, kProphPDelayEffectBalance),      plain(t, kProphPReverbEffectBalance)
        },
        .depthSource      = chosen(t, kProphPChorusFlangerDepthModSource),
        .depthIntensity   = plain(t, kProphPChorusFlangerDepthModIntensity),
        .depth            = plain(t, kProphPChorusFlangerDepth),
    };
}

// notes §24a: a 0..99 setting as the instrument's fraction, 50 exactly a half, signed
static double fx_fraction(double v) {
    double a = fmin(99.0, fabs(v));
    double f = (fabs(a - 50.0) < 1e-9) ? 0.5 : (a / 99.0);

    return (v < 0.0) ? -f : f;
}

// notes §24a: setting + fraction(Intensity) x source, in the setting's own range
static double fx_moved(double setting, double intensity, int source, double top, const tProphVoices * v, const tProphSound * sound) {
    if ((source == 0) || (intensity == 0.0)) {
        return setting;
    }
    return fmin(top, fmax(0.0, setting + (fx_fraction(intensity) * top * proph_voices_mod_source(v, sound, source))));
}

// the parts of the effect settings that move with a voice engine's modulators
static void fx_modulate(tProphFxSound * fx, const tProphVoices * v, const tProphSound * sound, const tProphFxSources * src) {
    fx->panMod      = src->panIntensity * proph_voices_mod_source(v, sound, src->panSource);
    fx->wahSweep    = proph_voices_mod_source(v, sound, src->wahSource);
    fx->chorusLfo   = proph_voices_mod_lfo(v, src->chorusLfo);

    double * balance[kFxBalances] = {&fx->distBalance, &fx->wahBalance, &fx->chorusBalance, &fx->delayBalance, &fx->reverbBalance};

    for (int b = 0; b < kFxBalances; b++) {
        *balance[b] = fx_moved(src->balance[b], src->balanceIntensity[b], src->balanceSource[b], 100.0, v, sound);
    }

    fx->chorusDepth = 99.0 * fx_moved(fx_fraction(src->depth), src->depthIntensity, src->depthSource, 1.0, v, sound);
}

// notes §25: the GLOBAL page's Effects Bypass takes every effect's balance to 0; the EQ, pan and level stay
static void fx_bypass(const tProphPlugin * t, tProphFxSound * fx) {
    if (t->values[kProphParamEffectsBypass] >= 0.5) {
        fx->distBalance   = 0.0;
        fx->wahBalance    = 0.0;
        fx->chorusBalance = 0.0;
        fx->delayBalance  = 0.0;
        fx->reverbBalance = 0.0;
    }
}

static tProphFxSound fx_sound(const tProphPlugin * t, const tProphSound * sound) {
    tProphFxSources src = fx_sources(t);
    tProphFxSound   fx  = (tProphFxSound){
        .eqHighFreq     = plain(t, kProphP2BandPEQHighFreq),
        .eqHighQ        = plain(t, kProphP2BandPEQHighQ),
        .eqHighGain     = plain(t, kProphP2BandPEQHighGain),
        .eqLowFreq      = plain(t, kProphP2BandPEQLowFreq),
        .eqLowQ         = plain(t, kProphP2BandPEQLowQ),
        .eqLowGain      = plain(t, kProphP2BandPEQLowGain),
        .pan            = plain(t, kProphPOutputPanpot),
        .wahLow         = plain(t, kProphPWahLowFrequency),
        .wahHigh        = plain(t, kProphPWahHighFrequency),
        .wahResonance   = plain(t, kProphPWahResonance),
        .wahLevel       = plain(t, kProphPWahLevel),
        .wahBalance     = plain(t, kProphPWahEffectBalance),
        .wahDown        = chosen(t, kProphPWahSweepDirection) != 0,
        .delayOn        = chosen(t, kProphPDelayReverbSelect) == 0,
        .delayTime      = plain(t, kProphPDelayTime),
        .delayFeedback  = plain(t, kProphPDelayFeedback),
        .delayDamp      = plain(t, kProphPDelayHighDump),
        .delayBalance   = plain(t, kProphPDelayEffectBalance),
        .chorusTime     = plain(t, kProphPChorusFlangerDelayTime),
        .chorusDepth    = plain(t, kProphPChorusFlangerDepth),
        .chorusFeedback = plain(t, kProphPChorusFlangerFeedback),
        .chorusBalance  = plain(t, kProphPChorusFlangerEffectBalance),
        .distGain       = plain(t, kProphPDistortionGain),
        .distTone       = plain(t, kProphPDistortionTone),
        .distLevel      = plain(t, kProphPDistortionLevel),
        .distBalance    = plain(t, kProphPDistortionEffectBalance),
        .reverbPreDelay = plain(t, kProphPReverbPreDelay),
        .reverbTime     = plain(t, kProphPReverbTime),
        .reverbDamp     = plain(t, kProphPReverbHighDump),
        .reverbBalance  = plain(t, kProphPReverbEffectBalance),
        .level          = t->values[kProphParamVolume] * 127.0,   // fx notes §11
        .voiceGain      = proph_volume_gain(t->values[kProphParamVolume]),
    };

    fx_modulate(&fx, t->voices, sound, &src);
    fx_bypass(t, &fx);
    return fx;
}

// modulators notes: EG n and LFO n; voices notes §22: OSC n's pitch modulation
#define EG_SOUND(t, n)     {                                                                                                              \
       .start         = plain(t, kProphPEG ## n ## StartLevel) / 99.0, .attackLevel = plain(t, kProphPEG ## n ## AttackLevel) / 99.0,     \
       .breakPoint    = plain(t, kProphPEG ## n ## BreakPoint) / 99.0, .sustain = plain(t, kProphPEG ## n ## SustainLevel) / 99.0,        \
       .releaseLevel  = plain(t, kProphPEG ## n ## ReleaseLevel) / 99.0,                                                                  \
       .attack        = (uint32_t)chosen(t, kProphPEG ## n ## AttackTime), .decay = (uint32_t)chosen(t, kProphPEG ## n ## DecayTime),     \
       .slope         = (uint32_t)chosen(t, kProphPEG ## n ## SlopeTime), .release = (uint32_t)chosen(t, kProphPEG ## n ## ReleaseTime),  \
       .velocityLevel = plain(t, kProphPEG ## n ## VelocityControlLevel),                                                                 \
       .velocityTime  = {plain(t, kProphPEG ## n ## VelocityControlAttackTime), plain(t, kProphPEG ## n ## VelocityControlDecayTime),     \
                         plain(t,  kProphPEG ## n ## VelocityControlSlopeTime),  plain(t, kProphPEG ## n ## VelocityControlReleaseTime)}, \
       .keyTime       = {plain(t, kProphPEG ## n ## TimeKBDTRKAttackTime), plain(t, kProphPEG ## n ## TimeKBDTRKDecayTime),               \
                         plain(t,       kProphPEG ## n ## TimeKBDTRKSlopeTime),  plain(t, kProphPEG ## n ## TimeKBDTRKReleaseTime)},      \
}
#define LFO_SOUND(t, n)    {                                                                                                                      \
       .wave       = (uint32_t)chosen(t, kProphPLFO ## n ## WaveForm), .keySync = chosen(t, kProphPLFO ## n ## KeySyncSW) != 0,                   \
       .mode       = (uint32_t)chosen(t, kProphPLFO ## n ## Mode), .frequency = (uint32_t)chosen(t, kProphPLFO ## n ## Frequency),                \
       .offset     = plain(t, kProphPLFO ## n ## Offset) / 99.0, .delay = (uint32_t)chosen(t, kProphPLFO ## n ## Delay),                          \
       .fade       = chosen(t, kProphPLFO ## n ## FadeIn),                                                                                        \
       .ampSource  = chosen(t, kProphPLFO ## n ## AmplitudeModSource), .ampIntensity = plain(t, kProphPLFO ## n ## AmplitudeModIntensity),        \
       .keyTrack   = (int32_t)lround(plain(t, kProphPLFO ## n ## FrequencyKBDTRK)), .freqCc1 = plain(t, kProphPLFO ## n ## FrequencyCCn1Control), \
       .freqSource = chosen(t, kProphPLFO ## n ## FrequencyModSource), .freqIntensity = plain(t, kProphPLFO ## n ## FrequencyModIntensity),       \
}
#define PITCH_MOD(t, n)    {                                                                                                             \
       .lfo    = (uint32_t)chosen(t, kProphPOSC ## n ## PitchModLFO), .lfoIntensity = plain(t, kProphPOSC ## n ## PitchModLFOIntensity), \
       .lfoCc1 = plain(t, kProphPOSC ## n ## PitchModLFOIntCCn1Control), .lfoAt = plain(t, kProphPOSC ## n ## PitchModLFOIntATControl),  \
       .source = (uint32_t)chosen(t, kProphPOSC ## n ## PitchModSrource), .intensity = plain(t, kProphPOSC ## n ## PitchModIntensity),   \
}

// vpmOsc notes §4: the VPM's controls for OSC n; a selector becomes its mod source number
#define VPM_SOUND(t, n)    {                                                                       \
       .carrierWave         = chosen(t, kProphPOsc ## n ## VPMOSCCarrierWave),                     \
       .carrierLevel        = plain(t, kProphPOsc ## n ## VPMOSCCarrierLevel),                     \
       .carrierEg           = chosen(t, kProphPOsc ## n ## VPMOSCCarrierLevelModEG) + 1,           \
       .carrierEgAmount     = plain(t, kProphPOsc ## n ## VPMOSCCarrierLevelModEGIntensity),       \
       .carrierSource       = chosen(t, kProphPOsc ## n ## VPMOSCCarrierLevelModSource),           \
       .carrierAmount       = plain(t, kProphPOsc ## n ## VPMOSCCarrierLevelModIntensity),         \
       .tableShape          = plain(t, kProphPOsc ## n ## VPMOSCCarrierTableShape),                \
       .shapeLfo            = chosen(t, kProphPOsc ## n ## VPMOSCCarrierTableShapeModLFO) + 7,     \
       .shapeLfoAmount      = plain(t, kProphPOsc ## n ## VPMOSCCarrierTableShapeModLFOIntensity), \
       .shapeSource         = chosen(t, kProphPOsc ## n ## VPMOSCCarrierTableShapeModSource),      \
       .shapeAmount         = plain(t, kProphPOsc ## n ## VPMOSCCarrierTableShapeModIntensity),    \
       .feedback            = plain(t, kProphPOsc ## n ## VPMOSCCarrierFeedbackGain),              \
       .semitone            = plain(t, kProphPOsc ## n ## VPMOSCModulatorFrequencySemiTone),       \
       .fine                = plain(t, kProphPOsc ## n ## VPMOSCModulatorFrequencyFineTune),       \
       .keyTrack            = plain(t, kProphPOsc ## n ## VPMOSCModulatorPitchKeyboardTrack),      \
       .pitchSource         = chosen(t, kProphPOsc ## n ## VPMOSCModulatorPitchModSource),         \
       .pitchAmount         = plain(t, kProphPOsc ## n ## VPMOSCModulatorPitchModIntensity),       \
       .modulatorWave       = chosen(t, kProphPOsc ## n ## VPMOSCModulatorWave),                   \
       .modulatorLevel      = plain(t, kProphPOsc ## n ## VPMOSCModulatorLevel),                   \
       .modulatorEg         = chosen(t, kProphPOsc ## n ## VPMOSCModulatorLevelModEG) + 1,         \
       .modulatorEgAmount   = plain(t, kProphPOsc ## n ## VPMOSCModulatorLevelModEGInt),           \
       .modulatorEgKeyTrack = plain(t, kProphPOsc ## n ## VPMOSCModulatorLevelModEGIntKTrk),       \
       .modulatorSource     = chosen(t, kProphPOsc ## n ## VPMOSCModulatorLevelModSource),         \
       .modulatorAmount     = plain(t, kProphPOsc ## n ## VPMOSCModulatorLevelModIntensity),       \
}

// modOsc notes §4: MOD's controls (OSC 2 only); its EG selector becomes a mod source number
static tProphModOscSound mod_sound(const tProphPlugin * t) {
    tProphModOscSound s = {
        .type          = chosen(t, kProphPOsc2ModOSCModulationType),
        .input         = chosen(t, kProphPOsc2ModOSCInputSelect),
        .ringCarrier   = chosen(t, kProphPOsc2ModOSCRingCarrierSelect),
        .crossCarrier  = chosen(t, kProphPOsc2ModOSCCrossCarrierSelect),
        .depth         = plain(t,  kProphPOsc2ModOSCCrossModulationDepth),
        .depthEg       = chosen(t, kProphPOsc2ModOSCCrossModDepthModEG) + 1,
        .depthEgAmount = plain(t,  kProphPOsc2ModOSCCrossModDepthModEGIntensity),
        .depthSource   = chosen(t, kProphPOsc2ModOSCCrossModDepthModSource),
        .depthAmount   = plain(t,  kProphPOsc2ModOSCCrossModDepthModIntensity),
        .slaveWave     = chosen(t, kProphPOsc2ModOSCSyncSlaveWaveSelect),
        .syncShape     = plain(t,  kProphPOsc2ModOSCSyncModulatorShape),
    };

    return s;
}

static int osc_set(const tProphPlugin * t) {
    return (int)lround(t->values[kProphPOSCSet] * gProphParams[kProphPOSCSet].stepCount);
}

// reedOsc notes §3: the Reed's controls
static tProphReedOscSound reed_sound(const tProphPlugin * t) {
    return (tProphReedOscSound){
        .instrumentType      = (int)lround(plain(t, kProphPOsc1ReedOSCInstrumentType)),
        .pressureEg          = chosen(t, kProphPOsc1ReedOSCPressureEG),
        .pressureEgAmount    = plain(t, kProphPOsc1ReedOSCPressureEGIntensity),
        .pressureEgModSource = chosen(t, kProphPOsc1ReedOSCPressureEGIntModSource),
        .pressureEgModAmount = plain(t, kProphPOsc1ReedOSCPressureEGIntModIntensity),
        .pressureLfo         = (int)lround(plain(t, kProphPOsc1ReedOSCPressureLFO)),
        .pressureLfoAmount   = plain(t, kProphPOsc1ReedOSCPressureLFOIntensity),
        .pressureSource      = chosen(t, kProphPOsc1ReedOSCPressureModSource),
        .pressureAmount      = plain(t, kProphPOsc1ReedOSCPressureModIntensity),
        .reedSource          = chosen(t, kProphPOsc1ReedOSCReedModSource),
        .reedAmount          = plain(t, kProphPOsc1ReedOSCReedModIntensity),
        .noiseLevel          = plain(t, kProphPOsc1ReedOSCNoiseLevel),
    };
}

// brassOsc notes §4: the Brass's controls
static tProphBrassOscSound brass_sound(const tProphPlugin * t) {
    return (tProphBrassOscSound){
        .instrumentType      = (int)lround(plain(t, kProphPOsc1BrassOSCInstrumentType)),
        .pressureEg          = chosen(t, kProphPOsc1BrassOSCPressureEG),
        .pressureEgAmount    = plain(t, kProphPOsc1BrassOSCPressureEGIntensity),
        .pressureEgModSource = chosen(t, kProphPOsc1BrassOSCPressureEGIntModSource),
        .pressureEgModAmount = plain(t, kProphPOsc1BrassOSCPressureEGIntModIntensity),
        .pressureLfo         = (int)lround(plain(t, kProphPOsc1BrassOSCPressureLFO)),
        .pressureLfoAmount   = plain(t, kProphPOsc1BrassOSCPressureLFOIntensity),
        .pressureSource      = chosen(t, kProphPOsc1BrassOSCPressureModSource),
        .pressureAmount      = plain(t, kProphPOsc1BrassOSCPressureModIntensity),
        .lip                 = plain(t, kProphPOsc1BrassOSCLipCharactor),
        .lipSource           = chosen(t, kProphPOsc1BrassOSCLipCharactorModSource),
        .lipAmount           = plain(t, kProphPOsc1BrassOSCLipCharactorModIntensity),
        .bellType            = chosen(t, kProphPOsc1BrassOSCBellType),
        .bellTone            = plain(t, kProphPOsc1BrassOSCBellTone),
        .bellResonance       = plain(t, kProphPOsc1BrassOSCBellResonance),
        .noiseLevel          = plain(t, kProphPOsc1BrassOSCNoiseLevel),
    };
}

// pluckOsc notes §2: the Pluck's controls
static tProphPluckOscSound pluck_sound(const tProphPlugin * t) {
    return (tProphPluckOscSound){
        .attackLevel     = plain(t, kProphPOsc1PluckOSCAttackLevel), .attackLevelVelocity = plain(t, kProphPOsc1PluckOSCAttackLevelVelocityControl),
        .noiseLevel      = plain(t, kProphPOsc1PluckOSCAttackNoiseLevel), .noiseLevelVelocity = plain(t, kProphPOsc1PluckOSCAttackNoiseLevelVelControl),
        .noiseFilterType = chosen(t, kProphPOsc1PluckOSCAttackNoiseFilterType),
        .noiseFc         = plain(t, kProphPOsc1PluckOSCAttackNoiseFilterFc), .noiseFcVelocity = plain(t, kProphPOsc1PluckOSCAttackNoiseFilterFcVelCtl),
        .noiseResonance  = plain(t, kProphPOsc1PluckOSCAttackNoiseFilterResonance),
        .curveUp         = plain(t, kProphPOsc1PluckOSCAttackCurveUp), .curveUpVelocity = plain(t, kProphPOsc1PluckOSCAttackCurveUpVelocityCtl),
        .curveDown       = plain(t, kProphPOsc1PluckOSCAttackCurveDown), .curveDownVelocity = plain(t, kProphPOsc1PluckOSCAttackCurveDownVelocityCtl),
        .edge            = plain(t, kProphPOsc1PluckOSCAttackEdge),
        .position        = plain(t, kProphPOsc1PluckOSCStringPosition), .positionVelocity = plain(t, kProphPOsc1PluckOSCStringPositionVelocityCtl),
        .positionSource  = chosen(t, kProphPOsc1PluckOSCStringPositionModSource),
        .positionAmount  = plain(t, kProphPOsc1PluckOSCStringPositionModIntensity),
        .loss            = plain(t, kProphPOsc1PluckOSCStringLoss), .lossTrack = plain(t, kProphPOsc1PluckOSCStringLossKeyboardTrack),
        .lossSource      = chosen(t, kProphPOsc1PluckOSCStringLossModSource),
        .lossAmount      = plain(t, kProphPOsc1PluckOSCStringLossModIntensity),
        .inharmonicity   = plain(t, kProphPOsc1PluckOSCInharmonicityAmount), .inharmonicityTrack = plain(t, kProphPOsc1PluckOSCInharmonicityKeyboardTrack),
        .decay           = plain(t, kProphPOsc1PluckOSCDecay), .decayTrack = plain(t, kProphPOsc1PluckOSCDecayKeyboardTrack),
        .release         = plain(t, kProphPOsc1PluckOSCRelease), .releaseTrack = plain(t, kProphPOsc1PluckOSCReleaseKeyboardTrack),
    };
}

// prophVoices notes §29 (voices): OSC n's wave shaper
#define SHAPER_SOUND(t, n)                 {                                          \
       .inputGain      = plain(t, kProphPOSC ## n ## WaveShapeInputGain),             \
       .offset         = plain(t, kProphPOSC ## n ## WaveShapeInputOffset),           \
       .feedback       = plain(t, kProphPOSC ## n ## WaveShapeFeedbackLevel),         \
       .crossLoop      = plain(t, kProphPOSC ## n ## WaveShapeCrossLoopLevel),        \
       .shape          = plain(t, kProphPOSC ## n ## WaveShape),                      \
       .outputGain     = plain(t, kProphPOSC ## n ## WaveShapeOutputGain),            \
       .thruGain       = plain(t, kProphPOSC ## n ## WaveShapeThruGain),              \
       .gainIntensity  = plain(t, kProphPOSC ## n ## WaveShapeInputGainModIntensity), \
       .shapeIntensity = plain(t, kProphPOSC ## n ## WaveShapeModIntensity),          \
       .gainSource     = chosen(t, kProphPOSC ## n ## WaveShapeInputGainModSource),   \
       .shapeSource    = chosen(t, kProphPOSC ## n ## WaveShapeModSource),            \
       .table          = chosen(t, kProphPOSC ## n ## WaveShapeTableSelect),          \
}

#define MIX_LEVEL(t, level_, name, out)    {                                              \
       .level     = (level_),                                                             \
       .intensity = plain(t, kProphP ## name ## MixerOutput ## out ## LevelModIntensity), \
       .source    = chosen(t, kProphP ## name ## MixerOutput ## out ## LevelModSource),   \
}

static tProphSound make_sound(const tProphPlugin * t) {
    bool        brass = proph_osc_set_model(osc_set(t), 1) == kProphModelBrass;
    bool        reed  = proph_osc_set_model(osc_set(t), 1) == kProphModelReed;
    tProphSound sound = (tProphSound){
        .std               = {
            .pulse     = t->values[kProphParamStdWave] >= 0.5,
            .edge      = t->values[kProphParamStdEdge] * 99.0,
            .waveLevel = t->values[kProphParamStdWaveLevel] * 99.0,
            .rampLevel = t->values[kProphParamStdRampLevel] * 99.0,
            .waveForm  = (t->values[kProphParamStdWaveForm] * 198.0) - 99.0,
        },
        .std2              = {  // voices notes §33
            .pulse     = chosen(t, kProphPOsc2StdOSCWaveSelect) != 0,
            .edge      = plain(t,  kProphPOsc2StdOSCWaveEdge),
            .waveLevel = plain(t,  kProphPOsc2StdOSCWaveLevel),
            .rampLevel = plain(t,  kProphPOsc2StdOSCRampWaveLevel),
            .waveForm  = plain(t,  kProphPOsc2StdOSCWaveForm),
        },
        .std2On            = proph_osc_set_model(osc_set(t), 2) == kProphModelStd,
        .comb              = {COMB_SOUND(t->values, 1), COMB_SOUND(t->values, 2)},
        .mod               = mod_sound(t),
        .sub               = {
            .source   = chosen(t, kProphPSubOSCPitchSource),
            .semitone = plain(t,  kProphPSubOSCRelativeSemiTone),
            .fine     = plain(t,  kProphPSubOSCRelativeFineTune),
            .wave     = chosen(t, kProphPSubOSCWaveForm),
        },
        .shaper            = {SHAPER_SOUND(t, 1), SHAPER_SOUND(t, 2)},
        .feedbackOut1      = plain(t, kProphPFeedbackMixerOutput1Level),
        .feedbackOut2      = plain(t, kProphPFeedbackMixerOutput2Level),
        .mix               = {  // prophVoices notes §31
            {MIX_LEVEL(t, t->values[kProphParamOsc1Mix] * 99.0, OSC1,                                    1), MIX_LEVEL(t, plain(t,     kProphPOSC1MixerOutput2Level), OSC1,                              2)},
            {MIX_LEVEL(t, plain(t,                              kProphPOSC2MixerOutput1Level),     OSC2,              1), MIX_LEVEL(t, plain(t,                       kProphPOSC2MixerOutput2Level),     OSC2, 2)},
            {MIX_LEVEL(t, plain(t,                              kProphPSubOSCMixerOutput1Level),   SubOSC,            1), MIX_LEVEL(t, plain(t,                       kProphPSubOSCMixerOutput2Level),   SubOSC, 2)},
            {MIX_LEVEL(t, plain(t,                              kProphPNoiseMixerOutput1Level),    Noise,             1), MIX_LEVEL(t, plain(t,                       kProphPNoiseMixerOutput2Level),    Noise, 2)},
            {MIX_LEVEL(t, plain(t,                              kProphPFeedbackMixerOutput1Level), Feedback,          1), MIX_LEVEL(t, plain(t,                       kProphPFeedbackMixerOutput2Level), Feedback, 2)},
        },
        .noiseLpf          = plain(t, kProphPNoiseLPFFrequency),
        .noiseLpfTrack     = plain(t, kProphPNoiseLPFFrequencyKBDTRK),
        .osc2Out1          = plain(t, kProphPOSC2MixerOutput1Level),
        .subOut1           = plain(t, kProphPSubOSCMixerOutput1Level),
        .eg                = {EG_SOUND(t, 1), EG_SOUND(t, 2), EG_SOUND(t, 3), EG_SOUND(t, 4)},
        .modLfo            = {LFO_SOUND(t, 1), LFO_SOUND(t, 2), LFO_SOUND(t, 3), LFO_SOUND(t, 4)},
        .pitchMod          = {PITCH_MOD(t, 1), PITCH_MOD(t, 2)},
        .formMod           = {
            .lfo    = (uint32_t)chosen(t, kProphPOsc1StdOSCWaveFormModLFO),    .lfoIntensity = plain(t, kProphPOsc1StdOSCWaveFormModLFOIntensity),
            .source = (uint32_t)chosen(t, kProphPOsc1StdOSCWaveFormModSource), .intensity    = plain(t, kProphPOsc1StdOSCWaveFormModIntensity),
        },
        .formMod2          = {
            .lfo    = (uint32_t)chosen(t, kProphPOsc2StdOSCWaveFormModLFO),    .lfoIntensity = plain(t, kProphPOsc2StdOSCWaveFormModLFOIntensity),
            .source = (uint32_t)chosen(t, kProphPOsc2StdOSCWaveFormModSource), .intensity    = plain(t, kProphPOsc2StdOSCWaveFormModIntensity),
        },
        .pitchEg           = {  // voices notes §34: EG 1-4's law, its sustain at 0
            .start         = plain(t,            kProphPPitchEGStartLevel) / 99.0,    .attackLevel  = plain(t,            kProphPPitchEGAttackLevel) / 99.0,
            .breakPoint    = plain(t,            kProphPPitchEGBreakPoint) / 99.0,    .releaseLevel = plain(t,            kProphPPitchEGReleaseLevel) / 99.0,
            .attack        = (uint32_t)chosen(t, kProphPPitchEGAttackTime),           .decay        = (uint32_t)chosen(t, kProphPPitchEGDecayTime),
            .slope         = (uint32_t)chosen(t, kProphPPitchEGSlopeTime),            .release      = (uint32_t)chosen(t, kProphPPitchEGReleaseTime),
            .velocityLevel = plain(t,            kProphPPitchEGVelocityControlLevel),
            .velocityTime  = {
                plain(t, kProphPPitchEGVelocityControlTime), plain(t, kProphPPitchEGVelocityControlTime),
                plain(t, kProphPPitchEGVelocityControlTime), plain(t, kProphPPitchEGVelocityControlTime)
            },
            .keyTime       = {
                plain(t, kProphPPitchEGKBDTRKTime), plain(t, kProphPPitchEGKBDTRKTime),
                plain(t, kProphPPitchEGKBDTRKTime), plain(t, kProphPPitchEGKBDTRKTime)
            },
        },
        .pitchEgKeyLevel   = plain(t, kProphPPitchEGKBDTRKLevel),
        .bendUp            = plain(t, kProphPPitchBenderIntensityPlusX),  // voices notes §36
        .bendDown          = plain(t, kProphPPitchBenderIntensityMinusX),
        .bendStepUp        = (uint32_t)chosen(t, kProphPPitchBenderStepPlusX),
        .bendStepDown      = (uint32_t)chosen(t, kProphPPitchBenderStepMinusX),
        .atBend            = plain(t, kProphPAfterTouchBending),
        .freqOffset        = {plain(t, kProphPOSC1FrequencyOffset) * 0.1, plain(t, kProphPOSC2FrequencyOffset) * 0.1},  // voices notes §37
        .slopeLowKey       = {(uint32_t)chosen(t, kProphPOSC1PitchSlopeLowKey), (uint32_t)chosen(t, kProphPOSC2PitchSlopeLowKey)},
        .slopeHighKey      = {(uint32_t)chosen(t, kProphPOSC1PitchSlopeHighKey), (uint32_t)chosen(t, kProphPOSC2PitchSlopeHighKey)},
        .slopeLower        = {plain(t, kProphPOSC1PitchSlopeLowerSlope), plain(t, kProphPOSC2PitchSlopeLowerSlope)},
        .slopeHigher       = {plain(t, kProphPOSC1PitchSlopeHigherSlope), plain(t, kProphPOSC2PitchSlopeHigherSlope)},
        .scaleType         = (uint32_t)chosen(t, kProphPScaleType),  // voices notes §39
        .scaleKey          = (uint32_t)chosen(t, kProphPScaleKey),
        .filter1Mod        = {
            .eg             = (uint32_t)chosen(t, kProphPFilter1CutoffFrequencyModEG),                .egIntensity     = plain(t,            kProphPFilter1CutoffFrequencyModEGInt),
            .lfo            = (uint32_t)chosen(t, kProphPFilter1CutoffFrequencyModLFO),               .lfoIntensity    = plain(t,            kProphPFilter1CutoffFrequencyModLFOInt),
            .source         = (uint32_t)chosen(t, kProphPFilter1CutoffFrequencyModSource),            .intensity       = plain(t,            kProphPFilter1CutoffFrequencyModIntensity),
            .lowKey         = (uint32_t)chosen(t, kProphPFilter1CutoffFrequencyKBDTRKLowKey),         .highKey         = (uint32_t)chosen(t, kProphPFilter1CutoffFrequencyKBDTRKHighKey),
            .lowerIntensity = plain(t,            kProphPFilter1CutoffFrequencyKBDTRKLowerIntensity), .higherIntensity = plain(t,            kProphPFilter1CutoffFrequencyKBDTRKHigherIntensity),
            .resSource      = (uint32_t)chosen(t, kProphPFilter1ResonanceModSource),                  .resIntensity    = plain(t,            kProphPFilter1ResonanceModIntensity),
        },
        .filter2Mod        = {
            .eg             = (uint32_t)chosen(t, kProphPFilter2CutoffFrequencyModEG),                .egIntensity     = plain(t,            kProphPFilter2CutoffFrequencyModEGInt),
            .lfo            = (uint32_t)chosen(t, kProphPFilter2CutoffFrequencyModLFO),               .lfoIntensity    = plain(t,            kProphPFilter2CutoffFrequencyModLFOInt),
            .source         = (uint32_t)chosen(t, kProphPFilter2CutoffFrequencyModSource),            .intensity       = plain(t,            kProphPFilter2CutoffFrequencyModIntensity),
            .lowKey         = (uint32_t)chosen(t, kProphPFilter2CutoffFrequencyKBDTRKLowKey),         .highKey         = (uint32_t)chosen(t, kProphPFilter2CutoffFrequencyKBDTRKHighKey),
            .lowerIntensity = plain(t,            kProphPFilter2CutoffFrequencyKBDTRKLowerIntensity), .higherIntensity = plain(t,            kProphPFilter2CutoffFrequencyKBDTRKHigherIntensity),
            .resSource      = (uint32_t)chosen(t, kProphPFilter2ResonanceModSource),                  .resIntensity    = plain(t,            kProphPFilter2ResonanceModIntensity),
        },
        .routing           = (uint32_t)chosen(t, kProphPFilterRouting),
        .filter2Type       = (uint32_t)chosen(t, kProphPFilter2FilterType),
        .filter2Trim       = plain(t, kProphPFilter2InputTrim),
        .filter2Cutoff     = plain(t, kProphPFilter2CutoffFrequency),
        .filter2Resonance  = plain(t, kProphPFilter2Resonance),
        .osc1Out2          = plain(t, kProphPOSC1MixerOutput2Level),
        .osc2Out2          = plain(t, kProphPOSC2MixerOutput2Level),
        .subOut2           = plain(t, kProphPSubOSCMixerOutput2Level),
        .amp               = {{
                                  .amplitude      = plain(t, kProphPAmp1Amplitude),
                                  .lowKey         = (uint32_t)chosen(t, kProphPAmp1AmplitudeKBDTRKLowKey), .highKey = (uint32_t)chosen(t, kProphPAmp1AmplitudeKBDTRKHighKey),
                                  .lowerIntensity = plain(t, kProphPAmp1AmplitudeKBDTRKLowerIntensity), .higherIntensity = plain(t, kProphPAmp1AmplitudeKBDTRKHigherIntensity),
                                  .eg             = (uint32_t)chosen(t, kProphPAmp1AmplitudeModEG), .egIntensity = plain(t, kProphPAmp1AmplitudeModEGIntensity),
                                  .source         = (uint32_t)chosen(t, kProphPAmp1AmplitudeModSource), .intensity = plain(t, kProphPAmp1AmplitudeModIntensity),
                              },            {
                                  .amplitude      = plain(t, kProphPAmp2Amplitude),
                                  .lowKey         = (uint32_t)chosen(t, kProphPAmp2AmplitudeKBDTRKLowKey), .highKey = (uint32_t)chosen(t, kProphPAmp2AmplitudeKBDTRKHighKey),
                                  .lowerIntensity = plain(t, kProphPAmp2AmplitudeKBDTRKLowerIntensity), .higherIntensity = plain(t, kProphPAmp2AmplitudeKBDTRKHigherIntensity),
                                  .eg             = (uint32_t)chosen(t, kProphPAmp2AmplitudeModEG), .egIntensity = plain(t, kProphPAmp2AmplitudeModEGIntensity),
                                  .source         = (uint32_t)chosen(t, kProphPAmp2AmplitudeModSource), .intensity = plain(t, kProphPAmp2AmplitudeModIntensity),
                              }},
        .ampEg             = { // the Amp EG's own settings are the skeleton's parameters
            .start         = t->values[kProphParamAmpStart],                           .attackLevel = t->values[kProphParamAmpAttackLevel],
            .breakPoint    = t->values[kProphParamAmpBreak],                           .sustain     = t->values[kProphParamAmpSustain],                         .releaseLevel= 0.0,
            .attack        = (uint32_t)lround(t->values[kProphParamAmpAttack] * 99.0), .decay       = (uint32_t)lround(t->values[kProphParamAmpDecay] * 99.0),
            .slope         = (uint32_t)lround(t->values[kProphParamAmpSlope] * 99.0),  .release     = (uint32_t)lround(t->values[kProphParamAmpRelease] * 99.0),
            .velocityLevel = plain(t,                                                  kProphPAmpEGVelocityControlLevel),
            .velocityTime  = {
                plain(t, kProphPAmpEGVelocityControlAttackTime), plain(t, kProphPAmpEGVelocityControlDecayTime),
                plain(t, kProphPAmpEGVelocityControlSlopeTime),  plain(t, kProphPAmpEGVelocityControlReleaseTime)
            },
            .keyTime       = {
                plain(t, kProphPAmpEGKBDTRKAttackTime), plain(t, kProphPAmpEGKBDTRKDecayTime),
                plain(t, kProphPAmpEGKBDTRKSlopeTime),  plain(t, kProphPAmpEGKBDTRKReleaseTime)
            },
        },
        .modOn             = proph_osc_set_model(osc_set(t), 2) == kProphModelMod,
        .vpm               = {VPM_SOUND(t, 1), VPM_SOUND(t, 2)},
        .vpmOn             = {proph_osc_set_model(osc_set(t), 1) == kProphModelVpm, proph_osc_set_model(osc_set(t), 2) == kProphModelVpm},
        .combOn            = {proph_osc_set_model(osc_set(t), 1) == kProphModelComb, proph_osc_set_model(osc_set(t), 2) == kProphModelComb},
        .reed              = reed_sound(t),
        .reedOn            = proph_osc_set_model(osc_set(t), 1) == kProphModelReed,
        .brass             = brass_sound(t),
        .brassOn           = proph_osc_set_model(osc_set(t), 1) == kProphModelBrass,
        .pluck             = pluck_sound(t),
        .pluckOn           = proph_osc_set_model(osc_set(t), 1) == kProphModelPluck,
        .osc1Mix           = t->values[kProphParamOsc1Mix] * 99.0,
        .filterTrim        = t->values[kProphParamFilterTrim] * 99.0,
        .osc               = {
            OSC_SOUND(t->values, kProphParamOscShape,  kProphParamPulseWidth, kProphParamOscSoften,  kProphParamOscLevel,  kProphParamOsc1Octave, kProphParamOsc1Semitone, kProphParamOsc1Fine),
            OSC_SOUND(t->values, kProphParamOsc2Shape, kProphParamOsc2Width,  kProphParamOsc2Soften, kProphParamOsc2Level, kProphParamOsc2Octave, kProphParamOsc2Semitone, kProphParamOsc2Fine),
            OSC_SOUND(t->values, kProphParamOsc3Shape, kProphParamOsc3Width,  kProphParamOsc3Soften, kProphParamOsc3Level, kProphParamOsc3Octave, kProphParamOsc3Semitone, kProphParamOsc3Fine),
        },
        .cutoff            = t->values[kProphParamCutoff] * 99.0,
        .resonance         = t->values[kProphParamResonance] * 99.0,
        .overdrive         = t->values[kProphParamFilterDrive] * 127.0,
        .normalise         = t->values[kProphParamFilterQ] * 127.0,
        .oscsFree          = t->values[kProphParamOscTrigger] > 0.5,
        .glideTime         = t->values[kProphParamGlideTime] * 127.0,
        .glideStyle        = (int)lround(t->values[kProphParamGlideStyle]),
        .glideCurve        = (int)lround(t->values[kProphParamGlideCurve]),
        .glideType         = (int)lround(t->values[kProphParamGlideType] * 9.0),
        .portaOn           = chosen(t, kProphPPortamentoSW) != 0,  // voices notes §40
        .portaFingered     = chosen(t, kProphPPortamentoFingeredMode) != 0,
        .portaTime         = plain(t, kProphPPortamentoTime),
        .portaVelocity     = plain(t, kProphPPortamentoTimeVelocityControl),
        .keyPriority       = (uint32_t)chosen(t, kProphPKeyPriority),   // voices notes §41-§42
        .triggerMode       = (uint32_t)chosen(t, kProphPTriggerModeRetriggerVelocityControl),
        .thresholdVelocity = (uint32_t)chosen(t, kProphPThresholdVelocity),
        .thresholdBelow    = chosen(t, kProphPAboveBelow) != 0,
        .hold              = chosen(t, kProphPHold) != 0,
        .randomPitch       = plain(t, kProphPRandomPitchIntensity),
        .smoothSource      = (uint32_t)chosen(t, brass ? kProphPOsc1BrassOSCSmoothBendingController : kProphPOsc1ReedOSCSmoothBendingController),   // voices notes §43
        .smoothIntensity   = (brass || reed) ? plain(t, brass ? kProphPOsc1BrassOSCSmoothBendingIntensity : kProphPOsc1ReedOSCSmoothBendingIntensity) : 0.0,
        .smoothDirection   = (uint32_t)chosen(t, brass ? kProphPOsc1BrassOSCSmoothBendingDirection : kProphPOsc1ReedOSCSmoothBendingDirection),
        .ampVelocity       = t->values[kProphParamAmpVelocity] * 127.0,
        .filterType        = (uint32_t)lround(t->values[kProphParamFilterType] * 4.0),
        .filterSlope       = (uint32_t)lround(t->values[kProphParamFilterSlope] * 2.0),
        .ampAttack         = t->values[kProphParamAmpAttack] * 99.0,
        .ampDecay          = t->values[kProphParamAmpDecay] * 99.0,
        .ampSustain        = t->values[kProphParamAmpSustain] * 99.0,
        .ampRelease        = t->values[kProphParamAmpRelease] * 99.0,
        .ampStart          = t->values[kProphParamAmpStart] * 99.0,
        .ampAttackLevel    = t->values[kProphParamAmpAttackLevel] * 99.0,
        .ampBreak          = t->values[kProphParamAmpBreak] * 99.0,
        .ampSlope          = t->values[kProphParamAmpSlope] * 99.0,
        .ampSustainTime    = t->values[kProphParamAmpSustainTime] * 127.0,
        .ampSustainRate    = t->values[kProphParamAmpSustainRate] * 127.0,
        .noiseLevel        = t->values[kProphParamNoiseLevel] * 127.0 / 128.0,
        .noiseSoften       = t->values[kProphParamNoiseSoften] * 127.0,
        .ring13            = t->values[kProphParamRing13] * 127.0 / 128.0,
        .ring23            = t->values[kProphParamRing23] * 127.0 / 128.0,
        .env               = {MOD_ENV_SOUND(t->values, kProphParamEnv2Attack, kProphParamEnv2Decay, kProphParamEnv2Sustain, kProphParamEnv2Release, kProphParamEnv2Velocity, kProphParamEnv2Cutoff, kProphParamEnv2SustainTime, kProphParamEnv2SustainRate), MOD_ENV_SOUND(t->values, kProphParamEnv3Attack, kProphParamEnv3Decay, kProphParamEnv3Sustain, kProphParamEnv3Release, kProphParamEnv3Velocity, kProphParamEnv3Cutoff, kProphParamEnv3SustainTime, kProphParamEnv3SustainRate)},
    };

    proph_controls_sound(t->values, &sound);
    return sound;
}

static void play(tProphPlugin * t, const tProphSound * sound, const tProphEvent * e) {
    if (e->on) {
        proph_voices_note_on(t->voices, sound, e->note, e->velocity);
    } else {
        proph_voices_note_off(t->voices, sound, e->note);
    }
}

// notes §2: a full queue plays the note at once rather than lose it
static void queue(tProphPlugin * t, tProphEvent e) {
    if (t->eventCount < MAX_EVENTS) {
        t->events[t->eventCount++] = e;
    } else {
        tProphSound sound = make_sound(t);

        play(t, &sound, &e);
    }
}

// notes §20: the oscilloscope steadies on the lowest key held
static void note_heard(tProphPlugin * t, uint8_t note, bool on) {
    int lowest = synthlib_held_notes_change(&t->held, note, on);

    if (lowest >= 0) {
        synthlib_tap_note(&t->tapVoices, 440.0 * pow(2.0, (lowest - 69) / 12.0));
    }
}

// The linked instrument plays alone
static bool engine_off(const void * inst) {
    const tProphPlugin * t = (const tProphPlugin *)inst;

    return t->through.on || ((t->values[kProphParamHwLink] >= 0.5) && !(t->values[kProphParamHwEngine] >= 0.5));
}

static void proph_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    tProphPlugin * t = (tProphPlugin *)inst;

    (void)t;   // notes §14: the instrument takes its notes from the host, not from Link
    (void)channel;
    note_heard((tProphPlugin *)inst, note, true);

    if (engine_off(inst)) {
        return;
    }
    queue((tProphPlugin *)inst, (tProphEvent){sampleOffset, note, true, velocity});
}

static void proph_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    tProphPlugin * t = (tProphPlugin *)inst;

    (void)t;
    (void)channel;
    (void)velocity;
    note_heard((tProphPlugin *)inst, note, false);
    queue((tProphPlugin *)inst, (tProphEvent){sampleOffset, note, false, 0.0f});
}

static void proph_host_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset);
static void proph_host_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset);

// notes §27: notes played on the front panel, at the block's start
static void take_panel_keys(tProphPlugin * t) {
    uint8_t note;
    float   velocity;

    while (synthlib_key_ring_take(&t->keys, &note, &velocity)) {
        if (velocity > 0.0f) {
            proph_host_note_on(t, 0, note, velocity, 0);
        } else {
            proph_host_note_off(t, 0, note, 0.0f, 0);
        }
    }
}

static void proph_play_key(void * user, int note, double velocity) {
    synthlib_key_ring_put(&((tProphPlugin *)user)->keys, note, velocity);
}

static double proph_tempo(void * user) {
    return ((tProphPlugin *)user)->tempo;
}

static void proph_load_single(void * user, const uint8_t * single, const char * path, int index, int preset);

// A new instance plays A000, first audio block or first editor frame; with no presets it stays on Init
static void take_start_preset(tProphPlugin * t) {
    uint8_t single[PROPH_SINGLE_LENGTH];

    if (atomic_exchange(&t->startPreset, false) && preset_banks_copy(proph_presets(), 1, single)) {
        proph_load_single(t, single, "", 0, 1);
    }
}

static void take_program_change(tProphPlugin * t) {
    uint8_t single[PROPH_SINGLE_LENGTH];
    int     number = atomic_load(&t->wantPreset);

    if ((number != 0) && (tails(t) || synthlib_swap_fade_silent(&t->fade))) {
        atomic_store(&t->wantPreset, 0);

        if (tails(t)) {
            tail_take(t);   // notes §18: this is the audio thread, so at once
        }

        if (preset_banks_copy(proph_presets(), number, single)) {
            proph_load_single(t, single, "", 0, number);
        }
        synthlib_swap_fade_end(&t->fade);
    }
}

// notes §23: where each edit of the selected pattern lives in its record - a setting, or a field of the selected step
typedef struct {
    uint32_t id;
    int      at;     // the byte; for a step, the field 0-3
    bool     step;
    int      low, high;
    bool     sign;
} tArpEdit;

static const tArpEdit kArpEdits[] = {
    {kProphParamArpResolution,   kProphArpStepBase, false,   0,   5, false},
    {kProphParamArpSort,         kProphArpSort,     false,   0,   1, false},
    {kProphParamArpScanBottom,   kProphArpBottom,   false,   0, 127, false},
    {kProphParamArpScanTop,      kProphArpTop,      false,   0, 127, false},
    {kProphParamArpVelocity,     kProphArpVelocity, false,   1, 129, false},
    {kProphParamArpVelInt,       kProphArpVelInt,   false, -99,  99, true },
    {kProphParamArpGate,         kProphArpGate,     false,   0, 101, false},
    {kProphParamArpGateInt,      kProphArpGateInt,  false, -99,  99, true },
    {kProphParamArpType,         kProphArpType,     false,   0,   3, false},
    {kProphParamArpOctMotion,    kProphArpOctAlt,   false,   0,   2, false},
    {kProphParamArpStepOffset,                   0, true,  -49,  49, true },
    {kProphParamArpStepTone,                     1, true,    0,  13, false},
    {kProphParamArpStepVelocity,                 2, true,    1, 127, false},
    {kProphParamArpStepGate,                     3, true,    0, 100, false},
};

static int arp_pattern(const tProphPlugin * t) {
    return (int)lround(t->values[kProphParamArpPattern] * (PROPH_ARP_PATTERNS - 1));
}

static uint8_t * arp_byte(tProphPlugin * t, const tArpEdit * e) {
    uint8_t * record = t->arpPatterns[arp_pattern(t)];
    int       step   = (int)lround(t->values[kProphParamArpStep] * (PROPH_ARP_STEPS - 1));

    return e->step ? (record + kProphArpSteps + (4 * step) + e->at) : (record + e->at);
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
static void arp_refresh(tProphPlugin * t, bool tellHost) {
    for (uint32_t i = 0; i < sizeof(kArpEdits) / sizeof(kArpEdits[0]); i++) {
        const tArpEdit * e          = &kArpEdits[i];
        uint8_t          b          = *arp_byte(t, e);
        int              value      = e->sign ? (int)(int8_t)b : (int)b;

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

static void arp_store(tProphPlugin * t, const tArpEdit * e, double normalized) {
    int value = e->low + (int)lround(normalized * (e->high - e->low));

    *arp_byte(t, e) = (uint8_t)value;
}

// notes §23: an arp controller's position, 0..127 - OFF, the bender, aftertouch, or CC#0-95 where the plug-in has it
static double arp_controller(const tProphPlugin * t, uint32_t id) {
    int choice = (int)lround(t->values[id] * (PROPH_ARP_CONTROLLERS - 1));
    int cc     = choice - 3;

    if (choice == 1) {
        return fabs((t->values[kProphParamPitchBend] * 2.0) - 1.0) * 127.0;
    }

    if (choice == 2) {
        return t->values[kProphParamAftertouch] * 127.0;
    }

    if (cc == 1) {
        return t->values[kProphParamModWheel] * 127.0;
    }

    if (cc == 64) {
        return t->values[kProphParamSustainPedal] * 127.0;
    }

    for (int c = 0; (cc >= 0) && (c < PROPH_HOST_CCS); c++) {
        if (gProphHostCcs[c] == cc) {
            return t->values[kProphParamFirstHostCc + c] * 127.0;
        }
    }

    return 0.0;
}

static tProphArpSettings arp_settings(tProphPlugin * t) {
    int pattern = arp_pattern(t);

    return (tProphArpSettings){
        .on              = (t->values[kProphParamArpOn] >= 0.5) && ((t->values[kProphParamPolyMode] > 0.5) || (voice_limit(t) == 1)),   // notes §23: mono only
        .pattern         = pattern,
        .record          = t->arpPatterns[pattern],
        .octaves         = 1 + (int)lround(t->values[kProphParamArpOctave] * 3.0),
        .latch           = t->values[kProphParamArpLatch] >= 0.5,
        .keySync         = t->values[kProphParamArpKeySync] >= 0.5,
        .velocityControl = arp_controller(t, kProphParamArpVelCtrl),
        .gateControl     = arp_controller(t, kProphParamArpGateCtrl),
    };
}

static void arp_emit(void * user, double tick, int note, int velocity) {
    tProphPlugin * t      = (tProphPlugin *)user;
    double         at     = floor((tick - t->arpBlockTick) * t->arpSamplesPerTick);
    uint32_t       offset = (at <= 0.0) ? 0u : ((at >= t->arpFrames) ? (t->arpFrames - 1u) : (uint32_t)at);

    if (t->arpEventCount < ((velocity > 0) ? (MAX_EVENTS - KEYS_LET_GO) : MAX_EVENTS)) {
        t->arpEvents[t->arpEventCount++] = (tProphEvent){
            offset, (uint8_t)note, velocity > 0, (float)velocity / 127.0f
        };
    }
}

static void arp_pass(tProphPlugin * t, tProphEvent e) {
    if (t->arpEventCount < (e.on ? (MAX_EVENTS - KEYS_LET_GO) : MAX_EVENTS)) {
        t->arpEvents[t->arpEventCount++] = e;
    }
}

// notes §23: the block's notes through the arpeggiator - the keys it takes become its notes, the rest pass
static void arp_block(tProphPlugin * t, uint32_t frames, const tSynthLibTransport * transport) {
    tProphArpSettings s             = arp_settings(t);
    double            ticksPerFrame = (t->tempo / 60.0) * PROPH_ARP_TICKS_PER_QUARTER / t->hostRate;

    if ((transport != NULL) && transport->playing && transport->musicTimeValid) {
        double host = transport->projectTimeMusic * PROPH_ARP_TICKS_PER_QUARTER;

        if (fabs(host - t->arpTick) > 0.5) {
            proph_arp_shift(&t->arp, host - t->arpTick);
            t->arpTick = host;
        }
    }
    bool              stopped       = synthlib_transport_stopped(&t->hostPlays, transport);

    if (!s.on && !t->arpWasOn) {
        t->arpTick += frames * ticksPerFrame;
        return;
    }
    t->arpEventCount     = 0;
    t->arpBlockTick      = t->arpTick;
    t->arpSamplesPerTick = 1.0 / ticksPerFrame;
    t->arpFrames         = frames;

    if (!s.on) {
        proph_arp_stop(&t->arp, t->arpTick, arp_emit, t);
        memset(t->arpTaken, 0, sizeof(t->arpTaken));
        t->arpWasOn = false;
    } else if (!t->arpWasOn) {
        proph_arp_reset(&t->arp);   // notes §23: keys already down are not taken
        t->arpWasOn = true;
    }

    if (s.on && stopped) {   // notes §23: the host's Stop lets go of every key, Latch's included
        proph_arp_stop(&t->arp, t->arpTick, arp_emit, t);
        memset(t->arpTaken, 0, sizeof(t->arpTaken));
    }

    if (s.on && !s.latch) {
        proph_arp_unlatch(&t->arp);
    }

    for (uint32_t i = 0; i < t->eventCount; i++) {
        tProphEvent e    = t->events[i];
        double      tick = t->arpTick + (((e.offset < frames) ? e.offset : frames) * ticksPerFrame);
        bool        zone = (e.note >= s.record[kProphArpBottom]) && (e.note <= s.record[kProphArpTop]);

        if (s.on && e.on && zone) {
            int velocity = (int)lround(e.velocity * 127.0f);

            t->arpTaken[e.note] = true;
            proph_arp_key(&t->arp, &s, e.note, (velocity < 1) ? 1 : velocity, true, tick, arp_emit, t);
        } else if (!e.on && t->arpTaken[e.note]) {
            t->arpTaken[e.note] = false;
            proph_arp_key(&t->arp, &s, e.note, 0, false, tick, arp_emit, t);
        } else {
            arp_pass(t, e);
        }
    }

    t->arpTick   += frames * ticksPerFrame;

    if (s.on) {
        proph_arp_advance(&t->arp, &s, t->arpTick, arp_emit, t);
    }

    // in time order, each instant's events as they came
    for (uint32_t i = 1; i < t->arpEventCount; i++) {
        for (uint32_t j = i; (j > 0) && (t->arpEvents[j - 1].offset > t->arpEvents[j].offset); j--) {
            tProphEvent x = t->arpEvents[j];

            t->arpEvents[j]     = t->arpEvents[j - 1];
            t->arpEvents[j - 1] = x;
        }
    }

    memcpy(t->events, t->arpEvents, t->arpEventCount * sizeof(tProphEvent));
    t->eventCount = t->arpEventCount;
}

// notes §26: a knob away from where it last acted has been turned - what it is assigned to moves, for the host too
static void take_knobs(tProphPlugin * t) {
    for (int knob = 0; knob < PROPH_KNOBS; knob++) {
        tProphKnobEdit edits[PROPH_KNOB_PAGES];
        uint8_t        at    = knob_position(t, knob);
        bool           moved = (at != t->knobAt[knob]);

        if (moved && t->knobMoved[knob]) {   // seen a block ago too, so not a project half restored
            uint32_t count = proph_patch_knob(t->values, knob, edits);

            for (uint32_t i = 0; i < count; i++) {
                if (t->values[edits[i].paramId] != edits[i].normalized) {
                    t->values[edits[i].paramId] = edits[i].normalized;
                    synthlib_plugin_param_edited(t, edits[i].paramId, edits[i].normalized);
                }
            }

            t->knobAt[knob] = at;
        }
        t->knobMoved[knob] = moved;
    }
}

// notes §15: before the block's own notes, so one arriving with the change is the new sound's first and not cut with the old
static void take_new_sound(tProphPlugin * t) {
    if (atomic_exchange(&t->tailWanted, false)) {
        tail_take(t);
    }

    if (atomic_exchange(&t->clearEffects, false)) {
        pz_effects_reset(&t->effects);
        proph_voices_all_off(t->voices);         // the old sound's notes stop too, rather than playing on in the new one
        proph_voices_program_arrived(t->voices); // voices notes §50
    }
}

// notes §28
#define EDIT_LIMIT    (1u)
#define EDIT_CLEAN    (4u)

static void take_edits(tProphPlugin * t) {
    uint32_t edits = atomic_exchange(&t->edits, 0u);

    if ((edits & EDIT_LIMIT) != 0u) {
        proph_voices_set_limit(t->voices, voice_limit(t));
    }

    if ((edits & EDIT_CLEAN) != 0u) {
        proph_voices_set_clean(t->voices, t->values[kProphParamAntiAlias] >= 0.5);   // voices notes §17
    }
}

static void proph_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                          uint32_t frames, const tSynthLibTransport * transport) {
    tProphPlugin * t      = (tProphPlugin *)inst;

    take_edits(t);
    take_start_preset(t);
    take_program_change(t);
    take_panel_keys(t);
    take_new_sound(t);
    take_knobs(t);
    double         gain   = proph_volume_gain(t->values[kProphParamVolume]);
    double         master = t->values[kProphParamMaster];
    tProphSound    sound  = make_sound(t);

    (void)in;
    (void)numIn;

    if ((transport != NULL) && transport->tempoValid && (transport->tempo > 0.0)) {
        t->tempo = transport->tempo;    // notes §13: otherwise the last the host gave
    }
    arp_block(t, frames, transport);

    if ((out == NULL) || (numOut == 0) || (out[0] == NULL)) {
        for (uint32_t k = 0; k < t->ctl.count; k++) {
            proph_set_param(t, t->ctl.point[k].id, t->ctl.point[k].value);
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
            proph_set_param(t, c.id, c.value);
            sound = make_sound(t);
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

static void proph_process_or_mute(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                                  uint32_t frames, const tSynthLibTransport * transport) {
    tProphPlugin * t = (tProphPlugin *)inst;

    synthlib_hardware_notes_block(&t->hwNotes, frames);
    synthlib_through_process(&t->through, proph_process, engine_off, inst, in, numIn, out, numOut, frames, transport);
}

// patch notes §6a: Bank Select picks a bank of 64 (0 A, 1 B), a program change 0-63 the program in it; 0 for one
// the instrument ignores (64-127, or a bank that is not there)
static int program_number(double bankNormalized, double programNormalized) {
    int bank    = (int)lround(bankNormalized * 127.0);
    int program = (int)lround(programNormalized * 127.0);

    return ((bank < preset_banks_banks(proph_presets())) && (program < PROPH_BANK_SIZE)) ? ((bank * PROPH_BANK_SIZE) + program + 1) : 0;
}

static void proph_set_param(void * inst, uint32_t id, double normalized) {
    tProphPlugin * t = (tProphPlugin *)inst;

    if (id >= kProphParamCount) {
        return;
    }

    if ((id >= kProphParamKnobCc) && (id < kProphParamKnobCc + PROPH_KNOBS) && (t->values[id] != normalized)) {   // notes §26: the knob's controller
        uint32_t knob = kProphPPENob1Value + (id - kProphParamKnobCc);

        t->values[knob] = normalized;
        synthlib_plugin_param_edited(t, knob, normalized);
    }
    t->values[id] = normalized;

    if (id == kProphParamProgram) {
        int number = program_number(t->values[kProphParamBank], normalized);

        // already on it, nothing happens, edits and all
        if ((number > 0) && (number != t->preset)) {
            atomic_store(&t->wantPreset, number);

            if (!tails(t)) {   // notes §18: with Tails, no fade - the old sound plays out beside the new
                synthlib_swap_fade_start(&t->fade);
            }
        }
    } else if (id == kProphParamAntiAlias) {
        atomic_fetch_or(&t->edits, EDIT_CLEAN);
    } else if (id == kProphParamVoiceLimit) {
        atomic_fetch_or(&t->edits, EDIT_LIMIT);
    } else if ((id == kProphParamArpPattern) || (id == kProphParamArpStep)) {
        arp_refresh(t, true);   // notes §23
    } else if (arp_edit(id) != NULL) {
        arp_store(t, arp_edit(id), normalized);
    }
}

// notes §17: every value a block brings, at its frame - the performance controllers' kept for the block, the rest at once
static void proph_param_points(void * inst, uint32_t id, const tSynthLibParamPoint * points, uint32_t count) {
    tProphPlugin * t = (tProphPlugin *)inst;

    if ((count == 0u) || (id >= kProphParamCount)) {
        return;
    }

    if ((id == kProphParamModWheel) || (id == kProphParamPitchBend)) {
        synthlib_ctl_points_add(&t->ctl, id, points, count);
    } else {
        proph_set_param(inst, id, points[count - 1].value);
    }
}

static double proph_get_param(void * inst, uint32_t id) {
    return (id < kProphParamCount) ? ((tProphPlugin *)inst)->values[id] : 0.0;
}

static bool proph_param_text(const tSynthLibPluginDesc * desc, void * inst, uint32_t id, double value, char * out, size_t len) {
    static const char *const shapes[]  = {"Saw", "Square", "Double Saw"};
    static const char *const filters[] = {"LPF", "BPF", "HPF", "Res LPF", "Res BPF", "Res HPF", "Notch", "LPF+LPF", "BPF+BPF", "HPF+HPF", "LPF+BPF", "BPF+HPF"};
    static const char *const slopes[]  = {"12 dB", "18 dB", "24 dB"};

    (void)desc;
    (void)inst;

    if (id >= kProphParamCount) {
        return false;
    }
    long                     step      = lround(value * gProphParams[id].stepCount);

    if (proph_arp_text(id, value, out, len)) {
        return true;
    }

    if (id == kProphParamMasterTune) {
        snprintf(out, len, "%ld Hz", 420 + step);
        return true;
    }

    if ((id >= kProphParamUserScale0) && (id <= kProphParamUserScale11)) {
        snprintf(out, len, "%+ld ct", step - 100);
        return true;
    }

    if ((id >= kProphParamFirstProgram) && proph_program_text(id, value, out, len)) {
        return true;
    }

    if (id == kProphPOSC2Octave) {   // on no page of its own
        static const char *const octaves[] = {"32'", "16'", "8'", "4'"};

        snprintf(out, len, "%s", octaves[(step < 0) ? 0 : ((step > 3) ? 3 : step)]);
        return true;
    }

    if ((id == kProphParamProgram) && (inst != NULL)) {   // the stored sound a program change would load (the MPC lists these)
        const char * name = preset_banks_name(proph_presets(), program_number(((tProphPlugin *)inst)->values[kProphParamBank], value));

        snprintf(out, len, "%s", (name[0] != '\0') ? name : "-");   // a bank holds 64, a program change reaches 128
        return true;
    }

    if ((id == kProphParamOscShape) || (id == kProphParamOsc2Shape) || (id == kProphParamOsc3Shape)) {
        snprintf(out, len, "%s", shapes[(step < 0) ? 0 : ((step > 2) ? 2 : step)]);
    } else if (id == kProphParamStdWave) {
        snprintf(out, len, "%s", (step > 0) ? "PULSE" : "SAW");
    } else if (id == kProphParamStdWaveForm) {
        snprintf(out, len, "%+ld", step - 99);
    } else if (id == kProphParamFilterType) {
        snprintf(out, len, "%s", filters[(step < 0) ? 0 : ((step > 11) ? 11 : step)]);
    } else if (id == kProphParamChorusType) {
        static const char *const types[] = {"Quad Chorus", "Chorus/Flanger", "Phaser"};

        snprintf(out, len, "%s", types[(step < 0) ? 0 : ((step > 2) ? 2 : step)]);
    } else if (id == kProphParamGlideType) {
        static const char *const types[] = {"Normal", "Auto", "2 Semi Down", "2 Semi Up", "5 Semi Down", "5 Semi Up", "7 Semi Down", "7 Semi Up", "12 Semi Down", "12 Semi Up"};

        snprintf(out, len, "%s", types[(step < 0) ? 0 : ((step > 9) ? 9 : step)]);
    } else if (id == kProphParamGlideStyle) {
        snprintf(out, len, "%s", (step > 0) ? "Glissando" : "Portamento");
    } else if (id == kProphParamGlideCurve) {
        snprintf(out, len, "%s", (step > 0) ? "Exponential" : "Linear");
    } else if (id == kProphParamReverbType) {
        static const char *const types[] = {"Gated Reverse", "Gated Rising", "Gated Gentle", "Gated Falling", "Dry Chamber", "Echo Chamber", "Small Room", "Big Room", "Medium 1", "Medium 2", "Medium Plate 1", "Medium Plate 2", "Large 1", "Large 2", "Large Plate 1", "Large Plate 2"};

        snprintf(out, len, "%s", types[(step < 0) ? 0 : ((step > 15) ? 15 : step)]);
    } else if (id == kProphParamEffectsOrder) {
        static const char *const orders[] = {"D+R+C", "D>R>C", "D>C>R", "R>D>C", "R>C>D", "C>D>R", "C>R>D", "D+[R>C]", "D+[C>R]", "R+[D>C]", "R+[C>D]", "C+[D>R]", "C+[R>D]", "D>[R+C]", "R>[D+C]", "C>[D+R]", "[R+C]>D", "[D+C]>R", "[D+R]>C"};

        snprintf(out, len, "%s", orders[(step < 0) ? 0 : ((step > 18) ? 18 : step)]);
    } else if (id == kProphParamOscTrigger) {
        snprintf(out, len, "%s", (step > 0) ? "Ensemble" : "Percussive");
    } else if (id == kProphParamDelaySync) {
        static const char *const syncs[] = {"Off", "32nd T", "32nd", "16th T", "16th", "8th T", "16th .", "8th", "4th T", "8th .", "4th", "2nd T", "4th .", "2nd", "1 Bar T", "2nd .", "1 Bar", "2 Bar T", "1 Bar .", "2 Bars", "4 Bar T", "3 Bars", "5 Bar T", "4 Bars", "3 Bar .", "7 Bar T", "5 Bars", "8 Bar T", "6 Bars", "7 Bars", "5 Bar .", "8 Bars", "6 Bar .", "7 Bar .", "8 Bar ."};

        snprintf(out, len, "%s", syncs[(step < 0) ? 0 : ((step > 34) ? 34 : step)]);
    } else if (id == kProphParamDelayRatio) {
        static const char *const ratios[] = {"1:1", "1:0.75", "0.75:1", "1:0.66", "0.66:1", "1:0.5", "0.5:1", "1:0.33", "0.33:1", "1:0.25", "0.25:1", "1:Off", "Off:1"};

        snprintf(out, len, "%s", ratios[(step < 0) ? 0 : ((step > 12) ? 12 : step)]);
    } else if ((id == kProphParamDelayOn) || (id == kProphParamReverbOn)) {
        snprintf(out, len, "%s", (step > 0) ? "On" : "Off");
    } else if ((id == kProphParamLfo1Shape) || (id == kProphParamLfo2Shape)) {
        static const char *const shapes[] = {"Square", "Saw", "Triangle", "S+H"};

        snprintf(out, len, "%s", shapes[(step < 0) ? 0 : ((step > 3) ? 3 : step)]);
    } else if ((id == kProphParamLfo1Range) || (id == kProphParamLfo2Range)) {
        static const char *const ranges[] = {"x1", "x10", "x100"};

        snprintf(out, len, "%s", ranges[(step < 0) ? 0 : ((step > 2) ? 2 : step)]);
    } else if ((id == kProphParamLfo1Trigger) || (id == kProphParamLfo2Trigger)) {
        snprintf(out, len, "%s", (step > 0) ? "Key" : "Free");
    } else if ((id == kProphParamLfo1Fade) || (id == kProphParamLfo2Fade)) {
        snprintf(out, len, "%s", (step > 0) ? "Out" : "In");
    } else if ((id == kProphParamHwLink) || (id == kProphParamHwEngine) || (id == kProphParamHwNotes) || (id == kProphParamPanEffects) || (id == kProphParamReceiveCc)) {
        snprintf(out, len, "%s", (step > 0) ? "On" : "Off");
    } else if (id == kProphParamHwChannel) {
        snprintf(out, len, "%ld", step + 1);
    } else if (id == kProphParamEffectsBypass) {
        snprintf(out, len, "%s", (step > 0) ? "Bypass" : "On");
    } else if (id == kProphParamPolyMode) {
        snprintf(out, len, "%s", (step > 0) ? "Mono" : "Poly");
    } else if (id == kProphParamEnvTrigger) {
        snprintf(out, len, "%s", (step > 0) ? "Legato" : "Retrigger");
    } else if (id == kProphParamFilterSlope) {
        snprintf(out, len, "%s", slopes[(step < 0) ? 0 : ((step > 2) ? 2 : step)]);
    } else if (synthlib_panel_value_name(gProphPages, gProphPageCount, id, value, out, len)) {
        return true;
    } else {
        snprintf(out, len, "%ld", lround(gProphParams[id].plainMin) + step);
    }
    return true;
}

// ---- the editor - notes §3: Pulse2Alike's panel view, with this plug-in's pages --------------------------------

// ---- Singles and presets - notes §5 ------------------------------------------------------------------------

// What a sound carries: everything but the plug-in's own settings
static bool sound_param(uint32_t id) {
    return (id != kProphParamVoiceLimit) && (id != kProphParamAntiAlias) && (id != kProphParamArithmetic) && (id != kProphParamSameNote) && (id != kProphParamHeadroom) && (id != kProphParamTails) && (id != kProphParamMaster) && (id != kProphParamEffectsBypass) && (id != kProphParamSustainPedal)
           && (id != kProphParamHwLink) && (id != kProphParamHwEngine) && (id != kProphParamHwNotes) && (id != kProphParamHwChannel) && (id != kProphParamHwDevice) && (id != kProphParamProgram) && (id != kProphParamBank)
           && (id != kProphParamPitchBend) && (id != kProphParamModWheel) && (id < kProphParamArpOn);
}

static void current_values(void * user, double values[kProphParamCount]) {
    for (uint32_t id = 0; id < kProphParamCount; id++) {
        values[id] = synthlib_plugin_param_value(user, id);
    }
}

// The sound as it is now, as a Single: the host's values over the Single it came from
static void current_single(void * user, uint8_t single[PROPH_SINGLE_LENGTH]) {
    tProphPlugin * t = (tProphPlugin *)user;
    double         values[kProphParamCount];

    current_values(user, values);
    proph_patch_to_single(values, t->haveBase ? t->base : NULL, t->soundName, single);
}

// notes §6: every parameter the sound carries, through the host, so the change is one the host sees
static void proph_load_single(void * user, const uint8_t * single, const char * path, int index, int preset) {
    tProphPlugin * t = (tProphPlugin *)user;
    double         values[kProphParamCount];

    // the instance's own values, not the host's: asking the host takes a lock on VST3, and a program
    // change runs this on the audio thread
    memcpy(values, t->values, sizeof(values));
    proph_patch_from_single(single, values);
    atomic_store(&t->clearEffects, true);   // notes §15: before the new values, so the audio thread sees the change of sound first

    // The whole sound into the engine now, while the fade holds it silent. The host's copies come back
    // later - a block or more on VST3, and on an Audio Unit only once the main thread is free - so
    // waiting for them let the fade open on half the old sound and half the new.
    for (uint32_t id = 0; id < kProphParamCount; id++) {
        if (sound_param(id) && (values[id] != t->values[id])) {   // notes §6: only what changes - each one is an edit to the host
            t->values[id] = values[id];
            synthlib_plugin_param_edited(user, id, values[id]);
        }
    }

    memcpy(t->base, single, PROPH_SINGLE_LENGTH);
    knobs_settle(t);
    t->haveBase   = true;
    proph_patch_name(single, t->soundName);
    snprintf(t->patchPath, sizeof(t->patchPath), "%s", path);
    t->patchIndex = index;
    t->preset     = preset;
}

static bool proph_save_patch(void * user, const char * path) {
    tProphPlugin * t = (tProphPlugin *)user;
    uint8_t        single[PROPH_SINGLE_LENGTH];

    current_single(user, single);

    if (!proph_patch_save_file(path, single)) {
        synthlib_log_line("could not write %s", path);
        return false;
    }
    memcpy(t->base, single, PROPH_SINGLE_LENGTH);
    knobs_settle(t);
    t->haveBase   = true;
    snprintf(t->patchPath, sizeof(t->patchPath), "%s", path);
    t->patchIndex = 0;
    t->preset     = 0;
    return true;
}

// prophParams notes §21: a sound loads with the controllers at rest
static void controls_at_rest(void * user) {
    static const uint32_t kControls[] = {kProphParamModWheel, kProphParamWheel3Up, kProphParamWheel3Down, kProphParamRibbonX, kProphParamRibbonZ, kProphParamFootPedal, kProphParamAftertouch};

    for (size_t k = 0; k < sizeof(kControls) / sizeof(kControls[0]); k++) {
        proph_set_param(user, kControls[k], 0.0);
        synthlib_plugin_param_edited(user, kControls[k], 0.0);
    }
}

static void proph_load_faded(void * user, const uint8_t * single, const char * path, int index, int preset) {
    synthlib_undo_label_current("Load Preset");   // SynthLib synthlibUndo notes §5

    tProphPlugin * t = (tProphPlugin *)user;

    if (tails(t)) {   // notes §18: the tail is taken before any value changes, and no fade
        const struct timespec tick = {0, 1000000};

        atomic_store(&t->tailWanted, true);

        for (int ms = 0; (ms < TAIL_WAIT_MS) && atomic_load(&t->tailWanted); ms++) {
            nanosleep(&tick, NULL);
        }

        atomic_store(&t->tailWanted, false);   // not playing: nothing to keep
        proph_load_single(user, single, path, index, preset);
        controls_at_rest(user);
    } else {
        synthlib_swap_fade_begin(&t->fade);
        proph_load_single(user, single, path, index, preset);
        controls_at_rest(user);
        synthlib_swap_fade_end(&t->fade);
    }
    synthlib_log_line("loaded \"%s\" (%s #%d, preset %d)", t->soundName, path, index, preset);
}

static bool proph_store_preset(void * user, int number) {
    tProphPlugin * t = (tProphPlugin *)user;
    uint8_t        single[PROPH_SINGLE_LENGTH];

    current_single(user, single);

    if (!preset_banks_store(proph_presets(), number, single)) {
        return false;
    }
    memcpy(t->base, preset_banks_single(proph_presets(), number), PROPH_SINGLE_LENGTH);
    knobs_settle(t);
    t->haveBase     = true;
    t->patchPath[0] = '\0';
    t->patchIndex   = 0;
    t->preset       = number;
    return true;
}

// every sound parameter to its default; the next save has no Single to keep bytes from
static void proph_init_patch(void * user) {
    tProphPlugin * t = (tProphPlugin *)user;

    for (uint32_t id = 0; id < kProphParamCount; id++) {
        if (sound_param(id)) {
            synthlib_plugin_param_edited(user, id, gProphParams[id].defaultNormalized);
        }
    }

    memset(t->knobAt, 0, sizeof(t->knobAt));   // notes §26: their default
    t->haveBase     = false;
    t->patchPath[0] = '\0';
    t->patchIndex   = 0;
    t->preset       = 0;
    snprintf(t->soundName, sizeof(t->soundName), "Init");
}

static const char * proph_sound_name(void * user) {
    return ((tProphPlugin *)user)->soundName;
}

// notes §5: the name only - written to a Single at the next save or store
static void proph_rename(void * user, const char * name) {
    snprintf(((tProphPlugin *)user)->soundName, PROPH_SINGLE_NAME_LENGTH + 1, "%s", name);
}

// notes §7: edited, if a parameter it carries or its name differs from the stored preset
static bool preset_edited(tProphPlugin * t, void * user) {
    double values[kProphParamCount], stored[kProphParamCount];
    char   name[PROPH_SINGLE_NAME_LENGTH + 1];

    if (t->preset == 0) {
        return false;
    }
    current_values(user, values);
    memcpy(stored, values, sizeof(stored));
    proph_patch_from_single(preset_banks_single(proph_presets(), t->preset), stored);
    proph_patch_name(preset_banks_single(proph_presets(), t->preset), name);

    for (uint32_t id = 0; id < kProphParamCount; id++) {
        if (sound_param(id) && (fabs(stored[id] - values[id]) > 1e-6)) {
            return true;
        }
    }

    return strcmp(name, t->soundName) != 0;
}

#define LINK_FOLLOW_SECONDS    (1.0) // hardware notes §5: how long the host has to take an incoming edit

#ifndef SYNTHLIB_NO_EDITOR   // an editor-less build (the MPC) leaves out the panel and the instrument link

// hardware notes §5: the instrument's program after its panel moved - what changed, as edits, not a program change
static void follow_single(tProphPlugin * t, void * user, const uint8_t single[PROPH_SINGLE_LENGTH]) {
    double values[kProphParamCount];

    current_values(user, values);
    proph_patch_from_single(single, values);

    for (uint32_t id = 0; id < kProphParamCount; id++) {
        if (sound_param(id) && (values[id] != synthlib_plugin_param_value(user, id))) {
            proph_set_param(user, id, values[id]);
            synthlib_plugin_param_edited(user, id, values[id]);
        }
    }

    memcpy(t->base, single, PROPH_SINGLE_LENGTH);
    knobs_settle(t);
    t->haveBase     = true;
    t->hw.sent      = true;
    t->hwFollowedAt = synthlib_now_seconds();
    hardware_sender_has(&t->hw, single);
}

// notes §14: the instrument follows the sound, whole; notes and controllers come from the host
static void hardware_link(tProphPlugin * t, void * user) {
    tHardwareClaim  claim  = hardware_sender_claim(&t->hw, synthlib_plugin_param_value(user, kProphParamHwLink) >= 0.5);
    uint8_t         device = (uint8_t)lround(synthlib_plugin_param_value(user, kProphParamHwDevice) * 15.0);   // hardware notes §2: the global channel
    uint8_t         single[PROPH_SINGLE_LENGTH];
    tHardwareResult result;

    t->hwBusy = (claim == eHardwareTaken);

    if (claim != eHardwareHeld) {
        if (t->hwHeld) {
            (void)proph_hardware_follow(0, false, NULL);   // only the one that listened: it is every instance's
        }
        t->hwHeld = false;
        return;
    }
    t->hwHeld = true;

    if (!hardware_sender_ready(&t->hw, device)) {
        return;
    }

    if (proph_hardware_follow(device, synthlib_plugin_param_value(user, kProphParamReceiveCc) >= 0.5, single)) {
        follow_single(t, user, single);
        return;
    }
    current_single(user, single);

    if ((synthlib_now_seconds() - t->hwFollowedAt) < LINK_FOLLOW_SECONDS) {
        hardware_sender_has(&t->hw, single);   // hardware notes §5: the instrument's own edit is not sent back to it
        return;
    }

    if (hardware_sender_send(&t->hw, single, device, &result)) {
        synthlib_log_line("Link: sound sent to \"%s\" (result %d)", hardware_link_port(), (int)result);
    }
    // notes §14: bend, wheel and pedal reach the instrument from the host with the notes, not from Link
}

static const tProphPatchHost gPatchHost = {
    .sound   = {
        .load = proph_load_faded, .save = proph_save_patch, .storePreset = proph_store_preset,
        .init = proph_init_patch, .name = proph_sound_name, .rename      = proph_rename,
    },
    .playKey = proph_play_key,
    .tempo   = proph_tempo,
};

// In mono the voice limit means nothing: the dial says so
static bool limit_display(uint32_t paramId, const double * values, int32_t * step, char * text, size_t len) {
    static const uint32_t arpDials[] = {
        kProphParamArpVelCtrl, kProphParamArpGateCtrl, kProphParamArpScanBottom, kProphParamArpScanTop, kProphParamArpVelocity,
        kProphParamArpVelInt,  kProphParamArpGate,     kProphParamArpGateInt,    kProphParamArpStepTone
    };
    bool                  arpDial    = false;

    for (uint32_t i = 0; i < sizeof(arpDials) / sizeof(arpDials[0]); i++) {
        arpDial = arpDial || (arpDials[i] == paramId);
    }

    if (arpDial) {
        *step = (int32_t)lround(values[paramId] * gProphParams[paramId].stepCount);   // notes §23: the lists the dials step through
        return proph_arp_text(paramId, values[paramId], text, len);
    }

    if ((paramId != kProphParamVoiceLimit) || (values[kProphParamPolyMode] <= 0.5)) {
        return false;
    }
    *step = 0;
    snprintf(text, len, "Mono");
    return true;
}

static bool dial_units(uint32_t id, const double * values, char * out, size_t len) {
    if (id == kProphParamMasterTune) {
        snprintf(out, len, "%.0f Hz", 420.0 + (values[id] * 40.0));
        return true;
    }

    if ((id >= kProphParamUserScale0) && (id <= kProphParamUserScale11)) {
        snprintf(out, len, "%+.0f ct", (values[id] * 200.0) - 100.0);
        return true;
    }
    return false;
}

static void proph_panel_init(void) {
    proph_draw_init(gProphPages, gProphPageCount, dial_units, limit_display);

    for (uint32_t i = 0; i < kProphParamCount; i++) {
        synthlib_panel_ui_set_default(gProphParams[i].id, gProphParams[i].defaultNormalized);
    }

    proph_draw_set_host(&gPatchHost);
}

// notes: a plain-text channel, off until /tmp/prophalike-backdoor exists
static double bd_get(void * user, uint32_t id) {
    return proph_get_param(user, id);
}

static void bd_set(void * user, uint32_t id, double normalized) {
    proph_set_param(user, id, normalized);
    synthlib_plugin_param_edited(user, id, normalized);
}

static bool bd_text(void * user, uint32_t id, double normalized, char * out, size_t len) {
    return proph_param_text(NULL, user, id, normalized, out, len);
}

static bool bd_preset(void * user, int number) {
    if ((number < 1) || (number > preset_banks_count(proph_presets()))) {
        return false;
    }
    (void)preset_banks_refresh(proph_presets());
    proph_load_faded(user, preset_banks_single(proph_presets(), number), "", 0, number);
    return true;
}

static const tSynthLibBackdoor gBackdoor = {
    .params = gProphParams,     .count  = kProphParamCount,
    .get    = bd_get,           .set    = bd_set,          .text  = bd_text,
    .name   = proph_sound_name, .rename = proph_rename,
    .preset = bd_preset,        .save   = proph_save_patch,.init  = proph_init_patch,
};

// About 30 times a second, window or not, so a project's sound reaches the instrument as it opens
static void link_tick(void * inst) {
    tProphPlugin * t = (tProphPlugin *)inst;

    hardware_link(t, inst);
    synthlib_hardware_notes_tick(&t->hwNotes, (t->hw.lock >= 0) && (synthlib_plugin_param_value(inst, kProphParamHwNotes) >= 0.5),
                                 (int)lround(synthlib_plugin_param_value(inst, kProphParamHwDevice) * 15.0));
}

static void proph_panel_sync(void * user) {
    synthlib_backdoor_poll("prophalike", &gBackdoor, user);
    tProphPlugin * t  = (tProphPlugin *)user;

    preset_panel_set_user(user);

    if (atomic_exchange(&t->clipped, false)) {
        t->clipUntil = synthlib_now_seconds() + CLIP_HOLD_S;
    }
    proph_draw_set_clip(synthlib_now_seconds() < t->clipUntil);
    proph_draw_set_taps(&t->tapVoices, &t->tapOutput);
    proph_draw_set_link_busy(t->hwBusy);
    synthlib_panel_ui_set_effect(t->through.on, kProphParamHwEngine);
    preset_panel_read_tick();
    int            id = hardware_link_identified(); // hardware notes §4

    if (id >= 0) {
        proph_set_param(user, kProphParamHwDevice, (double)(id & 0x0F) / 15.0);   // hardware notes §4: the Prophecy's global channel
        synthlib_plugin_param_edited(user, kProphParamHwDevice, (double)(id & 0x0F) / 15.0);
    }

    // another instance's store shows within a second
    if ((synthlib_now_seconds() - t->presetsChecked) >= 1.0) {
        t->presetsChecked = synthlib_now_seconds();
        (void)preset_banks_refresh(proph_presets());
    }
    preset_panel_set_file(t->patchPath, t->patchIndex);   // this instance's, every sync
    preset_panel_set_preset(t->preset, preset_edited(t, user));

    take_start_preset((tProphPlugin *)user);

    synthlib_panel_ui_sync(user);
}

static const tSynthLibPanel gPanel = {
    .canvasWidth  = PROPH_CANVAS_W,
    .init         = proph_panel_init,
    .sync         = proph_panel_sync,
    .frame        = synthlib_panel_ui_frame,
    .press        = synthlib_panel_ui_press,
    .dragBy       = synthlib_panel_ui_drag_by,
    .keepsPointer = synthlib_panel_ui_keeps_pointer,
    .dragTo       = synthlib_panel_ui_drag_to,
    .release      = synthlib_panel_ui_release,
    .scroll       = synthlib_panel_ui_scroll,
    .key          = synthlib_panel_ui_key,
    .pointer      = proph_draw_set_mouse,
    .menuActive   = synthlib_panel_ui_menu_active,
};

static void * proph_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height) {
    (void)desc;
    return synthlib_panel_view_create(&gPanel, inst, width, height);
}
#endif // SYNTHLIB_NO_EDITOR

// notes §29: what the host plays, to the plug-in and to the linked instrument
static void proph_host_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    synthlib_hardware_notes_key(&((tProphPlugin *)inst)->hwNotes, note, velocity, sampleOffset);
    proph_note_on(inst, channel, note, velocity, sampleOffset);
}

static void proph_host_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    synthlib_hardware_notes_key(&((tProphPlugin *)inst)->hwNotes, note, 0.0f, sampleOffset);
    proph_note_off(inst, channel, note, velocity, sampleOffset);
}

static void proph_host_set_param(void * inst, uint32_t id, double normalized) {
    if (id < kProphParamCount) {
        synthlib_hardware_notes_control(&((tProphPlugin *)inst)->hwNotes, &gProphParams[id], normalized);
    }
    proph_set_param(inst, id, normalized);
}

static void proph_host_param_points(void * inst, uint32_t id, const tSynthLibParamPoint * points, uint32_t count) {
    if (id < kProphParamCount) {
        synthlib_hardware_notes_points(&((tProphPlugin *)inst)->hwNotes, &gProphParams[id], points, count);
    }
    proph_param_points(inst, id, points, count);
}

static const tSynthLibBus        gOutputs[1] = {{"Out", 2, false, true}};

static const tSynthLibPluginDesc gDescriptor = {
    .name               = "ProphAlike",
    .vendor             = "Chris Purusha",
    .url                = "https://github.com/chrispurusha/AllAlike",
    .email              = "",
    .version            = PROPH_VERSION_STRING,

    .isInstrument       = true,
    .vst3SubCategory    = "Instrument|Synth",
    .outputs            = gOutputs,
    .numOutputs         =                                          1,
    .wantsMidiIn        = true,
    .wantsTransport     = true,   // notes §23: the tempo and song position, for the arpeggiator and the synced delay
    .wantsBypass        = true,

    .vst3ProcessorUid   = gProcessorUid,
    .vst3ControllerUid  = gControllerUid,
    .auType             = PROPH_AU_TYPE,
    .auSubType          = PROPH_AU_SUBTYPE,
    .auManufacturer     = PROPH_AU_MANUFACTURER,
    .auVersion          = PROPH_AU_VERSION,
    .auBundleId         = PROPH_AU_BUNDLE_ID,

    .params             = gProphParams,
    .numParams          = kProphParamCount,

    .editorDefaultWidth = PROPH_CANVAS_W,
    .editorMinWidth     = PROPH_CANVAS_W * 0.75,
    .editorMaxWidth     = PROPH_CANVAS_W * 2.0,
    .editorAspect       = PROPH_CANVAS_W / PROPH_CANVAS_H,

    .cb                 = {
        .create         = proph_create,
        .destroy        = proph_destroy,
        .prepare        = proph_prepare,
        .latencySamples = proph_latency_samples,
        .setActive      = proph_set_active,
        .setProcessing  = proph_set_processing,
        .reset          = proph_let_go,
        .process        = proph_process_or_mute,
        .noteOn         = proph_host_note_on,
        .noteOff        = proph_host_note_off,
        .setParam       = proph_host_set_param,
        .paramPoints    = proph_host_param_points,
        .getParam       = proph_get_param,
        .paramText      = proph_param_text,
        .getState       = proph_get_state,
        .setState       = proph_set_state,
#ifndef SYNTHLIB_NO_EDITOR
        .createView     = proph_create_view,
#endif
    }
};

SYNTHLIB_THROUGH_REGISTER(gDescriptor, "ProphAlike FX", gFxProcessorUid, gFxControllerUid, PROPH_AU_FX_SUBTYPE, "prophalike")
