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
#include "z1Params.h"
#include "z1Patch.h"
#include "z1Fx.h"
#include "z1Arp.h"
#include "z1Prefs.h"
#include "z1Hardware.h"
#include "synthlibCtlPoints.h"
#include "z1Effects.h"
#include "z1Voices.h"
#include "synthlibTap.h"

// touch /tmp/z1alike-log, read /tmp/z1alike.log - see SynthLib's plugin/synthlibLog.h.

#ifndef Z1_VERSION_STRING
#define Z1_VERSION_STRING    "0.1.0"
#endif

#ifndef Z1_AU_VERSION
#define Z1_AU_VERSION    (0x00000100)
#endif

// THESE MAY NEVER CHANGE: a saved project finds the plug-in by them.
static const uint8_t gProcessorUid[16]  = {0x0E, 0xAC, 0xB6, 0xEA, 0xB6, 0xE8, 0x4E, 0x2E, 0xAE, 0x12, 0xA8, 0xDA, 0xE7, 0xA0, 0xFF, 0xD8};
static const uint8_t gControllerUid[16] = {0xF9, 0x59, 0x81, 0x88, 0x0B, 0xC6, 0x44, 0x58, 0xB2, 0x0B, 0x3D, 0x99, 0xC8, 0xA6, 0x8A, 0x19};

// THESE MUST MATCH do-plugin - the bundle identifier especially
#define FOUR_CC(a, b, c, d)    (((uint32_t)(a) << 24) | ((uint32_t)(b) << 16) | ((uint32_t)(c) << 8) | (uint32_t)(d))
#define Z1_AU_TYPE            FOUR_CC('a', 'u', 'm', 'u')
#define Z1_AU_SUBTYPE         FOUR_CC('Z', '1', 'a', 'l')
#define Z1_AU_MANUFACTURER    FOUR_CC('C', 'P', 'u', 'r')
#define Z1_AU_BUNDLE_ID       "com.chrispurusha.z1alike.au"

// notes §2: a block's notes, played at their own sample when the block renders
#define MAX_EVENTS            (256)

#define DEFAULT_TEMPO         (120.0)    // notes §13: until the host gives one
#define CLIP_HOLD_S           (1.5)
#define HOST_CEILING          (0.97675f)
#define HOST_CHUNK            (256u)
#define TAIL_FLOOR            (1.0e-5f)    // notes §18: -100 dB
#define TAIL_HOLD_SECONDS     (3.0)        // notes §18: that quiet for this long, delay gaps included
#define SLEEP_SECONDS         (3.0)        // notes §21: silent this long with no voice sounding, the engine is not run
#define TAIL_WAIT_MS          (100)        // notes §18: a load gives the audio thread this long to take the tail
#define ENGINE_FRAMES         (4096u)      // notes §12: HOST_CHUNK at a host rate down to 2.5 kHz

typedef struct {
    uint32_t offset;
    uint8_t  note;
    bool     on;
    float    velocity;
} tZ1Event;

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
} tZ1FxSources;

typedef struct {
    tSynthLibTap       tapVoices;  // notes §20: the voices before the effects, and what leaves the plug-in, for the panel
    tSynthLibTap       tapOutput;
    tSynthLibHeldNotes held;
    tZ1Voices          voiceSets[2]; // notes §18: the live set and the tail's, swapped at a change of sound
    tZ1Voices *        voices;
    tSynthLibResampler resampler;    // notes §12
    tSynthLibResampler resamplerR;
    tZ1Effects         effects;
    tZ1Fx              fx; // the program's own effects
    double             hostRate;
    double             tempo;
    float              engine[ENGINE_FRAMES];
    float              engineL[ENGINE_FRAMES], engineR[ENGINE_FRAMES];
    tZ1Event           events[MAX_EVENTS];
    uint32_t           eventCount;
    double             values[kZ1ParamCount]; // normalized
    // notes §5: the sound, beyond its parameters - main thread, and the host's state calls
    char               soundName[Z1_SINGLE_NAME_LENGTH + 1];
    bool               haveBase;
    uint8_t            base[Z1_SINGLE_LENGTH]; // the Single it came from, whose bytes a save keeps
    char               patchPath[1024];
    int                patchIndex;             // its place in that file
    int                preset;                 // 1..z1_presets_count(), 0 none
    double             presetsChecked;
    tSynthLibSwapFade  fade;
    _Atomic bool       clipped;     // the audio thread saw the ceiling; the panel holds the lamp
    double             clipUntil;
    // notes §14: the link to the instrument
    int                hwLock;
    bool               hwSent, hwExtensionDue;
    double             hwSentAt;
    uint8_t            hwLast[Z1_SINGLE_LENGTH];
    _Atomic bool       startPreset;  // notes: a new instance plays A000
    _Atomic int        wantPreset;   // a program change waiting for the fade
    _Atomic bool       clearEffects; // notes §15: a new sound starts with empty effects, the old one's echoes gone
    tZ1Voices *        tailVoices;   // notes §18: the last sound, playing out beside the new one
    tZ1Effects         tailEffects;
    tZ1Sound           tailSound, lastSound;
    tZ1EffectsSound    tailFx, lastFx;
    tZ1Fx              tailFxState; // notes §18: the old sound's effects, playing out with the tail
    tZ1FxSound         tailFxSound, lastFxSound;
    tZ1FxSources       tailFxSources, lastFxSources;
    double             tailGain, lastGain;
    bool               tailOn, haveLast;
    uint32_t           tailQuiet;    // engine frames below TAIL_FLOOR
    uint32_t           outQuiet;     // notes §21: host frames the output has been silent
    _Atomic bool       tailWanted;   // a load from the main thread waits for the audio thread to take the tail
    float              tailEngine[ENGINE_FRAMES], tailL[ENGINE_FRAMES], tailR[ENGINE_FRAMES];
    tSynthLibCtlPoints ctl;          // notes §17: this block's wheel and bend, each at its frame
    // notes §23: the arpeggiator
    tZ1Arp             arp;
    uint8_t            arpPatterns[Z1_ARP_PATTERNS][Z1_ARP_RECORD];
    bool               arpTaken[128];   // keys it took, whose release is its too
    bool               arpWasOn;
    double             arpTick;         // its clock, in MIDI clocks: the host's song position while it plays
    tZ1Event           arpEvents[MAX_EVENTS];
    uint32_t           arpEventCount;
    double             arpBlockTick, arpSamplesPerTick;
    uint32_t           arpFrames;
} tZ1Plugin;

static uint32_t voice_limit(const tZ1Plugin * t) {
    return 1u + (uint32_t)lround(t->values[kZ1ParamVoiceLimit] * (Z1_MAX_VOICES - 1));
}

// notes §22: a chord's headroom - the mix scaled by Voices^-1/4 (none in mono or at one voice)
static float voices_headroom(const tZ1Plugin * t) {
    uint32_t voices = (t->values[kZ1ParamPolyMode] > 0.5) ? 1u : voice_limit(t);

    return powf((float)voices, -0.25f);
}

static void arp_refresh(tZ1Plugin * t, bool tellHost);

static void * z1_create(const tSynthLibPluginDesc * desc) {
    tZ1Plugin * t = (tZ1Plugin *)calloc(1, sizeof(tZ1Plugin));

    (void)desc;

    if (t == NULL) {
        return NULL;
    }

    for (uint32_t i = 0; i < kZ1ParamCount; i++) {
        t->values[i] = gZ1Params[i].defaultNormalized;
    }

    t->hwLock      = -1;
    synthlib_swap_fade_init(&t->fade);
    z1_presets_refresh();
    t->startPreset = true;

    snprintf(t->soundName, sizeof(t->soundName), "Init");
    t->voices      = &t->voiceSets[0];
    t->tailVoices  = &t->voiceSets[1];
    z1_voices_init(t->voices);
    z1_voices_set_clean(t->voices, t->values[kZ1ParamAntiAlias] >= 0.5);   // voices notes §17: On unless the host says otherwise
    z1_voices_set_fixed(t->voices, t->values[kZ1ParamArithmetic] >= 0.5);
    z1_effects_reset(&t->effects);
    z1_fx_reset(&t->fx);
    z1_voices_init(t->tailVoices);
    t->hostRate    = 48000.0;
    t->tempo       = DEFAULT_TEMPO;
    synthlib_resample_init(&t->resampler, Z1_ENGINE_HZ, t->hostRate);
    synthlib_resample_init(&t->resamplerR, Z1_ENGINE_HZ, t->hostRate);
    synthlib_tap_init(&t->tapVoices, Z1_ENGINE_HZ);
    synthlib_tap_init(&t->tapOutput, t->hostRate);
    z1_voices_set_limit(t->voices, voice_limit(t));
    memcpy(t->arpPatterns, gZ1ArpFactory, sizeof(t->arpPatterns));
    z1_arp_reset(&t->arp);
    arp_refresh(t, false);
#ifndef SYNTHLIB_NO_EDITOR
    z1_prefs_init();
#endif
    synthlib_log_line("created - Z1Alike %s", Z1_VERSION_STRING);
    return t;
}

static void z1_destroy(void * inst) {
    z1_hardware_release(&((tZ1Plugin *)inst)->hwLock);
    synthlib_resample_free(&((tZ1Plugin *)inst)->resampler);
    synthlib_resample_free(&((tZ1Plugin *)inst)->resamplerR);
    free(inst);
}

// notes §5: the plug-in's own state, after the parameters
#define STATE_MAGIC       "TIS1"
#define STATE_LENGTH      (4 + (Z1_SINGLE_NAME_LENGTH + 1) + 1 + Z1_SINGLE_LENGTH + 1024 + 2 + 2)
#define STATE_WITH_ARP    (STATE_LENGTH + (Z1_ARP_PATTERNS * Z1_ARP_RECORD)) // notes §23: the patterns after, so an older state still reads

static size_t z1_get_state(void * inst, void * out, size_t len) {
    tZ1Plugin * t = (tZ1Plugin *)inst;
    uint8_t *   o = (uint8_t *)out;

    if ((out == NULL) || (len < STATE_WITH_ARP)) {
        return STATE_WITH_ARP;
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
    return STATE_WITH_ARP;
}

static void z1_set_state(void * inst, const void * data, size_t len) {
    tZ1Plugin *     t = (tZ1Plugin *)inst;
    const uint8_t * d = (const uint8_t *)data;

    if ((data == NULL) || (len < STATE_LENGTH) || (memcmp(d, STATE_MAGIC, 4) != 0)) {
        return;
    }
    atomic_store(&t->startPreset, false);   // a project's sound, not A001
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
        memcpy(t->arpPatterns, gZ1ArpFactory, sizeof(t->arpPatterns));
    }
    arp_refresh(t, true);
}

static bool tails(const tZ1Plugin * t) {
    return t->values[kZ1ParamTails] >= 0.5;
}

// notes §18: the sounding voices and their effects carry on with the sound they had, every note let go
static void tail_take(tZ1Plugin * t) {
    if (!t->haveLast) {
        return;
    }
    tZ1Voices * old = t->voices;   // notes §18: handed over, not copied - the voices are too big to copy in one audio block

    t->voices        = t->tailVoices;
    t->tailVoices    = old;
    z1_voices_all_off(t->voices);
    z1_voices_carry(t->voices, old);
    t->tailEffects   = t->effects;
    t->tailSound     = t->lastSound;
    t->tailFx        = t->lastFx;
    t->tailGain      = t->lastGain;
    t->tailFxState   = t->fx;   // notes §18: moved, not copied - the new sound starts with empty effects
    t->tailFxSound   = t->lastFxSound;
    t->tailFxSources = t->lastFxSources;
    z1_fx_reset(&t->fx);
    z1_voices_release_all(t->tailVoices, &t->tailSound);
    t->tailOn        = true;
    t->tailQuiet     = 0u;
}

static void fx_modulate(tZ1FxSound * fx, const tZ1Voices * v, const tZ1Sound * sound, const tZ1FxSources * src);
static tZ1FxSources fx_sources(const tZ1Plugin * t);

// notes §18: the tail into the engine-rate output, until it has been quiet long enough to be let go
static void tail_render(tZ1Plugin * t, uint32_t need) {
    float      peak = 0.0f;

    memset(t->tailEngine, 0, (size_t)need * sizeof(float));
    z1_voices_render(t->tailVoices, &t->tailSound, t->tailEngine, need, t->tailGain);

    tZ1FxSound fx   = t->tailFxSound; // notes §18: the old sound's effects, moved by the old sound's modulators

    fx_modulate(&fx, t->tailVoices, &t->tailSound, &t->tailFxSources);
    z1_fx_process(&t->tailFxState, &fx, t->tailEngine, t->tailL, t->tailR, need);
    z1_effects_clamp(&t->tailEffects, t->tailL, t->tailR, need);

    for (uint32_t k = 0; k < need; k++) {
        t->engineL[k] += t->tailL[k];
        t->engineR[k] += t->tailR[k];
        peak           = fmaxf(peak, fmaxf(fabsf(t->tailL[k]), fabsf(t->tailR[k])));
    }

    t->tailQuiet = (peak < TAIL_FLOOR) ? (t->tailQuiet + need) : 0u;
    t->tailOn    = (t->tailQuiet < (uint32_t)(TAIL_HOLD_SECONDS * Z1_ENGINE_HZ));
}

// notes §12: voices at their own rate, converted to the host's
// notes §21: nothing sounding, no tail, and the output silent long enough for any echo to have died
static bool asleep(const tZ1Plugin * t) {
    for (size_t i = 0; i < (sizeof(t->voices->voice) / sizeof(t->voices->voice[0])); i++) {
        if (t->voices->voice[i].active) {
            return false;
        }
    }

    return !t->tailOn && (t->outQuiet >= (uint32_t)(SLEEP_SECONDS * t->hostRate));
}

// notes §21
static void count_quiet(tZ1Plugin * t, const float * l, const float * r, uint32_t frames) {
    float peak = 0.0f;

    for (uint32_t i = 0; i < frames; i++) {
        peak = fmaxf(peak, fmaxf(fabsf(l[i]), (r != NULL) ? fabsf(r[i]) : 0.0f));
    }

    t->outQuiet = (peak < TAIL_FLOOR) ? (t->outQuiet + frames) : 0u;
}

static tZ1FxSound fx_sound(const tZ1Plugin * t, const tZ1Sound * sound);

static void render_host(tZ1Plugin * t, const tZ1Sound * sound, float * outL, float * outR, uint32_t frames, double gain) {
    tZ1EffectsSound effects = z1_effects_sound(t->values, t->tempo);

    if (atomic_exchange(&t->tailWanted, false)) {
        tail_take(t);
    }
    t->lastSound = *sound;   // notes §18: what a tail taken at the next change keeps
    t->lastFx    = effects;
    t->lastGain  = gain;
    t->haveLast  = true;

    if (atomic_exchange(&t->clearEffects, false)) {
        z1_effects_reset(&t->effects);  // notes §15
        z1_voices_all_off(t->voices);   // the old sound's notes stop too, rather than playing on in the new one
    }

    while (frames > 0) {
        uint32_t   chunk = (frames < HOST_CHUNK) ? frames : HOST_CHUNK;

        if (asleep(t)) {                                          // notes §21
            memset(outL, 0, chunk * sizeof(float));
            synthlib_tap_write(&t->tapVoices, outL, NULL, chunk); // notes §21: the scope empties rather than holding its last trace
            synthlib_tap_write(&t->tapOutput, outL, NULL, chunk);

            if (outR != NULL) {
                memset(outR, 0, chunk * sizeof(float));
            }
            outL   += chunk;
            outR    = (outR != NULL) ? (outR + chunk) : NULL;
            frames -= chunk;
            continue;
        }
        uint32_t   need  = synthlib_resample_needed(&t->resampler, chunk);

        memset(t->engine, 0, (size_t)need * sizeof(float));
        z1_voices_render(t->voices, sound, t->engine, need, gain);
        synthlib_tap_write(&t->tapVoices, t->engine, NULL, need); // notes §20

        tZ1FxSound fx    = fx_sound(t, sound);                    // fx notes §4: the program's own effects, always

        t->lastFxSound   = fx;                                    // notes §18: what a tail taken at the next change plays through
        t->lastFxSources = fx_sources(t);

        z1_fx_process(&t->fx, &fx, t->engine, t->engineL, t->engineR, need);

        float      chord = voices_headroom(t);                   // notes §22: after the effects, which run on the voices' sum

        for (uint32_t i = 0; i < need; i++) {
            t->engineL[i] *= chord;
            t->engineR[i] *= chord;
        }

        z1_effects_clamp(&t->effects, t->engineL, t->engineR, need);

        if (t->tailOn) {
            tail_render(t, need);
        }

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
        float headroom = synthlib_headroom_gain(synthlib_headroom_step(t->values[kZ1ParamHeadroom]));         // the GLOBAL page's Headroom: 0 dB is the instrument's level

        for (uint32_t i = 0; i < chunk; i++) {
            outL[i] = headroom * fminf(HOST_CEILING, fmaxf(-HOST_CEILING, outL[i]));

            if (outR != NULL) {
                outR[i] = headroom * fminf(HOST_CEILING, fmaxf(-HOST_CEILING, outR[i]));
            }
        }

        synthlib_tap_write(&t->tapOutput, outL, outR, chunk);
        count_quiet(t, outL, outR, chunk);
        outL   += chunk;
        outR    = (outR != NULL) ? (outR + chunk) : NULL;
        frames -= chunk;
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
}

static void z1_set_active(void * inst, bool active) {
    (void)active;
    ((tZ1Plugin *)inst)->eventCount = 0;
    z1_voices_all_off(((tZ1Plugin *)inst)->voices);
}

static void z1_set_param(void * inst, uint32_t id, double normalized);

// combOsc notes §9: the Comb's controls for OSC n
#define COMB_SOUND(v, n)    {                                                                         \
       .inputForm        = (int)lround((v)[kZ1POsc ## n ## CombFilterOSCInputWaveForm] * 2.0),        \
       .noiseLevel       = (v)[kZ1POsc ## n ## CombFilterOSCNoiseLevel] * 99.0,                       \
       .inputLevel       = (v)[kZ1POsc ## n ## CombFilterOSCInputWaveLevel] * 99.0,                   \
       .inputGain        = (v)[kZ1POsc ## n ## CombFilterOSCInputGain] * 99.0,                        \
       .feedback         = (v)[kZ1POsc ## n ## CombFilterOSCCombFilterFeedback] * 99.0,               \
       .loopLpf          = (v)[kZ1POsc ## n ## CombFilterOSCLoopLPFFrequency] * 99.0,                 \
       .feedbackEg       = (int)lround((v)[kZ1POsc ## n ## CombFilterOSCFeedbackModEG] * 5.0),        \
       .feedbackEgAmount = ((v)[kZ1POsc ## n ## CombFilterOSCFeedbackModEGIntensity] * 198.0) - 99.0, \
       .feedbackSource   = (int)lround((v)[kZ1POsc ## n ## CombFilterOSCFeedbackModSource] * 111.0),  \
       .feedbackAmount   = ((v)[kZ1POsc ## n ## CombFilterOSCFeedbackModIntensity] * 198.0) - 99.0,   \
}

static double plain(const tZ1Plugin * t, int id) {   // a parameter in its panel units
    return gZ1Params[id].plainMin + (t->values[id] * (gZ1Params[id].plainMax - gZ1Params[id].plainMin));
}

static int chosen(const tZ1Plugin * t, int id) {
    return (int)lround(plain(t, id));
}

// fx notes: the program's effects, from its own parameters
static tZ1FxSources fx_sources(const tZ1Plugin * t) {
    return (tZ1FxSources){
        .wahSource        = chosen(t, kZ1PWahSweepSource),
        .panSource        = chosen(t, kZ1POutputPanpotModSource),
        .chorusLfo        = (uint32_t)chosen(t, kZ1PChorusFlangerLFOSelect),
        .panIntensity     = plain(t, kZ1POutputPanpotModIntensity) / 99.0,
        .balanceSource    = {
            chosen(t, kZ1PDistortionEffectBalanceModSource),    chosen(t, kZ1PWahEffectBalanceModSource),
            chosen(t, kZ1PChorusFlangerEffectBalanceModSource), chosen(t, kZ1PDelayEffectBalanceModSource),
            chosen(t, kZ1PReverbEffectBalanceModSource)
        },
        .balanceIntensity = {
            plain(t, kZ1PDistortionEffectBalanceModIntensity),    plain(t, kZ1PWahEffectBalanceModIntensity),
            plain(t, kZ1PChorusFlangerEffectBalanceModIntensity), plain(t, kZ1PDelayEffectBalanceModIntensity),
            plain(t, kZ1PReverbEffectBalanceModIntensity)
        },
        .balance          = {
            plain(t, kZ1PDistortionEffectBalance), plain(t, kZ1PWahEffectBalance), plain(t, kZ1PChorusFlangerEffectBalance),
            plain(t, kZ1PDelayEffectBalance),      plain(t, kZ1PReverbEffectBalance)
        },
        .depthSource      = chosen(t, kZ1PChorusFlangerDepthModSource),
        .depthIntensity   = plain(t, kZ1PChorusFlangerDepthModIntensity),
        .depth            = plain(t, kZ1PChorusFlangerDepth),
    };
}

// notes §24a: a 0..99 setting as the instrument's fraction, 50 exactly a half, signed
static double fx_fraction(double v) {
    double a = fmin(99.0, fabs(v));
    double f = (fabs(a - 50.0) < 1e-9) ? 0.5 : (a / 99.0);

    return (v < 0.0) ? -f : f;
}

// notes §24a: setting + fraction(Intensity) x source, in the setting's own range
static double fx_moved(double setting, double intensity, int source, double top, const tZ1Voices * v, const tZ1Sound * sound) {
    if ((source == 0) || (intensity == 0.0)) {
        return setting;
    }
    return fmin(top, fmax(0.0, setting + (fx_fraction(intensity) * top * z1_voices_mod_source(v, sound, source))));
}

// the parts of the effect settings that move with a voice engine's modulators
static void fx_modulate(tZ1FxSound * fx, const tZ1Voices * v, const tZ1Sound * sound, const tZ1FxSources * src) {
    fx->panMod      = src->panIntensity * z1_voices_mod_source(v, sound, src->panSource);
    fx->wahSweep    = z1_voices_mod_source(v, sound, src->wahSource);
    fx->chorusLfo   = z1_voices_mod_lfo(v, src->chorusLfo);

    double * balance[kFxBalances] = {&fx->distBalance, &fx->wahBalance, &fx->chorusBalance, &fx->delayBalance, &fx->reverbBalance};

    for (int b = 0; b < kFxBalances; b++) {
        *balance[b] = fx_moved(src->balance[b], src->balanceIntensity[b], src->balanceSource[b], 100.0, v, sound);
    }

    fx->chorusDepth = 99.0 * fx_moved(fx_fraction(src->depth), src->depthIntensity, src->depthSource, 1.0, v, sound);
}

static tZ1FxSound fx_sound(const tZ1Plugin * t, const tZ1Sound * sound) {
    tZ1FxSources src = fx_sources(t);
    tZ1FxSound   fx  = (tZ1FxSound){
        .eqHighFreq     = plain(t, kZ1P2BandPEQHighFreq),
        .eqHighQ        = plain(t, kZ1P2BandPEQHighQ),
        .eqHighGain     = plain(t, kZ1P2BandPEQHighGain),
        .eqLowFreq      = plain(t, kZ1P2BandPEQLowFreq),
        .eqLowQ         = plain(t, kZ1P2BandPEQLowQ),
        .eqLowGain      = plain(t, kZ1P2BandPEQLowGain),
        .pan            = plain(t, kZ1POutputPanpot),
        .wahLow         = plain(t, kZ1PWahLowFrequency),
        .wahHigh        = plain(t, kZ1PWahHighFrequency),
        .wahResonance   = plain(t, kZ1PWahResonance),
        .wahLevel       = plain(t, kZ1PWahLevel),
        .wahBalance     = plain(t, kZ1PWahEffectBalance),
        .wahDown        = chosen(t, kZ1PWahSweepDirection) != 0,
        .delayOn        = chosen(t, kZ1PDelayReverbSelect) == 0,
        .delayTime      = plain(t, kZ1PDelayTime),
        .delayFeedback  = plain(t, kZ1PDelayFeedback),
        .delayDamp      = plain(t, kZ1PDelayHighDump),
        .delayBalance   = plain(t, kZ1PDelayEffectBalance),
        .chorusTime     = plain(t, kZ1PChorusFlangerDelayTime),
        .chorusDepth    = plain(t, kZ1PChorusFlangerDepth),
        .chorusFeedback = plain(t, kZ1PChorusFlangerFeedback),
        .chorusBalance  = plain(t, kZ1PChorusFlangerEffectBalance),
        .distGain       = plain(t, kZ1PDistortionGain),
        .distTone       = plain(t, kZ1PDistortionTone),
        .distLevel      = plain(t, kZ1PDistortionLevel),
        .distBalance    = plain(t, kZ1PDistortionEffectBalance),
        .reverbPreDelay = plain(t, kZ1PReverbPreDelay),
        .reverbTime     = plain(t, kZ1PReverbTime),
        .reverbDamp     = plain(t, kZ1PReverbHighDump),
        .reverbBalance  = plain(t, kZ1PReverbEffectBalance),
        .level          = t->values[kZ1ParamVolume] * 127.0,   // fx notes §11
        .voiceGain      = z1_volume_gain(t->values[kZ1ParamVolume]),
    };

    fx_modulate(&fx, t->voices, sound, &src);
    return fx;
}

// modulators notes: EG n and LFO n; voices notes §22: OSC n's pitch modulation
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
}
#define LFO_SOUND(t, n)    {                                                                                                                \
       .wave       = (uint32_t)chosen(t, kZ1PLFO ## n ## WaveForm), .keySync = chosen(t, kZ1PLFO ## n ## KeySyncSW) != 0,                   \
       .mode       = (uint32_t)chosen(t, kZ1PLFO ## n ## Mode), .frequency = (uint32_t)chosen(t, kZ1PLFO ## n ## Frequency),                \
       .offset     = plain(t, kZ1PLFO ## n ## Offset) / 99.0, .delay = (uint32_t)chosen(t, kZ1PLFO ## n ## Delay),                          \
       .fade       = chosen(t, kZ1PLFO ## n ## FadeIn),                                                                                     \
       .ampSource  = chosen(t, kZ1PLFO ## n ## AmplitudeModSource), .ampIntensity = plain(t, kZ1PLFO ## n ## AmplitudeModIntensity),        \
       .keyTrack   = (int32_t)lround(plain(t, kZ1PLFO ## n ## FrequencyKBDTRK)), .freqCc1 = plain(t, kZ1PLFO ## n ## FrequencyCCn1Control), \
       .freqSource = chosen(t, kZ1PLFO ## n ## FrequencyModSource), .freqIntensity = plain(t, kZ1PLFO ## n ## FrequencyModIntensity),       \
}
#define PITCH_MOD(t, n)    {                                                                                                       \
       .lfo    = (uint32_t)chosen(t, kZ1POSC ## n ## PitchModLFO), .lfoIntensity = plain(t, kZ1POSC ## n ## PitchModLFOIntensity), \
       .lfoCc1 = plain(t, kZ1POSC ## n ## PitchModLFOIntCCn1Control), .lfoAt = plain(t, kZ1POSC ## n ## PitchModLFOIntATControl),  \
       .source = (uint32_t)chosen(t, kZ1POSC ## n ## PitchModSrource), .intensity = plain(t, kZ1POSC ## n ## PitchModIntensity),   \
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
}

// modOsc notes §4: MOD's controls (OSC 2 only); its EG selector becomes a mod source number
static tZ1ModOscSound mod_sound(const tZ1Plugin * t) {
    tZ1ModOscSound s = {
        .type          = chosen(t, kZ1POsc2ModOSCModulationType),
        .input         = chosen(t, kZ1POsc2ModOSCInputSelect),
        .ringCarrier   = chosen(t, kZ1POsc2ModOSCRingCarrierSelect),
        .crossCarrier  = chosen(t, kZ1POsc2ModOSCCrossCarrierSelect),
        .depth         = plain(t,  kZ1POsc2ModOSCCrossModulationDepth),
        .depthEg       = chosen(t, kZ1POsc2ModOSCCrossModDepthModEG) + 1,
        .depthEgAmount = plain(t,  kZ1POsc2ModOSCCrossModDepthModEGIntensity),
        .depthSource   = chosen(t, kZ1POsc2ModOSCCrossModDepthModSource),
        .depthAmount   = plain(t,  kZ1POsc2ModOSCCrossModDepthModIntensity),
        .slaveWave     = chosen(t, kZ1POsc2ModOSCSyncSlaveWaveSelect),
        .syncShape     = plain(t,  kZ1POsc2ModOSCSyncModulatorShape),
    };

    return s;
}

static int osc_set(const tZ1Plugin * t) {
    return (int)lround(t->values[kZ1POSCSet] * gZ1Params[kZ1POSCSet].stepCount);
}

// reedOsc notes §3: the Reed's controls
static tZ1ReedOscSound reed_sound(const tZ1Plugin * t) {
    return (tZ1ReedOscSound){
        .instrumentType      = (int)lround(plain(t, kZ1POsc1ReedOSCInstrumentType)),
        .pressureEg          = chosen(t, kZ1POsc1ReedOSCPressureEG),
        .pressureEgAmount    = plain(t, kZ1POsc1ReedOSCPressureEGIntensity),
        .pressureEgModSource = chosen(t, kZ1POsc1ReedOSCPressureEGIntModSource),
        .pressureEgModAmount = plain(t, kZ1POsc1ReedOSCPressureEGIntModIntensity),
        .pressureLfo         = (int)lround(plain(t, kZ1POsc1ReedOSCPressureLFO)),
        .pressureLfoAmount   = plain(t, kZ1POsc1ReedOSCPressureLFOIntensity),
        .pressureSource      = chosen(t, kZ1POsc1ReedOSCPressureModSource),
        .pressureAmount      = plain(t, kZ1POsc1ReedOSCPressureModIntensity),
        .reedSource          = chosen(t, kZ1POsc1ReedOSCReedModSource),
        .reedAmount          = plain(t, kZ1POsc1ReedOSCReedModIntensity),
        .noiseLevel          = plain(t, kZ1POsc1ReedOSCNoiseLevel),
    };
}

// brassOsc notes §4: the Brass's controls
static tZ1BrassOscSound brass_sound(const tZ1Plugin * t) {
    return (tZ1BrassOscSound){
        .instrumentType      = (int)lround(plain(t, kZ1POsc1BrassOSCInstrumentType)),
        .pressureEg          = chosen(t, kZ1POsc1BrassOSCPressureEG),
        .pressureEgAmount    = plain(t, kZ1POsc1BrassOSCPressureEGIntensity),
        .pressureEgModSource = chosen(t, kZ1POsc1BrassOSCPressureEGIntModSource),
        .pressureEgModAmount = plain(t, kZ1POsc1BrassOSCPressureEGIntModIntensity),
        .pressureLfo         = (int)lround(plain(t, kZ1POsc1BrassOSCPressureLFO)),
        .pressureLfoAmount   = plain(t, kZ1POsc1BrassOSCPressureLFOIntensity),
        .pressureSource      = chosen(t, kZ1POsc1BrassOSCPressureModSource),
        .pressureAmount      = plain(t, kZ1POsc1BrassOSCPressureModIntensity),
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
        .attackLevel     = plain(t, kZ1POsc1PluckOSCAttackLevel), .attackLevelVelocity = plain(t, kZ1POsc1PluckOSCAttackLevelVelocityControl),
        .noiseLevel      = plain(t, kZ1POsc1PluckOSCAttackNoiseLevel), .noiseLevelVelocity = plain(t, kZ1POsc1PluckOSCAttackNoiseLevelVelControl),
        .noiseFilterType = chosen(t, kZ1POsc1PluckOSCAttackNoiseFilterType),
        .noiseFc         = plain(t, kZ1POsc1PluckOSCAttackNoiseFilterFc), .noiseFcVelocity = plain(t, kZ1POsc1PluckOSCAttackNoiseFilterFcVelCtl),
        .noiseResonance  = plain(t, kZ1POsc1PluckOSCAttackNoiseFilterResonance),
        .curveUp         = plain(t, kZ1POsc1PluckOSCAttackCurveUp), .curveUpVelocity = plain(t, kZ1POsc1PluckOSCAttackCurveUpVelocityCtl),
        .curveDown       = plain(t, kZ1POsc1PluckOSCAttackCurveDown), .curveDownVelocity = plain(t, kZ1POsc1PluckOSCAttackCurveDownVelocityCtl),
        .edge            = plain(t, kZ1POsc1PluckOSCAttackEdge),
        .position        = plain(t, kZ1POsc1PluckOSCStringPosition), .positionVelocity = plain(t, kZ1POsc1PluckOSCStringPositionVelocityCtl),
        .positionSource  = chosen(t, kZ1POsc1PluckOSCStringPositionModSource),
        .positionAmount  = plain(t, kZ1POsc1PluckOSCStringPositionModIntensity),
        .loss            = plain(t, kZ1POsc1PluckOSCStringLoss), .lossTrack = plain(t, kZ1POsc1PluckOSCStringLossKeyboardTrack),
        .lossSource      = chosen(t, kZ1POsc1PluckOSCStringLossModSource),
        .lossAmount      = plain(t, kZ1POsc1PluckOSCStringLossModIntensity),
        .inharmonicity   = plain(t, kZ1POsc1PluckOSCInharmonicityAmount), .inharmonicityTrack = plain(t, kZ1POsc1PluckOSCInharmonicityKeyboardTrack),
        .decay           = plain(t, kZ1POsc1PluckOSCDecay), .decayTrack = plain(t, kZ1POsc1PluckOSCDecayKeyboardTrack),
        .release         = plain(t, kZ1POsc1PluckOSCRelease), .releaseTrack = plain(t, kZ1POsc1PluckOSCReleaseKeyboardTrack),
    };
}

// notes §29 (voices): OSC n's wave shaper
#define SHAPER_SOUND(t, n)                 {                                       \
       .inputGain      = plain(t, kZ1POSC ## n ## WaveShapeInputGain),             \
       .offset         = plain(t, kZ1POSC ## n ## WaveShapeInputOffset),           \
       .feedback       = plain(t, kZ1POSC ## n ## WaveShapeFeedbackLevel),         \
       .crossLoop      = plain(t, kZ1POSC ## n ## WaveShapeCrossLoopLevel),        \
       .shape          = plain(t, kZ1POSC ## n ## WaveShape),                      \
       .outputGain     = plain(t, kZ1POSC ## n ## WaveShapeOutputGain),            \
       .thruGain       = plain(t, kZ1POSC ## n ## WaveShapeThruGain),              \
       .gainIntensity  = plain(t, kZ1POSC ## n ## WaveShapeInputGainModIntensity), \
       .shapeIntensity = plain(t, kZ1POSC ## n ## WaveShapeModIntensity),          \
       .gainSource     = chosen(t, kZ1POSC ## n ## WaveShapeInputGainModSource),   \
       .shapeSource    = chosen(t, kZ1POSC ## n ## WaveShapeModSource),            \
       .table          = chosen(t, kZ1POSC ## n ## WaveShapeTableSelect),          \
}

#define MIX_LEVEL(t, level_, name, out)    {                                           \
       .level     = (level_),                                                          \
       .intensity = plain(t, kZ1P ## name ## MixerOutput ## out ## LevelModIntensity), \
       .source    = chosen(t, kZ1P ## name ## MixerOutput ## out ## LevelModSource),   \
}

static tZ1Sound make_sound(const tZ1Plugin * t) {
    bool     brass = z1_osc_set_model(osc_set(t), 1) == kZ1ModelBrass;
    bool     reed  = z1_osc_set_model(osc_set(t), 1) == kZ1ModelReed;
    tZ1Sound sound = (tZ1Sound){
        .std               = {
            .pulse     = t->values[kZ1ParamStdWave] >= 0.5,
            .edge      = t->values[kZ1ParamStdEdge] * 99.0,
            .waveLevel = t->values[kZ1ParamStdWaveLevel] * 99.0,
            .rampLevel = t->values[kZ1ParamStdRampLevel] * 99.0,
            .sineLevel = plain(t,                                        kZ1ParamStdSineLevel),
            .waveForm  = (t->values[kZ1ParamStdWaveForm] * 198.0) - 99.0,
        },
        .std2              = {  // voices notes §33
            .pulse     = chosen(t, kZ1POsc2StdOSCWaveSelect) != 0,
            .edge      = plain(t,  kZ1POsc2StdOSCWaveEdge),
            .waveLevel = plain(t,  kZ1POsc2StdOSCWaveLevel),
            .rampLevel = plain(t,  kZ1POsc2StdOSCRampWaveLevel),
            .sineLevel = plain(t,  kZ1ParamStd2SineLevel),
            .waveForm  = plain(t,  kZ1POsc2StdOSCWaveForm),
        },
        .std2On            = z1_osc_set_model(osc_set(t), 2) == kZ1ModelStd,
        .comb              = {COMB_SOUND(t->values, 1), COMB_SOUND(t->values, 2)},
        .mod               = mod_sound(t),
        .sub               = {
            .source   = chosen(t, kZ1PSubOSCPitchSource),
            .semitone = plain(t,  kZ1PSubOSCRelativeSemiTone),
            .fine     = plain(t,  kZ1PSubOSCRelativeFineTune),
            .wave     = chosen(t, kZ1PSubOSCWaveForm),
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
        },
        .filter2Mod        = {
            .eg             = (uint32_t)chosen(t, kZ1PFilter2CutoffFrequencyModEG),                .egIntensity     = plain(t,            kZ1PFilter2CutoffFrequencyModEGInt),
            .lfo            = (uint32_t)chosen(t, kZ1PFilter2CutoffFrequencyModLFO),               .lfoIntensity    = plain(t,            kZ1PFilter2CutoffFrequencyModLFOInt),
            .source         = (uint32_t)chosen(t, kZ1PFilter2CutoffFrequencyModSource),            .intensity       = plain(t,            kZ1PFilter2CutoffFrequencyModIntensity),
            .lowKey         = (uint32_t)chosen(t, kZ1PFilter2CutoffFrequencyKBDTRKLowKey),         .highKey         = (uint32_t)chosen(t, kZ1PFilter2CutoffFrequencyKBDTRKHighKey),
            .lowerIntensity = plain(t,            kZ1PFilter2CutoffFrequencyKBDTRKLowerIntensity), .higherIntensity = plain(t,            kZ1PFilter2CutoffFrequencyKBDTRKHigherIntensity),
            .resSource      = (uint32_t)chosen(t, kZ1PFilter2ResonanceModSource),                  .resIntensity    = plain(t,            kZ1PFilter2ResonanceModIntensity),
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
        },
        .modOn             = z1_osc_set_model(osc_set(t), 2) == kZ1ModelMod,
        .vpm               = {VPM_SOUND(t, 1), VPM_SOUND(t, 2)},
        .vpmOn             = {z1_osc_set_model(osc_set(t), 1) == kZ1ModelVpm, z1_osc_set_model(osc_set(t), 2) == kZ1ModelVpm},
        .combOn            = {z1_osc_set_model(osc_set(t), 1) == kZ1ModelComb, z1_osc_set_model(osc_set(t), 2) == kZ1ModelComb},
        .reed              = reed_sound(t),
        .reedOn            = z1_osc_set_model(osc_set(t), 1) == kZ1ModelReed,
        .brass             = brass_sound(t),
        .brassOn           = z1_osc_set_model(osc_set(t), 1) == kZ1ModelBrass,
        .pluck             = pluck_sound(t),
        .pluckOn           = z1_osc_set_model(osc_set(t), 1) == kZ1ModelPluck,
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
        .oscsFree          = t->values[kZ1ParamOscTrigger] > 0.5,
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
        .thresholdBelow    = chosen(t, kZ1PAboveBelow) != 0,
        .hold              = chosen(t, kZ1PHold) != 0,
        .randomPitch       = plain(t, kZ1PRandomPitchIntensity),
        .smoothSource      = (uint32_t)chosen(t, brass ? kZ1POsc1BrassOSCSmoothBendingController : kZ1POsc1ReedOSCSmoothBendingController),   // voices notes §43
        .smoothIntensity   = (brass || reed) ? plain(t, brass ? kZ1POsc1BrassOSCSmoothBendingIntensity : kZ1POsc1ReedOSCSmoothBendingIntensity) : 0.0,
        .smoothDirection   = (uint32_t)chosen(t, brass ? kZ1POsc1BrassOSCSmoothBendingDirection : kZ1POsc1ReedOSCSmoothBendingDirection),
        .ampVelocity       = t->values[kZ1ParamAmpVelocity] * 127.0,
        .filterType        = (uint32_t)lround(t->values[kZ1ParamFilterType] * 4.0),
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

    z1_controls_sound(t->values, &sound);
    return sound;
}

static void play(tZ1Plugin * t, const tZ1Sound * sound, const tZ1Event * e) {
    if (e->on) {
        z1_voices_note_on(t->voices, sound, e->note, e->velocity);
    } else {
        z1_voices_note_off(t->voices, sound, e->note);
    }
}

// notes §2: a full queue plays the note at once rather than lose it
static void queue(tZ1Plugin * t, tZ1Event e) {
    if (t->eventCount < MAX_EVENTS) {
        t->events[t->eventCount++] = e;
    } else {
        tZ1Sound sound = make_sound(t);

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

static void z1_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    tZ1Plugin * t = (tZ1Plugin *)inst;

    (void)t;   // notes §14: the instrument takes its notes from the host, not from Link
    (void)channel;
    note_heard((tZ1Plugin *)inst, note, true);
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

static void z1_load_single(void * user, const uint8_t * single, const char * path, int index, int preset);

// A new instance plays A000, first audio block or first editor frame; with no presets it stays on Init
static void take_start_preset(tZ1Plugin * t) {
    if (atomic_exchange(&t->startPreset, false) && (z1_presets_single(1)[0] == 0xF0)) {
        z1_load_single(t, z1_presets_single(1), "", 0, 1);
    }
}

static void take_program_change(tZ1Plugin * t) {
    int number = atomic_load(&t->wantPreset);

    if ((number != 0) && (tails(t) || synthlib_swap_fade_silent(&t->fade))) {
        atomic_store(&t->wantPreset, 0);

        if (tails(t)) {
            tail_take(t);   // notes §18: this is the audio thread, so at once
        }
        z1_load_single(t, z1_presets_single(number), "", 0, number);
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
    {kZ1ParamArpResolution,   kZ1ArpStepBase, false,   0,   5, false},
    {kZ1ParamArpSort,         kZ1ArpSort,     false,   0,   1, false},
    {kZ1ParamArpScanBottom,   kZ1ArpBottom,   false,   0, 127, false},
    {kZ1ParamArpScanTop,      kZ1ArpTop,      false,   0, 127, false},
    {kZ1ParamArpVelocity,     kZ1ArpVelocity, false,   1, 129, false},
    {kZ1ParamArpVelInt,       kZ1ArpVelInt,   false, -99,  99, true },
    {kZ1ParamArpGate,         kZ1ArpGate,     false,   0, 101, false},
    {kZ1ParamArpGateInt,      kZ1ArpGateInt,  false, -99,  99, true },
    {kZ1ParamArpType,         kZ1ArpType,     false,   0,   3, false},
    {kZ1ParamArpOctMotion,    kZ1ArpOctAlt,   false,   0,   2, false},
    {kZ1ParamArpStepOffset,                0, true,  -49,  49, true },
    {kZ1ParamArpStepTone,                  1, true,    0,  13, false},
    {kZ1ParamArpStepVelocity,              2, true,    1, 127, false},
    {kZ1ParamArpStepGate,                  3, true,    0, 100, false},
};

static int arp_pattern(const tZ1Plugin * t) {
    return (int)lround(t->values[kZ1ParamArpPattern] * (Z1_ARP_PATTERNS - 1));
}

static uint8_t * arp_byte(tZ1Plugin * t, const tArpEdit * e) {
    uint8_t * record = t->arpPatterns[arp_pattern(t)];
    int       step   = (int)lround(t->values[kZ1ParamArpStep] * (Z1_ARP_STEPS - 1));

    return e->step ? (record + kZ1ArpSteps + (4 * step) + e->at) : (record + e->at);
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

static void arp_store(tZ1Plugin * t, const tArpEdit * e, double normalized) {
    int value = e->low + (int)lround(normalized * (e->high - e->low));

    *arp_byte(t, e) = (uint8_t)value;
}

// notes §23: an arp controller's position, 0..127 - OFF, the bender, aftertouch, or CC#0-95 where the plug-in has it
static double arp_controller(const tZ1Plugin * t, uint32_t id) {
    int choice = (int)lround(t->values[id] * (Z1_ARP_CONTROLLERS - 1));
    int cc     = choice - 3;

    if (choice == 1) {
        return fabs((t->values[kZ1ParamPitchBend] * 2.0) - 1.0) * 127.0;
    }

    if (choice == 2) {
        return t->values[kZ1ParamAftertouch] * 127.0;
    }

    if (cc == 1) {
        return t->values[kZ1ParamModWheel] * 127.0;
    }

    if (cc == 64) {
        return t->values[kZ1ParamSustainPedal] * 127.0;
    }

    for (int c = 0; (cc >= 0) && (c < Z1_HOST_CCS); c++) {
        if (gZ1HostCcs[c] == cc) {
            return t->values[kZ1ParamFirstHostCc + c] * 127.0;
        }
    }

    return 0.0;
}

static tZ1ArpSettings arp_settings(tZ1Plugin * t) {
    int pattern = arp_pattern(t);

    return (tZ1ArpSettings){
        .on              = (t->values[kZ1ParamArpOn] >= 0.5) && ((t->values[kZ1ParamPolyMode] > 0.5) || (voice_limit(t) == 1)),   // notes §23: mono only
        .pattern         = pattern,
        .record          = t->arpPatterns[pattern],
        .octaves         = 1 + (int)lround(t->values[kZ1ParamArpOctave] * 3.0),
        .latch           = t->values[kZ1ParamArpLatch] >= 0.5,
        .keySync         = t->values[kZ1ParamArpKeySync] >= 0.5,
        .velocityControl = arp_controller(t, kZ1ParamArpVelCtrl),
        .gateControl     = arp_controller(t, kZ1ParamArpGateCtrl),
    };
}

static void arp_emit(void * user, double tick, int note, int velocity) {
    tZ1Plugin * t      = (tZ1Plugin *)user;
    double      at     = floor((tick - t->arpBlockTick) * t->arpSamplesPerTick);
    uint32_t    offset = (at <= 0.0) ? 0u : ((at >= t->arpFrames) ? (t->arpFrames - 1u) : (uint32_t)at);

    if (t->arpEventCount < MAX_EVENTS) {
        t->arpEvents[t->arpEventCount++] = (tZ1Event){
            offset, (uint8_t)note, velocity > 0, (float)velocity / 127.0f
        };
    }
}

static void arp_pass(tZ1Plugin * t, tZ1Event e) {
    if (t->arpEventCount < MAX_EVENTS) {
        t->arpEvents[t->arpEventCount++] = e;
    }
}

// notes §23: the block's notes through the arpeggiator - the keys it takes become its notes, the rest pass
static void arp_block(tZ1Plugin * t, uint32_t frames, const tSynthLibTransport * transport) {
    tZ1ArpSettings s             = arp_settings(t);
    double         ticksPerFrame = (t->tempo / 60.0) * Z1_ARP_TICKS_PER_QUARTER / t->hostRate;

    if ((transport != NULL) && transport->playing && transport->musicTimeValid) {
        double host = transport->projectTimeMusic * Z1_ARP_TICKS_PER_QUARTER;

        if (fabs(host - t->arpTick) > 0.5) {
            z1_arp_shift(&t->arp, host - t->arpTick);
            t->arpTick = host;
        }
    }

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
        t->arpWasOn = false;
    } else if (!t->arpWasOn) {
        z1_arp_reset(&t->arp);   // notes §23: keys already down are not taken
        t->arpWasOn = true;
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

            t->arpTaken[e.note] = true;
            z1_arp_key(&t->arp, &s, e.note, (velocity < 1) ? 1 : velocity, true, tick, arp_emit, t);
        } else if (!e.on && t->arpTaken[e.note]) {
            t->arpTaken[e.note] = false;
            z1_arp_key(&t->arp, &s, e.note, 0, false, tick, arp_emit, t);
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

static void z1_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                       uint32_t frames, const tSynthLibTransport * transport) {
    tZ1Plugin * t      = (tZ1Plugin *)inst;

    take_start_preset(t);
    take_program_change(t);
    double      gain   = z1_volume_gain(t->values[kZ1ParamVolume]);
    double      master = t->values[kZ1ParamMaster];
    tZ1Sound    sound  = make_sound(t);

    (void)in;
    (void)numIn;

    if ((transport != NULL) && transport->tempoValid && (transport->tempo > 0.0)) {
        t->tempo = transport->tempo;    // notes §13: otherwise the last the host gave
    }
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

static void z1_set_param(void * inst, uint32_t id, double normalized) {
    tZ1Plugin * t = (tZ1Plugin *)inst;

    if (id >= kZ1ParamCount) {
        return;
    }
    t->values[id] = normalized;

    if (id == kZ1ParamProgram) {
        int bank   = (int)lround(t->values[kZ1ParamBank] * 127.0) % z1_presets_banks();
        int number = (bank * Z1_BANK_SIZE) + (int)lround(normalized * 127.0) + 1;

        // already on it, nothing happens, edits and all
        if ((number != t->preset) && (z1_presets_single(number)[0] == 0xF0)) {
            atomic_store(&t->wantPreset, number);

            if (!tails(t)) {   // notes §18: with Tails, no fade - the old sound plays out beside the new
                synthlib_swap_fade_start(&t->fade);
            }
        }
    } else if (id == kZ1ParamAntiAlias) {
        z1_voices_set_clean(t->voices, normalized >= 0.5);   // voices notes §17
    } else if (id == kZ1ParamArithmetic) {
        z1_voices_set_fixed(t->voices, normalized >= 0.5);   // filter notes §8
    } else if (id == kZ1ParamVoiceLimit) {
        z1_voices_set_limit(t->voices, voice_limit(t));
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
    static const char *const filters[] = {"THRU", "LPF", "HPF", "BPF", "BRF"};   // z1Filter notes §3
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

    if ((id >= kZ1ParamFirstProgram) && z1_program_text(id, value, out, len)) {
        return true;
    }

    if ((id == kZ1ParamProgram) && (inst != NULL)) {   // the stored sound a program change would load (the MPC lists these)
        int bank = (int)lround(((tZ1Plugin *)inst)->values[kZ1ParamBank] * 127.0) % z1_presets_banks();

        snprintf(out, len, "%s", z1_presets_name((bank * Z1_BANK_SIZE) + (int)step + 1));
        return true;
    }

    if ((id == kZ1ParamOscShape) || (id == kZ1ParamOsc2Shape) || (id == kZ1ParamOsc3Shape)) {
        snprintf(out, len, "%s", shapes[(step < 0) ? 0 : ((step > 2) ? 2 : step)]);
    } else if (id == kZ1ParamStdWave) {
        snprintf(out, len, "%s", (step > 0) ? "PULSE" : "SAW");
    } else if (id == kZ1ParamStdWaveForm) {
        snprintf(out, len, "%+ld", step - 99);
    } else if (id == kZ1ParamFilterType) {
        snprintf(out, len, "%s", filters[(step < 0) ? 0 : ((step > 4) ? 4 : step)]);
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
    } else if ((id == kZ1ParamHwLink) || (id == kZ1ParamPanEffects)) {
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
    } else {
        snprintf(out, len, "%ld", lround(gZ1Params[id].plainMin) + step);
    }
    return true;
}

// ---- the editor - notes §3: Pulse2Alike's panel view, with this plug-in's pages --------------------------------

// ---- Singles and presets - notes §5 ------------------------------------------------------------------------

// What a sound carries: everything but the plug-in's own settings
static bool sound_param(uint32_t id) {
    return (id != kZ1ParamVoiceLimit) && (id != kZ1ParamAntiAlias) && (id != kZ1ParamArithmetic) && (id != kZ1ParamSameNote) && (id != kZ1ParamHeadroom) && (id != kZ1ParamTails) && (id != kZ1ParamMaster) && (id != kZ1ParamEffectsBypass) && (id != kZ1ParamSustainPedal)
           && (id != kZ1ParamHwLink) && (id != kZ1ParamHwChannel) && (id != kZ1ParamHwDevice) && (id != kZ1ParamProgram) && (id != kZ1ParamBank)
           && (id != kZ1ParamPitchBend) && (id != kZ1ParamModWheel) && ((id < kZ1ParamArpOn) || (id == kZ1ParamStdSineLevel) || (id == kZ1ParamStd2SineLevel));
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
        if (sound_param(id)) {
            t->values[id] = values[id];
            synthlib_plugin_param_edited(user, id, values[id]);
        }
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
    static const uint32_t kControls[] = {kZ1ParamModWheel, kZ1ParamWheel3Up, kZ1ParamWheel3Down, kZ1ParamRibbonX, kZ1ParamRibbonZ, kZ1ParamFootPedal, kZ1ParamAftertouch};

    for (size_t k = 0; k < sizeof(kControls) / sizeof(kControls[0]); k++) {
        z1_set_param(user, kControls[k], 0.0);
        synthlib_plugin_param_edited(user, kControls[k], 0.0);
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

    if (!z1_presets_store(number, single)) {
        return false;
    }
    memcpy(t->base, z1_presets_single(number), Z1_SINGLE_LENGTH);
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
    z1_patch_from_single(z1_presets_single(t->preset), stored);
    z1_patch_name(z1_presets_single(t->preset), name);

    for (uint32_t id = 0; id < kZ1ParamCount; id++) {
        if (sound_param(id) && (fabs(stored[id] - values[id]) > 1e-6)) {
            return true;
        }
    }

    return strcmp(name, t->soundName) != 0;
}

#define LINK_MIN_SECONDS    (0.5)    // notes §14: a whole sound, at most this often
#define LINK_EXT_SECONDS    (0.2)    // the extension after the main message

#ifndef SYNTHLIB_NO_EDITOR   // an editor-less build (the MPC) leaves out the panel and the instrument link

static double now_seconds(void) {
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (ts.tv_nsec * 1e-9);
}

// notes §14: the instrument follows the sound, whole; notes and controllers come from the host
static void hardware_link(tZ1Plugin * t, void * user) {
    if (synthlib_plugin_param_value(user, kZ1ParamHwLink) < 0.5) {
        z1_hardware_release(&t->hwLock);
        t->hwSent         = false;
        t->hwExtensionDue = false;
        z1_draw_set_link_busy(false);
        return;
    }
    bool    busy   = !z1_hardware_claim(&t->hwLock);

    z1_draw_set_link_busy(busy);

    if (busy) {
        t->hwSent = false;      // all of the sound once the instrument is free
        return;
    }
    uint8_t single[Z1_SINGLE_LENGTH];
    uint8_t device = (uint8_t)lround(synthlib_plugin_param_value(user, kZ1ParamHwDevice) * 127.0);

    if (t->hwExtensionDue) {
        if ((now_seconds() - t->hwSentAt) >= LINK_EXT_SECONDS) {
            (void)z1_hardware_send_extension(t->hwLast, z1_hw_port(), device);
            t->hwExtensionDue = false;
        }
        return;
    }
    current_single(user, single);

    if ((!t->hwSent || (memcmp(single, t->hwLast, Z1_SINGLE_LENGTH) != 0)) && ((now_seconds() - t->hwSentAt) >= LINK_MIN_SECONDS)) {
        tZ1HardwareResult r = z1_hardware_send_main(single, z1_hw_port(), device);

        memcpy(t->hwLast, single, Z1_SINGLE_LENGTH);
        t->hwSentAt       = now_seconds();
        t->hwSent         = (r == eZ1HardwareSent);
        t->hwExtensionDue = t->hwSent;
        synthlib_log_line("Link: sound sent to \"%s\" (result %d)", z1_hw_port(), (int)r);
    }
    // notes §14: bend, wheel and pedal reach the instrument from the host with the notes, not from Link
}

static const tZ1PatchHost gPatchHost = {
    .load = z1_load_faded, .save   = z1_save_patch, .storePreset = z1_store_preset, .init = z1_init_patch,
    .name = z1_sound_name, .rename = z1_rename,
};

// In mono the voice limit means nothing: the dial says so
static bool limit_display(uint32_t paramId, const double * values, int32_t * step, char * text, size_t len) {
    static const uint32_t arpDials[] = {
        kZ1ParamArpVelCtrl, kZ1ParamArpGateCtrl, kZ1ParamArpScanBottom, kZ1ParamArpScanTop, kZ1ParamArpVelocity,
        kZ1ParamArpVelInt,  kZ1ParamArpGate,     kZ1ParamArpGateInt,    kZ1ParamArpStepTone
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

static void z1_panel_init(void) {
    z1_draw_init(gZ1Pages, gZ1PageCount, NULL, limit_display);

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
    if ((number < 1) || (number > z1_presets_count())) {
        return false;
    }
    (void)z1_presets_refresh();
    z1_load_faded(user, z1_presets_single(number), "", 0, number);
    return true;
}

static const tSynthLibBackdoor gBackdoor = {
    .params = gZ1Params,     .count  = kZ1ParamCount,
    .get    = bd_get,        .set    = bd_set,       .text  = bd_text,
    .name   = z1_sound_name, .rename = z1_rename,
    .preset = bd_preset,     .save   = z1_save_patch,.init  = z1_init_patch,
};

static void z1_panel_sync(void * user) {
    synthlib_backdoor_poll("z1alike", &gBackdoor, user);
    tZ1Plugin * t  = (tZ1Plugin *)user;

    z1_draw_set_user(user);

    if (atomic_exchange(&t->clipped, false)) {
        t->clipUntil = now_seconds() + CLIP_HOLD_S;
    }
    z1_draw_set_clip(now_seconds() < t->clipUntil);
    z1_draw_set_taps(&t->tapVoices, &t->tapOutput);
    hardware_link(t, user);
    z1_draw_read_tick();
    int         id = z1_hardware_identified();    // hardware notes §4

    if (id >= 0) {
        z1_set_param(user, kZ1ParamHwDevice, (double)id / 127.0);
        synthlib_plugin_param_edited(user, kZ1ParamHwDevice, (double)id / 127.0);
    }

    // another instance's store shows within a second
    if ((now_seconds() - t->presetsChecked) >= 1.0) {
        t->presetsChecked = now_seconds();
        (void)z1_presets_refresh();
    }
    z1_draw_set_patch(t->patchPath, t->patchIndex);   // this instance's, every sync
    z1_draw_set_preset(t->preset, preset_edited(t, user));

    take_start_preset((tZ1Plugin *)user);

    synthlib_panel_ui_sync(user);
}

static const tSynthLibPanel      gPanel = {
    .canvasWidth  = Z1_CANVAS_W,
    .init         = z1_panel_init,
    .sync         = z1_panel_sync,
    .frame        = synthlib_panel_ui_frame,
    .press        = synthlib_panel_ui_press,
    .dragBy       = synthlib_panel_ui_drag_by,
    .keepsPointer = synthlib_panel_ui_keeps_pointer,
    .dragTo       = synthlib_panel_ui_drag_to,
    .release      = synthlib_panel_ui_release,
    .scroll       = synthlib_panel_ui_scroll,
    .key          = synthlib_panel_ui_key,
    .pointer      = z1_draw_set_mouse,
    .menuActive   = synthlib_panel_ui_menu_active,
};

static void * z1_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height) {
    (void)desc;
    return synthlib_panel_view_create(&gPanel, inst, width, height);
}
#endif // SYNTHLIB_NO_EDITOR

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
        .process        = z1_process,
        .noteOn         = z1_note_on,
        .noteOff        = z1_note_off,
        .setParam       = z1_set_param,
        .paramPoints    = z1_param_points,
        .getParam       = z1_get_param,
        .paramText      = z1_param_text,
        .getState       = z1_get_state,
        .setState       = z1_set_state,
#ifndef SYNTHLIB_NO_EDITOR
        .createView     = z1_create_view,
#endif
    }
};

static const tSynthLibPluginSet  gSet = {
    .variants = &gDescriptor,
    .count    = 1
};

static const tSynthLibPluginSet * plugin_variants(void) {
    return &gSet;
}

SYNTHLIB_PLUGIN_REGISTER(plugin_variants, "z1alike")
