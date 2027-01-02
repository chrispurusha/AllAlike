/*
 * Nl3Alike - a synthesizer inspired by the Clavia Nord Lead 3, as a VST3 and Audio Unit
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
// Notes: Docs/code-notes/nl3Plugin.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "synthlibKeyRing.h"
#include "synthlibHeadroom.h"
#include "synthlibHardwareNotes.h"
#include "synthlibThrough.h"
#include "synthlibIdle.h"
#include "synthlibUndo.h"
#include "synthlibPlugin.h"
#include "synthlibBackdoor.h"
#include "synthlibResample.h"
#include "synthlibLog.h"
#include "synthlibSwapFade.h"
#include "synthlibPanelView.h"
#include "synthlibTypes.h"
#include "inputState.h"
#include "nl3Draw.h"
#include "nl3Params.h"
#include "synthlibCcIn.h"
#include "nl3Patch.h"
#include "nl3Hardware.h"
#include "hardwareLinkMenu.h"
#include "synthlibPanelUi.h"
#include "synthlibCtlPoints.h"
#include "pzEffects.h"
#include "nl3Voices.h"
#include "synthlibTap.h"
#include "synthlibSynthParts.h"

// touch /tmp/nl3alike-log, read /tmp/nl3alike.log - see SynthLib's plugin/synthlibLog.h.

#ifndef NL3_VERSION_STRING
#define NL3_VERSION_STRING    "0.1.0"
#endif

#ifndef NL3_AU_VERSION
#define NL3_AU_VERSION    (0x00000100)
#endif

// THESE MAY NEVER CHANGE: a saved project finds the plug-in by them.
static const uint8_t gProcessorUid[16]    = {0x17, 0xE5, 0xB8, 0x3A, 0x85, 0xFE, 0x42, 0x7F, 0x94, 0xA6, 0x6C, 0x41, 0x8F, 0x65, 0x56, 0xBD};
static const uint8_t gControllerUid[16]   = {0xDB, 0xDA, 0x8B, 0x35, 0x1F, 0xAB, 0x42, 0xB0, 0xB4, 0xFC, 0x91, 0xDC, 0xD8, 0xC4, 0x54, 0x30};
static const uint8_t gFxProcessorUid[16]  = {0x5A, 0xC6, 0xDF, 0x46, 0x62, 0xC0, 0x46, 0x29, 0xA3, 0x53, 0x4D, 0xD1, 0xEF, 0xB5, 0x6E, 0xC1};  // the effect: SynthLib's synthlibThrough
static const uint8_t gFxControllerUid[16] = {0x05, 0x4F, 0xB5, 0xD1, 0x5A, 0x17, 0x45, 0x6F, 0xAC, 0x51, 0x8D, 0x70, 0xBB, 0xB6, 0x83, 0xF9};

// THESE MUST MATCH do-plugin - the bundle identifier especially
#define FOUR_CC(a, b, c, d)    (((uint32_t)(a) << 24) | ((uint32_t)(b) << 16) | ((uint32_t)(c) << 8) | (uint32_t)(d))
#define NL3_AU_TYPE            FOUR_CC('a', 'u', 'm', 'u')
#define NL3_AU_SUBTYPE         FOUR_CC('N', 'l', '3', 'a')
#define NL3_AU_FX_SUBTYPE      FOUR_CC('N', 'l', '3', 'x')
#define NL3_AU_MANUFACTURER    FOUR_CC('C', 'P', 'u', 'r')
#define NL3_AU_BUNDLE_ID       "com.chrispurusha.nl3alike.au"

// notes §2: a block's notes, played at their own sample when the block renders
#define ENGINE_CEILING         (0.97675)   // notes §15
#define MAX_EVENTS             (256)

#define DEFAULT_TEMPO          (120.0) // notes §13: until the host gives one
#define CLIP_HOLD_S            (1.5)
#define HOST_CEILING           (0.97675f)
#define HOST_CHUNK             (256u)
#define WHEEL_STEPS            (8)              // notes §18: a jump of the wheel takes 8 equal steps
#define WHEEL_GLIDE_S          (0.05)           // and a slow turn glides from value to value
#define WHEEL_NEAR             (2.5 / 127.0)
#define WHEEL_STEP_S           (20.0 / 22050.0) // about 0.9 ms apart (6.5 ms in all)
#define TAIL_FLOOR             (1.0e-5f)        // notes §20: -100 dB
#define TAIL_HOLD_SECONDS      (3.0)            // notes §20: that quiet for this long
#define SLEEP_SECONDS          (3.0)            // notes §24: silent this long with no voice sounding, the engine is not run
#define TAIL_WAIT_MS           (100)            // notes §20: a load gives the audio thread this long to take the tail
#define TAIL_DROP_FRAMES       (240u)           // notes §20
#define ENGINE_FRAMES          (4096u)          // notes §12: HOST_CHUNK at a host rate down to 2.5 kHz

typedef struct {
    uint32_t offset;
    uint8_t  note;
    bool     on;
    float    velocity;
} tNl3Event;

typedef struct {
    tSynthLibTap           tapVoices; // notes §23: the voices before the effects, and what leaves the plug-in, for the panel
    tSynthLibTap           tapOutput;
    tSynthLibHeldNotes     held;
    tNl3Voices             voices;
    tSynthLibResampler     resampler; // notes §12
    tSynthLibResampler     resamplerR;
    tPzEffects             effects;
    double                 hostRate;
    double                 wheelHeard, wheelFrom, wheelTo; // notes §18: the wheel the engine hears, stepping to the host's
    int                    wheelStep, wheelSteps;          // the same when arrived
    double                 wheelSince;                     // seconds since the host's last value
    tSynthLibCtlPoints     ctl;                            // notes §18: this block's wheel, bend and pressure, each at its frame
    double                 wheelLeft;                      // host frames to the next step
    double                 tempo;
    tNl3Arp                arp;                            // arp notes: the arpeggiator, audio thread only
    tNl3ArpSettings        arpSet;                         // this block's
    const tNl3Sound *      playSound;                      // the sound an arpeggio's notes start with
    bool                   keyDown[128];                   // arp notes §9: the keys, and those that sound or that KB Hold keeps
    bool                   keyHeld[128];
    float                  keyVelocity[128];
    bool                   arpWas, keepWas;                // Run, and whether held keys were kept, at the last look
    bool                   hostPlays;                      // for synthlib_transport_stopped()
    double                 beats;                          // arp notes §5: quarter notes at this block's start - the host's, or run on at its tempo
    double                 beatZero;                       // arp notes §8: where KB Sync last started the clock
    float                  engine[ENGINE_FRAMES];
    float                  engineL[ENGINE_FRAMES], engineR[ENGINE_FRAMES];
    float                  engineRight[ENGINE_FRAMES]; // voices notes §23: the voices' right channel
    tNl3Event              events[MAX_EVENTS];
    uint32_t               eventCount;
    double                 values[kNl3ParamCount];  // normalized
    double                 morphed[kNl3ParamCount]; // voices notes §25: one voice's values with its morphs, audio thread only
    // notes §5: the sound, beyond its parameters - main thread, and the host's state calls
    char                   soundName[NL3_SINGLE_NAME_LENGTH + 1];
    bool                   haveBase;
    uint8_t                base[NL3_SINGLE_LENGTH]; // the Single it came from, whose bytes a save keeps
    char                   patchPath[1024];
    int                    patchIndex;              // its place in that file
    int                    preset;                  // from 1, 0 none
    double                 presetsChecked;
    tSynthLibSwapFade      fade;
    tSynthLibKeyRing       keys;      // notes §27: the front panel's
    _Atomic bool           wantPanic; // and its Panic
    _Atomic bool           clipped;   // the audio thread saw the ceiling; the panel holds the lamp
    double                 clipUntil;
    // notes §14: the link to the instrument
    tHardwareSender        hw;                           // the link to the instrument, hardwareLink notes §3
    bool                   hwBusy;                       // Link on, but another instance has the instrument
    tSynthLibHardwareNotes hwNotes;                      // Notes on: what the host plays, to the instrument
    tSynthLibThrough       through;                      // the effect: the instrument's own sound, unchanged
    double                 hwLastValues[kNl3ParamCount]; // notes §14: as last sent, to find what changed
    _Atomic bool           startPreset;                  // notes: a new instance plays 1:1
    _Atomic int            wantPreset;                   // a program change waiting for the fade
    _Atomic uint32_t       edits;                        // notes §28: a setting of the voices' own changed, for the audio thread to take
    _Atomic bool           clearEffects;                 // notes §15: a new sound starts with empty effects, the old one's echoes gone
    tNl3Voices             tailVoices;                   // notes §20: the last sound's notes, playing out beside the new one
    tNl3Sound              tailSound, lastSound;
    double                 tailGain, lastGain;
    bool                   tailOn, haveLast;
    uint32_t               tailQuiet;                                        // engine frames below TAIL_FLOOR
    float                  dropL[TAIL_DROP_FRAMES], dropR[TAIL_DROP_FRAMES]; // notes §20: a replaced tail's last 5 ms
    uint32_t               dropAt, dropCount;
    uint32_t               outQuiet;                                         // notes §24: host frames the output has been silent
    _Atomic bool           tailWanted;                                       // a load from the main thread waits for the audio thread to take the tail
    float                  tailLeft[ENGINE_FRAMES], tailRight[ENGINE_FRAMES];
    tSynthLibCcInState     ccState;                                          // notes §26
} tNl3Plugin;

static uint32_t voice_limit(const tNl3Plugin * t) {
    return 1u + (uint32_t)lround(t->values[kNl3ParamVoiceLimit] * (NL3_MAX_VOICES - 1));
}

static void link_tick(void * inst);

static void * nl3_create(const tSynthLibPluginDesc * desc) {
    tNl3Plugin * t = (tNl3Plugin *)calloc(1, sizeof(tNl3Plugin));

    if (t == NULL) {
        return NULL;
    }
    t->through.on  = !desc->isInstrument;
    synthlib_cc_in_reset(&t->ccState);

    for (uint32_t i = 0; i < kNl3ParamCount; i++) {
        t->values[i] = gNl3Params[i].defaultNormalized;
    }

    t->hw.lock     = -1;
    synthlib_swap_fade_init(&t->fade);
    preset_banks_refresh(nl3_presets());
    t->startPreset = true;

    snprintf(t->soundName, sizeof(t->soundName), "Init");
    nl3_voices_init(&t->voices);
    nl3_arp_init(&t->arp);
    pz_effects_reset(&t->effects);
    nl3_voices_init(&t->tailVoices);
    t->hostRate    = 48000.0;
    t->tempo       = DEFAULT_TEMPO;
    synthlib_resample_init(&t->resampler, NL3_ENGINE_HZ, t->hostRate);
    synthlib_resample_init(&t->resamplerR, NL3_ENGINE_HZ, t->hostRate);
    synthlib_tap_init(&t->tapVoices, NL3_ENGINE_HZ);
    synthlib_tap_init(&t->tapOutput, t->hostRate);
    nl3_voices_set_limit(&t->voices, voice_limit(t));
    nl3_voices_set_clean(&t->voices, t->values[kNl3ParamAliasing] >= 0.5);   // voices notes §20: On unless the host says otherwise
#ifndef SYNTHLIB_NO_EDITOR
    nl3_hardware_init();
    synthlib_panel_ui_prefs_init("Nl3Alike");   // the prefs file, the dial mode and the look
    hardware_link_menu_init("hardwarePort", NULL);
    synthlib_idle_add(t, link_tick);
#endif
    synthlib_log_line("created - Nl3Alike %s", NL3_VERSION_STRING);
    return t;
}

static void nl3_destroy(void * inst) {
    synthlib_idle_remove(inst);
    synthlib_hardware_notes_stop(&((tNl3Plugin *)inst)->hwNotes);
    synthlib_through_free(&((tNl3Plugin *)inst)->through);
    hardware_link_release(&((tNl3Plugin *)inst)->hw.lock);
    synthlib_resample_free(&((tNl3Plugin *)inst)->resampler);
    synthlib_resample_free(&((tNl3Plugin *)inst)->resamplerR);
    free(inst);
}

// notes §5: the plug-in's own state, after the parameters
#define STATE_MAGIC     "TIS1"
#define STATE_LENGTH    (4 + (NL3_SINGLE_NAME_LENGTH + 1) + 1 + NL3_SINGLE_LENGTH + 1024 + 2 + 2)
#define STATE_SAVED     (STATE_LENGTH + 1)   // notes §31: and a byte that says the lists are as they are now

static size_t nl3_get_state(void * inst, void * out, size_t len) {
    tNl3Plugin * t = (tNl3Plugin *)inst;
    uint8_t *    o = (uint8_t *)out;

    if ((out == NULL) || (len < STATE_SAVED)) {
        return STATE_SAVED;
    }
    memcpy(o, STATE_MAGIC, 4);
    o   += 4;
    memcpy(o, t->soundName, NL3_SINGLE_NAME_LENGTH + 1);
    o   += NL3_SINGLE_NAME_LENGTH + 1;
    *o++ = t->haveBase ? 1 : 0;
    memcpy(o, t->base, NL3_SINGLE_LENGTH);
    o   += NL3_SINGLE_LENGTH;
    memcpy(o, t->patchPath, 1024);
    o   += 1024;
    *o++ = (uint8_t)(t->patchIndex >> 8);
    *o++ = (uint8_t)(t->patchIndex & 0xFF);
    *o++ = (uint8_t)(t->preset >> 8);
    *o++ = (uint8_t)(t->preset & 0xFF);
    *o   = 1;
    return STATE_SAVED;
}

// notes §31: up to 1.1.1 the chord's notes were read wrongly from the program, which the project also holds
static void nl3_chord_again(tNl3Plugin * t) {
    double values[kNl3ParamCount];

    if (!t->haveBase) {
        return;
    }
    nl3_patch_from_single(t->base, values);

    for (uint32_t id = kNl3ParamChordCount; id <= kNl3ParamChordNote11; id++) {
        t->values[id] = values[id];
    }
}

static void nl3_set_state(void * inst, const void * data, size_t len) {
    tNl3Plugin *    t = (tNl3Plugin *)inst;
    const uint8_t * d = (const uint8_t *)data;

    if ((data == NULL) || (len < STATE_LENGTH) || (memcmp(d, STATE_MAGIC, 4) != 0)) {
        return;
    }
    atomic_store(&t->startPreset, false); // a project's sound, not 1:1
    atomic_store(&t->wantPreset, 0);      // nor a program change still waiting for its fade, which would land on this sound
    synthlib_swap_fade_end(&t->fade);
    atomic_store(&t->clearEffects, true); // notes §15
    d                                   += 4;
    memcpy(t->soundName, d, NL3_SINGLE_NAME_LENGTH + 1);
    t->soundName[NL3_SINGLE_NAME_LENGTH] = '\0';
    d                                   += NL3_SINGLE_NAME_LENGTH + 1;
    t->haveBase                          = (*d++ != 0);
    memcpy(t->base, d, NL3_SINGLE_LENGTH);
    d                                   += NL3_SINGLE_LENGTH;
    memcpy(t->patchPath, d, 1024);
    t->patchPath[1023]                   = '\0';
    d                                   += 1024;
    t->patchIndex                        = (d[0] << 8) | d[1];
    t->preset                            = (d[2] << 8) | d[3];
    t->preset                            = ((t->preset >= 1) && (t->preset <= NL3_MAX_PRESETS)) ? t->preset : 0;

    if (len < STATE_SAVED) {
        nl3_chord_again(t);
    }
}

static bool tails(const tNl3Plugin * t) {
    return t->values[kNl3ParamTails] >= 0.5;
}

// notes §20: the tail's next frames, in tailLeft and tailRight; false when they are no good
static bool tail_voice(tNl3Plugin * t, uint32_t need) {
    memset(t->tailLeft, 0, (size_t)need * sizeof(float));
    memset(t->tailRight, 0, (size_t)need * sizeof(float));
    nl3_voices_render(&t->tailVoices, &t->tailSound, t->tailLeft, t->tailRight, need, t->tailGain);

    for (uint32_t k = 0; k < need; k++) {
        if (!isfinite(t->tailLeft[k]) || !isfinite(t->tailRight[k])) {   // notes §17
            return false;
        }
    }

    return true;
}

// notes §20: a tail another is about to replace - its next 5 ms, fading, kept to be played under the new sound
static void tail_drop(tNl3Plugin * t) {
    uint32_t left = t->dropCount - t->dropAt;

    if (!t->tailOn) {
        return;
    }

    if (!tail_voice(t, TAIL_DROP_FRAMES)) {
        return;
    }

    for (uint32_t k = 0; k < TAIL_DROP_FRAMES; k++) {
        float g = 1.0f - ((float)(k + 1) / (float)TAIL_DROP_FRAMES);

        t->dropL[k] = (g * t->tailLeft[k]) + ((k < left) ? t->dropL[t->dropAt + k] : 0.0f);   // one dropped less than 5 ms ago plays out too
        t->dropR[k] = (g * t->tailRight[k]) + ((k < left) ? t->dropR[t->dropAt + k] : 0.0f);
    }

    t->dropAt    = 0u;
    t->dropCount = TAIL_DROP_FRAMES;
}

// notes §20: the sounding voices carry on with the sound they had, every note let go
static void tail_take(tNl3Plugin * t) {
    if (!t->haveLast) {
        return;
    }
    tail_drop(t);

    t->tailVoices = t->voices;
    t->tailSound  = t->lastSound;
    t->tailGain   = t->lastGain;
    nl3_voices_release_all(&t->tailVoices);
    t->tailOn     = true;
    t->tailQuiet  = 0u;
}

// notes §20: the tail into the output, until it has been quiet long enough to be let go
static void tail_render(tNl3Plugin * t, uint32_t need) {
    float peak = 0.0f;

    if (!tail_voice(t, need)) {
        t->tailOn = false;
        return;
    }

    for (uint32_t k = 0; k < need; k++) {
        t->engine[k]      += t->tailLeft[k];
        t->engineRight[k] += t->tailRight[k];
        peak               = fmaxf(peak, fmaxf(fabsf(t->tailLeft[k]), fabsf(t->tailRight[k])));
    }

    t->tailQuiet = (peak < TAIL_FLOOR) ? (t->tailQuiet + need) : 0u;
    t->tailOn    = (t->tailQuiet < (uint32_t)(TAIL_HOLD_SECONDS * NL3_ENGINE_HZ));
}

static void tail_drop_render(tNl3Plugin * t, uint32_t need) {
    for (uint32_t k = 0; (k < need) && (t->dropAt < t->dropCount); k++, t->dropAt++) {
        t->engine[k]      += t->dropL[t->dropAt];
        t->engineRight[k] += t->dropR[t->dropAt];
    }
}

// notes §12: voices at their own rate, converted to the host's
// notes §24: nothing sounding, no tail, and the output silent long enough for any echo to have died
static bool asleep(const tNl3Plugin * t) {
    for (size_t i = 0; i < (sizeof(t->voices.voice) / sizeof(t->voices.voice[0])); i++) {
        if (t->voices.voice[i].active) {
            return false;
        }
    }

    return !t->tailOn && (t->dropAt >= t->dropCount) && (t->outQuiet >= (uint32_t)(SLEEP_SECONDS * t->hostRate));
}

// arp notes §9: with the arpeggiator running KB Hold keeps its keys, not its notes
static void sound_of(const tNl3Plugin * t, const double * values, tNl3Sound * sound) {
    nl3_sound_from_values(values, sound);
    sound->pedal = sound->pedal && !t->arpSet.run;
}

// notes §18: a near value is a turn in progress, heard as a glide; a far one is a jump, or as quick as the turn it is part of
static int wheel_steps(double distance, double since) {
    double seconds = (distance <= WHEEL_NEAR) ? WHEEL_GLIDE_S : ((since < WHEEL_GLIDE_S) ? since : 0.0);

    return (int)fmax(WHEEL_STEPS, ceil(seconds / WHEEL_STEP_S));
}

static void render_host(tNl3Plugin * t, const tNl3Sound * sound, float * outL, float * outR, uint32_t frames, double gain) {
    t->lastSound = *sound;   // notes §20: what a tail taken at the next change keeps
    t->lastGain  = gain;
    t->haveLast  = true;

    const tNl3Sound * given = sound;

    while (frames > 0) {
        uint32_t chunk = (frames < HOST_CHUNK) ? frames : HOST_CHUNK;

        // notes §18: the wheel steps to a new value - the chunk ends at the next step
        if (t->values[kNl3ParamModWheel] != t->wheelTo) {
            t->wheelFrom  = t->wheelHeard;
            t->wheelTo    = t->values[kNl3ParamModWheel];
            t->wheelSteps = wheel_steps(fabs(t->wheelTo - t->wheelFrom), t->wheelSince);
            t->wheelSince = 0.0;
            t->wheelStep  = 0;
            t->wheelLeft  = 0.0;
        }

        if ((t->wheelStep < t->wheelSteps) && (t->wheelLeft <= 0.0)) {
            t->wheelStep++;
            t->wheelHeard = t->wheelFrom + ((t->wheelTo - t->wheelFrom) * t->wheelStep / t->wheelSteps);
            t->wheelLeft += WHEEL_STEP_S * t->hostRate;
        }

        if (t->wheelStep < t->wheelSteps) {
            chunk = (uint32_t)fmin((double)chunk, fmax(1.0, ceil(t->wheelLeft)));
        }
        t->wheelSince += chunk / t->hostRate;

        if (asleep(t)) {                                          // notes §24
            nl3_voices_idle(&t->voices, sound, chunk / t->hostRate);
            memset(outL, 0, chunk * sizeof(float));
            synthlib_tap_write(&t->tapVoices, outL, NULL, chunk); // notes §24: the scope empties rather than holding its last trace
            synthlib_tap_write(&t->tapOutput, outL, NULL, chunk);

            if (outR != NULL) {
                memset(outR, 0, chunk * sizeof(float));
            }
            t->wheelLeft -= chunk;
            outL         += chunk;
            outR          = (outR != NULL) ? (outR + chunk) : NULL;
            frames       -= chunk;
            continue;
        }
        double    heard[kNl3ParamCount];
        tNl3Sound stepped;

        memcpy(heard, t->values, sizeof(heard));
        heard[kNl3ParamModWheel] = t->wheelHeard;
        sound                    = given;

        if (t->wheelHeard != t->values[kNl3ParamModWheel]) {
            sound_of(t, heard, &stepped);
            sound = &stepped;
        }
        uint32_t  need = synthlib_resample_needed(&t->resampler, chunk);

        memset(t->engine, 0, (size_t)need * sizeof(float));
        memset(t->engineRight, 0, (size_t)need * sizeof(float));

        // voices notes §25: each sounding voice's own sound where a morph moves it
        for (uint32_t i = 0; i < NL3_MAX_VOICES; i++) {
            const tNl3Voice * vc = &t->voices.voice[i];

            t->voices.voiceMorphed[i] = vc->active && nl3_morph_values(heard, vc->velocity, vc->note, t->morphed);

            if (t->voices.voiceMorphed[i]) {
                nl3_sound_from_values(t->morphed, &t->voices.voiceSound[i]);
            }
        }

        nl3_voices_render(&t->voices, sound, t->engine, t->engineRight, need, gain);
        t->wheelLeft -= chunk;

        // notes §17: a sample that is not a number would silence everything after it for good - the block is let go and
        // the voices cleared, so the next note plays
        for (uint32_t k = 0; k < need; k++) {
            if (!isfinite(t->engine[k]) || !isfinite(t->engineRight[k])) {
                memset(t->engine, 0, need * sizeof(t->engine[0]));
                memset(t->engineRight, 0, need * sizeof(t->engineRight[0]));
                nl3_voices_all_off(&t->voices);
                synthlib_log_line("non-finite voice output - voices cleared");
                break;
            }
        }

        synthlib_tap_write(&t->tapVoices, t->engine, t->engineRight, need);   // notes §23

        if (t->tailOn) {
            tail_render(t, need);
        }
        tail_drop_render(t, need);
        memcpy(t->engineL, t->engine, need * sizeof(float));
        memcpy(t->engineR, t->engineRight, need * sizeof(float));
        pz_effects_clamp(&t->effects, t->engineL, t->engineR, need, ENGINE_CEILING);    // notes §15: the instrument has no effects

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
        float headroom = synthlib_headroom_gain(synthlib_headroom_step(t->values[kNl3ParamHeadroom]));   // the GLOBAL page's Headroom: 0 dB is the instrument's level

        for (uint32_t i = 0; i < chunk; i++) {
            outL[i] = headroom * fminf(HOST_CEILING, fmaxf(-HOST_CEILING, outL[i]));

            if (outR != NULL) {
                outR[i] = headroom * fminf(HOST_CEILING, fmaxf(-HOST_CEILING, outR[i]));
            }
        }

        synthlib_tap_write(&t->tapOutput, outL, outR, chunk);
        t->outQuiet = synthlib_count_quiet(t->outQuiet, TAIL_FLOOR, outL, outR, chunk);   // notes §24
        outL       += chunk;
        outR        = (outR != NULL) ? (outR + chunk) : NULL;
        frames     -= chunk;
    }
}

static uint32_t nl3_latency_samples(void * inst) {
    return ((tNl3Plugin *)inst)->resampler.latency;
}

static void nl3_prepare(void * inst, const tSynthLibSetup * setup) {
    tNl3Plugin * t = (tNl3Plugin *)inst;

    t->hostRate = setup->sampleRate;
    t->outQuiet = (uint32_t)(SLEEP_SECONDS * t->hostRate);   // notes §24: a plug-in that has played nothing starts asleep
    synthlib_resample_init(&t->resampler, NL3_ENGINE_HZ, t->hostRate);
    synthlib_resample_init(&t->resamplerR, NL3_ENGINE_HZ, t->hostRate);
    synthlib_tap_init(&t->tapOutput, t->hostRate);

    if (setup->offline) {
        atomic_store(&t->startPreset, false);   // an offline render plays what it is given
    }
    synthlib_hardware_notes_prepare(&t->hwNotes, setup);
    synthlib_through_prepare(&t->through, setup);
}

static void forget_keys(tNl3Plugin * t);

static void nl3_set_active(void * inst, bool active) {
    (void)active;
    ((tNl3Plugin *)inst)->eventCount = 0;
    nl3_voices_all_off(&((tNl3Plugin *)inst)->voices);
    forget_keys((tNl3Plugin *)inst);
    synthlib_hardware_notes_stop(&((tNl3Plugin *)inst)->hwNotes);
}

// a host may stop without switching off, or ask for silence: no key stays down here or on the linked instrument
static void nl3_let_go(void * inst) {
    nl3_set_active(inst, false);
}

static void nl3_set_processing(void * inst, bool running) {
    (void)running;
    nl3_let_go(inst);
}

static void nl3_set_param(void * inst, uint32_t id, double normalized);
static const tSynthLibCcIn gCcIn;   // notes §26

static tNl3Sound make_sound(const tNl3Plugin * t) {
    tNl3Sound sound;

    sound_of(t, t->values, &sound);
    return sound;
}

static void arp_note(void * user, uint8_t note, float velocity, bool on) {
    tNl3Plugin * t = (tNl3Plugin *)user;

    if (on) {
        nl3_voices_note_on(&t->voices, t->playSound, note, velocity);
    } else {
        nl3_voices_note_off(&t->voices, t->playSound, note);
    }
}

// arp notes §5: the host's beat at this frame of the block
static tNl3ArpClock arp_clock(const tNl3Plugin * t, uint32_t frame) {
    return (tNl3ArpClock){
        t->hostRate, t->tempo, true, t->beats - t->beatZero + ((double)frame * t->tempo / (60.0 * t->hostRate))
    };
}

static bool keys_down(const tNl3Plugin * t) {
    for (int n = 0; n < 128; n++) {
        if (t->keyDown[n]) {
            return true;
        }
    }

    return false;
}

static bool hold_on(const tNl3Plugin * t) {
    return t->values[kNl3ParamKbHold] >= 0.5;
}

static bool pedal_on(const tNl3Plugin * t) {
    return t->values[kNl3ParamSustainPedal] >= 0.5;
}

static void arp_key(tNl3Plugin * t, const tNl3Sound * sound, int note, bool on, uint32_t frame) {
    tNl3ArpClock c = arp_clock(t, frame);

    t->playSound = sound;
    nl3_arp_key(&t->arp, &t->arpSet, &c, (uint8_t)note, t->keyVelocity[note], on, arp_note, t);
}

// arp notes §9: the keys no finger is on
static void let_go_held(tNl3Plugin * t, const tNl3Sound * sound, uint32_t frame) {
    for (int n = 0; n < 128; n++) {
        if (!t->keyHeld[n] || t->keyDown[n]) {
            continue;
        }
        t->keyHeld[n] = false;

        if (t->arpSet.run) {
            arp_key(t, sound, n, false, frame);
        } else {
            nl3_voices_note_off(&t->voices, sound, (uint8_t)n);
        }
    }
}

// arp notes §9: KB Hold or the pedal let go, or Run switched, since the last look
static void hold_follow(tNl3Plugin * t, const tNl3Sound * sound, uint32_t frame) {
    bool hold  = hold_on(t);
    bool pedal = pedal_on(t);
    bool run   = t->arpSet.run;

    if (t->arpWas && !run) {   // the arpeggio ends, and what was held sounds as a chord
        t->playSound = sound;
        nl3_arp_stop(&t->arp, arp_note, t);

        for (int n = 0; n < 128; n++) {
            if (t->keyHeld[n] && (hold || pedal)) {
                nl3_voices_note_on(&t->voices, sound, (uint8_t)n, t->keyVelocity[n]);
            }
            t->keyHeld[n] = t->keyHeld[n] && (hold || pedal || t->keyDown[n]);
        }
    } else if (!t->arpWas && run) {   // the keys held go to the arpeggiator
        for (int n = 0; n < 128; n++) {
            if (t->keyHeld[n]) {
                nl3_voices_note_off(&t->voices, sound, (uint8_t)n);
                arp_key(t, sound, n, true, frame);
            }
        }
    }
    t->arpWas  = run;

    if (t->keepWas && !hold && !(run && pedal)) {
        let_go_held(t, sound, frame);
    }
    t->keepWas = hold || (run && pedal);

    for (int n = 0; !hold && !pedal && (n < 128); n++) {   // the voices let go of the pedal's themselves
        t->keyHeld[n] = t->keyDown[n];
    }
}

// every key forgotten, the arpeggio ended
static void forget_keys(tNl3Plugin * t) {
    memset(t->keyDown, 0, sizeof(t->keyDown));
    memset(t->keyHeld, 0, sizeof(t->keyHeld));
    nl3_arp_init(&t->arp);
}

static void play(tNl3Plugin * t, const tNl3Sound * sound, const tNl3Event * e) {
    if (e->on && (t->values[kNl3ParamArpKbdSync] >= 0.5) && !keys_down(t)) {
        t->beatZero = t->beats + ((double)e->offset * t->tempo / (60.0 * t->hostRate));
        nl3_voices_clock(&t->voices, 0.0, t->tempo);
    }
    int  note = e->note & 127;
    bool keep = hold_on(t) || (t->arpSet.run && pedal_on(t));   // arp notes §9: the button's, or the pedal's for the arpeggiator

    if (e->on && hold_on(t) && !keys_down(t)) {
        let_go_held(t, sound, e->offset);                       // arp notes §9: a new chord takes the held one's place
    }
    t->keyDown[note]     = e->on;
    t->keyVelocity[note] = e->on ? e->velocity : t->keyVelocity[note];

    if (!e->on && keep) {
        return;
    }
    t->keyHeld[note]     = e->on || pedal_on(t);

    if (t->arpSet.run) {   // arp notes §3: the keys go to the arpeggiator, which plays the voices
        arp_key(t, sound, note, e->on, e->offset);
    } else if (e->on) {
        nl3_voices_note_on(&t->voices, sound, e->note, e->velocity);
    } else {
        nl3_voices_note_off(&t->voices, sound, e->note);
    }
}

// notes §2: a full queue plays the note at once rather than lose it
static void queue(tNl3Plugin * t, tNl3Event e) {
    if (t->eventCount < MAX_EVENTS) {
        t->events[t->eventCount++] = e;
    } else {
        tNl3Sound sound = make_sound(t);

        play(t, &sound, &e);
    }
}

// notes §23: the oscilloscope steadies on the lowest key held
static void note_heard(tNl3Plugin * t, uint8_t note, bool on) {
    int lowest = synthlib_held_notes_change(&t->held, note, on);

    if (lowest >= 0) {
        synthlib_tap_note(&t->tapVoices, 440.0 * pow(2.0, (lowest - 69) / 12.0));
    }
}

// The linked instrument plays alone
static bool engine_off(const void * inst) {
    const tNl3Plugin * t = (const tNl3Plugin *)inst;

    return t->through.on || ((t->values[kNl3ParamHwLink] >= 0.5) && !(t->values[kNl3ParamHwEngine] >= 0.5));
}

static void nl3_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    tNl3Plugin * t = (tNl3Plugin *)inst;

    (void)channel;
    note_heard(t, note, true);   // notes §14: the instrument takes its notes from the host, not from Link

    if (engine_off(inst)) {
        return;
    }
    queue((tNl3Plugin *)inst, (tNl3Event){sampleOffset, note, true, velocity});
}

static void nl3_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    tNl3Plugin * t = (tNl3Plugin *)inst;

    (void)channel;
    (void)velocity;
    note_heard(t, note, false);
    queue((tNl3Plugin *)inst, (tNl3Event){sampleOffset, note, false, 0.0f});
}

static void nl3_host_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset);
static void nl3_host_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset);

// notes §27: notes played on the front panel, at the block's start
static void take_panel_keys(tNl3Plugin * t) {
    uint8_t note;
    float   velocity;

    if (atomic_exchange(&t->wantPanic, false)) {
        nl3_voices_all_off(&t->voices);
        forget_keys(t);
    }

    while (synthlib_key_ring_take(&t->keys, &note, &velocity)) {
        if (velocity > 0.0f) {
            nl3_host_note_on(t, 0, note, velocity, 0);
        } else {
            nl3_host_note_off(t, 0, note, 0.0f, 0);
        }
    }
}

static void nl3_play_key(void * user, int note, double velocity) {
    synthlib_key_ring_put(&((tNl3Plugin *)user)->keys, note, velocity);
}

static void nl3_panic(void * user) {
    atomic_store(&((tNl3Plugin *)user)->wantPanic, true);
}

static double nl3_tempo(void * user) {
    return ((tNl3Plugin *)user)->tempo;
}

static void nl3_load_single(void * user, const uint8_t * single, const char * path, int index, int preset);

// A new instance plays 1:1, first audio block or first editor frame; with no presets it stays on Init
static void take_start_preset(tNl3Plugin * t) {
    uint8_t single[NL3_SINGLE_LENGTH];

    if (atomic_exchange(&t->startPreset, false) && preset_banks_copy(nl3_presets(), 1, single)) {
        nl3_load_single(t, single, "", 0, 1);
    }
}

static void take_program_change(tNl3Plugin * t) {
    uint8_t single[NL3_SINGLE_LENGTH];
    int     number = atomic_load(&t->wantPreset);

    if ((number != 0) && (tails(t) || synthlib_swap_fade_silent(&t->fade))) {
        atomic_store(&t->wantPreset, 0);

        if (tails(t)) {
            tail_take(t);   // notes §20: this is the audio thread, so at once
        }

        if (preset_banks_copy(nl3_presets(), number, single)) {
            nl3_load_single(t, single, "", 0, number);
        }
        synthlib_swap_fade_end(&t->fade);
    }
}

// render_host from one frame of the block to another, the arpeggio's steps at their frames
static void render_span(tNl3Plugin * t, const tNl3Sound * sound, float * left, float * right, uint32_t from, uint32_t to, double gain) {
    while (from < to) {
        uint32_t step = nl3_arp_frames_to_step(&t->arp);
        uint32_t n    = (step < (to - from)) ? step : (to - from);

        if (n > 0) {
            nl3_voices_clock(&t->voices, arp_clock(t, from).beats, t->tempo);   // voices notes §50
            render_host(t, sound, left + from, (right != NULL) ? (right + from) : NULL, n, gain);
            nl3_arp_elapse(&t->arp, n);
            from += n;
        }

        if ((n == step) && (from <= to)) {
            tNl3ArpClock c = arp_clock(t, from);

            t->playSound = sound;
            nl3_arp_step(&t->arp, &t->arpSet, &c, arp_note, t);
        }
    }
}

// notes §15: before the block's own notes, so one arriving with the change is the new sound's first and not cut with the old
static void take_new_sound(tNl3Plugin * t) {
    if (atomic_exchange(&t->tailWanted, false)) {
        tail_take(t);
    }

    if (atomic_exchange(&t->clearEffects, false)) {
        pz_effects_reset(&t->effects);
        nl3_voices_all_off(&t->voices);   // the old sound's notes stop too, rather than playing on in the new one
    }
}

// notes §28
#define EDIT_LIMIT         (1u)
#define EDIT_ARITHMETIC    (2u)
#define EDIT_CLEAN         (4u)

static void take_edits(tNl3Plugin * t) {
    uint32_t edits = atomic_exchange(&t->edits, 0u);

    if ((edits & EDIT_LIMIT) != 0u) {
        nl3_voices_set_limit(&t->voices, voice_limit(t));
    }

    if ((edits & EDIT_CLEAN) != 0u) {
        nl3_voices_set_clean(&t->voices, t->values[kNl3ParamAliasing] >= 0.5);   // voices notes §20
    }

    if ((edits & EDIT_ARITHMETIC) != 0u) {
        nl3_voices_set_fixed(&t->voices, t->values[kNl3ParamArithmetic] >= 0.5);
    }
}

static void nl3_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                        uint32_t frames, const tSynthLibTransport * transport) {
    tNl3Plugin * t      = (tNl3Plugin *)inst;

    take_edits(t);
    take_start_preset(t);
    take_program_change(t);
    take_new_sound(t);
    take_panel_keys(t);
    double       gain   = nl3_volume_gain(t->values[kNl3ParamLevel]);
    double       master = t->values[kNl3ParamMaster];

    nl3_arp_from_values(t->values, &t->arpSet);
    tNl3Sound    sound  = make_sound(t);

    (void)in;
    (void)numIn;

    if ((transport != NULL) && transport->tempoValid && (transport->tempo > 0.0)) {
        t->tempo = transport->tempo;    // notes §13: otherwise the last the host gave
    }

    if ((transport != NULL) && transport->playing && transport->musicTimeValid) {
        t->beats = transport->projectTimeMusic;
    }
    t->beatZero = (t->values[kNl3ParamArpKbdSync] >= 0.5) ? t->beatZero : 0.0;
    hold_follow(t, &sound, 0);

    if (synthlib_transport_stopped(&t->hostPlays, transport) && t->arpSet.run) {   // arp notes §5
        t->playSound = &sound;
        nl3_arp_stop(&t->arp, arp_note, t);
        forget_keys(t);
    }

    if ((out == NULL) || (numOut == 0) || (out[0] == NULL)) {
        for (uint32_t k = 0; k < t->ctl.count; k++) {
            nl3_set_param(t, t->ctl.point[k].id, t->ctl.point[k].value);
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

    // notes §2: up to each note, then the note; the host sends them in time order. Notes §18: each wheel value at its frame
    uint32_t done  = 0;

    for (uint32_t i = 0; i <= t->eventCount; i++) {
        uint32_t          at = (i < t->eventCount) ? ((t->events[i].offset < frames) ? t->events[i].offset : frames) : frames;

        tSynthLibCtlPoint c;

        while (synthlib_ctl_points_due(&t->ctl, at, &c)) {
            uint32_t w = (c.offset < frames) ? c.offset : frames;

            if (w > done) {
                render_span(t, &sound, left, right, done, w, gain);
                done = w;
            }
            nl3_set_param(t, c.id, c.value);
            sound = make_sound(t);
            hold_follow(t, &sound, w);
        }

        if (i == t->eventCount) {
            break;
        }

        if (at > done) {
            render_span(t, &sound, left, right, done, at, gain);
            done = at;
        }
        play(t, &sound, &t->events[i]);
    }

    t->eventCount = 0;
    synthlib_ctl_points_clear(&t->ctl);

    if (done < frames) {
        render_span(t, &sound, left, right, done, frames, gain);
    }

    // after the ceiling: it turns the output down and never saves the sound from it
    for (uint32_t f = 0; f < frames; f++) {
        left[f] *= (float)master;

        if (right != NULL) {
            right[f] *= (float)master;
        }
    }

    synthlib_swap_fade_apply(&t->fade, left, right, frames, t->hostRate);
    t->beats     += (double)frames * t->tempo / (60.0 * t->hostRate); // arp notes §5: runs on while the host is stopped

    for (uint32_t ch = 2; ch < numOut; ch++) {
        if (out[ch] != NULL) {
            memcpy(out[ch], left, (size_t)frames * sizeof(float));
        }
    }
}

static void nl3_process_or_mute(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                                uint32_t frames, const tSynthLibTransport * transport) {
    tNl3Plugin * t = (tNl3Plugin *)inst;

    synthlib_hardware_notes_block(&t->hwNotes, frames);
    synthlib_through_process(&t->through, nl3_process, engine_off, inst, in, numIn, out, numOut, frames, transport);
}

static void nl3_set_param(void * inst, uint32_t id, double normalized) {
    tNl3Plugin * t = (tNl3Plugin *)inst;

    if (id >= kNl3ParamCount) {
        return;
    }

    if (synthlib_cc_in_set(&gCcIn, &t->ccState, t, t->values, id, normalized, nl3_set_param)) {   // notes §26
        return;
    }
    t->values[id] = normalized;

    if (id == kNl3ParamProgram) {
        int bank   = (int)lround(t->values[kNl3ParamBank] * 127.0) % preset_banks_banks(nl3_presets());
        int number = (bank * NL3_BANK_SIZE) + (int)lround(normalized * 127.0) + 1;

        // already on it, nothing happens, edits and all
        if (number != t->preset) {
            atomic_store(&t->wantPreset, number);

            if (!tails(t)) {   // notes §20: with Tails, no fade - the old sound plays out beside the new
                synthlib_swap_fade_start(&t->fade);
            }
        }
    } else if (id == kNl3ParamVoiceLimit) {
        atomic_fetch_or(&t->edits, EDIT_LIMIT);
    } else if (id == kNl3ParamArithmetic) {
        atomic_fetch_or(&t->edits, EDIT_ARITHMETIC);
    } else if (id == kNl3ParamAliasing) {
        atomic_fetch_or(&t->edits, EDIT_CLEAN);
    }
}

// notes §18: every value a block brings, at its frame - the performance controllers' are kept for the block, the rest
// settle at once
static void nl3_param_points(void * inst, uint32_t id, const tSynthLibParamPoint * points, uint32_t count) {
    tNl3Plugin * t = (tNl3Plugin *)inst;

    if ((count == 0u) || (id >= kNl3ParamCount)) {
        return;
    }

    if ((id == kNl3ParamModWheel) || (id == kNl3ParamPitchBend) || (id == kNl3ParamPressure)) {
        synthlib_ctl_points_add(&t->ctl, id, points, count);
    } else {
        nl3_set_param(inst, id, points[count - 1].value);
    }
}

// notes §19: a keyboard sending polyphonic pressure (0xA0) reaches the plug-in as an event, never as the channel pressure
// parameter - the instrument has one pressure, so each key's pressure stands for it, at its own frame
static void nl3_poly_pressure(void * inst, uint8_t channel, uint8_t note, float pressure, uint32_t sampleOffset) {
    tNl3Plugin *        t        = (tNl3Plugin *)inst;
    tSynthLibParamPoint point    = {sampleOffset, (double)pressure};

    bool                sounding = false;

    (void)channel;

    // as G2Alike: only a key actually sounding moves it - in Mono a key held underneath would fight the one played
    for (uint32_t i = 0; i < NL3_MAX_VOICES; i++) {
        sounding = sounding || (t->voices.voice[i].active && t->voices.voice[i].gate && (t->voices.voice[i].note == note));
    }

    if (sounding) {
        synthlib_ctl_points_add(&t->ctl, kNl3ParamPressure, &point, 1);
    }
}

static double nl3_get_param(void * inst, uint32_t id) {
    return (id < kNl3ParamCount) ? ((tNl3Plugin *)inst)->values[id] : 0.0;
}

static bool nl3_param_text(const tSynthLibPluginDesc * desc, void * inst, uint32_t id, double value, char * out, size_t len) {
    (void)desc;

    if (id >= kNl3ParamCount) {
        return false;
    }
    const tSynthLibParam * p       = &gNl3Params[id];
    long                   step    = lround(value * p->stepCount);

    if ((id == kNl3ParamProgram) && (inst != NULL)) {   // the stored sound a program change would load (the MPC lists these)
        int bank = (int)lround(((tNl3Plugin *)inst)->values[kNl3ParamBank] * 127.0) % preset_banks_banks(nl3_presets());

        snprintf(out, len, "%s", preset_banks_name(nl3_presets(), (bank * NL3_BANK_SIZE) + (int)step + 1));
        return true;
    }
    const char *const *    choices = nl3_param_choices(id);

    if (inst != NULL) {   // nl3Params notes §6: in its unit, where the other settings say how
        double values[kNl3ParamCount];

        memcpy(values, ((tNl3Plugin *)inst)->values, sizeof(values));
        values[id] = value;

        if (nl3_param_units(id, values, out, len)) {
            return true;
        }
    }

    if (choices != NULL) {
        snprintf(out, len, "%s", choices[(step < 0) ? 0 : ((step > p->stepCount) ? p->stepCount : step)]);
    } else if (id == kNl3ParamHwChannel) {
        snprintf(out, len, "%ld", step + 1);
    } else {
        snprintf(out, len, "%ld", lround(p->plainMin) + step);
    }
    return true;
}

// ---- the editor - notes §3: Pulse2Alike's panel view, with this plug-in's pages --------------------------------

// ---- Singles and presets - notes §5 ------------------------------------------------------------------------

// What a sound carries: everything but the plug-in's own settings
static bool sound_param(uint32_t id) {
    return (id >= NL3_FIRST_PROGRAM_PARAM) && (id != kNl3ParamHeadroom) && (id != kNl3ParamTails) && (id != kNl3ParamAftertouch) && (id < kNl3ParamReceiveCc);
}

static void current_values(void * user, double values[kNl3ParamCount]) {
    for (uint32_t id = 0; id < kNl3ParamCount; id++) {
        values[id] = synthlib_plugin_param_value(user, id);
    }
}

// The sound as it is now, as a Single: the host's values over the Single it came from
static void current_single(void * user, uint8_t single[NL3_SINGLE_LENGTH]) {
    tNl3Plugin * t = (tNl3Plugin *)user;
    double       values[kNl3ParamCount];

    current_values(user, values);
    nl3_patch_to_single(values, t->haveBase ? t->base : NULL, t->soundName, single);
}

// notes §6: every parameter the sound carries, through the host, so the change is one the host sees
static void nl3_load_single(void * user, const uint8_t * single, const char * path, int index, int preset) {
    tNl3Plugin * t = (tNl3Plugin *)user;
    double       values[kNl3ParamCount];

    // the instance's own values, not the host's: asking the host takes a lock on VST3, and a program
    // change runs this on the audio thread
    memcpy(values, t->values, sizeof(values));
    nl3_patch_from_single(single, values);
    atomic_store(&t->clearEffects, true);   // notes §15: before the new values, so the audio thread sees the change of sound first

    // The whole sound into the engine now, while the fade holds it silent. The host's copies come back
    // later - a block or more on VST3, and on an Audio Unit only once the main thread is free - so
    // waiting for them let the fade open on half the old sound and half the new.
    for (uint32_t id = 0; id < kNl3ParamCount; id++) {
        if (sound_param(id) && (values[id] != t->values[id])) {   // notes §6: only what changes - each one is an edit to the host
            t->values[id] = values[id];
            synthlib_plugin_param_edited(user, id, values[id]);
        }
    }

    memcpy(t->base, single, NL3_SINGLE_LENGTH);
    t->haveBase   = true;
    nl3_patch_name(single, t->soundName);
    snprintf(t->patchPath, sizeof(t->patchPath), "%s", path);
    t->patchIndex = index;
    t->preset     = preset;
}

static bool nl3_save_patch(void * user, const char * path) {
    tNl3Plugin * t = (tNl3Plugin *)user;
    uint8_t      single[NL3_SINGLE_LENGTH];

    current_single(user, single);

    if (!nl3_patch_save_file(path, single)) {
        synthlib_log_line("could not write %s", path);
        return false;
    }
    memcpy(t->base, single, NL3_SINGLE_LENGTH);
    t->haveBase   = true;
    snprintf(t->patchPath, sizeof(t->patchPath), "%s", path);
    t->patchIndex = 0;
    t->preset     = 0;
    return true;
}

static void nl3_load_faded(void * user, const uint8_t * single, const char * path, int index, int preset) {
    synthlib_undo_label_current("Load Preset");   // SynthLib synthlibUndo notes §5

    tNl3Plugin * t = (tNl3Plugin *)user;

    if (tails(t)) {   // notes §20: the tail is taken before any value changes, and no fade
        const struct timespec tick = {0, 1000000};

        atomic_store(&t->tailWanted, true);

        for (int ms = 0; (ms < TAIL_WAIT_MS) && atomic_load(&t->tailWanted); ms++) {
            nanosleep(&tick, NULL);
        }

        atomic_store(&t->tailWanted, false);   // not playing: nothing to keep
        nl3_load_single(user, single, path, index, preset);
    } else {
        synthlib_swap_fade_begin(&t->fade);
        nl3_load_single(user, single, path, index, preset);
        synthlib_swap_fade_end(&t->fade);
    }
    synthlib_log_line("loaded \"%s\" (%s #%d, preset %d)", t->soundName, path, index, preset);
}

static bool nl3_store_preset(void * user, int number) {
    tNl3Plugin * t = (tNl3Plugin *)user;
    uint8_t      single[NL3_SINGLE_LENGTH];

    current_single(user, single);

    if (!preset_banks_store(nl3_presets(), number, single)) {
        return false;
    }
    memcpy(t->base, preset_banks_single(nl3_presets(), number), NL3_SINGLE_LENGTH);
    t->haveBase     = true;
    t->patchPath[0] = '\0';
    t->patchIndex   = 0;
    t->preset       = number;
    return true;
}

// every sound parameter to its default; the next save has no Single to keep bytes from
static void nl3_init_patch(void * user) {
    tNl3Plugin * t = (tNl3Plugin *)user;

    for (uint32_t id = 0; id < kNl3ParamCount; id++) {
        if (sound_param(id)) {
            synthlib_plugin_param_edited(user, id, gNl3Params[id].defaultNormalized);
        }
    }

    t->haveBase     = false;
    t->patchPath[0] = '\0';
    t->patchIndex   = 0;
    t->preset       = 0;
    snprintf(t->soundName, sizeof(t->soundName), "Init");
}

static const char * nl3_sound_name(void * user) {
    return ((tNl3Plugin *)user)->soundName;
}

// notes §5: the name only - written to a Single at the next save or store
static void nl3_rename(void * user, const char * name) {
    snprintf(((tNl3Plugin *)user)->soundName, NL3_SINGLE_NAME_LENGTH + 1, "%s", name);
}

// notes §7: edited, if a parameter it carries or its name differs from the stored preset
static bool preset_edited(tNl3Plugin * t, void * user) {
    double values[kNl3ParamCount], stored[kNl3ParamCount];
    char   name[NL3_SINGLE_NAME_LENGTH + 1];

    if (t->preset == 0) {
        return false;
    }
    current_values(user, values);
    memcpy(stored, values, sizeof(stored));
    nl3_patch_from_single(preset_banks_single(nl3_presets(), t->preset), stored);
    nl3_patch_name(preset_banks_single(nl3_presets(), t->preset), name);

    for (uint32_t id = 0; id < kNl3ParamCount; id++) {
        if (sound_param(id) && (fabs(stored[id] - values[id]) > 1e-6)) {
            return true;
        }
    }

    return strcmp(name, t->soundName) != 0;
}


// notes §14: the knobs the instrument takes as a controller, its value the knob's (measured: each CC sent, the slot
// read back) - a sounding note follows these, where a whole sound reaches only the next note
static const struct {
    uint32_t id;
    uint8_t  cc;
} kLinkControllers[] = {
    {kNl3ParamGlideRate,       5}, {kNl3ParamOscMix,          8}, {kNl3ParamLfo1Rate,       19}, {kNl3ParamLfo1Amount,    22}, {kNl3ParamLfo2Rate, 23},
    {kNl3ParamLfo2Amount,     25}, {kNl3ParamMEnvAttack,     26}, {kNl3ParamMEnvDecay,      27}, {kNl3ParamMEnvAmount,    29},
    {kNl3ParamOsc2Fine,       33}, {kNl3ParamAmpDecay,       36}, {kNl3ParamAmpSustain,     37}, {kNl3ParamFEnvAttack,    38},
    {kNl3ParamFEnvDecay,      39}, {kNl3ParamFEnvSustain,    40}, {kNl3ParamFEnvRelease,    41}, {kNl3ParamResonance,     42},
    {kNl3ParamFEnvAmount,     43}, {kNl3ParamArpRate,        50}, {kNl3ParamUnisonDetune,   53}, {kNl3ParamVibratoRate,   54},
    {kNl3ParamCutoff2,        59}, {kNl3ParamOscModAmount,   70}, {kNl3ParamLevel,          71},
    {kNl3ParamAmpRelease,     72}, {kNl3ParamAmpAttack,      73}, {kNl3ParamCutoff,         74}, {kNl3ParamOsc2Coarse,    78},
    {kNl3ParamOsc1Shape,      79}, {kNl3ParamOsc2NoiseType,  90}, {kNl3ParamOsc2FmAmount,   93}, {kNl3ParamOsc2Carrier,   95},
    {kNl3ParamOsc2Modulator,  96}, {kNl3ParamOsc2NoiseFreq,  97}, {kNl3ParamArpDivisor,     98}, {kNl3ParamLfo1Divisor,   99},
    {kNl3ParamLfo2Divisor,   100}, {kNl3ParamOsc2Shape,     102}, {kNl3ParamFilterDist,    114}, {kNl3ParamOsc1SyncTune, 115},
    {kNl3ParamOsc2SyncTune,  116}, {kNl3ParamOsc1NoiseSeed, 117}, {kNl3ParamOsc2NoiseSeed, 118}, {kNl3ParamOsc1FmAmount, 119},
};

// notes §14: the switches the instrument takes as a controller - the position sent in the middle of its share of 0-127
// (measured: each position's middle value sent, the slot read back, the position stored)
static const struct {
    uint32_t id;
    uint8_t  cc, positions;
} kLinkSwitches[]    = {
    {kNl3ParamOsc1Waveform,  30,   6}, {kNl3ParamOsc2Waveform, 31, 6}, {kNl3ParamOscModType,  105,  6}, {kNl3ParamLfo1Waveform, 20,  6},
    {kNl3ParamLfo1Dest,      21,  12}, {kNl3ParamLfo2Waveform, 85, 6}, {kNl3ParamLfo2Dest,     24, 12}, {kNl3ParamMEnvDest,     28, 12},
    {kNl3ParamFilterSlope,   58,   3}, {kNl3ParamLfo1EnvKbs,   82, 3}, {kNl3ParamLfo2EnvKbs,   87,  3}, {kNl3ParamGlideMode,    65,  3},
    {kNl3ParamVibratoSource, 56,   3}, {kNl3ParamMonoPriority, 94, 3}, {kNl3ParamOctaveShift,  17,  5},
    {kNl3ParamVibratoAmount, 55, 101}, // notes §14: stored 0-100, its controller in 101 shares
};

#define LINK_FILTER_TYPE_CC    (44)   // notes §14: one switch over the single modes (0-5) and the multi modes (6-11)

// notes §26: the same controllers the other way - a knob takes the value as it is, a switch the position whose share
// of 0-127 holds it, the filter type the single or multi mode
static int cc_put(uint32_t id, double plain, uint32_t ids[], double normalized[], int n) {
    const tSynthLibParam * p    = &gNl3Params[id];
    double                 span = p->plainMax - p->plainMin;

    ids[n]        = id;
    normalized[n] = (span > 0.0) ? fmin(1.0, fmax(0.0, (plain - p->plainMin) / span)) : 0.0;
    return n + 1;
}

static int cc_translate(void * inst, const double * values, int control, int value, uint32_t ids[], double normalized[]) {
    (void)inst;
    (void)values;

    if (control == LINK_FILTER_TYPE_CC) {
        int position = (value * 12) / 128;

        if (position < 6) {
            return cc_put(kNl3ParamFilterType, gNl3Params[kNl3ParamFilterType].plainMin + position, ids, normalized,
                          cc_put(kNl3ParamFilterMode, gNl3Params[kNl3ParamFilterMode].plainMin, ids, normalized, 0));
        }
        return cc_put(kNl3ParamFilter2Type, gNl3Params[kNl3ParamFilter2Type].plainMin + position - 6, ids, normalized,
                      cc_put(kNl3ParamFilterMode, gNl3Params[kNl3ParamFilterMode].plainMax, ids, normalized, 0));
    }

    for (size_t k = 0; k < sizeof(kLinkControllers) / sizeof(kLinkControllers[0]); k++) {
        if (kLinkControllers[k].cc == control) {
            return cc_put(kLinkControllers[k].id, value, ids, normalized, 0);
        }
    }

    for (size_t k = 0; k < sizeof(kLinkSwitches) / sizeof(kLinkSwitches[0]); k++) {
        if (kLinkSwitches[k].cc == control) {
            uint32_t id = kLinkSwitches[k].id;

            return cc_put(id, gNl3Params[id].plainMin + ((value * kLinkSwitches[k].positions) / 128), ids, normalized, 0);
        }
    }

    return 0;
}

static const tSynthLibCcIn gCcIn = {kNl3ParamCcIn, kNl3ParamReceiveCc, cc_translate, false};

// notes §26: the controllers the parameters name, then every other one to its own hidden parameter
static bool nl3_midi_mapping(const tSynthLibPluginDesc * desc, void * inst, uint8_t channel, int16_t control, uint32_t * idOut) {
    (void)desc;
    (void)inst;
    (void)channel;

    for (uint32_t id = 0; id < kNl3ParamCount; id++) {
        if ((gNl3Params[id].midiControl != SYNTHLIB_MIDI_NONE) && (gNl3Params[id].midiControl == control)) {
            *idOut = id;
            return true;
        }
    }

    return synthlib_cc_in_mapping(&gCcIn, control, idOut);
}

#ifndef SYNTHLIB_NO_EDITOR   // notes §21: the MPC build has no editor and no instrument link

// notes §14: the middle of the controller values that land on the position, exact however narrow the share
static uint8_t link_position_value(long position, int positions) {
    long first = ((position * 128) + positions - 1) / positions;
    long last  = ((((position + 1) * 128) + positions - 1) / positions) - 1;

    return (uint8_t)((first + last) / 2);
}

static long link_plain(uint32_t id, double normalized) {
    const tSynthLibParam * p = &gNl3Params[id];

    return lround(p->plainMin + (fmin(1.0, fmax(0.0, normalized)) * (p->plainMax - p->plainMin)));
}

static int link_controller(uint32_t id) {
    for (size_t k = 0; k < sizeof(kLinkControllers) / sizeof(kLinkControllers[0]); k++) {
        if (kLinkControllers[k].id == id) {
            return kLinkControllers[k].cc;
        }
    }

    return -1;
}

static int link_switch(uint32_t id) {
    for (size_t k = 0; k < sizeof(kLinkSwitches) / sizeof(kLinkSwitches[0]); k++) {
        if (kLinkSwitches[k].id == id) {
            return (int)k;
        }
    }

    return -1;
}

static void link_send_cc(uint8_t channel, int cc, uint8_t value) {
    const uint8_t m[3] = {(uint8_t)(0xB0 | channel), (uint8_t)cc, (uint8_t)(value & 0x7F)};

    (void)hardware_link_send(m, sizeof(m));
    synthlib_log_line("Link: CC %d = %d on channel %d", cc, value, channel + 1);
}

// notes §14: what changed since the last send, as controllers (knobs, switches, the filter type) - false (nothing
// sent) when any of it has none
static bool link_by_controllers(tNl3Plugin * t, const double * values, uint8_t channel) {
    for (int pass = 0; pass < 2; pass++) {
        bool filterSent = false;

        for (uint32_t k = 0; k < gNl3FieldCount; k++) {
            uint32_t id = gNl3Fields[k].paramId;
            long     v  = link_plain(id, values[id]);

            if (v == link_plain(id, t->hwLastValues[id])) {
                continue;
            }
            int      cc = link_controller(id);
            int      sw = link_switch(id);

            if ((id == kNl3ParamFilterType) || (id == kNl3ParamFilterMode) || (id == kNl3ParamFilter2Type)) {
                if ((pass == 1) && !filterSent) {
                    long position = link_plain(kNl3ParamFilterMode, values[kNl3ParamFilterMode]) ? (6 + link_plain(kNl3ParamFilter2Type, values[kNl3ParamFilter2Type]))
                                                                                                   : link_plain(kNl3ParamFilterType, values[kNl3ParamFilterType]);

                    link_send_cc(channel, LINK_FILTER_TYPE_CC, link_position_value(position, 12));
                    filterSent = true;
                }
                continue;
            }

            if ((cc < 0) && (sw < 0)) {
                return false;
            }

            if (pass == 1) {
                link_send_cc(channel, (cc >= 0) ? cc : kLinkSwitches[sw].cc,
                             (cc >= 0) ? (uint8_t)v : link_position_value(v - (long)gNl3Params[id].plainMin, kLinkSwitches[sw].positions));
            }
        }
    }

    return true;
}

// notes §14: the instrument follows the sound - knobs as controllers, anything else whole; notes come from the host
static void hardware_link(tNl3Plugin * t, void * user) {
    tHardwareClaim  claim   = hardware_sender_claim(&t->hw, synthlib_plugin_param_value(user, kNl3ParamHwLink) >= 0.5);
    uint8_t         device  = (uint8_t)lround(synthlib_plugin_param_value(user, kNl3ParamHwDevice) * 127.0);
    uint8_t         single[NL3_SINGLE_LENGTH];
    tHardwareResult result;

    t->hwBusy = (claim == eHardwareTaken);

    if (claim != eHardwareHeld) {
        return;
    }

    if (!hardware_sender_ready(&t->hw, device)) {
        return;
    }
    double          values[kNl3ParamCount];
    uint8_t         channel = (uint8_t)(link_plain(kNl3ParamHwChannel, synthlib_plugin_param_value(user, kNl3ParamHwChannel)) - 1);

    current_values(user, values);
    nl3_patch_to_single(values, t->haveBase ? t->base : NULL, t->soundName, single);

    if (t->hw.sent && hardware_sender_differs(&t->hw, single) && link_by_controllers(t, values, channel & 0x0F)) {
        hardware_sender_has(&t->hw, single);
        memcpy(t->hwLastValues, values, sizeof(values));
        return;
    }

    if (hardware_sender_send(&t->hw, single, device, &result)) {
        memcpy(t->hwLastValues, values, sizeof(values));
        synthlib_log_line("Link: sound sent to \"%s\" (result %d)", hardware_link_port(), (int)result);
    }
    // notes §14: bend, wheel and pedal reach the instrument from the host with the notes, not from Link
}

static const tNl3PatchHost gPatchHost = {
    .sound   = {
        .load = nl3_load_faded, .save = nl3_save_patch, .storePreset = nl3_store_preset,
        .init = nl3_init_patch, .name = nl3_sound_name, .rename      = nl3_rename,
    },
    .playKey = nl3_play_key,
    .panic   = nl3_panic,
    .tempo   = nl3_tempo,
};

// In mono the voice limit means nothing: the dial says so
static bool limit_display(uint32_t paramId, const double * values, int32_t * step, char * text, size_t len) {
    if ((paramId != kNl3ParamVoiceLimit) || (values[kNl3ParamMono] <= 0.5)) {
        return false;
    }
    *step = 0;
    snprintf(text, len, "Mono");
    return true;
}

static void nl3_panel_init(void) {
    nl3_draw_init(gNl3Pages, gNl3PageCount, nl3_param_units, limit_display);

    for (uint32_t i = 0; i < kNl3ParamCount; i++) {
        synthlib_panel_ui_set_default(gNl3Params[i].id, gNl3Params[i].defaultNormalized);
    }

    nl3_draw_set_host(&gPatchHost);
}

// notes: a plain-text channel, off until /tmp/nl3alike-backdoor exists
static double bd_get(void * user, uint32_t id) {
    return nl3_get_param(user, id);
}

static void bd_set(void * user, uint32_t id, double normalized) {
    nl3_set_param(user, id, normalized);
    synthlib_plugin_param_edited(user, id, normalized);
}

static bool bd_text(void * user, uint32_t id, double normalized, char * out, size_t len) {
    return nl3_param_text(NULL, user, id, normalized, out, len);
}

static bool bd_preset(void * user, int number) {
    if ((number < 1) || (number > preset_banks_count(nl3_presets()))) {
        return false;
    }
    (void)preset_banks_refresh(nl3_presets());
    nl3_load_faded(user, preset_banks_single(nl3_presets(), number), "", 0, number);
    return true;
}

static const tSynthLibBackdoor gBackdoor = {
    .params = gNl3Params,     .count  = kNl3ParamCount,
    .get    = bd_get,         .set    = bd_set,        .text  = bd_text,
    .name   = nl3_sound_name, .rename = nl3_rename,
    .preset = bd_preset,      .save   = nl3_save_patch,.init  = nl3_init_patch,
};

// About 30 times a second, window or not, so a project's sound reaches the instrument as it opens
static void link_tick(void * inst) {
    tNl3Plugin * t = (tNl3Plugin *)inst;

    hardware_link(t, inst);
    synthlib_hardware_notes_tick(&t->hwNotes, (t->hw.lock >= 0) && (synthlib_plugin_param_value(inst, kNl3ParamHwNotes) >= 0.5),
                                 (int)lround(synthlib_plugin_param_value(inst, kNl3ParamHwChannel) * 15.0));
}

static void nl3_panel_sync(void * user) {
    synthlib_backdoor_poll("nl3alike", &gBackdoor, user);
    tNl3Plugin * t = (tNl3Plugin *)user;

    preset_panel_set_user(user);

    if (atomic_exchange(&t->clipped, false)) {
        t->clipUntil = synthlib_now_seconds() + CLIP_HOLD_S;
    }
    nl3_draw_set_clip(synthlib_now_seconds() < t->clipUntil);
    nl3_draw_set_taps(&t->tapVoices, &t->tapOutput);
    nl3_draw_set_link_busy(t->hwBusy);
    synthlib_panel_ui_set_effect(t->through.on, kNl3ParamHwEngine);
    preset_panel_read_tick();

    // another instance's store shows within a second
    if ((synthlib_now_seconds() - t->presetsChecked) >= 1.0) {
        t->presetsChecked = synthlib_now_seconds();
        (void)preset_banks_refresh(nl3_presets());
    }
    preset_panel_set_file(t->patchPath, t->patchIndex);   // this instance's, every sync
    preset_panel_set_preset(t->preset, preset_edited(t, user));

    take_start_preset((tNl3Plugin *)user);

    synthlib_panel_ui_sync(user);
}

static const tSynthLibPanel gPanel = {
    .canvasWidth  = NL3_CANVAS_W,
    .init         = nl3_panel_init,
    .sync         = nl3_panel_sync,
    .frame        = synthlib_panel_ui_frame,
    .press        = synthlib_panel_ui_press,
    .dragBy       = synthlib_panel_ui_drag_by,
    .keepsPointer = synthlib_panel_ui_keeps_pointer,
    .dragTo       = synthlib_panel_ui_drag_to,
    .release      = synthlib_panel_ui_release,
    .scroll       = synthlib_panel_ui_scroll,
    .key          = synthlib_panel_ui_key,
    .pointer      = nl3_draw_set_mouse,
    .menuActive   = synthlib_panel_ui_menu_active,
};

static void * nl3_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height) {
    (void)desc;
    return synthlib_panel_view_create(&gPanel, inst, width, height);
}
#endif // SYNTHLIB_NO_EDITOR

// notes §29: what the host plays, to the plug-in and to the linked instrument
static void nl3_host_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    synthlib_hardware_notes_key(&((tNl3Plugin *)inst)->hwNotes, note, velocity, sampleOffset);
    nl3_note_on(inst, channel, note, velocity, sampleOffset);
}

static void nl3_host_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    synthlib_hardware_notes_key(&((tNl3Plugin *)inst)->hwNotes, note, 0.0f, sampleOffset);
    nl3_note_off(inst, channel, note, velocity, sampleOffset);
}

static void nl3_host_set_param(void * inst, uint32_t id, double normalized) {
    if (id < kNl3ParamCount) {
        synthlib_hardware_notes_control(&((tNl3Plugin *)inst)->hwNotes, &gNl3Params[id], normalized);
    }
    nl3_set_param(inst, id, normalized);
}

static void nl3_host_poly_pressure(void * inst, uint8_t channel, uint8_t note, float pressure, uint32_t sampleOffset) {
    synthlib_hardware_notes_pressure(&((tNl3Plugin *)inst)->hwNotes, note, pressure, sampleOffset);
    nl3_poly_pressure(inst, channel, note, pressure, sampleOffset);
}

static void nl3_host_param_points(void * inst, uint32_t id, const tSynthLibParamPoint * points, uint32_t count) {
    if (id < kNl3ParamCount) {
        synthlib_hardware_notes_points(&((tNl3Plugin *)inst)->hwNotes, &gNl3Params[id], points, count);
    }
    nl3_param_points(inst, id, points, count);
}

static const tSynthLibBus        gOutputs[1] = {{"Out", 2, false, true}};

static const tSynthLibPluginDesc gDescriptor = {
    .name               = "Nl3Alike",
    .vendor             = "Chris Purusha",
    .url                = "https://github.com/chrispurusha/AllAlike",
    .email              = "",
    .version            = NL3_VERSION_STRING,

    .isInstrument       = true,
    .vst3SubCategory    = "Instrument|Synth",
    .outputs            = gOutputs,
    .numOutputs         =                                          1,
    .wantsMidiIn        = true,
    .wantsTransport     = true,   // notes §25: the host tempo and song position
    .wantsBypass        = true,

    .vst3ProcessorUid   = gProcessorUid,
    .vst3ControllerUid  = gControllerUid,
    .auType             = NL3_AU_TYPE,
    .auSubType          = NL3_AU_SUBTYPE,
    .auManufacturer     = NL3_AU_MANUFACTURER,
    .auVersion          = NL3_AU_VERSION,
    .auBundleId         = NL3_AU_BUNDLE_ID,

    .params             = gNl3Params,
    .numParams          = kNl3ParamCount,

    .editorDefaultWidth = NL3_CANVAS_W,
    .editorMinWidth     = NL3_CANVAS_W * 0.75,
    .editorMaxWidth     = NL3_CANVAS_W * 2.0,
    .editorAspect       = NL3_CANVAS_W / NL3_CANVAS_H,

    .cb                 = {
        .create         = nl3_create,
        .destroy        = nl3_destroy,
        .prepare        = nl3_prepare,
        .latencySamples = nl3_latency_samples,
        .setActive      = nl3_set_active,
        .setProcessing  = nl3_set_processing,
        .reset          = nl3_let_go,
        .process        = nl3_process_or_mute,
        .noteOn         = nl3_host_note_on,
        .noteOff        = nl3_host_note_off,
        .polyPressure   = nl3_host_poly_pressure,
        .setParam       = nl3_host_set_param,
        .midiMapping    = nl3_midi_mapping,
        .paramPoints    = nl3_host_param_points,
        .getParam       = nl3_get_param,
        .paramText      = nl3_param_text,
        .getState       = nl3_get_state,
        .setState       = nl3_set_state,
#ifndef SYNTHLIB_NO_EDITOR
        .createView     = nl3_create_view,
#endif
    }
};

SYNTHLIB_THROUGH_REGISTER(gDescriptor, "Nl3Alike FX", gFxProcessorUid, gFxControllerUid, NL3_AU_FX_SUBTYPE, "nl3alike")
