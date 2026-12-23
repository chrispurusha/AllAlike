/*
 * UltraAlike - a preset's voices: every zone a note reaches, from an E-mu bank.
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
// Notes: Docs/code-notes/uaBankVoice.md - "// notes §k" refers there.

#ifndef __UA_BANK_VOICE_H__
#define __UA_BANK_VOICE_H__

#include <stdbool.h>
#include <stdint.h>

#include "emuBank.h"
#include "samplerVoice.h"
#include "uaEosEnv.h"
#include "uaFilter.h"
#include "uaLfo.h"
#include "uaModDials.h"
#include "uaModEnv.h"

#define UA_BANK_VOICES    (64)
#define UA_BANK_HEADS     (16)   // notes §30: the newest voices whose places the panel is told

// notes §20: the cord destinations played, each a word
enum {
    UA_DEST_FINE,
    UA_DEST_PITCH,
    UA_DEST_CUTOFF,
    UA_DEST_Q,
    UA_DEST_VOLUME,
    UA_DEST_PAN,
    UA_DEST_ATTACK,
    UA_DEST_DECAY,
    UA_DEST_RELEASE,
    UA_DEST_RATES,
    UA_DEST_F_ATTACK,   // notes §22: the filter and auxiliary envelopes', in the same order
    UA_DEST_F_DECAY,
    UA_DEST_F_RELEASE,
    UA_DEST_F_RATES,
    UA_DEST_A_ATTACK,
    UA_DEST_A_DECAY,
    UA_DEST_A_RELEASE,
    UA_DEST_A_RATES,
    UA_DEST_LAG0,       // notes §23
    UA_DEST_LAG1,
    UA_DEST_CHORUS,     // notes §31
    UA_DEST_CHORUS_DELAY,
    UA_DEST_START,      // notes §32
    UA_DEST_FADE,       // notes §34
    UA_DEST_LFO1_RATE,  // uaLfo notes §6
    UA_DEST_LFO1_TRIGGER,
    UA_DEST_LFO2_RATE,
    UA_DEST_LFO2_TRIGGER,
    UA_DEST_F_TRIGGER,  // uaModEnv notes §5
    UA_DEST_A_TRIGGER,
    UA_DEST_SUM,        // notes §33: the processors, in E-mu's order
    UA_DEST_SWITCH,
    UA_DEST_ABS,
    UA_DEST_DIODE,
    UA_DEST_FLIPFLOP,
    UA_DEST_QUANTIZE,
    UA_DEST_GAIN4X,
    UA_DEST_KEPT,       // notes §9: KeySust, already the pedal's
    UA_DESTS
};

// What a note plays with, read from the parameters once a block: what every sampler's note has, and the instrument's own
typedef struct {
    tSamplerPlay   sample;
    bool           panBug;       // notes §18: pan as EOS 4.70, hard at half range
    bool           antiAlias;    // Off: a bank's notes read through the E-mu kernels (uaEmuInterp), aliasing as it does
    bool           invert;       // the output's polarity flipped, as the E5000's main outputs are
    double         outputGain;   // the GLOBAL page's Headroom: the output's gain, 1 at the instrument's level
    // the E5000's own controls, which a bank preset and a loose sample both play through
    tUaEosEnvelope eosEnv;       // the AMP ENVELOPE dials
    int            depth;        // its range: 96 - 3 x depth dB
    bool           nonTranspose; // every key at the root's pitch
    bool           solo;         // any Solo mode but Off: a new note ends the ones sounding
    bool           loose;        // a loose sample, played as a one-voice preset: its root is rootKey
    bool           pedal;        // the sustain pedal is down: a note off leaves its voices sounding
    double         bend;         // the pitch wheel as a ratio on every sounding voice's rate (notes §10)
    double         modWheel;     // 0..1
    int            bendWord;     // notes §17: the controllers as the cords read them
    int            modWord;
    int            pressureWord;
    int            voiceLimit;   // notes §11: 1..UA_BANK_VOICES sounding at once
    bool           stealOldest;  // a voice taken at the limit: the oldest, not the quietest let go
    bool           piano;        // Same Note Piano: a key struck again fades its last voice
    double         tempo;        // notes §33: beats a minute, for the clock sources
    tUaModDials    mod;          // notes §24: the modulation pages' dials
} tUaPlay;

typedef struct {
    const tEmuPreset * preset;        // what started it: kept in memory while it sounds
    const tEmuSample * sample;
    double             position;      // in the sample's frames
    double             step;          // frames per output frame
    double             cutoff;        // the interpolator's bandwidth for that step
    int                emu;           // notes §4: the E-mu kernel (uaEmuInterp) read with Anti-alias Off, or -1
    bool               looping;       // notes §2: has passed its loop's end at least once
    double             level;         // velocity's part
    double             panL, panR;    // notes §12: the zone's pan and level, 1 and 1 in the centre at 0 dB
    bool               oneShot;       // notes §12: a note off leaves it playing to its end
    double             fade;          // 1 while sounding; falls to 0 when stolen
    double             fadeStep;
    tUaEosEnvelope     amp;           // notes §6: its amplifier envelope, the dials' edits included
    tUaEosEnvState     env;
    tUaFilter          filter;        // notes §15: its voice's filter, from the bank
    tUaModEnvelope     filterEnv;     // notes §16: what moves its filter
    tUaModEnvState     fenv;
    tUaModEnvelope     filterEnvBase; // notes §22: the filter and auxiliary envelopes before the cords to their rates
    tUaModEnvelope     auxEnv;        // notes §22: the auxiliary envelope, a cord source only
    tUaModEnvelope     auxEnvBase;
    tUaModEnvState     aenv;
    int32_t            lagAcc[2];  // notes §23: the two lag processors
    int16_t            lagOut[2];
    uint8_t            lagShift[2];
    bool               lagsSet;        // notes §23: a lag starts where its input stands at the first tick
    tUaLfoState        lfo[2];
    uint8_t            cords;          // notes §17, §20: how many of the bank's cords are played
    const tEmuZone *   stored;         // notes §25: the zone as the bank holds it
    tEmuZone           current;        // and as the modulation dials last made it
    tUaModDials        applied;        // the dials it was made from
    bool               filterGlides;   // uaFilter notes §6: false for the note's first setting
    bool               plain;          // notes §26: no filter of its own (a loose sample, SFZ, Emulator X)
    double             plainL, plainR; // the level and pan it was given, as the simpler path gives them
    double             baseStep;       // notes §27: the step at the semitones it started at
    double             semis, semisNow;
    double             zoneTune;
    int                zoneRoot;
    bool               cordOn[EMU_CORDS];
    uint8_t            cordSource[EMU_CORDS];
    uint8_t            cordDest[EMU_CORDS];
    int16_t            cordAmount[EMU_CORDS]; // notes §20: amount << 5, moved by the cords to it
    int16_t            cordLast[EMU_CORDS];   // what each last added to its destination
    int16_t            dest[UA_DESTS];        // notes §20: each played destination's word
    tUaEosEnvelope     ampBase;               // notes §21: the amplifier envelope before the cords to its rates
    bool               eos;                   // notes §20: pitch from its cords (the wheel among them), not the Bend dial
    double             pitch;                 // notes §20: its cords' pitch, as a ratio
    uint8_t            filterType;
    uint8_t            velocity;              // 0-127, as struck
    int                baseFreq, baseQ;       // the bank's
    double             freq;                  // what the filter is set to now: notes §29, in 1/16 steps
    int                q;
    int                volumeWord;            // notes §18: the voice and zone volume and pan, before the cords
    int                panWord;
    double             targetL, targetR;      // where panL and panR are heading this tick
    double             tickLeft;              // output frames to the next 10 ms tick
    uint8_t            morph[EMU_MORPHS];     // uaFilter notes §9
    uint8_t            playsType;             // notes §15: the type it runs, until it has faded for another
    bool               ducked;
    bool               refilter;              // a dial moved something the filter's freq and Q do not show
    bool               doubled;               // notes §31: chorused, on two channels
    double             position2, detune;     // the second's place, and how far each is from the voice's step
    bool               looping2;
    double             panL2, panR2, targetL2, targetR2;
    double             wait;                  // notes §32: output frames before it starts
    double             windowGain;            // notes §34: what the key and velocity fades leave
    double             glide;                 // notes §35: semitones still to go
    int                noteRandom, random[2]; // notes §33
    int                white, pink;
    uint32_t           ticks;                 // since its start, for the clock sources
    bool               flip, flipHigh;
    bool               triggered[2];          // uaModEnv notes §5
    uint8_t            note;
    bool               pedalHeld;             // notes §9: its key is up, the sustain pedal holds it
    bool               active;
    uint32_t           age;
} tUaBankVoice;

typedef struct {
    tUaBankVoice   voice[UA_BANK_VOICES];
    double         hostRate;
    uint32_t       started;
    double         outL, outR;
    bool           outSet;
    uint32_t       seed;                                   // the LFOs' random numbers
    uint64_t       clock;                                  // output frames since the start, for free-running LFOs
    float          keyVelocity[128];                       // notes §13: what each key was struck with, for its release zones
    bool           keyDown[128];
    int            lastNote;                               // notes §35: what a glide starts from, -1 none yet
    uint32_t       noteAge;                                // the first voice of the note being started
    int            noteRandom;                             // notes §33: one for every voice of a note
    _Atomic(const tEmuSample *) headSample[UA_BANK_HEADS]; // notes §30: newest first, NULL past the last
    _Atomic double headPosition[UA_BANK_HEADS];
} tUaBankVoices;

void ua_bank_voices_init(tUaBankVoices * v, double hostRate);
void ua_bank_voices_stop(tUaBankVoices * v);
double ua_bank_voices_playhead(const tUaBankVoices * v, const tEmuSample * sample); // notes §30: any thread; -1 none
void ua_bank_voices_fade_all(tUaBankVoices * v);
void ua_bank_voices_release_all(tUaBankVoices * v);                                 // notes §14: Tails - every note into its release, pedal and one-shot too
// notes §1: every zone of the preset whose keys and velocities hold the note
void ua_bank_voices_note_on(tUaBankVoices * v, const tEmuPreset * preset, const tUaEosEnvelope * envs, const tUaEosEnvelope * ref, const tUaPlay * play, uint8_t note, float velocity);
void ua_bank_voices_note_off(tUaBankVoices * v, uint8_t note, bool pedal);
// notes §13: after the note off, the zones that sound when this key is let go
void ua_bank_voices_release_zones(tUaBankVoices * v, const tEmuPreset * preset, const tUaEosEnvelope * envs, const tUaEosEnvelope * ref, const tUaPlay * play, uint8_t note);
void ua_bank_voices_pedal_up(tUaBankVoices * v);   // notes §9: releases what the pedal held
void ua_bank_voices_render(tUaBankVoices * v, const tUaPlay * play, float * left, float * right, uint32_t frames);
bool ua_bank_voices_use_other_than(const tUaBankVoices * v, const tEmuPreset * preset);

bool ua_bank_zone_sounds(const tEmuZone * zone, uint8_t note, int velocity, bool release);   // notes §19

#endif // __UA_BANK_VOICE_H__
