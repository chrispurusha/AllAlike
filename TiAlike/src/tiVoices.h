/*
 * TiAlike - the voices.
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
// Notes: Docs/code-notes/tiVoices.md - "// notes §k" refers there.

#ifndef __TI_VOICES_H__
#define __TI_VOICES_H__

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#include "tiArp.h"
#include "tiAtomizer.h"
#include "tiEffects.h"
#include "tiEnvelope.h"
#include "tiFilter.h"
#include "tiLfo.h"
#include "tiOsc.h"
#include "tiVocoder.h"
#include "synthlibDeclick.h"
#include "synthlibSynthParts.h"

#define TI_WIDTH_LATE      (12)         // blocks: an update at 192 kHz
#define TI_MAX_VOICES      (32)
#define TI_NOISE_BLOCK     (64)
#define TI_INPUT_VOICES    (2)    // notes §44b: the pair Static plays the input through, after the keys' voices
#define TI_PAGE            (128)

// notes §6: how the two filters are put together
typedef enum {
    eTiRoutingSerial4 = 0,
    eTiRoutingSerial6,
    eTiRoutingParallel4,
    eTiRoutingSplit,
    eTiRoutings
} tTiRouting;

// notes §8: the live controls a Single's matrix can read, 0..1 (bend -1..1)
typedef enum {
    eTiCtlBend = 0,
    eTiCtlPressure,
    eTiCtlWheel,
    eTiCtlBreath,
    eTiCtl3,
    eTiCtlFoot,
    eTiCtlData,
    eTiCtlBalance,
    eTiCtl9,
    eTiCtlExpression,
    eTiCtl12,
    eTiCtl13,
    eTiCtl14,
    eTiCtl15,
    eTiCtl16,
    eTiCtlHold,
    eTiCtlPortamento,
    eTiCtlSostenuto,
    eTiCtlCount
} tTiControlId;

// notes §40: what each voice's Chan Pressure reads, and where its own bend comes from
typedef enum {
    eTiPressureChannel = 0,   // the channel's one pressure, every key folded into it
    eTiPressurePoly,          // each key's own polyphonic pressure
    eTiPressureMpe,           // each note's own channel: its pressure and its bend
    eTiPressureModes
} tTiPressureMode;

#define TI_MIDI_CHANNELS    (16)

typedef struct {
    bool             active;
    bool             gate;
    uint8_t          note;
    uint8_t          channel;     // notes §40: the MIDI channel its note came on
    double           keyPressure; // notes §40: its key's polyphonic pressure, 0..1
    float            velocity, releaseVelocity;
    double           pitch;       // semitones, gliding to note
    double           glideFrom;   // notes §10: where the glide started, which sets its straight-line part
    double           glideClock;  // notes §10: seconds since the glide's last step
    bool             glideFresh;  // notes §10: a new note, before its glide has moved
    double           phase[3], subPhase;
    double           index[2];    // notes §31: the wavetable Index each oscillator last played, ramped from
    bool             indexSet;
    double           hyper[2][TI_HYPER_SAWS];
    bool             hyperOdd[2][TI_HYPER_SAWS];       // tiOsc notes §4a: which half of its sub square each saw is in
    double           twin[2][2];                       // notes §28: Wave PWM's two detuned copies of Osc 1 and Osc 2
    double           grain[2][3];                      // notes §29: the Complex models' half-rate phase and two drifts
    tTiOscPoints     points[3];                        // tiOsc notes §9: Anti-alias off, Osc 1, 2 and 3
    tTiTonePast      tonePast[4];                      // tiOsc notes §11: the Classic part on each filter's side, then each HyperSaw
    double           detune, pan;                      // unison's offsets
    double           place;                            // 0 at the centre of a stack, 1 at its edge
    double           stack;                            // -1..1 across a unison stack, signed
    double           fmHeld;                           // notes §14c: synced, the FM depth Osc 1's cycle started with
    bool             fmHeldSet;
    double           incHeld[2];                       // notes §7j: Osc 1 and Osc 2 keep their pitch until they start a new cycle; Osc 3 does not
    bool             incHeldSet;
    double           pulseHeld[2];                     // notes §7n: and their pulse width
    bool             pulseHeldSet;
    double           widthLate[TI_WIDTH_LATE];         // notes §7n: LFO 1 on its way to the pulse width, newest first
    bool             widthLateSet;
    double           widthBend, widthHeld, widthClock; // notes §7l: how far LFO 1 moved the pulse width in the last update, its place then, and the time since
    double           out[4];                           // notes §7c: the pan and level gains the last block ended on - Filter 1's left and right, then Filter 2's (Split)
    bool             outSet;
    double           noiseState, noiseLast;            // notes §7i: Noise Color's filter
    double           noiseColor, noiseB0, noiseGain;
    uint32_t         noiseAt;
    int32_t          noiseRing[TI_NOISE_BLOCK];
    float            noiseBlock[TI_NOISE_BLOCK];
    uint32_t         noise;
    double           emphasisLast[2];       // notes §7h: the Classic part's previous sample, each filter's side
    double           random;
    double           drift, driftStep;      // notes §7a: Osc 2 Detune's triangle, -1..1, and its step per second
    uint32_t         driftSeed;
    double           ringDc;
    double           lfoFmRaw;             // LFO 2's word for the FM route, kept for FM Mode 0 on a Wavetable Osc 2
    uint8_t          lfoFmDial;            // LFO 2's FM amount as the matrix moves it
    double           satState[5];          // [2]: notes §17a, the Rectifier's DC blocker already settled; [3], [4]: a filter curve's place and coefficient
    double           punchLeft;            // samples
    uint32_t         wait;                 // notes §13c: samples until a voice too many for its block starts
    double           punchSign;
    double           syncCarry;            // tiOsc notes §2a: the restart's correction still due on the next sample
    bool             syncJust;             // the restart came at the end of the last sample
    bool             syncPlace;            // notes §7g: synced, the first sample places Osc 2 where a restart would
    tTiEnv           amp, filterEnv, env3, env4;
    bool             steady;               // voices notes §44b: Static's own, its level already the whole of its gain
    tTiFollower      follower;             // tiEnvelope notes §8
    double           filtGain, filtGainTo; // voices notes §12c: LFO 1's Filter Gain, last block's and this one's
    bool             filtGainSet;
    tTiLfo           lfo[3];
    double           lfoClock[3];           // notes §13: the clock's phase as a clocked free LFO last saw it
    double           lfo3Fade;              // notes §37a: LFO 3's fade-in, from -1/8 up to 1
    bool             lfoStarted;
    double           pitchFixed[2];
    double           lfo3Width[2];             // notes §23            // notes §7b: LFO 1's fixed pitch routes, semitones added after the Semitone table
    tTiFilter        filter, filter2, filterB; // filterB: Filter 1's second section in Serial 6
    uint64_t         started;                  // for stealing the oldest
    tSynthLibDeclick click[4];                 // notes §47: Osc Reset's jumps - Osc 1, 2, 3 and the sub
} tTiVoice;

// A Single as the voices read it: pages A, B and C (notes §3)
typedef struct {
    uint8_t a[TI_PAGE], b[TI_PAGE], c[TI_PAGE], d[TI_PAGE];
} tTiSound;

typedef struct {
    tTiVoice        voice[TI_MAX_VOICES + TI_INPUT_VOICES];
    tSynthLibSmooth cutoff, resonance, cutoff2, resonance2, balance;
    tTiLfo          monoLfo[3];
    uint32_t        limit;                                                                 // 1..TI_MAX_VOICES (design §1: the instance's voice limit)
    double          rate, tempo;
    double          seconds;                                                               // since the instance started, for the free LFOs
    double          loaded;                                                                // notes §20: seconds at the sound's load, where the free LFOs count from
    double          freePhase[3];                                                          // notes §20: each free LFO's phase at that moment
    double          clockLag;                                                              // notes §20a: how long before the load a clocked LFO's cycles start
    double          monoClock[3];                                                          // notes §13: the clock's phase as a Mono LFO last saw it
    bool            monoSync[3];                                                           // notes §20a: a clocked Mono LFO takes its phase from the time at its next tick
    bool            arpStop;                                                               // tiArp notes §1: the host stopped - the arpeggiator forgets its keys
    bool            hostPlaying;                                                           // notes §5: Quantise counts the host's beats while it plays
    double          hostBeats;                                                             // quarter notes, as of the next sample to render
    bool            releaseHeld;                                                           // notes §5: the transport started - held controls land now
    bool            heard;                                                                 // sound holds a Single
    bool            glideNow;                                                              // notes §10: the note being started glides
    tTiArp          arp;                                                                   // notes §33: while it runs, the keys go to it
    double          fxMod[128];                                                            // the newest voice's modulation, for the effects
    double          control[eTiCtlCount];
    atomic_bool     pedalLifted;                                                           // notes §10a
    tTiFilterTables filterTables;
    tTiTone         tone[eTiToneCount];                                                    // tiOsc notes §11, at this rate
    uint64_t        clock;
    double          startAt;                                                               // notes §13c: when the last voices started, and how many together
    uint32_t        startCount;
    double          pairPhase;                                                             // notes §13: where the pair being started has its free LFOs begin
    uint32_t        pairCount;
    bool            pairOwn;                                                               // and whether it uses it
    bool            clipped;                                                               // set when the output hits full scale; the caller clears it
    void (*dryTap)(void * user, const float * left, const float * right, uint32_t frames); // notes §42: the voices before the effects, or NULL
    void *          dryTapUser;
    uint8_t         held[128];                                                             // notes §10: keys down, oldest first, for the mono modes
    uint32_t        heldCount;
    int             lastNote;
    bool            legatoNow;                     // the note being started follows a held key (mono)
    bool            fixedPoint;                    // notes §19: fixed or floating point
    double          masterTune;                    // notes §43: semitones, every oscillator
    bool            antiAlias;                     // tiOsc notes §9: off plays the instrument's own aliases
    bool            piano;                         // notes §34: Same Note Piano
    tTiPressureMode pressureMode;                  // notes §40
    bool            oscReset;                      // notes §47: a new note starts every oscillator at one phase
    bool            pressureOff;                   // notes §40: Aftertouch Off, every pressure reads 0
    uint8_t         noteChannel;                   // notes §40: the channel of the note being started
    double          mpePressure[TI_MIDI_CHANNELS]; // notes §40: each channel's pressure, 0..1
    double          mpeBend[TI_MIDI_CHANNELS];     // notes §40: each channel's bend, -1..1
    double          dcIn[2], dcOut[2];             // notes §7: the DC blocker on the summed voices, left and right
    const float *   input[2];                      // notes §44: the side-chain for the block being rendered, or NULL
    tTiVocoder      vocoder;                       // notes §46
    double          lfoNow[3];                     // the newest voice's LFOs
    tTiEffects      effects;
    uint32_t        fxQuietFrames;                 // notes §41: how long the effects have heard and made nothing
    tTiSound        sound;                         // as the voices play it: a Quantise-held byte keeps its old value (notes §5)
    tTiAtomizer     atomizer;                      // notes §45: LAST - a tail leaves its line behind (tiPlugin notes §25)
} tTiVoices;

// notes §30: the rate the voices run at for a host rate - the host's own if the instrument has it
double ti_voices_engine_rate(double hostRate);
void ti_voices_init(tTiVoices * v, double rate);
void ti_voices_set_rate(tTiVoices * v, double rate);
void ti_voices_set_limit(tTiVoices * v, uint32_t limit);
void ti_voices_set_effects(tTiVoices * v, bool delay, bool reverb);             // notes tiEffects §8
void ti_voices_set_tempo(tTiVoices * v, double bpm);
void ti_voices_set_transport(tTiVoices * v, bool playing, double quarterNotes); // notes §5
void ti_voices_new_sound(tTiVoices * v, const tTiSound * s);                    // notes §5
void ti_voices_hear(tTiVoices * v, const tTiSound * s);                         // notes §5
void ti_voices_set_fixed(tTiVoices * v, bool fixed);
void ti_voices_note_on(tTiVoices * v, uint8_t note, float velocity);
void ti_voices_note_off(tTiVoices * v, uint8_t note, float velocity);
void ti_voices_control(tTiVoices * v, tTiControlId id, double value);
void ti_voices_key_pressure(tTiVoices * v, uint8_t note, double value);                        // notes §40
void ti_voices_channel_control(tTiVoices * v, uint8_t channel, tTiControlId id, double value); // notes §40: pressure or bend
void ti_voices_all_off(tTiVoices * v);
void ti_voices_release_all(tTiVoices * v);                                                     // notes §5b: every note into its release
void ti_voices_silence(tTiVoices * v);                                                         // notes §5a: a new sound stops the old one's notes
// notes §6: Filter 2's cutoff, 0..127 and beyond, from Cutoff, Cutoff 2 and Link
double ti_voices_cutoff2(double cutoff, double cutoff2, bool link);
// The dials' laws, as the panel's units read them
double ti_patch_volume(double dial);          // notes §7: gains, 1 at the top ...
double ti_mix_level(double dial);
double ti_osc_volume(double dial);            // ... but Osc Volume's, 1 at the centre or so
double ti_unison_cents(double dial);          // notes §13: from the centre to the stack's edge
double ti_osc2_detune_cents(double dial);     // notes §7
double ti_osc3_detune_cents(double dial);     // notes §7b: downwards
double ti_env_amount(double dial);            // notes §11: in dial units of cutoff
double ti_glide_seconds(double dial);         // notes §10: from one note to the next, whatever the interval
// Adds frames of every voice into left and right
// notes §17: curves 1-5, also what Distortion Light to Digital are
double ti_saturate_curve(double x, uint8_t curve, double drive, double unit);
#ifdef TI_STATE_DUMP
void ti_voices_tap_mix(const float * l0, const float * r0, const float * l1, const float * r1, uint32_t frames);
#endif
// notes §44: the side-chain at the voices' own rate, for the next render alone; NULL is silence
void ti_voices_set_input(tTiVoices * v, const float * left, const float * right);
bool ti_sound_uses_input(const tTiSound * s);
void ti_voices_idle(tTiVoices * v, uint32_t frames);   // notes §48: asleep, the LFOs' clock goes on; frames at the voices' rate
void ti_voices_render(tTiVoices * v, const tTiSound * sound, float * left, float * right, uint32_t frames);

#endif // __TI_VOICES_H__
