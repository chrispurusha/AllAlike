/*
 * Sn2Alike - a synthesizer inspired by the Novation Supernova II, as a VST3 and Audio Unit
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
// Notes: Docs/code-notes/sn2Plugin.md - "// notes §k" refers there.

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
#include "synthlibBackdoor.h"
#include "synthlibResample.h"
#include "synthlibInput.h"
#include "synthlibLog.h"
#include "synthlibSwapFade.h"
#include "synthlibPanelView.h"
#include "synthlibTypes.h"
#include "inputState.h"
#include "sn2Draw.h"
#include "sn2Params.h"
#include "sn2Patch.h"
#include "synthlibCcIn.h"
#include "sn2Hardware.h"
#include "hardwareLinkMenu.h"
#include "synthlibPanelUi.h"
#include "synthlibCtlPoints.h"
#include "sn2Effects.h"
#include "sn2Voices.h"
#include "synthlibTap.h"
#include "synthlibSynthParts.h"
#include "sn2Arp.h"

// touch /tmp/sn2alike-log, read /tmp/sn2alike.log - see SynthLib's plugin/synthlibLog.h.

#ifndef SN2_VERSION_STRING
#define SN2_VERSION_STRING    "0.1.0"
#endif

#ifndef SN2_AU_VERSION
#define SN2_AU_VERSION    (0x00000100)
#endif

// THESE MAY NEVER CHANGE: a saved project finds the plug-in by them.
static const uint8_t gProcessorUid[16]    = {0xA3, 0xAF, 0x37, 0xA1, 0x94, 0xDF, 0x43, 0xD3, 0xB9, 0x53, 0xDF, 0x1E, 0x87, 0x62, 0xF5, 0xA2};
static const uint8_t gControllerUid[16]   = {0x2B, 0xE4, 0x1E, 0xF9, 0xA5, 0x0F, 0x4C, 0xF3, 0xAF, 0x46, 0xF5, 0x6D, 0x8F, 0x77, 0x8D, 0x53};
static const uint8_t gFxProcessorUid[16]  = {0xCD, 0x72, 0x14, 0x8F, 0x64, 0x93, 0x48, 0x1C, 0x94, 0xD0, 0xD7, 0x8C, 0x05, 0x5F, 0xE7, 0xFB};  // the effect: SynthLib's synthlibThrough
static const uint8_t gFxControllerUid[16] = {0x41, 0x6E, 0x7D, 0x34, 0xA4, 0xFE, 0x49, 0x11, 0x8A, 0x2F, 0x6F, 0x24, 0x14, 0x94, 0x63, 0x97};

// THESE MUST MATCH do-plugin - the bundle identifier especially
#define FOUR_CC(a, b, c, d)    (((uint32_t)(a) << 24) | ((uint32_t)(b) << 16) | ((uint32_t)(c) << 8) | (uint32_t)(d))
#define SN2_AU_TYPE            FOUR_CC('a', 'u', 'm', 'u')
#define SN2_AU_SUBTYPE         FOUR_CC('S', 'n', '2', 'a')
#define SN2_AU_FX_SUBTYPE      FOUR_CC('S', 'n', '2', 'x')
#define SN2_AU_MANUFACTURER    FOUR_CC('C', 'P', 'u', 'r')
#define SN2_AU_BUNDLE_ID       "com.chrispurusha.sn2alike.au"

// notes §2: a block's notes, played at their own sample when the block renders
#define MAX_EVENTS             (256)

#define DEFAULT_TEMPO          (120.0) // notes §13: until the host gives one
#define CLIP_HOLD_S            (1.5)
#define HOST_CEILING           (0.97675f)
#define HOST_CHUNK             (256u)
#define TAIL_FLOOR             (1.0e-5f) // notes §18: -100 dB
#define TAIL_HOLD_SECONDS      (3.0)     // notes §18: that quiet for this long, delay gaps included
#define SLEEP_SECONDS          (3.0)     // notes §22: silent this long with no voice sounding, the engine is not run
#define TAIL_WAIT_MS           (100)     // notes §18: a load gives the audio thread this long to take the tail
#define TAIL_DROP_FRAMES       (240u)    // notes §18
#define ZONE_CENTRE            (60)      // sn2Arp notes §8
#define GATE_NOTE              (60)      // notes §27: the instrument's C3
#define GATE_VELOCITY          (100.0f / 127.0f)
#define ENGINE_FRAMES          (4096u)   // notes §12: HOST_CHUNK at a host rate down to 2.5 kHz

typedef struct {
    uint32_t offset;
    uint8_t  note;
    bool     on;
    float    velocity;
} tSn2Event;

typedef struct {
    tSynthLibTap           tapVoices; // notes §21: the voices before the effects, and what leaves the plug-in, for the panel
    tSynthLibTap           tapOutput;
    tSynthLibHeldNotes     held;
    tSn2Voices             voices;
    tSynthLibResampler     resampler; // notes §12
    tSynthLibResampler     resamplerR;
    tSn2Effects            effects;
    bool                   bypassed;
    double                 hostRate;
    double                 tempo;
    float                  engine[ENGINE_FRAMES];
    float                  engineL[ENGINE_FRAMES], engineR[ENGINE_FRAMES];
    tSn2Event              events[MAX_EVENTS];
    uint32_t               eventCount;
    double                 values[kSn2ParamCount]; // normalized
    // notes §5: the sound, beyond its parameters - main thread, and the host's state calls
    char                   soundName[SN2_SINGLE_NAME_LENGTH + 1];
    bool                   haveBase;
    uint8_t                base[SN2_SINGLE_LENGTH]; // the Single it came from, whose bytes a save keeps
    char                   patchPath[1024];
    int                    patchIndex;              // its place in that file
    int                    preset;                  // from 1, 0 none
    double                 presetsChecked;
    tSynthLibSwapFade      fade;
    _Atomic bool           clipped; // the audio thread saw the ceiling; the panel holds the lamp
    double                 clipUntil;
    // notes §14: the link to the instrument
    tHardwareSender        hw;           // the link to the instrument, hardwareLink notes §3
    bool                   hwBusy;       // Link on, but another instance has the instrument
    tSynthLibHardwareNotes hwNotes;      // Notes on: what the host plays, to the instrument
    tSynthLibThrough       through;      // the effect: the instrument's own sound, unchanged
    uint8_t                hwDevice;
    _Atomic bool           startPreset;  // notes: a new instance plays A000
    _Atomic int            wantPreset;   // a program change waiting for the fade
    _Atomic uint32_t       edits;        // notes §28: a setting of the voices' own changed, for the audio thread to take
    _Atomic bool           clearEffects; // notes §15: a new sound starts with empty effects, the old one's echoes gone
    tSn2Voices             tailVoices;   // notes §18: the last sound, playing out beside the new one
    tSn2Effects            tailEffects;
    tSn2Sound              tailSound, lastSound;
    tSn2EffectsSound       tailFx, lastFx;
    double                 tailGain, lastGain;
    bool                   tailOn, haveLast;
    uint32_t               tailQuiet;                                        // engine frames below TAIL_FLOOR
    float                  dropL[TAIL_DROP_FRAMES], dropR[TAIL_DROP_FRAMES]; // notes §18: a replaced tail's last 5 ms
    uint32_t               dropAt, dropCount;
    uint32_t               outQuiet;                                         // notes §22: host frames the output has been silent
    _Atomic bool           tailWanted;                                       // a load from the main thread waits for the audio thread to take the tail
    float                  tailEngine[ENGINE_FRAMES], tailL[ENGINE_FRAMES], tailR[ENGINE_FRAMES];
    tSynthLibCtlPoints     ctl;                                              // notes §17: this block's wheel and bend, each at its frame
    tSn2Arp                arp;                                              // notes §19: between the keys and the voices
    int                    arpTranspose;                                     // sn2Arp notes §8: the last zone key, in semitones
    bool                   arpPedal;                                         // the pedal as the arpeggiator last saw it
    tSynthLibCcInState     ccState;                                          // notes §24
    tSynthLibInput         input;                                            // notes §26: the side-chain at the engine's rate
    const float *          hostIn[2];                                        // this block's, as far as it has been rendered; NULL with none
    float                  engineIn[2][ENGINE_FRAMES];
    bool                   gateHeld;                                         // notes §27: Constant Gate's key is down
    bool                   hostPlays;                                        // for synthlib_transport_stopped()
} tSn2Plugin;

// notes §20a: an optional second set of voices, chosen by Maths
#ifdef SN2_TWIN
#include "sn2TwinPlugin.inc"
#else
#define twin_chosen(normalized)    (false)
#define twin_set(voices, on)       ((void)(voices))
#define twin_words(t, sound)       ((void)(sound))
#endif

static uint32_t voice_limit(const tSn2Plugin * t) {
    return 1u + (uint32_t)lround(t->values[kSn2ParamVoiceLimit] * (SN2_MAX_VOICES - 1));
}

static void link_tick(void * inst);

static void * sn2_create(const tSynthLibPluginDesc * desc) {
    tSn2Plugin * t = (tSn2Plugin *)calloc(1, sizeof(tSn2Plugin));

    if (t == NULL) {
        return NULL;
    }
    t->through.on  = !desc->isInstrument;
    synthlib_cc_in_reset(&t->ccState);

    for (uint32_t i = 0; i < kSn2ParamCount; i++) {
        t->values[i] = gSn2Params[i].defaultNormalized;
    }

    t->hw.lock     = -1;
    synthlib_swap_fade_init(&t->fade);
    preset_banks_refresh(sn2_presets());
    t->startPreset = true;

    snprintf(t->soundName, sizeof(t->soundName), "Init");
    sn2_voices_init(&t->voices);
    sn2_arp_reset(&t->arp);
    sn2_voices_set_clean(&t->voices, t->values[kSn2ParamAntiAlias] >= 0.5);        // voices notes §17: On unless the host says otherwise
    twin_set(&t->voices, twin_chosen(t->values[kSn2ParamArithmetic]));
    sn2_effects_reset(&t->effects);
    sn2_voices_init(&t->tailVoices);
    twin_set(&t->tailVoices, true);   // allocated here and not on the audio thread
    t->hostRate    = 48000.0;
    t->tempo       = DEFAULT_TEMPO;
    synthlib_resample_init(&t->resampler, SN2_ENGINE_HZ, t->hostRate);
    synthlib_resample_init(&t->resamplerR, SN2_ENGINE_HZ, t->hostRate);
    synthlib_input_init(&t->input, t->hostRate, SN2_ENGINE_HZ);
    synthlib_tap_init(&t->tapVoices, SN2_ENGINE_HZ);
    synthlib_tap_init(&t->tapOutput, t->hostRate);
    sn2_voices_set_limit(&t->voices, voice_limit(t));
#ifndef SYNTHLIB_NO_EDITOR
    sn2_hardware_init();
    synthlib_panel_ui_prefs_init("Sn2Alike");   // the prefs file, the dial mode and the look
    hardware_link_menu_init("hardwarePort", NULL);
    synthlib_idle_add(t, link_tick);
#endif
    synthlib_log_line("created - Sn2Alike %s", SN2_VERSION_STRING);
    return t;
}

static void sn2_destroy(void * inst) {
    synthlib_idle_remove(inst);
    synthlib_hardware_notes_stop(&((tSn2Plugin *)inst)->hwNotes);
    synthlib_through_free(&((tSn2Plugin *)inst)->through);
    sn2_voices_free(&((tSn2Plugin *)inst)->voices);
    sn2_voices_free(&((tSn2Plugin *)inst)->tailVoices);
    hardware_link_release(&((tSn2Plugin *)inst)->hw.lock);
    synthlib_resample_free(&((tSn2Plugin *)inst)->resampler);
    synthlib_resample_free(&((tSn2Plugin *)inst)->resamplerR);
    synthlib_input_free(&((tSn2Plugin *)inst)->input);
    free(inst);
}

// notes §5: the plug-in's own state, after the parameters
#define STATE_MAGIC     "TIS1"
#define STATE_LENGTH    (4 + (SN2_SINGLE_NAME_LENGTH + 1) + 1 + SN2_SINGLE_LENGTH + 1024 + 2 + 2)
#define STATE_SAVED     (STATE_LENGTH + 1)   // notes §31: and a byte that says the lists are as they are now

static size_t sn2_get_state(void * inst, void * out, size_t len) {
    tSn2Plugin * t = (tSn2Plugin *)inst;
    uint8_t *    o = (uint8_t *)out;

    if ((out == NULL) || (len < STATE_SAVED)) {
        return STATE_SAVED;
    }
    memcpy(o, STATE_MAGIC, 4);
    o   += 4;
    memcpy(o, t->soundName, SN2_SINGLE_NAME_LENGTH + 1);
    o   += SN2_SINGLE_NAME_LENGTH + 1;
    *o++ = t->haveBase ? 1 : 0;
    memcpy(o, t->base, SN2_SINGLE_LENGTH);
    o   += SN2_SINGLE_LENGTH;
    memcpy(o, t->patchPath, 1024);
    o   += 1024;
    *o++ = (uint8_t)(t->patchIndex >> 8);
    *o++ = (uint8_t)(t->patchIndex & 0xFF);
    *o++ = (uint8_t)(t->preset >> 8);
    *o++ = (uint8_t)(t->preset & 0xFF);
    *o   = 1;
    return STATE_SAVED;
}

// notes §31: a project from 1.1.1 or before holds these as steps of a list of three; they have five now
static void sn2_lists_have_grown(tSn2Plugin * t) {
    static const uint32_t kGrown[] = {kSn2ParamOscShape, kSn2ParamOsc2Shape, kSn2ParamOsc3Shape, kSn2ParamChorusType};

    for (size_t i = 0; i < sizeof(kGrown) / sizeof(kGrown[0]); i++) {
        t->values[kGrown[i]] = (double)lround(t->values[kGrown[i]] * 2.0) / 4.0;
    }
}

static void sn2_set_state(void * inst, const void * data, size_t len) {
    tSn2Plugin *    t = (tSn2Plugin *)inst;
    const uint8_t * d = (const uint8_t *)data;

    if ((data == NULL) || (len < STATE_LENGTH) || (memcmp(d, STATE_MAGIC, 4) != 0)) {
        return;
    }
    atomic_store(&t->startPreset, false); // a project's sound, not A001
    atomic_store(&t->wantPreset, 0);      // nor a program change still waiting for its fade, which would land on this sound
    synthlib_swap_fade_end(&t->fade);
    atomic_store(&t->clearEffects, true); // notes §15
    d                                   += 4;
    memcpy(t->soundName, d, SN2_SINGLE_NAME_LENGTH + 1);
    t->soundName[SN2_SINGLE_NAME_LENGTH] = '\0';
    d                                   += SN2_SINGLE_NAME_LENGTH + 1;
    t->haveBase                          = (*d++ != 0);
    memcpy(t->base, d, SN2_SINGLE_LENGTH);
    d                                   += SN2_SINGLE_LENGTH;
    memcpy(t->patchPath, d, 1024);
    t->patchPath[1023]                   = '\0';
    d                                   += 1024;
    t->patchIndex                        = (d[0] << 8) | d[1];
    t->preset                            = (d[2] << 8) | d[3];
    t->preset                            = ((t->preset >= 1) && (t->preset <= SN2_MAX_PRESETS)) ? t->preset : 0;

    if (len < STATE_SAVED) {
        sn2_lists_have_grown(t);
    }
}

static bool tails(const tSn2Plugin * t) {
    return t->values[kSn2ParamTails] >= 0.5;
}

// notes §18: the tail's next frames, in tailL and tailR
static void tail_voice(tSn2Plugin * t, uint32_t need) {
    memset(t->tailEngine, 0, (size_t)need * sizeof(float));
    sn2_voices_render(&t->tailVoices, &t->tailSound, t->tailEngine, need, t->tailGain);

    if (t->values[kSn2ParamEffectsBypass] > 0.5) {
        sn2_effects_bypass(&t->tailEffects, t->tailEngine, t->tailL, t->tailR, need);
    } else {
        sn2_effects_process(&t->tailEffects, &t->tailFx, t->tailEngine, t->tailL, t->tailR, need);
    }
}

// notes §18: a tail another is about to replace - its next 5 ms, fading, kept to be played under the new sound
static void tail_drop(tSn2Plugin * t) {
    uint32_t left = t->dropCount - t->dropAt;

    if (!t->tailOn) {
        return;
    }
    tail_voice(t, TAIL_DROP_FRAMES);

    for (uint32_t k = 0; k < TAIL_DROP_FRAMES; k++) {
        float g = 1.0f - ((float)(k + 1) / (float)TAIL_DROP_FRAMES);

        t->dropL[k] = (g * t->tailL[k]) + ((k < left) ? t->dropL[t->dropAt + k] : 0.0f);   // one dropped less than 5 ms ago plays out too
        t->dropR[k] = (g * t->tailR[k]) + ((k < left) ? t->dropR[t->dropAt + k] : 0.0f);
    }

    t->dropAt    = 0u;
    t->dropCount = TAIL_DROP_FRAMES;
}

// notes §18: the sounding voices and their effects carry on with the sound they had, every note let go
static void tail_take(tSn2Plugin * t) {
    if (!t->haveLast) {
        return;
    }
    tail_drop(t);

    sn2_voices_copy(&t->tailVoices, &t->voices);
    t->tailEffects = t->effects;
    t->tailSound   = t->lastSound;
    t->tailFx      = t->lastFx;
    t->tailGain    = t->lastGain;
    sn2_voices_release_all(&t->tailVoices, &t->tailSound);
    t->tailOn      = true;
    t->tailQuiet   = 0u;
    sn2_effects_reset(&t->effects);   // notes §18a: moved, not copied
    sn2_voices_all_off(&t->voices);
    t->gateHeld    = false;           // notes §27: the new sound's starts with it
    sn2_arp_reset(&t->arp);           // notes §19a
}

// notes §18: the tail into the output, until it has been quiet long enough to be let go
static void tail_render(tSn2Plugin * t, uint32_t need) {
    float peak = 0.0f;

    tail_voice(t, need);

    for (uint32_t k = 0; k < need; k++) {
        t->engineL[k] += t->tailL[k];
        t->engineR[k] += t->tailR[k];
        peak           = fmaxf(peak, fmaxf(fabsf(t->tailL[k]), fabsf(t->tailR[k])));
    }

    t->tailQuiet = (peak < TAIL_FLOOR) ? (t->tailQuiet + need) : 0u;
    t->tailOn    = (t->tailQuiet < (uint32_t)(TAIL_HOLD_SECONDS * SN2_ENGINE_HZ));
}

static void tail_drop_render(tSn2Plugin * t, uint32_t need) {
    for (uint32_t k = 0; (k < need) && (t->dropAt < t->dropCount); k++, t->dropAt++) {
        t->engineL[k] += t->dropL[t->dropAt];
        t->engineR[k] += t->dropR[t->dropAt];
    }
}

// notes §12: voices at their own rate, converted to the host's
// notes §22: nothing sounding, no tail, and the output silent long enough for any echo to have died
static bool asleep(const tSn2Plugin * t) {
    for (size_t i = 0; i < (sizeof(t->voices.voice) / sizeof(t->voices.voice[0])); i++) {
        if (t->voices.voice[i].active) {
            return false;
        }
    }

    return !t->tailOn && (t->dropAt >= t->dropCount) && (t->outQuiet >= (uint32_t)(SLEEP_SECONDS * t->hostRate));
}

// notes §26: the side-chain's next frames, at the engine's rate and into the voices, while a sound plays them
static void feed_input(tSn2Plugin * t, const tSn2Sound * sound, uint32_t chunk, uint32_t need) {
    bool live = (t->hostIn[0] != NULL) && (sn2_sound_uses_input(sound) || (t->tailOn && sn2_sound_uses_input(&t->tailSound)));

    if (live) {
        synthlib_input_convert(&t->input, t->hostIn[0], t->hostIn[1], chunk, t->engineIn[0], t->engineIn[1], need);
    } else {
        synthlib_input_reset(&t->input);
    }
    sn2_voices_set_input(&t->voices, live ? t->engineIn[0] : NULL, live ? t->engineIn[1] : NULL);
    sn2_voices_set_input(&t->tailVoices, live ? t->engineIn[0] : NULL, live ? t->engineIn[1] : NULL);
}

// notes §26: past what has been rendered, or slept through
static void input_past(tSn2Plugin * t, uint32_t frames) {
    for (int c = 0; c < 2; c++) {
        t->hostIn[c] = (t->hostIn[c] != NULL) ? (t->hostIn[c] + frames) : NULL;
    }
}

// notes §27: Constant Gate holds C3 from the moment a sound has it, and lets it go with it
static void gate_follow(tSn2Plugin * t, const tSn2Sound * sound) {
    bool want = t->values[kSn2ParamConstantGate] >= 0.5;

    if (want && !t->gateHeld) {
        sn2_voices_note_on(&t->voices, sound, GATE_NOTE, GATE_VELOCITY);
    } else if (!want && t->gateHeld) {
        sn2_voices_note_off(&t->voices, sound, GATE_NOTE);
    }
    t->gateHeld = want;
}

static void render_host(tSn2Plugin * t, const tSn2Sound * sound, float * outL, float * outR, uint32_t frames, double gain) {
    tSn2EffectsSound effects = sn2_effects_sound(t->values, t->tempo);

    t->lastSound = *sound;   // notes §18: what a tail taken at the next change keeps
    t->lastFx    = effects;
    t->lastGain  = gain;
    t->haveLast  = true;

    while (frames > 0) {
        uint32_t chunk = (frames < HOST_CHUNK) ? frames : HOST_CHUNK;

        if (asleep(t)) {                                          // notes §22
            sn2_voices_idle(&t->voices, sound, chunk / t->hostRate);
            memset(outL, 0, chunk * sizeof(float));
            synthlib_tap_write(&t->tapVoices, outL, NULL, chunk); // notes §22: the scope empties rather than holding its last trace
            synthlib_tap_write(&t->tapOutput, outL, NULL, chunk);

            if (outR != NULL) {
                memset(outR, 0, chunk * sizeof(float));
            }
            input_past(t, chunk);
            outL   += chunk;
            outR    = (outR != NULL) ? (outR + chunk) : NULL;
            frames -= chunk;
            continue;
        }
        uint32_t need  = synthlib_resample_needed(&t->resampler, chunk);

        memset(t->engine, 0, (size_t)need * sizeof(float));
        feed_input(t, sound, chunk, need);
        input_past(t, chunk);
        sn2_voices_render(&t->voices, sound, t->engine, need, gain);
        synthlib_tap_write(&t->tapVoices, t->engine, NULL, need);   // notes §21

        if (t->values[kSn2ParamEffectsBypass] > 0.5) {
            sn2_effects_bypass(&t->effects, t->engine, t->engineL, t->engineR, need);
            t->bypassed = true;
        } else {
            if (t->bypassed) {   // notes §15: they start from silence
                sn2_effects_reset(&t->effects);
                t->bypassed = false;
            }
            sn2_effects_process(&t->effects, &effects, t->engine, t->engineL, t->engineR, need);
        }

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
        float headroom = synthlib_headroom_gain(synthlib_headroom_step(t->values[kSn2ParamHeadroom]));    // the GLOBAL page's Headroom: 0 dB is the instrument's level

        for (uint32_t i = 0; i < chunk; i++) {
            outL[i] = headroom * fminf(HOST_CEILING, fmaxf(-HOST_CEILING, outL[i]));

            if (outR != NULL) {
                outR[i] = headroom * fminf(HOST_CEILING, fmaxf(-HOST_CEILING, outR[i]));
            }
        }

        synthlib_tap_write(&t->tapOutput, outL, outR, chunk);
        t->outQuiet = synthlib_count_quiet(t->outQuiet, TAIL_FLOOR, outL, outR, chunk);   // notes §22
        outL       += chunk;
        outR        = (outR != NULL) ? (outR + chunk) : NULL;
        frames     -= chunk;
    }
}

static uint32_t sn2_latency_samples(void * inst) {
    return ((tSn2Plugin *)inst)->resampler.latency;
}

static void sn2_prepare(void * inst, const tSynthLibSetup * setup) {
    tSn2Plugin * t = (tSn2Plugin *)inst;

    t->hostRate = setup->sampleRate;
    t->outQuiet = (uint32_t)(SLEEP_SECONDS * t->hostRate);   // notes §22: a plug-in that has played nothing starts asleep
    synthlib_resample_init(&t->resampler, SN2_ENGINE_HZ, t->hostRate);
    synthlib_resample_init(&t->resamplerR, SN2_ENGINE_HZ, t->hostRate);
    synthlib_input_init(&t->input, t->hostRate, SN2_ENGINE_HZ);
    synthlib_tap_init(&t->tapOutput, t->hostRate);

    if (setup->offline) {
        atomic_store(&t->startPreset, false);   // an offline render plays what it is given
    }
    synthlib_hardware_notes_prepare(&t->hwNotes, setup);
    synthlib_through_prepare(&t->through, setup);
}

static void sn2_set_active(void * inst, bool active) {
    (void)active;
    ((tSn2Plugin *)inst)->eventCount = 0;
    ((tSn2Plugin *)inst)->gateHeld   = false;
    sn2_voices_all_off(&((tSn2Plugin *)inst)->voices);
    sn2_arp_reset(&((tSn2Plugin *)inst)->arp);
    synthlib_hardware_notes_stop(&((tSn2Plugin *)inst)->hwNotes);
}

// a host may stop without switching off, or ask for silence: no key stays down here or on the linked instrument
static void sn2_let_go(void * inst) {
    sn2_set_active(inst, false);
}

static void sn2_set_processing(void * inst, bool running) {
    (void)running;
    sn2_let_go(inst);
}

static void sn2_set_param(void * inst, uint32_t id, double normalized);

// notes §24: the instrument's controller table (its manual), each onto the parameter it sets
static const struct {
    uint8_t  cc;
    uint32_t id;
}                          kControllers[] = {
    {  4, kSn2ParamRing23        },
    {  5, kSn2ParamGlideTime     },
    {  7, kSn2ParamVolume        },
    { 10, kSn2ParamPan           },
    { 11, kSn2ParamOsc1Fine      },
    { 12, kSn2ParamOsc3Fine      },
    { 13, kSn2ParamOscSoften     },
    { 14, kSn2ParamOsc2Soften    },
    { 15, kSn2ParamOsc3Soften    },
    { 16, kSn2ParamLfo1Speed     },
    { 17, kSn2ParamLfo1Delay     },
    { 18, kSn2ParamLfo2Speed     },
    { 19, kSn2ParamLfo2Delay     },
    { 20, kSn2ParamOsc1PitchEnv2 },
    { 21, kSn2ParamOsc1Lfo1Pitch },
    { 22, kSn2ParamPulseWidth    },
    { 23, kSn2ParamOsc2Fine      },
    { 24, kSn2ParamNoiseSoften   },
    { 25, kSn2ParamOsc2PitchEnv2 },
    { 26, kSn2ParamOsc2Lfo1Pitch },
    { 27, kSn2ParamOsc2Width     },
    { 28, kSn2ParamOscLevel      },
    { 29, kSn2ParamOsc2Level     },
    { 30, kSn2ParamNoiseLevel    },
    { 31, kSn2ParamRing13        },
    { 33, kSn2ParamOsc3Level     },
    { 34, kSn2ParamFilterTrack   },
    { 35, kSn2ParamLfo2Cutoff    },
    { 36, kSn2ParamOsc1Env2Level },
    { 37, kSn2ParamOsc2Env2Level },
    { 38, kSn2ParamOsc3Env2Level },
    { 39, kSn2ParamNoiseEnv2Level},
    { 40, kSn2ParamOsc3PitchEnv2 },
    { 41, kSn2ParamOsc3Lfo1Pitch },
    { 42, kSn2ParamOsc3Width     },
    { 43, kSn2ParamOsc1WidthEnv2 },
    { 44, kSn2ParamOsc2WidthEnv2 },
    { 45, kSn2ParamOsc3WidthEnv2 },
    { 46, kSn2ParamOsc1Lfo1Width },
    { 47, kSn2ParamOsc2Lfo1Width },
    { 48, kSn2ParamOsc3Lfo1Width },
    { 49, kSn2ParamOscSync       },
    { 50, kSn2ParamOsc2Sync      },
    { 51, kSn2ParamOsc3Sync      },
    { 52, kSn2ParamOsc1SyncEnv2  },
    { 53, kSn2ParamOsc2SyncEnv2  },
    { 54, kSn2ParamOsc3SyncEnv2  },
    { 55, kSn2ParamOsc1SyncLfo1  },
    { 56, kSn2ParamOsc2SyncLfo1  },
    { 57, kSn2ParamOsc3SyncLfo1  },
    { 59, kSn2ParamEnv3Cutoff    },
    { 60, kSn2ParamLfo1Cutoff    },
    { 61, kSn2ParamOsc1SoftenEnv2},
    { 62, kSn2ParamOsc2SoftenEnv2},
    { 63, kSn2ParamOsc3SoftenEnv2},
    { 66, kSn2ParamOsc1PitchEnv3 },
    { 67, kSn2ParamOsc2PitchEnv3 },
    { 68, kSn2ParamOsc3PitchEnv3 },
    { 69, kSn2ParamOsc1Lfo2Width },
    { 70, kSn2ParamOsc2Lfo2Width },
    { 71, kSn2ParamOsc3Lfo2Width },
    { 72, kSn2ParamResEnv2       },
    { 73, kSn2ParamResLfo1       },
    { 74, kSn2ParamEnv3Delay     },
    { 75, kSn2ParamEnv3Attack    },
    { 76, kSn2ParamEnv3Decay     },
    { 77, kSn2ParamEnv3Sustain   },
    { 78, kSn2ParamEnv3Release   },
    { 79, kSn2ParamEnv3Velocity  },
    { 82, kSn2ParamLfo1Offset    },
    { 83, kSn2ParamLfo2Offset    },
    { 85, kSn2ParamResEnv3       },
    { 86, kSn2ParamResLfo2       },
    { 87, kSn2ParamChorusSpeed   },
    { 88, kSn2ParamChorusDepth   },
    { 89, kSn2ParamChorusFeedback},
    { 90, kSn2ParamDistLevel     },
    { 91, kSn2ParamReverbSend    },
    { 92, kSn2ParamDelaySend     },
    { 93, kSn2ParamChorusSend    },
    { 95, kSn2ParamReverbDecay   },
    { 96, kSn2ParamReverbDamp    },
    {101, kSn2ParamDelayTime     },
    {102, kSn2ParamDelayFeedback },
    {103, kSn2ParamDelayDamp     },
    {104, kSn2ParamFilterDrive   },
    {105, kSn2ParamCutoff        },
    {106, kSn2ParamResonance     },
    {107, kSn2ParamEnv2Cutoff    },
    {108, kSn2ParamAmpAttack     },
    {109, kSn2ParamAmpDecay      },
    {110, kSn2ParamAmpSustain    },
    {111, kSn2ParamAmpRelease    },
    {112, kSn2ParamAmpVelocity   },
    {113, kSn2ParamEnv2Delay     },
    {114, kSn2ParamEnv2Attack    },
    {115, kSn2ParamEnv2Decay     },
    {116, kSn2ParamEnv2Sustain   },
    {117, kSn2ParamEnv2Release   },
    {118, kSn2ParamEnv2Velocity  },
};

static int cc_translate(void * inst, const double * values, int control, int value, uint32_t ids[], double normalized[]) {
    (void)inst;
    (void)values;

    for (size_t k = 0; k < sizeof(kControllers) / sizeof(kControllers[0]); k++) {
        if ((kControllers[k].cc == control) && sn2_patch_from_controller(kControllers[k].id, value, &normalized[0])) {
            ids[0] = kControllers[k].id;
            return 1;
        }
    }

    return 0;
}

static const tSynthLibCcIn gCcIn = {kSn2ParamCcIn, kSn2ParamReceiveCc, cc_translate, false};

// notes §24: the controllers the parameters name, then every other one to its own hidden parameter
static bool sn2_midi_mapping(const tSynthLibPluginDesc * desc, void * inst, uint8_t channel, int16_t control, uint32_t * idOut) {
    (void)desc;
    (void)inst;
    (void)channel;

    for (uint32_t id = 0; id < kSn2ParamCount; id++) {
        if ((gSn2Params[id].midiControl != SYNTHLIB_MIDI_NONE) && (gSn2Params[id].midiControl == control)) {
            *idOut = id;
            return true;
        }
    }

    return synthlib_cc_in_mapping(&gCcIn, control, idOut);
}

static tSn2Sound make_sound(const tSn2Plugin * t) {
    tSn2Sound sound = (tSn2Sound){
        .osc            = {
            OSC_SOUND(t->values, kSn2ParamOscShape,  kSn2ParamPulseWidth, kSn2ParamOscSoften,  kSn2ParamOscLevel,  kSn2ParamOsc1Octave, kSn2ParamOsc1Semitone, kSn2ParamOsc1Fine, kSn2ParamOscSync),
            OSC_SOUND(t->values, kSn2ParamOsc2Shape, kSn2ParamOsc2Width,  kSn2ParamOsc2Soften, kSn2ParamOsc2Level, kSn2ParamOsc2Octave, kSn2ParamOsc2Semitone, kSn2ParamOsc2Fine, kSn2ParamOsc2Sync),
            OSC_SOUND(t->values, kSn2ParamOsc3Shape, kSn2ParamOsc3Width,  kSn2ParamOsc3Soften, kSn2ParamOsc3Level, kSn2ParamOsc3Octave, kSn2ParamOsc3Semitone, kSn2ParamOsc3Fine, kSn2ParamOsc3Sync),
        },
        .cutoff         = t->values[kSn2ParamCutoff] * 127.0,
        .resonance      = t->values[kSn2ParamResonance] * 127.0,
        .tracking       = t->values[kSn2ParamFilterTrack],
        .overdrive      = t->values[kSn2ParamFilterDrive] * 127.0,
        .normalise      = t->values[kSn2ParamFilterQ] * 127.0,
        .filterWidth    = t->values[kSn2ParamFilterWidth] * 127.0,
        .oscsFree       = t->values[kSn2ParamOscTrigger] > 0.5,
        .glideTime      = t->values[kSn2ParamGlideTime] * 127.0,
        .glideStyle     = (int)lround(t->values[kSn2ParamGlideStyle]),
        .glideCurve     = (int)lround(t->values[kSn2ParamGlideCurve]),
        .glideType      = (int)lround(t->values[kSn2ParamGlideType] * 9.0),
        .ampVelocity    = t->values[kSn2ParamAmpVelocity] * 127.0,
        .filterType     = (uint32_t)lround(t->values[kSn2ParamFilterType] * 11.0),
        .filterSlope    = (uint32_t)lround(t->values[kSn2ParamFilterSlope] * 2.0),
        .ampAttack      = t->values[kSn2ParamAmpAttack] * 127.0,
        .ampDecay       = t->values[kSn2ParamAmpDecay] * 127.0,
        .ampSustain     = t->values[kSn2ParamAmpSustain] * 127.0,
        .ampRelease     = t->values[kSn2ParamAmpRelease] * 127.0,
        .ampSustainTime = t->values[kSn2ParamAmpSustainTime] * 127.0,
        .ampSustainRate = t->values[kSn2ParamAmpSustainRate] * 127.0,
        .noiseLevel     = t->values[kSn2ParamNoiseLevel] * 127.0 / 128.0,
        .noiseSoften    = t->values[kSn2ParamNoiseSoften] * 127.0,
        .ring13         = t->values[kSn2ParamRing13] * 127.0 / 128.0,
        .ring23         = t->values[kSn2ParamRing23] * 127.0 / 128.0,
        .env            = {MOD_ENV_SOUND(t->values, kSn2ParamEnv2Attack, kSn2ParamEnv2Decay, kSn2ParamEnv2Sustain, kSn2ParamEnv2Release, kSn2ParamEnv2Velocity, kSn2ParamEnv2Cutoff, kSn2ParamEnv2SustainTime, kSn2ParamEnv2SustainRate), MOD_ENV_SOUND(t->values, kSn2ParamEnv3Attack, kSn2ParamEnv3Decay, kSn2ParamEnv3Sustain, kSn2ParamEnv3Release, kSn2ParamEnv3Velocity, kSn2ParamEnv3Cutoff, kSn2ParamEnv3SustainTime, kSn2ParamEnv3SustainRate)},
    };

    sn2_controls_sound(t->values, t->tempo, &sound);
    sound.tempo = t->tempo;

    if (t->values[kSn2ParamArpOn] >= 0.5) {
        sound.pedal = false;   // notes §19: with the arpeggiator on the pedal latches it, and holds no voice
    }
    sound.twin  = twin_chosen(t->values[kSn2ParamArithmetic]);
    twin_words(t, &sound);
    return sound;
}

// sn2Arp notes §8: the keys that move the arpeggio rather than join it
static bool zone_listens(const tSn2Plugin * t) {
    return (t->values[kSn2ParamArpTranspose] >= 0.5) && (t->values[kSn2ParamArpZone] >= 0.5);
}

static bool zone_takes(tSn2Plugin * t, const tSn2Event * e) {
    int low = (int)lround(t->values[kSn2ParamArpZoneLow] * 127.0), high = (int)lround(t->values[kSn2ParamArpZoneHigh] * 127.0);

    if (!e->on || !zone_listens(t) || (e->note < low) || (e->note > high)) {
        return false;
    }
    t->arpTranspose = e->note + (int)lround(t->values[kSn2ParamArpZoneTune] * 127.0) - 64 - ZONE_CENTRE;
    return true;
}

// notes §19: the arpeggiator's settings, from the panel; the pedal latches as Latch does
static tSn2ArpSettings arp_settings(const tSn2Plugin * t) {
    const double * v = t->values;

    return (tSn2ArpSettings){
        .on           = v[kSn2ParamArpOn] >= 0.5,
        .bank         = (int)lround(v[kSn2ParamArpBank] * 2.0),
        .pattern      = (int)lround(v[kSn2ParamArpPattern] * 127.0),
        .sync         = (int)lround(v[kSn2ParamArpSync] * 34.0),
        .gate         = (int)lround(v[kSn2ParamArpGate] * 3.0),
        .octaves      = 1 + (int)lround(v[kSn2ParamArpOctaves] * 3.0),
        .fill         = (int)lround(v[kSn2ParamArpFill] * 5.0),
        .velocity     = (int)lround(v[kSn2ParamArpVelocity] * 3.0),
        .keysync      = v[kSn2ParamArpKeysync] >= 0.5,
        .quantise     = (int)lround(v[kSn2ParamArpQuantise] * 4.0),
        .latch        = (v[kSn2ParamArpLatch] >= 0.5) || (v[kSn2ParamSustainPedal] >= 0.5),
        .latchPattern = v[kSn2ParamArpLatchType] >= 0.5,
        .constant     = v[kSn2ParamArpConstant] >= 0.5,
        .mute         = v[kSn2ParamArpMute] >= 0.5,
        .transpose    = zone_listens(t) ? t->arpTranspose : 0,
    };
}

static void play_arp(tSn2Plugin * t, const tSn2Sound * sound, const tSn2ArpEvent * events, uint32_t count) {
    for (uint32_t i = 0; i < count; i++) {
        if (events[i].on) {
            sn2_voices_note_on(&t->voices, sound, events[i].note, events[i].velocity);
        } else {
            sn2_voices_note_off(&t->voices, sound, events[i].note);
        }
    }
}

// notes §19: the arpeggiator switched off, the host stopped, or the pedal let up, since the last look
static void arp_follow(tSn2Plugin * t, const tSn2Sound * sound, bool stopped) {
    tSn2ArpEvent    events[SN2_ARP_EVENTS];
    tSn2ArpSettings s     = arp_settings(t);
    bool            pedal = t->values[kSn2ParamSustainPedal] >= 0.5;
    uint32_t        n     = 0;

    if (!s.on || stopped) {
        n = t->arp.running ? sn2_arp_stop(&t->arp, events) : 0;
        sn2_arp_reset(&t->arp);
    } else if (t->arpPedal && !pedal && (t->values[kSn2ParamArpLatch] < 0.5)) {
        n = sn2_arp_let_go(&t->arp, events);
    }
    t->arpPedal = pedal;
    play_arp(t, sound, events, n);
}

static void play(tSn2Plugin * t, const tSn2Sound * sound, const tSn2Event * e) {
    tSn2ArpSettings s = arp_settings(t);

    if (s.on && zone_takes(t, e)) {
        return;
    }

    if (s.on) {
        tSn2ArpEvent events[SN2_ARP_EVENTS];

        play_arp(t, sound, events, sn2_arp_key(&t->arp, &s, e->note, e->velocity, e->on, events));
    } else if (e->on) {
        sn2_voices_note_on(&t->voices, sound, e->note, e->velocity);
    } else {
        sn2_voices_note_off(&t->voices, sound, e->note);
        t->gateHeld = t->gateHeld && (e->note != GATE_NOTE);   // notes §27: struck again at the next block
    }
}

// notes §19: the host's audio up to a frame, the arpeggiator's notes at theirs
static void advance(tSn2Plugin * t, const tSn2Sound * sound, float * left, float * right, uint32_t * done, uint32_t to, double gain) {
    tSn2ArpEvent    events[SN2_ARP_EVENTS];
    tSn2ArpSettings s     = arp_settings(t);
    uint32_t        start = *done;   // what the arpeggiator counts its frames from
    uint32_t        n     = 0;

    if (to <= *done) {
        return;
    }

    if (s.on) {
        n = sn2_arp_run(&t->arp, &s, to - *done, t->hostRate, t->tempo, events);
    }

    for (uint32_t i = 0; i <= n; i++) {
        uint32_t at = (i < n) ? (start + events[i].frame) : to;

        if (at > *done) {
            render_host(t, sound, left + *done, (right != NULL) ? (right + *done) : NULL, at - *done, gain);
            *done = at;
        }

        if (i < n) {
            play_arp(t, sound, &events[i], 1);
        }
    }
}

// notes §2: a full queue plays the note at once rather than lose it
static void queue(tSn2Plugin * t, tSn2Event e) {
    if (t->eventCount < MAX_EVENTS) {
        t->events[t->eventCount++] = e;
    } else {
        tSn2Sound sound = make_sound(t);

        play(t, &sound, &e);
    }
}

// notes §14: the instrument takes its notes from the host, never from Link
// notes §21: the oscilloscope steadies on the lowest key held
static void note_heard(tSn2Plugin * t, uint8_t note, bool on) {
    int lowest = synthlib_held_notes_change(&t->held, note, on);

    if (lowest >= 0) {
        synthlib_tap_note(&t->tapVoices, 440.0 * pow(2.0, (lowest - 69) / 12.0));
    }
}

// The linked instrument plays alone
static bool engine_off(const void * inst) {
    const tSn2Plugin * t = (const tSn2Plugin *)inst;

    return t->through.on || ((t->values[kSn2ParamHwLink] >= 0.5) && !(t->values[kSn2ParamHwEngine] >= 0.5));
}

static void sn2_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    (void)channel;
    note_heard((tSn2Plugin *)inst, note, true);

    if (engine_off(inst)) {
        return;
    }
    queue((tSn2Plugin *)inst, (tSn2Event){sampleOffset, note, true, velocity});
}

static void sn2_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    (void)channel;
    (void)velocity;
    note_heard((tSn2Plugin *)inst, note, false);
    queue((tSn2Plugin *)inst, (tSn2Event){sampleOffset, note, false, 0.0f});
}

static void sn2_load_single(void * user, const uint8_t * single, const char * path, int index, int preset);

// A new instance plays A000, first audio block or first editor frame; with no presets it stays on Init
static void take_start_preset(tSn2Plugin * t) {
    uint8_t single[SN2_SINGLE_LENGTH];

    if (atomic_exchange(&t->startPreset, false) && preset_banks_copy(sn2_presets(), 1, single)) {
        sn2_load_single(t, single, "", 0, 1);
    }
}

static void take_program_change(tSn2Plugin * t) {
    uint8_t single[SN2_SINGLE_LENGTH];
    int     number = atomic_load(&t->wantPreset);

    if ((number != 0) && (tails(t) || synthlib_swap_fade_silent(&t->fade))) {
        atomic_store(&t->wantPreset, 0);

        if (tails(t)) {
            tail_take(t);   // notes §18: this is the audio thread, so at once
        }

        if (preset_banks_copy(sn2_presets(), number, single)) {
            sn2_load_single(t, single, "", 0, number);
        }
        synthlib_swap_fade_end(&t->fade);
    }
}

// notes §28
#define EDIT_LIMIT         (1u)
#define EDIT_ARITHMETIC    (2u)
#define EDIT_CLEAN         (4u)

static void take_edits(tSn2Plugin * t) {
    uint32_t edits = atomic_exchange(&t->edits, 0u);

    if ((edits & EDIT_LIMIT) != 0u) {
        sn2_voices_set_limit(&t->voices, voice_limit(t));
    }

    if ((edits & EDIT_CLEAN) != 0u) {
        sn2_voices_set_clean(&t->voices, t->values[kSn2ParamAntiAlias] >= 0.5);   // voices notes §17
    }

    if ((edits & EDIT_ARITHMETIC) != 0u) {
        twin_set(&t->voices, twin_chosen(t->values[kSn2ParamArithmetic]));
    }
}

static void sn2_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                        uint32_t frames, const tSynthLibTransport * transport) {
    tSn2Plugin * t       = (tSn2Plugin *)inst;

    take_edits(t);
    take_start_preset(t);
    take_program_change(t);

    if (atomic_exchange(&t->tailWanted, false)) {
        tail_take(t);   // notes §19a: before the arpeggiator plans this block
    }

    // notes §15: before the block's own notes, so one arriving with the change is the new sound's first and not cut with the old
    if (atomic_exchange(&t->clearEffects, false)) {
        sn2_effects_reset(&t->effects);
        sn2_voices_all_off(&t->voices);   // the old sound's notes stop too, rather than playing on in the new one
        sn2_arp_reset(&t->arp);           // notes §19a
        t->gateHeld = false;              // gate_follow() below strikes it again
    }
    double       gain    = sn2_volume_gain(t->values[kSn2ParamVolume]);
    double       master  = t->values[kSn2ParamMaster];
    tSn2Sound    sound   = make_sound(t);

    t->hostIn[0] = ((in != NULL) && (numIn > 0)) ? in[0] : NULL;   // notes §26
    t->hostIn[1] = ((in != NULL) && (numIn > 1)) ? in[1] : NULL;

    bool         stopped = synthlib_transport_stopped(&t->hostPlays, transport);

    if ((transport != NULL) && transport->tempoValid && (transport->tempo > 0.0)) {
        t->tempo = transport->tempo;    // notes §13: otherwise the last the host gave
    }

    if ((out == NULL) || (numOut == 0) || (out[0] == NULL)) {
        for (uint32_t k = 0; k < t->ctl.count; k++) {
            sn2_set_param(t, t->ctl.point[k].id, t->ctl.point[k].value);
        }

        synthlib_ctl_points_clear(&t->ctl);

        for (uint32_t i = 0; i < t->eventCount; i++) {
            play(t, &sound, &t->events[i]);
        }

        t->eventCount = 0;
        return;
    }
    float *      left    = out[0];
    float *      right   = (numOut > 1) ? out[1] : NULL;

    // notes §2: up to each note, then the note; the host sends them in time order
    uint32_t     done    = 0;

    arp_follow(t, &sound, stopped);
    gate_follow(t, &sound);

    for (uint32_t i = 0; i <= t->eventCount; i++) {
        uint32_t          at = (i < t->eventCount) ? ((t->events[i].offset < frames) ? t->events[i].offset : frames) : frames;
        tSynthLibCtlPoint c;

        // notes §17: each wheel and bend value at its own frame
        while (synthlib_ctl_points_due(&t->ctl, at, &c)) {
            uint32_t w = (c.offset < frames) ? c.offset : frames;

            advance(t, &sound, left, right, &done, w, gain);
            sn2_set_param(t, c.id, c.value);
            sound = make_sound(t);
        }

        if (i == t->eventCount) {
            break;
        }
        advance(t, &sound, left, right, &done, at, gain);
        play(t, &sound, &t->events[i]);
    }

    t->eventCount = 0;
    synthlib_ctl_points_clear(&t->ctl);

    advance(t, &sound, left, right, &done, frames, gain);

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

static void sn2_process_or_mute(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                                uint32_t frames, const tSynthLibTransport * transport) {
    tSn2Plugin * t = (tSn2Plugin *)inst;

    synthlib_hardware_notes_block(&t->hwNotes, frames);
    synthlib_through_process(&t->through, sn2_process, engine_off, inst, in, numIn, out, numOut, frames, transport);
}

static void sn2_set_param(void * inst, uint32_t id, double normalized) {
    tSn2Plugin * t = (tSn2Plugin *)inst;

    if (id >= kSn2ParamCount) {
        return;
    }

    if (synthlib_cc_in_set(&gCcIn, &t->ccState, t, t->values, id, normalized, sn2_set_param)) {   // notes §24
        return;
    }
    t->values[id] = normalized;

    if (id == kSn2ParamProgram) {
        int bank   = (int)lround(t->values[kSn2ParamBank] * 127.0) % preset_banks_banks(sn2_presets());
        int number = (bank * SN2_BANK_SIZE) + (int)lround(normalized * 127.0) + 1;

        // already on it, nothing happens, edits and all
        if (number != t->preset) {
            atomic_store(&t->wantPreset, number);

            if (!tails(t)) {   // notes §18: with Tails, no fade - the old sound plays out beside the new
                synthlib_swap_fade_start(&t->fade);
            }
        }
    } else if (id == kSn2ParamAntiAlias) {
        atomic_fetch_or(&t->edits, EDIT_CLEAN);
    } else if (id == kSn2ParamArithmetic) {
        atomic_fetch_or(&t->edits, EDIT_ARITHMETIC);
    } else if (id == kSn2ParamVoiceLimit) {
        atomic_fetch_or(&t->edits, EDIT_LIMIT);
    }
}

// notes §17: every value a block brings, at its frame - the performance controllers' kept for the block, the rest at once
static void sn2_param_points(void * inst, uint32_t id, const tSynthLibParamPoint * points, uint32_t count) {
    tSn2Plugin * t = (tSn2Plugin *)inst;

    if ((count == 0u) || (id >= kSn2ParamCount)) {
        return;
    }

    if ((id == kSn2ParamModWheel) || (id == kSn2ParamPitchBend) || (id == kSn2ParamPressure)) {
        synthlib_ctl_points_add(&t->ctl, id, points, count);
    } else {
        sn2_set_param(inst, id, points[count - 1].value);
    }
}

// notes §25: a keyboard's polyphonic pressure stands for the channel's, from a key that is sounding
static void sn2_poly_pressure(void * inst, uint8_t channel, uint8_t note, float pressure, uint32_t sampleOffset) {
    tSn2Plugin *        t     = (tSn2Plugin *)inst;
    tSynthLibParamPoint point = {sampleOffset, (double)pressure};

    (void)channel;

    for (uint32_t i = 0; i < SN2_MAX_VOICES; i++) {
        if (t->voices.voice[i].active && t->voices.voice[i].gate && (t->voices.voice[i].note == note)) {
            synthlib_ctl_points_add(&t->ctl, kSn2ParamPressure, &point, 1);
            return;
        }
    }
}

static double sn2_get_param(void * inst, uint32_t id) {
    return (id < kSn2ParamCount) ? ((tSn2Plugin *)inst)->values[id] : 0.0;
}

static bool sn2_param_text(const tSynthLibPluginDesc * desc, void * inst, uint32_t id, double value, char * out, size_t len) {
    static const char *const shapes[]  = {"Saw", "Square", "Double Saw", "Audio In 1", "Audio In 2"};
    static const char *const filters[] = {"LPF", "BPF", "HPF", "Res LPF", "Res BPF", "Res HPF", "Notch", "LPF+LPF", "BPF+BPF", "HPF+HPF", "LPF+BPF", "BPF+HPF"};
    static const char *const slopes[]  = {"12 dB", "18 dB", "24 dB"};

    (void)desc;

    if (id >= kSn2ParamCount) {
        return false;
    }
    long                     step      = lround(value * gSn2Params[id].stepCount);

    if ((id == kSn2ParamProgram) && (inst != NULL)) {   // the stored sound a program change would load (the MPC lists these)
        int bank = (int)lround(((tSn2Plugin *)inst)->values[kSn2ParamBank] * 127.0) % preset_banks_banks(sn2_presets());

        snprintf(out, len, "%s", preset_banks_name(sn2_presets(), (bank * SN2_BANK_SIZE) + (int)step + 1));
        return true;
    }

    if (inst != NULL) {   // sn2Params notes §4: in its unit, where the other settings say how
        double values[kSn2ParamCount];

        memcpy(values, ((tSn2Plugin *)inst)->values, sizeof(values));
        values[id] = value;

        if (sn2_param_units(id, values, out, len)) {
            return true;
        }
    }

    if ((id == kSn2ParamOscShape) || (id == kSn2ParamOsc2Shape) || (id == kSn2ParamOsc3Shape)) {
        snprintf(out, len, "%s", shapes[(step < 0) ? 0 : ((step > 4) ? 4 : step)]);
    } else if (id == kSn2ParamFilterType) {
        snprintf(out, len, "%s", filters[(step < 0) ? 0 : ((step > 11) ? 11 : step)]);
    } else if (id == kSn2ParamArithmetic) {
        snprintf(out, len, "%s", twin_chosen(step) ? "Fixed" : "Float");
    } else if (id == kSn2ParamChorusType) {
        static const char *const types[] = {"Quad Chorus", "Chorus/Flanger", "Phaser", "Ensemble", "Rotary Speaker"};

        snprintf(out, len, "%s", types[(step < 0) ? 0 : ((step > 4) ? 4 : step)]);
    } else if (id == kSn2ParamChorusWheelMode) {
        snprintf(out, len, "%s", (step > 0) ? "Speed 2" : "Send");
    } else if (id == kSn2ParamPanType) {
        static const char *const types[] = {"Autopan", "Tremolo", "L - R", "R - L", "Tremolo/Pan 1", "Tremolo/Pan 2", "Tremolo/Pan 3", "Tremolo/Pan 4", "Tremolo/Pan 5", "Tremolo/Pan 6", "Tremolo/Pan 7", "Left Only"};

        snprintf(out, len, "%s", types[(step < 0) ? 0 : ((step > 11) ? 11 : step)]);
    } else if (id == kSn2ParamGlideType) {
        static const char *const types[] = {"Normal", "Auto", "2 Semi Down", "2 Semi Up", "5 Semi Down", "5 Semi Up", "7 Semi Down", "7 Semi Up", "12 Semi Down", "12 Semi Up"};

        snprintf(out, len, "%s", types[(step < 0) ? 0 : ((step > 9) ? 9 : step)]);
    } else if (id == kSn2ParamGlideStyle) {
        snprintf(out, len, "%s", (step > 0) ? "Glissando" : "Portamento");
    } else if (id == kSn2ParamGlideCurve) {
        snprintf(out, len, "%s", (step > 0) ? "Exponential" : "Linear");
    } else if (id == kSn2ParamReverbType) {
        static const char *const types[] = {"Gated Reverse", "Gated Rising", "Gated Gentle", "Gated Falling", "Dry Chamber", "Echo Chamber", "Small Room", "Big Room", "Medium 1", "Medium 2", "Medium Plate 1", "Medium Plate 2", "Large 1", "Large 2", "Large Plate 1", "Large Plate 2"};

        snprintf(out, len, "%s", types[(step < 0) ? 0 : ((step > 15) ? 15 : step)]);
    } else if (id == kSn2ParamEffectsOrder) {
        static const char *const orders[] = {"D+R+C", "D>R>C", "D>C>R", "R>D>C", "R>C>D", "C>D>R", "C>R>D", "D+[R>C]", "D+[C>R]", "R+[D>C]", "R+[C>D]", "C+[D>R]", "C+[R>D]", "D>[R+C]", "R>[D+C]", "C>[D+R]", "[R+C]>D", "[D+C]>R", "[D+R]>C"};

        snprintf(out, len, "%s", orders[(step < 0) ? 0 : ((step > 18) ? 18 : step)]);
    } else if (id == kSn2ParamOscTrigger) {
        snprintf(out, len, "%s", (step > 0) ? "Ensemble" : "Percussive");
    } else if ((id == kSn2ParamDelaySync) || (id == kSn2ParamChorusSync) || (id == kSn2ParamPanSync)) {
        static const char *const syncs[] = {"Off", "32nd T", "32nd", "16th T", "16th", "8th T", "16th .", "8th", "4th T", "8th .", "4th", "2nd T", "4th .", "2nd", "1 Bar T", "2nd .", "1 Bar", "2 Bar T", "1 Bar .", "2 Bars", "4 Bar T", "3 Bars", "5 Bar T", "4 Bars", "3 Bar .", "7 Bar T", "5 Bars", "8 Bar T", "6 Bars", "7 Bars", "5 Bar .", "8 Bars", "6 Bar .", "7 Bar .", "8 Bar ."};

        snprintf(out, len, "%s", syncs[(step < 0) ? 0 : ((step > 34) ? 34 : step)]);
    } else if (id == kSn2ParamDelayRatio) {
        static const char *const ratios[] = {"1:1", "1:0.75", "0.75:1", "1:0.66", "0.66:1", "1:0.5", "0.5:1", "1:0.33", "0.33:1", "1:0.25", "0.25:1", "1:Off", "Off:1"};

        snprintf(out, len, "%s", ratios[(step < 0) ? 0 : ((step > 12) ? 12 : step)]);
    } else if ((id == kSn2ParamDelayOn) || (id == kSn2ParamReverbOn)) {
        snprintf(out, len, "%s", (step > 0) ? "On" : "Off");
    } else if ((id == kSn2ParamLfo1Shape) || (id == kSn2ParamLfo2Shape)) {
        static const char *const shapes[] = {"Square", "Saw", "Triangle", "S+H"};

        snprintf(out, len, "%s", shapes[(step < 0) ? 0 : ((step > 3) ? 3 : step)]);
    } else if ((id == kSn2ParamLfo1Range) || (id == kSn2ParamLfo2Range)) {
        static const char *const ranges[] = {"x1", "x10", "x100"};

        snprintf(out, len, "%s", ranges[(step < 0) ? 0 : ((step > 2) ? 2 : step)]);
    } else if ((id == kSn2ParamLfo1Trigger) || (id == kSn2ParamLfo2Trigger)) {
        snprintf(out, len, "%s", (step > 0) ? "Keysync" : "Freewheel");
    } else if ((id == kSn2ParamLfo1Fade) || (id == kSn2ParamLfo2Fade)) {
        snprintf(out, len, "%s", (step > 0) ? "Out" : "In");
    } else if (id == kSn2ParamArpBank) {
        static const char *const banks[] = {"Mono", "Poly", "User"};

        snprintf(out, len, "%s", banks[(step < 0) ? 0 : ((step > 2) ? 2 : step)]);
    } else if (id == kSn2ParamArpSync) {
        static const char *const syncs[] = {"Off", "32nd T", "32nd", "16th T", "16th", "8th T", "16th .", "8th", "4th T", "8th .", "4th", "2nd T", "4th .", "2nd", "1 Bar T", "2nd .", "1 Bar", "2 Bar T", "1 Bar .", "2 Bars", "4 Bar T", "3 Bars", "5 Bar T", "4 Bars", "3 Bar .", "7 Bar T", "5 Bars", "8 Bar T", "6 Bars", "7 Bars", "5 Bar .", "8 Bars", "6 Bar .", "7 Bar .", "8 Bar ."};

        snprintf(out, len, "%s", syncs[(step < 0) ? 0 : ((step > 34) ? 34 : step)]);
    } else if (id == kSn2ParamArpGate) {
        static const char *const gates[] = {"25%", "50%", "75%", "99%"};

        snprintf(out, len, "%s", gates[(step < 0) ? 0 : ((step > 3) ? 3 : step)]);
    } else if (id == kSn2ParamArpOctaves) {
        snprintf(out, len, "%ld", step + 1);
    } else if (id == kSn2ParamArpFill) {
        static const char *const fills[] = {"Off - Up", "On - Up", "Off - Down", "On - Down", "Off - Played", "On - Played"};

        snprintf(out, len, "%s", fills[(step < 0) ? 0 : ((step > 5) ? 5 : step)]);
    } else if (id == kSn2ParamArpVelocity) {
        static const char *const velocities[] = {"Played", "Full (127)", "Half (63)", "Programmed"};

        snprintf(out, len, "%s", velocities[(step < 0) ? 0 : ((step > 3) ? 3 : step)]);
    } else if (id == kSn2ParamArpQuantise) {
        static const char *const modes[] = {"Off", "Mode 1", "Mode 2", "Mode 3", "Mode 4"};

        snprintf(out, len, "%s", modes[(step < 0) ? 0 : ((step > 4) ? 4 : step)]);
    } else if (id == kSn2ParamArpLatchType) {
        snprintf(out, len, "%s", (step > 0) ? "Pattern" : "Constant");
    } else if ((id == kSn2ParamArpZoneLow) || (id == kSn2ParamArpZoneHigh)) {
        static const char *const names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

        snprintf(out, len, "%s%ld", names[step % 12], (step / 12) - 2);
    } else if (id == kSn2ParamArpZoneTune) {
        snprintf(out, len, "%+ld st", step - 64);
    } else if ((id == kSn2ParamArpConstant) || (id == kSn2ParamArpMute) || (id == kSn2ParamArpTranspose) || (id == kSn2ParamArpZone)) {
        snprintf(out, len, "%s", (step > 0) ? "On" : "Off");
    } else if ((id == kSn2ParamArpOn) || (id == kSn2ParamArpKeysync) || (id == kSn2ParamArpLatch)) {
        snprintf(out, len, "%s", (step > 0) ? "On" : "Off");
    } else if ((id == kSn2ParamHwLink) || (id == kSn2ParamHwEngine) || (id == kSn2ParamHwNotes) || (id == kSn2ParamPanEffects) || (id == kSn2ParamOscReset)) {
        snprintf(out, len, "%s", (step > 0) ? "On" : "Off");
    } else if (id == kSn2ParamHwChannel) {
        snprintf(out, len, "%ld", step + 1);
    } else if (id == kSn2ParamEffectsBypass) {
        snprintf(out, len, "%s", (step > 0) ? "Bypass" : "On");
    } else if (id == kSn2ParamUnison) {
        if (step > 0) {
            snprintf(out, len, "%ld", step + 1);
        } else {
            snprintf(out, len, "Off");
        }
    } else if (id == kSn2ParamPolyMode) {
        snprintf(out, len, "%s", (step > 0) ? "Mono" : "Poly");
    } else if (id == kSn2ParamEnvTrigger) {
        static const char *const triggers[] = {"All", "Env 1 + 2", "Env 1 + 3", "Env 1", "Env 2 + 3", "Env 2", "Env 3", "None"};

        snprintf(out, len, "%s", triggers[step & 7]);
    } else if (id == kSn2ParamConstantGate) {
        snprintf(out, len, "%s", (step > 0) ? "On" : "Off");
    } else if (id == kSn2ParamSameVoice) {
        snprintf(out, len, "%s", (step > 0) ? "Poly 2" : "Poly 1");
    } else if ((id == kSn2ParamLfo1DelayTrigger) || (id == kSn2ParamLfo2DelayTrigger)) {
        snprintf(out, len, "%s", (step > 0) ? "Single" : "Multi");
    } else if (id == kSn2ParamFilterSlope) {
        snprintf(out, len, "%s", slopes[(step < 0) ? 0 : ((step > 2) ? 2 : step)]);
    } else if (synthlib_panel_value_name(gSn2Pages, gSn2PageCount, id, value, out, len)) {
        return true;
    } else {
        snprintf(out, len, "%ld", lround(gSn2Params[id].plainMin) + step);
    }
    return true;
}

// ---- the editor - notes §3: Pulse2Alike's panel view, with this plug-in's pages --------------------------------

// ---- Singles and presets - notes §5 ------------------------------------------------------------------------

// What a sound carries: everything but the plug-in's own settings
static bool sound_param(uint32_t id) {
    return (id != kSn2ParamVoiceLimit) && (id != kSn2ParamAntiAlias) && (id != kSn2ParamArithmetic) && (id != kSn2ParamSameNote) && (id != kSn2ParamHeadroom) && (id != kSn2ParamTails) && (id != kSn2ParamOscReset) && (id != kSn2ParamMaster) && (id != kSn2ParamEffectsBypass) && (id != kSn2ParamSustainPedal)
           && (id != kSn2ParamHwLink) && (id != kSn2ParamHwEngine) && (id != kSn2ParamHwNotes) && (id != kSn2ParamHwChannel) && (id != kSn2ParamHwDevice) && (id != kSn2ParamProgram) && (id != kSn2ParamBank)
           && (id != kSn2ParamPitchBend) && (id != kSn2ParamModWheel) && (id != kSn2ParamPressure) && (id != kSn2ParamArpZone) && ((id < kSn2ParamReceiveCc) || (id > kSn2ParamMasterTune));
}

static void current_values(void * user, double values[kSn2ParamCount]) {
    for (uint32_t id = 0; id < kSn2ParamCount; id++) {
        values[id] = synthlib_plugin_param_value(user, id);
    }
}

// The sound as it is now, as a Single: the host's values over the Single it came from
static void current_single(void * user, uint8_t single[SN2_SINGLE_LENGTH]) {
    tSn2Plugin * t = (tSn2Plugin *)user;
    double       values[kSn2ParamCount];

    current_values(user, values);
    sn2_patch_to_single(values, t->haveBase ? t->base : NULL, t->soundName, single);
}

// notes §6: every parameter the sound carries, through the host, so the change is one the host sees
static void sn2_load_single(void * user, const uint8_t * single, const char * path, int index, int preset) {
    tSn2Plugin * t = (tSn2Plugin *)user;
    double       values[kSn2ParamCount];

    // the instance's own values, not the host's: asking the host takes a lock on VST3, and a program
    // change runs this on the audio thread
    memcpy(values, t->values, sizeof(values));
    sn2_patch_from_single(single, values);
    atomic_store(&t->clearEffects, true);   // notes §15: before the new values, so the audio thread sees the change of sound first

    // The whole sound into the engine now, while the fade holds it silent. The host's copies come back
    // later - a block or more on VST3, and on an Audio Unit only once the main thread is free - so
    // waiting for them let the fade open on half the old sound and half the new.
    for (uint32_t id = 0; id < kSn2ParamCount; id++) {
        if (sound_param(id) && (values[id] != t->values[id])) {   // notes §6: only what changes - each one is an edit to the host
            t->values[id] = values[id];
            synthlib_plugin_param_edited(user, id, values[id]);
        }
    }

    memcpy(t->base, single, SN2_SINGLE_LENGTH);
    t->haveBase   = true;
    sn2_patch_name(single, t->soundName);
    snprintf(t->patchPath, sizeof(t->patchPath), "%s", path);
    t->patchIndex = index;
    t->preset     = preset;
}

static bool sn2_save_patch(void * user, const char * path) {
    tSn2Plugin * t = (tSn2Plugin *)user;
    uint8_t      single[SN2_SINGLE_LENGTH];

    current_single(user, single);

    if (!sn2_patch_save_file(path, single)) {
        synthlib_log_line("could not write %s", path);
        return false;
    }
    memcpy(t->base, single, SN2_SINGLE_LENGTH);
    t->haveBase   = true;
    snprintf(t->patchPath, sizeof(t->patchPath), "%s", path);
    t->patchIndex = 0;
    t->preset     = 0;
    return true;
}

static void sn2_load_faded(void * user, const uint8_t * single, const char * path, int index, int preset) {
    synthlib_undo_label_current("Load Preset");   // SynthLib synthlibUndo notes §5

    tSn2Plugin * t = (tSn2Plugin *)user;

    if (tails(t)) {   // notes §18: the tail is taken before any value changes, and no fade
        const struct timespec tick = {0, 1000000};

        atomic_store(&t->tailWanted, true);

        for (int ms = 0; (ms < TAIL_WAIT_MS) && atomic_load(&t->tailWanted); ms++) {
            nanosleep(&tick, NULL);
        }

        atomic_store(&t->tailWanted, false);   // not playing: nothing to keep
        sn2_load_single(user, single, path, index, preset);
    } else {
        synthlib_swap_fade_begin(&t->fade);
        sn2_load_single(user, single, path, index, preset);
        synthlib_swap_fade_end(&t->fade);
    }
    synthlib_log_line("loaded \"%s\" (%s #%d, preset %d)", t->soundName, path, index, preset);
}

static bool sn2_store_preset(void * user, int number) {
    tSn2Plugin * t = (tSn2Plugin *)user;
    uint8_t      single[SN2_SINGLE_LENGTH];

    current_single(user, single);

    if (!preset_banks_store(sn2_presets(), number, single)) {
        return false;
    }
    memcpy(t->base, preset_banks_single(sn2_presets(), number), SN2_SINGLE_LENGTH);
    t->haveBase     = true;
    t->patchPath[0] = '\0';
    t->patchIndex   = 0;
    t->preset       = number;
    return true;
}

// every sound parameter to its default; the next save has no Single to keep bytes from
static void sn2_init_patch(void * user) {
    tSn2Plugin * t = (tSn2Plugin *)user;

    for (uint32_t id = 0; id < kSn2ParamCount; id++) {
        if (sound_param(id)) {
            synthlib_plugin_param_edited(user, id, gSn2Params[id].defaultNormalized);
        }
    }

    t->haveBase     = false;
    t->patchPath[0] = '\0';
    t->patchIndex   = 0;
    t->preset       = 0;
    snprintf(t->soundName, sizeof(t->soundName), "Init");
}

static const char * sn2_sound_name(void * user) {
    return ((tSn2Plugin *)user)->soundName;
}

// notes §5: the name only - written to a Single at the next save or store
static void sn2_rename(void * user, const char * name) {
    snprintf(((tSn2Plugin *)user)->soundName, SN2_SINGLE_NAME_LENGTH + 1, "%s", name);
}

// notes §7: edited, if a parameter it carries or its name differs from the stored preset
static bool preset_edited(tSn2Plugin * t, void * user) {
    double values[kSn2ParamCount], stored[kSn2ParamCount];
    char   name[SN2_SINGLE_NAME_LENGTH + 1];

    if (t->preset == 0) {
        return false;
    }
    current_values(user, values);
    memcpy(stored, values, sizeof(stored));
    sn2_patch_from_single(preset_banks_single(sn2_presets(), t->preset), stored);
    sn2_patch_name(preset_banks_single(sn2_presets(), t->preset), name);

    for (uint32_t id = 0; id < kSn2ParamCount; id++) {
        if (sound_param(id) && (fabs(stored[id] - values[id]) > 1e-6)) {
            return true;
        }
    }

    return strcmp(name, t->soundName) != 0;
}


#ifndef SYNTHLIB_NO_EDITOR   // notes §20: the MPC build has no editor and no instrument link

// notes §14: the instrument follows the sound, whole; notes and controllers come from the host
static void hardware_link(tSn2Plugin * t, void * user) {
    tHardwareClaim  claim  = hardware_sender_claim(&t->hw, synthlib_plugin_param_value(user, kSn2ParamHwLink) >= 0.5);
    uint8_t         device = (uint8_t)lround(synthlib_plugin_param_value(user, kSn2ParamHwChannel) * 15.0);   // hardware notes §4
    uint8_t         single[SN2_SINGLE_LENGTH];
    tHardwareResult result;

    t->hwBusy = (claim == eHardwareTaken);

    if (claim != eHardwareHeld) {
        return;
    }

    if (device != t->hwDevice) {
        t->hwDevice = device;
        t->hw.sent  = false;    // the sound again, to the channel now set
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

static const tSn2PatchHost gPatchHost = {
    .sound    = {
        .load = sn2_load_faded, .save = sn2_save_patch, .storePreset = sn2_store_preset,
        .init = sn2_init_patch, .name = sn2_sound_name, .rename      = sn2_rename,
    },
};

// In mono the voice limit means nothing: the dial says so
static bool limit_display(uint32_t paramId, const double * values, int32_t * step, char * text, size_t len) {
    if ((paramId != kSn2ParamVoiceLimit) || (values[kSn2ParamPolyMode] <= 0.5)) {
        return false;
    }
    *step = 0;
    snprintf(text, len, "Mono");
    return true;
}

static void sn2_panel_init(void) {
    sn2_draw_init(gSn2Pages, gSn2PageCount, sn2_param_units, limit_display);

    for (uint32_t i = 0; i < kSn2ParamCount; i++) {
        synthlib_panel_ui_set_default(gSn2Params[i].id, gSn2Params[i].defaultNormalized);
    }

    synthlib_panel_ui_set_unity(kSn2ParamFilterTrack, 127, 127);   // draw notes §15

    sn2_draw_set_host(&gPatchHost);
}

// notes: a plain-text channel, off until /tmp/sn2alike-backdoor exists
static double bd_get(void * user, uint32_t id) {
    return sn2_get_param(user, id);
}

static void bd_set(void * user, uint32_t id, double normalized) {
    sn2_set_param(user, id, normalized);
    synthlib_plugin_param_edited(user, id, normalized);
}

static bool bd_text(void * user, uint32_t id, double normalized, char * out, size_t len) {
    return sn2_param_text(NULL, user, id, normalized, out, len);
}

static bool bd_preset(void * user, int number) {
    if ((number < 1) || (number > preset_banks_count(sn2_presets()))) {
        return false;
    }
    (void)preset_banks_refresh(sn2_presets());
    sn2_load_faded(user, preset_banks_single(sn2_presets(), number), "", 0, number);
    return true;
}

static const tSynthLibBackdoor gBackdoor = {
    .params = gSn2Params,     .count  = kSn2ParamCount,
    .get    = bd_get,         .set    = bd_set,        .text  = bd_text,
    .name   = sn2_sound_name, .rename = sn2_rename,
    .preset = bd_preset,      .save   = sn2_save_patch,.init  = sn2_init_patch,
};

// About 30 times a second, window or not, so a project's sound reaches the instrument as it opens
static void link_tick(void * inst) {
    tSn2Plugin * t = (tSn2Plugin *)inst;

    hardware_link(t, inst);
    synthlib_hardware_notes_tick(&t->hwNotes, (t->hw.lock >= 0) && (synthlib_plugin_param_value(inst, kSn2ParamHwNotes) >= 0.5),
                                 (int)lround(synthlib_plugin_param_value(inst, kSn2ParamHwChannel) * 15.0));
}

static void sn2_panel_sync(void * user) {
    synthlib_backdoor_poll("sn2alike", &gBackdoor, user);
    tSn2Plugin * t  = (tSn2Plugin *)user;

    preset_panel_set_user(user);

    if (atomic_exchange(&t->clipped, false)) {
        t->clipUntil = synthlib_now_seconds() + CLIP_HOLD_S;
    }
    sn2_draw_set_clip(synthlib_now_seconds() < t->clipUntil);
    sn2_draw_set_taps(&t->tapVoices, &t->tapOutput);
    sn2_draw_set_link_busy(t->hwBusy);
    synthlib_panel_ui_set_effect(t->through.on, kSn2ParamHwEngine);
    preset_panel_read_tick();
    int          id = hardware_link_identified(); // hardware notes §4

    if ((id >= 0) && (id <= 15)) {
        sn2_set_param(user, kSn2ParamHwChannel, (double)id / 15.0);
        synthlib_plugin_param_edited(user, kSn2ParamHwChannel, (double)id / 15.0);
    }

    // another instance's store shows within a second
    if ((synthlib_now_seconds() - t->presetsChecked) >= 1.0) {
        t->presetsChecked = synthlib_now_seconds();
        (void)preset_banks_refresh(sn2_presets());
    }
    preset_panel_set_file(t->patchPath, t->patchIndex);   // this instance's, every sync
    preset_panel_set_preset(t->preset, preset_edited(t, user));

    take_start_preset((tSn2Plugin *)user);

    synthlib_panel_ui_sync(user);
}

static const tSynthLibPanel gPanel = {
    .canvasWidth  = SN2_CANVAS_W,
    .init         = sn2_panel_init,
    .sync         = sn2_panel_sync,
    .frame        = synthlib_panel_ui_frame,
    .press        = synthlib_panel_ui_press,
    .dragBy       = synthlib_panel_ui_drag_by,
    .keepsPointer = synthlib_panel_ui_keeps_pointer,
    .dragTo       = synthlib_panel_ui_drag_to,
    .release      = synthlib_panel_ui_release,
    .scroll       = synthlib_panel_ui_scroll,
    .key          = synthlib_panel_ui_key,
    .pointer      = sn2_draw_set_mouse,
    .menuActive   = synthlib_panel_ui_menu_active,
};

static void * sn2_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height) {
    (void)desc;
    return synthlib_panel_view_create(&gPanel, inst, width, height);
}
#endif // SYNTHLIB_NO_EDITOR

// notes §29: what the host plays, to the plug-in and to the linked instrument
static void sn2_host_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    synthlib_hardware_notes_key(&((tSn2Plugin *)inst)->hwNotes, note, velocity, sampleOffset);
    sn2_note_on(inst, channel, note, velocity, sampleOffset);
}

static void sn2_host_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    synthlib_hardware_notes_key(&((tSn2Plugin *)inst)->hwNotes, note, 0.0f, sampleOffset);
    sn2_note_off(inst, channel, note, velocity, sampleOffset);
}

static void sn2_host_set_param(void * inst, uint32_t id, double normalized) {
    if (id < kSn2ParamCount) {
        synthlib_hardware_notes_control(&((tSn2Plugin *)inst)->hwNotes, &gSn2Params[id], normalized);
    }
    sn2_set_param(inst, id, normalized);
}

static void sn2_host_poly_pressure(void * inst, uint8_t channel, uint8_t note, float pressure, uint32_t sampleOffset) {
    synthlib_hardware_notes_pressure(&((tSn2Plugin *)inst)->hwNotes, note, pressure, sampleOffset);
    sn2_poly_pressure(inst, channel, note, pressure, sampleOffset);
}

static void sn2_host_param_points(void * inst, uint32_t id, const tSynthLibParamPoint * points, uint32_t count) {
    if (id < kSn2ParamCount) {
        synthlib_hardware_notes_points(&((tSn2Plugin *)inst)->hwNotes, &gSn2Params[id], points, count);
    }
    sn2_param_points(inst, id, points, count);
}

static const tSynthLibBus        gInputs[1]  = {{"Side-chain (In 1/2)", 2, true, false}};   // notes §26
static const tSynthLibBus        gOutputs[1] = {{"Out", 2, false, true}};

static const tSynthLibPluginDesc gDescriptor = {
    .name               = "Sn2Alike",
    .vendor             = "Chris Purusha",
    .url                = "https://github.com/chrispurusha/AllAlike",
    .email              = "",
    .version            = SN2_VERSION_STRING,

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
    .auType             = SN2_AU_TYPE,
    .auSubType          = SN2_AU_SUBTYPE,
    .auManufacturer     = SN2_AU_MANUFACTURER,
    .auVersion          = SN2_AU_VERSION,
    .auBundleId         = SN2_AU_BUNDLE_ID,

    .params             = gSn2Params,
    .numParams          = kSn2ParamCount,

    .editorDefaultWidth = SN2_CANVAS_W,
    .editorMinWidth     = SN2_CANVAS_W * 0.75,
    .editorMaxWidth     = SN2_CANVAS_W * 2.0,
    .editorAspect       = SN2_CANVAS_W / SN2_CANVAS_H,

    .cb                 = {
        .create         = sn2_create,
        .destroy        = sn2_destroy,
        .prepare        = sn2_prepare,
        .latencySamples = sn2_latency_samples,
        .setActive      = sn2_set_active,
        .setProcessing  = sn2_set_processing,
        .reset          = sn2_let_go,
        .process        = sn2_process_or_mute,
        .noteOn         = sn2_host_note_on,
        .noteOff        = sn2_host_note_off,
        .polyPressure   = sn2_host_poly_pressure,
        .setParam       = sn2_host_set_param,
        .midiMapping    = sn2_midi_mapping,
        .paramPoints    = sn2_host_param_points,
        .getParam       = sn2_get_param,
        .paramText      = sn2_param_text,
        .getState       = sn2_get_state,
        .setState       = sn2_set_state,
#ifndef SYNTHLIB_NO_EDITOR
        .createView     = sn2_create_view,
#endif
    }
};

SYNTHLIB_THROUGH_REGISTER(gDescriptor, "Sn2Alike FX", gFxProcessorUid, gFxControllerUid, SN2_AU_FX_SUBTYPE, "sn2alike")
