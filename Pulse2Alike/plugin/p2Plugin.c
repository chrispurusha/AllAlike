/*
 * Pulse2Alike - a synthesizer inspired by the Waldorf Pulse 2, as a plug-in.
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
// Notes: Docs/code-notes/p2Plugin.md - "// notes §k" refers there.

#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "synthlibHeadroom.h"
#include "synthlibHardwareNotes.h"
#include "synthlibThrough.h"
#include "synthlibIdle.h"
#include "synthlibUndo.h"
#include "synthlibPlugin.h"
#include "synthlibBackdoor.h"
#include "synthlibLog.h"
#include "synthlibSwapFade.h"
#include "synthlibSynthParts.h"
#include "synthlibDeclick.h"
#include "synthlibCcIn.h"
#include "p2Dco.h"
#include "pvDump.h"
#include "p2Drive.h"
#include "p2Arp.h"
#include "p2Filter.h"
#include "p2Env.h"
#include "p2Lfo.h"
#include "p2Draw.h"
#include "p2Params.h"
#include "p2Patch.h"
#include "presetPanel.h"
#include "noteQueue.h"
#include "p2Hardware.h"
#include "synthlibPanelUi.h"
#include "synthlibTap.h"
#ifndef P2_NO_EDITOR
#include "synthlibPanelView.h"
#include "prefs.h"
#endif

// touch /tmp/pulse2alike-log, read /tmp/pulse2alike.log - see SynthLib's plugin/synthlibLog.h.

#ifndef P2A_VERSION_STRING
#define P2A_VERSION_STRING    "0.1.0"
#endif

#ifndef P2A_AU_VERSION
#define P2A_AU_VERSION    (0x00000100)
#endif

// THESE MAY NEVER CHANGE: a saved project finds the plug-in by them.
static const uint8_t gProcessorUid[16]    = {0x3B, 0x8E, 0x51, 0xC7, 0x0A, 0x64, 0x4D, 0x2F, 0x9E, 0x13, 0x7C, 0x48, 0xD5, 0x26, 0xA1, 0x90};
static const uint8_t gControllerUid[16]   = {0xC4, 0x71, 0x0E, 0x9B, 0x52, 0xF3, 0x48, 0x86, 0xB0, 0x2D, 0x6A, 0x1F, 0x83, 0xE7, 0x5C, 0x39};
static const uint8_t gFxProcessorUid[16]  = {0xF0, 0x64, 0xCE, 0x8A, 0x35, 0xB6, 0x40, 0x66, 0xAA, 0xBA, 0xAD, 0x72, 0xAA, 0xAB, 0x02, 0xF1};  // the effect: SynthLib's synthlibThrough
static const uint8_t gFxControllerUid[16] = {0x78, 0xF4, 0x9F, 0x79, 0x9C, 0xFD, 0x48, 0x91, 0x81, 0x04, 0x61, 0x3B, 0x0C, 0xF2, 0x87, 0x6C};

#define FOUR_CC(a, b, c, d)    (((uint32_t)(a) << 24) | ((uint32_t)(b) << 16) | ((uint32_t)(c) << 8) | (uint32_t)(d))
#define P2A_AU_TYPE                FOUR_CC('a', 'u', 'm', 'u')
#define P2A_AU_SUBTYPE             FOUR_CC('P', '2', 'a', 'l')
#define P2A_AU_FX_SUBTYPE          FOUR_CC('P', '2', 'a', 'x')
#define P2A_AU_MANUFACTURER        FOUR_CC('C', 'P', 'u', 'r')
#define P2A_AU_BUNDLE_ID           "com.chrispurusha.pulse2alike.au"

#define DCO_COUNT                  (3)
#define LEVEL_SILENT_BELOW         (11.41)  // notes §9
#define OSC3_LEVEL_FULL            (1.20)   // notes §36: +1.6 dB at level 127
#define OSC3_LEVEL_EXPONENT        (0.912)
#define LEVEL_EXPONENT             (0.979)
#define DETUNE_PITCH_PER_STEP      (2)       // 1/256 semitone units
#define NOTE_STACK_SIZE            (16)
#define OVERSAMPLE_DEFAULT         (4)       // notes §33: the Oversampling setting picks 1, 2 or 4
#define DECIMATOR_TAPS             (64)
#define CONTROL_GLIDE_SECONDS      (0.003)   // notes §7
#define CONTROL_TICK_SECONDS       (0.001)   // notes §10
#define LFO2_DELAY_MS_PER_STEP2    (2.0)     // notes §14: the wait is 2 x Delay^2 ms
#define LFO2_START_PHASE           (0.25)
#define CONTROL_SMOOTH_SECONDS     (0.0003)
#define KEYTRACK_REFERENCE_NOTE    (64.0)    // measured: keytrack changes nothing at note 64
#define ENV_CUTOFF_PER_UNIT        (2.0)     // cutoff steps per filter-env amount step from 64, measured
#define OSC_INTO_FILTER            (0.3)     // notes §4
// notes §25: osc 3 as a control - AC coupled, then into the cutoff, osc 2's level or the drive
#define OSC3_TO_CUTOFF_STEPS       (125.0)   // per unit of osc 3 (+-1) at full level, fitted to P002
#define OSC3_TO_DRIVE              (30.0)    // drive units per unit at full level, measured
#define OSC3_FB_GAIN               (5.7)     // the drive's output back into the mixer, at full level: measured with a saw
#define FEEDTHROUGH_COUPLING_HZ    (3)       // notes §43
#define OSC_EVEN_COUPLING_HZ       (20.0)    // notes §44: the asymmetry's DC goes no further
#define OSC_EVEN                   (0.06)    // notes §44: each oscillator level stage's asymmetry
#define HW_UNITS                   (0.888)   // the engine's pre-VCA level in the instrument's output units at Volume 40
#define VCA_FEEDTHROUGH            (0.0425)  // notes §43: the VCA's control leaking into its output (the thump)
#define VCA_FEEDTHROUGH_POWER      (0.95)
#define VCA_COUPLING_HZ            (0.58)
#define VCA_COUPLING2_HZ           (0.59)
#define LEVEL_FEEDTHROUGH          (0.0)     // notes §43: osc level modulation leaking into the mix as DC
#define ROUTED_MIX_GAIN            (1.8)     // notes §37: osc 3 routed away from the mix
#define MIX_SLEW_PER_SECOND        (15000.0) // notes §40: the filter input's slew, fitted to saws
#define MIX_COUPLING_HZ            (5.0)     // notes §37: the mix reaches the filter AC-coupled
#define LEVEL2_DEPTH_FULL          (4.02)    // notes §52: nepers per unit of osc 3, from osc 3's Level LEVEL2_DEPTH_FULL_AT up
#define LEVEL2_DEPTH_FULL_AT       (59.1)
#define LEVEL2_DEPTH_POWER         (2.73)    //   below it, (Level / LEVEL2_DEPTH_FULL_AT)^LEVEL2_DEPTH_POWER of it
#define LEVEL2_FROM                (50.0)    //   and x (127 - it) / (osc 2's Level - it): a lower osc 2 swings further
#define LEVEL2_COUPLING_S          (0.0274)  //   the path's AC coupling, a time constant
#define LEVEL2_HEADROOM            (-0.075)  //   nepers over Level 127's gain osc 2 can rise to,
#define LEVEL2_KNEE                (3.94)    //   reached through a soft minimum this sharp
#define SYNC_READ_OFFSET           (0.88)    // notes §22: synced, osc 2's wave read this far round its cycle
#define OSC3_COUPLING_HZ           (14.0)
#define EXT_IN_GAIN                (3.59)    // notes §65: the side-chain into osc 3's place, as EXT IN at INPUT GAIN 0, measured
#define EXT_IN_POLE_HZ             (4800.0)  // notes §65: the EXT input rolls off, one pole, measured with noise
#define OUTPUT_GAIN                (4.497)   // notes §19: the instrument's own level
#define FAULT_LEVEL                (16.0)    // notes §47: 24 dB over full scale, far past any sound

// notes §13: the mod matrix's targets, in the instrument's list order
enum {
    eModPitch = 0,
    eModOsc1Pitch,
    eModOsc2Pitch,
    eModOsc3Pitch,
    eModPulseWidth1,
    eModPulseWidth2,
    eModOsc1Level,
    eModOsc2Level,
    eModOsc3Level,
    eModNoiseLevel,
    eModCutoff,
    eModResonance,
    eModVolume,
    eModPanning,
    eModLfo1Speed,
    eModMod1Amount,
    eModDrive,
    eModGlideRate,
    eModEnvFRates,
    eModEnvARates,
    eModUnisonDetune,
    eModParaFade1,
    eModParaFade2,
    eModArpSwing,
    MOD_TARGETS      = 32,
    eModVcfEnvAmount = 31
};
#define MOD_SLOTS               (8)
#define MOD_DEPTH_PER_SQUARE    (1.0 / 32.0)    // ±(amount − 64)² / 32 per unit of source, in the target's units: measured

// notes §51: what an amount weighs, in 1/256 of full scale, at |amount − 64| = 0..64 - measured on the instrument.
// Near (d/4)² but not equal: 1/8 doubling to 1 at d 4, straight runs between, full scale at 127
static const double kModWeight[65] = {
    0.0,   0.125,  0.25,   0.5,   1.0,   1.5,   2.0,   3.0,   4.0,   5.0,   6.0,   7.0,   8.0,  10.0,  12.0,  14.0, 16.0,
    18.0,   20.0,  22.0,  24.0,  27.5, 30.25,  33.0,  36.0,  39.0,  42.0,  45.0,  49.0,  52.0,  56.0,  60.0,  64.0,
    68.0,   72.0,  76.0,  81.0,  85.0,  90.0,  95.0, 100.0, 105.0, 110.0, 115.0, 121.0, 128.0, 132.0, 138.0, 144.0,
    150.0, 156.0, 162.0, 169.0, 175.0, 182.0, 189.0, 196.0, 203.0, 210.0, 217.0, 225.0, 232.0, 240.0, 256.0, 256.0
};

// notes §51: an amount's weight as the d² it stands in for (16 x the table), between entries by interpolation
static double mod_square(double d) {
    double a = fmin(64.0, fabs(d));
    int    i = (int)a;

    return 16.0 * ((i >= 64) ? kModWeight[64] : (kModWeight[i] + ((a - i) * (kModWeight[i + 1] - kModWeight[i]))));
}

// notes §28: what is played reaches the engine through a short lag
enum {
    ePerformVelocity = 0,
    ePerformBend,
    ePerformWheel,
    ePerformPressure,
    ePerformBreath,
    ePerformControlX,
    eWheelCount
};
#define SONG_JUMP_TICKS         (1.0)            // further than this from where it should be, the song has jumped
#define PERFORM_SHARE_PER_MS    (1.0 / 32.0)
#define PERFORM_LEAST_PER_MS    (2.0 / 32768.0)
#define DIAL_TOP                (32767.0 / 256.0) // where a modulated dial stops
#define SEVEN_BITS              (127.0 / 128.0)   // a full controller or velocity, as a source

// notes §18: the math destinations, in the mod target list's order from M-ACCU, and as sources from 17
enum {
    eMathAccu = 0,
    eMathProduct,
    eMathDelay,
    eMathSmooth,
    eMathMin,
    eMathMax,
    MATH_COUNT
};
#define eModMathFirst           (25)
#define DELAY_LINE_MS           (1024)

#define PARA8_VOICE_LEVEL       (0.29)      // notes §12: one voice against the same pulse played mono, measured
#define PARA4_VOICE_LEVEL       (0.243)
#define PARA_LOWPASS_HZ         (9000.0)    // notes §58
#define NOISE_FLOOR             (1e-5)      // about -100 dB: the analogue floor
#define NOISE_LEVEL             (1.4)       // notes §34: measured against the saw and in P006
#define NOISE_REFERENCE_RATE    (768000.0)  // notes §34: the internal rate NOISE_LEVEL was measured at
#define NOISE_BANDWIDTH_HZ      (22000.0)
#define NOISE_COLOUR_HZ         (8500.0)    // notes §34: the noise is darker than white, measured on the noise itself
#define NOISE_DARK_FROM         (40.0)      // notes §64: above this Level the noise darkens as it gets louder:
#define NOISE_DARK_PER_STEP     (9.5e-11)   //   a further pole, 1/f^2 this much per Level step over NOISE_DARK_FROM
#define HISS_INTO_FILTER        (1.19e-3)   // notes §38: the instrument's hiss, measured against a saw
#define HISS_AFTER_FILTER       (2.03e-4)
#define PULSE_LEVEL             (0.525)     // notes §30: a pulse against the saw, measured
#define DRIVE_GATE_FALL_S       (0.032)
#define DRIVE_GATE_LP_FROM      (4.0)       // notes §55: the cutoff the low-passes' gate opens from, measured
#define XPWM_SWING              (1.11)      // notes §8: X1/X3-PWM swing against osc 2's own pulse, measured

// notes §21: unison - 8 oscillators, detune × 1.25 / 256 semitone apart, symmetric about the note
#define UNISON_OSCS             (8)
#define ANOMALY_INSTRUMENT      (50.0)                // notes §80: the dial's middle, the instrument as measured
#define DRIFT_SECONDS           (3.0)
#define DRIFT_COLD_CENTS        (9.0)                 // rms, with the dial at its top
#define UNISON_SPACING          (1.25)                // 1/256-semitone units per step of Unison Detune
#define UNISON_VOICE_GAIN       (0.27)                // each oscillator, so the eight sum near the measured level (notes §21)
#define UNISON_RESET_SPREAD     (0.6180339887498949)  // notes §76: the unison oscillators' starts, a golden-ratio step apart
#define CLICK_UNISON            (3)                   // notes §76: declicks 0-2 are osc 1-3
#define CLICK_PARA              (4)
#define CLICK_COUNT             (5)
#define CLICK_HEARD_VCA         (1e-3)    // notes §76: below this (-60 dB, over the closed VCA's leak) a jump is left undeclicked

// notes §12: a paraphonic voice - one pulse (PARA-8) or two (PARA-4), fading on its own into the shared filter
#define PARA_VOICES_MAX         (8)
// notes §26: a released voice decays as a release stage of R - 5.5 - 0.61 (127 - Fade)
#define FADE_RELEASE_OFFSET     (5.5)
#define FADE_RELEASE_SLOPE      (0.61)
#define FADE_SILENT             (1e-4)
#define SHAPE_PARA8             (8)
#define KEYTRACK_OFF_NOTE       (60.0)       // notes §31
#define SHAPE_PARA4             (9)

typedef struct {
    int      note;          // -1 when free
    bool     held;
    double   fade;          // 0..1, osc 1's part
    double   fade2;         // osc 2's part, in PARA-4
    uint32_t order;         // when it was allocated
    tP2Dco   a, b;
} tP2Voice;

#define POLY_VOICES_MAX      (32)         // notes §57
#define POLY_CHUNK           (512u)
#define POLY_QUIET           (1e-6f)
#define POLY_QUIET_BLOCKS    (50)

struct tP2Plugin_;

typedef struct {
    struct tP2Plugin_ * engine;    // NULL for the first, which is the plug-in's own
    int                 note;      // -1 when free
    bool                held;
    uint64_t            order;
    int                 quiet;     // blocks without sound or a held key
} tP2PolyVoice;

#define BUS_SAMPLES    (POLY_CHUNK * 4u)       // a chunk at the highest oversampling

// notes §60: the one drive every voice goes through above one voice, per oversampled sample of a chunk
typedef struct {
    double   sum[BUS_SAMPLES];    // each voice's filter output x its VCA gain
    double   loudest[BUS_SAMPLES];
    double   gain[BUS_SAMPLES];   // the VCA gains summed, for the weighted means below
    double   drive[BUS_SAMPLES];  // the drive amounts, weighted by VCA gain
    double   pan[2][BUS_SAMPLES]; // each side's pan ratio, weighted by VCA gain
    tP2Drive driver;
    double   history[DECIMATOR_TAPS];
    uint32_t historyPos;
} tP2Bus;

typedef struct tP2Plugin_ {
    double                 sampleRate;
    double                 param[kP2ParamCount]; // normalized
    bool                   isVoice;              // notes §57: an extra voice's engine
    tP2PolyVoice           poly[POLY_VOICES_MAX];
    tP2Bus *               busOwned;             // notes §60: the plug-in's own engine only
    tP2Bus *               bus;                  // where this engine's signal goes before the drive, NULL for its own drive
    uint32_t               busAt;                // this call's first oversampled sample in the bus
    double                 busPeak;              // the loudest it sent there this call, in output units
    uint64_t               polyClock;
    int                    polyLastNote;
    tP2Dco                 dco[DCO_COUNT];
    tP2Voice               voice[PARA_VOICES_MAX];
    tP2Dco                 unison[UNISON_OSCS];    // notes §21
    tSynthLibDeclick       click[CLICK_COUNT];     // notes §76: Osc Reset's jumps, per oscillator path
    tP2Drive               drive;
    tP2Arp                 arp;                    // notes §32
    double                 arpTicks;               // its own clock, when no host is playing
    bool                   hostPlaying;            // the last block had the host's song position
    double                 hostTempo;              // notes §32: the last the host gave, 120 before
    int                    arpActiveSeen;          // notes §45: Arp Active as the engine last followed it
    int                    voicesSeen;             // notes §57: Voices as the engine last followed it, -1 not yet
    bool                   arpGlide;               // the arp step now starting glides
    double                 source[25];             // the mod sources at the last control tick (the arp\'s accent)
    double                 driveOut;               // notes §25: the last drive output, which osc 3\'s FB shape feeds back
    double                 offVelocity;            // notes §28: the last note-off\'s
    double                 releaseVelocity;        // notes §28: V.RELEASE - a note-off's that gave way to a held key
    double                 performed[eWheelCount]; // notes §28: velocity and the wheels, smoothed, 0..1 (bend -1..+1)
    bool                   sustained[128];         // notes §28: released while the pedal was down
    double                 mixCoupled;             // notes §37
    double                 filterCoupled;
    double                 osc3Coupled;            // notes §25: the coupling capacitor on osc 3\'s control path
    double                 level2Coupled;          // notes §52: osc 3 on LEVEL2, its own coupling
    uint32_t               voiceClock;             // allocation order, for stealing the most recent

    uint8_t                notes[NOTE_STACK_SIZE];
    int                    noteCount;
    int64_t                glidePitch;                 // notes §17: the glided note, 1/256 semitone units
    uint32_t               randomSeed;                 // p2Patch notes §8: P500's generator, carried on between recalls
    uint8_t                randomDump[P2_DUMP_LENGTH]; // the last sound it made (a save keeps its other bytes)
    bool                   glideKnown;                 // a note has sounded, so there is somewhere to glide from
    double                 glideClock;                 // time not yet spent in 1 ms glide steps
    tP2Lfo                 lfo1, lfo2;
    double                 math[MATH_COUNT];           // notes §18
    double                 delayLine[DELAY_LINE_MS];
    int                    delayAt;
    double                 smooth;
    _Atomic int            programShown;                        // notes §20: the last program change's sound number, for the panel
    int                    preset;                              // notes §48: main thread; the preset the sound came from, 0 none
    _Atomic bool           clipped;                             // the output passed full scale; the panel holds the lamp
    double                 clipUntil;
    _Atomic bool           startPreset;                         // notes §48: a new instance loads P001 - first block or first frame
    double                 presetsChecked;                      // notes §48: when the presets file was last looked at
    bool                   haveBase;
    uint8_t                baseDump[P2_DUMP_LENGTH];            // notes §23: main thread; the bytes a save keeps
    char                   soundName[P2_SOUND_NAME_LENGTH + 1]; // notes §24: main thread, as the panel shows and a save writes it
    char                   patchPath[1024];                     // the file it came from or went to; "" for none
    double                 lfo2Wait;                            // LFO 2's delay: seconds left before it moves
    double                 velocity;                            // the last note's, 0..1
    double                 mod[MOD_TARGETS];                    // what the mod matrix adds to each target, at the last tick
    tP2Env                 ampEnv;
    tP2Env                 filterEnv;
    int                    tickCountdown;        // host samples to the next control tick
    double                 vcaTarget;            // what the last tick asked for
    double                 vca;                  // smoothed, applied to the audio
    double                 pan[2], panTarget[2]; // notes §53: each side against the centre's VCA gain
    double                 driveGate;            // notes §55
    double                 cutoffTarget;
    double                 cutoffNow;            // the cutoff the filter is set to, smoothed

    tP2Filter              filter;
    double                 cutoff; // gliding towards the parameter, in steps
    double                 resonance;
    double                 lastNote;
    int                    oversample; // notes §33: 1, 2 or 4
    double                 decimator[DECIMATOR_TAPS];
    double                 history[DECIMATOR_TAPS];
    uint32_t               historyPos;
    uint32_t               noise;               // xorshift state
    double                 wander[3], drift[3]; // notes §80
    uint32_t               driftSeed;
    double                 noiseLp[4];          // notes §34: the band limit, two biquad states
    double                 noiseColour;
    double                 noiseDark;           // notes §64
    double                 extLast;             // notes §65: the side-chain's previous sample, for the oversampling
    double                 extLp;               // notes §65: the EXT input's pole
    double                 levelTarget[5];      // notes §43: osc 1-3, noise, the feedthrough - set per control tick
    double                 levelNow[5];         //   and glided per sample
    bool                   levelsSet;
    double                 feedCoupled;
    double                 oscEvenDc[3];
    double                 vcaCoupled;
    double                 vcaCoupled2;
    double                 paraLp;                // the paraphonic voices' own low-pass
    double                 hwSent[kP2ParamCount]; // notes §41: what the instrument's edit buffer was last given
    bool                   hwValid;
    bool                   hwDumpDue;
    double                 hwLastDump;
    double                 hwDumpNotBefore;
    int                    hwProgram;      // notes §41: the library number the instrument was last sent, 0 none
    double                 hwChannelKnown; // notes §46: the channel as last read or saved, negative before the first
    int                    hwLock;         // notes §49: this instance's hold on the instrument, -1 none
    bool                   hwBusy;         // notes §49: Link on, but another instance owns the instrument
    tSynthLibHardwareNotes hwNotes;        // Notes on: what the host plays, to the instrument
    tNoteQueue             queue;          // noteQueue notes §1
    tSynthLibThrough       through;        // the effect: the instrument's own sound, unchanged
    bool                   hwMissing;      // it did not answer: tried again at hwRetryAt
    double                 hwRetryAt;
    double                 panelAt;        // the window was last drawn
    int                    hwTicks;        // with Link on
    bool                   backingUp;      // notes §50: this instance is reading the instrument's sounds
    bool                   backupLock;     //   and took the lock for it (Link did not already hold it)
    double                 slewed;         // notes §40
    double                 hissLp[8];      // notes §38: the same, for the two hiss sources
    uint32_t               faults;         // notes §47
    tSynthLibSwapFade      fade;
    _Atomic int            wantPreset;     // a program change waiting for the fade
    _Atomic uint32_t       edits;          // notes §77: what a dial changed, for the audio thread to work out
    int                    mainQuiet;      // notes §70: blocks the plug-in's own engine has been silent with nothing to wake it
    tSynthLibTap           tap;            // notes §72: what leaves the plug-in, for the panel's meters and oscilloscope
    tSynthLibHeldNotes     held;
    tSynthLibCcInState     ccState;        // notes §75
    bool                   hostPlays;      // for synthlib_transport_stopped()
} tP2Plugin;

static double plain(const tP2Plugin * p, uint32_t id) {
    return gP2Params[id].plainMin + (p->param[id] * (gP2Params[id].plainMax - gP2Params[id].plainMin));
}

static int32_t plain_int(const tP2Plugin * p, uint32_t id) {
    return (int32_t)lround(plain(p, id));
}

#ifndef P2_NO_EDITOR

// Main thread: the Voices parameter as the host holds it
static int host_voices(void * user) {
    return (int)lround(gP2Params[kP2ParamVoices].plainMin
                       + (synthlib_plugin_param_value(user, kP2ParamVoices) * (gP2Params[kP2ParamVoices].plainMax - gP2Params[kP2ParamVoices].plainMin)));
}
#endif

// A preset's voice count as the Voices parameter's normalized value
static double voices_normalized(int voices) {
    return (voices - gP2Params[kP2ParamVoices].plainMin) / (gP2Params[kP2ParamVoices].plainMax - gP2Params[kP2ParamVoices].plainMin);
}

// notes §2
static int32_t width_from_dial(const tP2Plugin * p, uint32_t id, int target) {
    return (int32_t)lround(256.0 * fmin(DIAL_TOP, fmax(0.0, plain(p, id) + p->mod[target])));
}

// notes §8: osc 2's X3-PWM and X1-PWM play its pulse, gated by osc 3 or osc 1
#define SHAPE_X3PWM    (3)
#define SHAPE_X1PWM    (4)

// notes §8: the shapes the DCO plays so far; every other entry of the list plays a saw until it is built
static tP2Shape dco_shape(int32_t listIndex) {
    return ((listIndex >= 0) && (listIndex < eP2ShapeCount)) ? (tP2Shape)listIndex : eP2ShapeSaw;
}

// notes §28: the wheel, -1..+1, scaled by Bend Up or Bend Down
static double bend_semitones(const tP2Plugin * p) {
    double b = p->performed[ePerformBend];

    return b * ((b >= 0.0) ? plain(p, kP2ParamBendUp) : plain(p, kP2ParamBendDown));
}

// notes §9
static int32_t osc_pitch(const tP2Plugin * p, double note, uint32_t semiId, uint32_t detuneId) {
    int      which  = (semiId == kP2ParamOsc1Semitone) ? eModOsc1Pitch : ((semiId == kP2ParamOsc2Semitone) ? eModOsc2Pitch : eModOsc3Pitch);
    double   mod    = p->mod[eModPitch] + p->mod[which] + bend_semitones(p);
    uint32_t keyId  = (semiId == kP2ParamOsc1Semitone) ? kP2ParamOsc1Keytrack : ((semiId == kP2ParamOsc2Semitone) ? kP2ParamOsc2Keytrack : UINT32_MAX);

    // notes §31: Keytrack OFF holds the oscillator at note 60, with its own offsets and modulation, but neither the
    // wheel nor the PITCH destination
    if ((keyId != UINT32_MAX) && (plain_int(p, keyId) == 0) && (plain_int(p, kP2ParamOsc1Shape) < 4)) {   // not in unison or para
        note = KEYTRACK_OFF_NOTE;
        mod  = p->mod[which];
    }
    // notes §59: the instrument's global Master Tune and Transpose
    double   global = (double)plain_int(p, kP2ParamTranspose) + (12.0 * log2((double)plain_int(p, kP2ParamMasterTune) / 440.0));

    return p2_pitch_from_midi_note(note + global + plain(p, semiId) + mod) + ((plain_int(p, detuneId) - 64) * DETUNE_PITCH_PER_STEP);
}

static void set_unison(tP2Plugin * p);

// notes §80: 0 to 1 up to the instrument's own quirks, and what is over that, 0 to 1
static double anomaly_amount(const tP2Plugin * p, double * beyond) {
    double a = (plain_int(p, kP2ParamAnomalies) != 0) ? (plain(p, kP2ParamAnomalyAmount) / ANOMALY_INSTRUMENT) : 0.0;

    *beyond = fmax(0.0, a - 1.0);
    return fmin(1.0, a);
}

static bool anomalies_on(const tP2Plugin * p) {
    double beyond;

    return anomaly_amount(p, &beyond) > 0.0;
}

static double drift_noise(tP2Plugin * p) {   // about normal, of its own so nothing else's noise moves
    double sum = 0.0;

    for (int i = 0; i < 4; i++) {
        p->driftSeed = (p->driftSeed * 1664525u) + 1013904223u;
        sum         += ((double)(p->driftSeed >> 8) / 8388608.0) - 1.0;
    }

    return 0.866 * sum;
}

// notes §80: the instrument's oscillators are timed digitally and do not drift; over the middle these do
static void drift_tick(tP2Plugin * p, double dt) {
    double beyond, keep = exp(-dt / DRIFT_SECONDS), kick = sqrt(1.0 - (keep * keep));

    (void)anomaly_amount(p, &beyond);

    for (int k = 0; k < 3; k++) {
        p->wander[k] = (keep * p->wander[k]) + (kick * drift_noise(p));
        p->drift[k]  = (beyond > 0.0) ? (exp2(p->wander[k] * beyond * beyond * DRIFT_COLD_CENTS / 1200.0) - 1.0) : 0.0;
    }
}

static void update_dcos(tP2Plugin * p) {
    // notes §42: pitch and its modulation go on through the release, and the oscillators run from the start
    double  note   = (double)p->glidePitch / 256.0;
    double  rate   = p->sampleRate * p->oversample;
    int32_t shape3 = plain_int(p, kP2ParamOsc3Shape);
    int     i      = 0;

    // p2Dco notes §12: the toggle flip is one of the instrument's quirks, so it follows Anomalies
    for (i = 0; i < 3; i++) {
        p->dco[i].anomalies = anomalies_on(p);
        p->dco[i].flipSeed  = (p->dco[i].flipSeed != 0) ? p->dco[i].flipSeed : (0x51ED27u * (uint32_t)(i + 1));
    }

    p2_dco_set(&p->dco[0], osc_pitch(p, note, kP2ParamOsc1Semitone, kP2ParamOsc1Detune), width_from_dial(p, kP2ParamOsc1Width, eModPulseWidth1),
               dco_shape(plain_int(p, kP2ParamOsc1Shape)), rate);
    int32_t shape2 = plain_int(p, kP2ParamOsc2Shape);

    p2_dco_set(&p->dco[1], osc_pitch(p, note, kP2ParamOsc2Semitone, kP2ParamOsc2Detune), width_from_dial(p, kP2ParamOsc2Width, eModPulseWidth2),
               (shape2 >= SHAPE_X3PWM) ? eP2ShapePulse : dco_shape(shape2), rate);
    // osc 3: SQR is an exact square (p2Dco notes §4); SAW and TRI as the others
    p2_dco_set(&p->dco[2], osc_pitch(p, note, kP2ParamOsc3Semitone, kP2ParamOsc3Detune), PV_WIDTH_SQUARE,
               (shape3 == 0) ? eP2ShapePulse : dco_shape(shape3), rate);

    for (i = 0; i < 3; i++) {   // notes §80
        p->dco[i].increment *= 1.0 + p->drift[i];
    }

    set_unison(p);
}

// 0 off, 1 UNISON-M, 2 UNISON-P, 3 UNIAPW-M, 4 UNIAPW-P
static int unison_mode(const tP2Plugin * p) {
    int shape = plain_int(p, kP2ParamOsc1Shape);

    return ((shape >= 4) && (shape <= 7)) ? (shape - 3) : 0;
}

// notes §21: the eight oscillators' pitches - all on the newest note (M), or shared between the held notes (P)
static void set_unison(tP2Plugin * p) {
    int    mode  = unison_mode(p);
    int    notes = ((mode == 2) || (mode == 4)) ? ((p->noteCount < UNISON_OSCS) ? p->noteCount : UNISON_OSCS) : 1;
    double rate  = p->sampleRate * p->oversample;
    double step  = fmin(127.0, fmax(0.0, plain(p, kP2ParamUnisonDetune) + p->mod[eModUnisonDetune])) * UNISON_SPACING;   // notes §21

    if ((mode == 0) || (p->noteCount == 0)) {
        return;
    }

    for (int i = 0; i < UNISON_OSCS; i++) {
        int    group = i % notes;
        int    size  = (UNISON_OSCS / notes) + ((group < (UNISON_OSCS % notes)) ? 1 : 0);
        int    k     = i / notes;                       // its place within the group
        double note  = (notes == 1) ? ((double)p->glidePitch / 256.0) : (double)p->notes[p->noteCount - 1 - group];
        double off   = (k - ((size - 1) / 2.0)) * step;

        p2_dco_set(&p->unison[i], osc_pitch(p, note, kP2ParamOsc1Semitone, kP2ParamOsc1Detune) + (int32_t)lround(off),
                   width_from_dial(p, kP2ParamOsc1Width, eModPulseWidth1),
                   (mode >= 3) ? eP2ShapeApw : eP2ShapePulse, rate);
        p->unison[i].increment *= 1.0 + p->drift[i % 3];
    }
}

// notes §26: the per-sample multiplier of a released voice - a release stage, shortened by Fade
static double voice_fade_out(const tP2Plugin * p, uint32_t fadeParam) {
    double fade    = fmin(127.0, fmax(0.0, plain(p, fadeParam) + p->mod[(fadeParam == kP2ParamOsc1Fade) ? eModParaFade1 : eModParaFade2]));
    double value   = plain(p, kP2ParamEnvARelease) - FADE_RELEASE_OFFSET - (FADE_RELEASE_SLOPE * (127.0 - fade));
    double seconds = (value <= 0.0) ? 0.0 : p2_env_decay_seconds(value);   // to -40 dB

    return (seconds <= 0.0) ? 0.0 : exp(-log(100.0) / (seconds * p->sampleRate * p->oversample));
}

static int para_voices(const tP2Plugin * p) {
    int shape = plain_int(p, kP2ParamOsc1Shape);

    return (shape == SHAPE_PARA8) ? 8 : ((shape == SHAPE_PARA4) ? 4 : 0);
}

static void set_voice_pitch(tP2Plugin * p, tP2Voice * v) {
    double rate = p->sampleRate * p->oversample;

    p2_dco_set(&v->a, osc_pitch(p, v->note, kP2ParamOsc1Semitone, kP2ParamOsc1Detune), width_from_dial(p, kP2ParamOsc1Width, eModPulseWidth1),
               eP2ShapePulse, rate);
    p2_dco_set(&v->b, osc_pitch(p, v->note, kP2ParamOsc2Semitone, kP2ParamOsc2Detune), width_from_dial(p, kP2ParamOsc2Width, eModPulseWidth2),
               eP2ShapePulse, rate);
}

// notes §76: Osc Reset - a new note starts the oscillators at fixed phases, each jump declicked
static bool osc_reset_on(const tP2Plugin * p) {
    return plain_int(p, kP2ParamOscReset) != 0;
}

static void init_clicks(tP2Plugin * p) {
    for (int k = 0; k < CLICK_COUNT; k++) {
        synthlib_declick_init(&p->click[k], p->sampleRate * p->oversample, SYNTHLIB_DECLICK_SECONDS);
    }
}

// notes §76: the paths not sounding (osc 3's always runs) go on at 0, so a reset that brings one in starts from silence
static void idle_clicks(tP2Plugin * p, unsigned sounding) {
    for (int k = 0; k < CLICK_COUNT; k++) {
        if ((k != 2) && !(sounding & (1u << k))) {
            (void)synthlib_declick_run(&p->click[k], 0.0);
        }
    }
}

static void reset_oscillators(tP2Plugin * p) {
    bool heard = p->vca > CLICK_HEARD_VCA;

    for (int i = 0; i < DCO_COUNT; i++) {
        p2_dco_reset(&p->dco[i], 0.0);

        if (heard) {
            synthlib_declick_mark(&p->click[i]);
        }
    }

    for (int i = 0; i < UNISON_OSCS; i++) {
        p2_dco_reset(&p->unison[i], fmod(i * UNISON_RESET_SPREAD, 1.0));
    }

    if (heard) {
        synthlib_declick_mark(&p->click[CLICK_UNISON]);
    }
}

// notes §12: the same note again reuses its voice; otherwise a free one, otherwise the most recent is stolen
static void para_note_on(tP2Plugin * p, int note, int count) {
    tP2Voice * pick = NULL;

    for (int i = 0; (i < count) && (pick == NULL); i++) {
        if (p->voice[i].note == note) {
            pick = &p->voice[i];
        }
    }

    for (int i = 0; (i < count) && (pick == NULL); i++) {
        if (!p->voice[i].held && (p->voice[i].fade <= 0.0) && (p->voice[i].fade2 <= 0.0)) {
            pick = &p->voice[i];
        }
    }

    if (pick == NULL) {
        pick = &p->voice[0];

        for (int i = 1; i < count; i++) {
            if (p->voice[i].order > pick->order) {
                pick = &p->voice[i];
            }
        }
    }
    pick->note  = note;
    pick->held  = true;
    pick->order = ++p->voiceClock;
    set_voice_pitch(p, pick);

    if (osc_reset_on(p)) {   // notes §76
        if (((pick->fade > 0.0) || (pick->fade2 > 0.0)) && (p->vca > CLICK_HEARD_VCA)) {
            synthlib_declick_mark(&p->click[CLICK_PARA]);
        }
        p2_dco_reset(&pick->a, 0.0);
        p2_dco_reset(&pick->b, 0.0);
    }
}

static void para_note_off(tP2Plugin * p, int note) {
    for (int i = 0; i < PARA_VOICES_MAX; i++) {
        if (p->voice[i].note == note) {
            p->voice[i].held = false;
        }
    }
}

// notes §54: ENVF RATES / ENVA RATES move that envelope's Attack, Decay and Release dials (not Sustain)
static double rate_dial(const tP2Plugin * p, uint32_t id, int target) {
    return fmin(127.0, fmax(0.0, plain(p, id) + p->mod[target]));
}

static double level_gain(const tP2Plugin * p, uint32_t id) {
    int    target = (id == kP2ParamOsc1Level) ? eModOsc1Level : ((id == kP2ParamOsc2Level) ? eModOsc2Level :
                                                                 ((id == kP2ParamOsc3Level) ? eModOsc3Level : eModNoiseLevel));
    double cc     = fmin(127.0, plain(p, id) + p->mod[target]);

    if (cc <= LEVEL_SILENT_BELOW) {
        return 0.0;
    }
    double x      = (cc - LEVEL_SILENT_BELOW) / (127.0 - LEVEL_SILENT_BELOW);

    // notes §36: osc 3 is louder than osc 1 and 2, and less tapered
    return pow(x, LEVEL_EXPONENT);
}

// notes §63: each shape's level against pitch, dB at notes 36..96 in octaves, measured at Level 40 (192k/shapes/).
// The DCOs' ramps (saw, triangle) are tracked against pitch only roughly by the instrument; its pulses are the pin
enum {
    eGainPulse12,
    eGainSaw12,
    eGainTri12,
    eGainSaw3,
    eGainTri3,
    GAIN_SHAPES
};
static const double kPitchGainDb[GAIN_SHAPES][6] = {
    { 0.6, 0.6,  0.6, 0.6, 0.6, 0.6},      // osc 1/2 PWM and APW
    {-0.9, 0.1,  0.5, 0.9, 1.2, 1.7},      // osc 1/2 SAW
    { 0.4, 0.6,  0.7, 0.9, 1.0, 1.4},      // osc 1/2 TRI
    {-0.8, 0.7,  1.3, 1.8, 2.2, 2.8},      // osc 3 SAW
    { 1.3, 1.5, 1.65, 1.8, 2.1, 2.6},      // osc 3 TRI
};

static double pitch_gain(const tP2Plugin * p, int osc, int kind) {
    double hz   = p->dco[osc].increment * p->sampleRate * p->oversample;
    double note = 69.0 + (12.0 * log2(fmax(1.0, hz) / 440.0));
    double at   = fmin(5.0, fmax(0.0, (note - 36.0) / 12.0));
    int    i    = (int)fmin(4.0, floor(at));
    double db   = kPitchGainDb[kind][i] + ((at - i) * (kPitchGainDb[kind][i + 1] - kPitchGainDb[kind][i]));

    return pow(10.0, db / 20.0);
}

// notes §63: the mix squeezes loud oscillator levels more than the engine's law: dB off at Levels 64..127, by 8s
// (127 last), measured on osc 1 (law_level/ and shapes/); osc 3's is the same curve, deeper
static const double kLevelTrimDb[10]             = {0.0, -0.1, -0.2, -0.3, -0.3, -0.5, -0.5, -0.7, -0.8, -0.8};
#define OSC3_LEVEL_TRIM_SCALE    (1.25)

static double level_trim(const tP2Plugin * p, uint32_t id, int target, double scale) {
    double cc = fmin(127.0, fmax(0.0, plain(p, id) + p->mod[target]));
    double at = fmin(8.0, fmax(0.0, (cc - 64.0) / 8.0));
    int    i  = (int)fmin(7.0, floor(at));
    double db = (cc >= 127.0) ? kLevelTrimDb[9] : (kLevelTrimDb[i] + ((at - i) * (kLevelTrimDb[i + 1] - kLevelTrimDb[i])));

    return pow(10.0, scale * db / 20.0);
}

// notes §64: the noise's level law, dB to add at Levels 12, 20, 30, 40, 64, 90, 127 (192k/noise_law/)
static const double kNoiseLevelAt[7]             = {12.0, 20.0, 30.0, 40.0, 64.0, 90.0, 127.0};
static const double kNoiseTrimDb[7]              = {10.6, 1.9, 1.3, 0.9, 0.1, -0.7, -2.0};

static double noise_trim(const tP2Plugin * p) {
    double cc = fmin(127.0, fmax(0.0, plain(p, kP2ParamNoiseLevel) + p->mod[eModNoiseLevel]));
    int    i  = 0;

    if (cc <= kNoiseLevelAt[0]) {
        return pow(10.0, kNoiseTrimDb[0] / 20.0);
    }

    while ((i < 5) && (cc > kNoiseLevelAt[i + 1])) {
        i++;
    }
    return pow(10.0, (kNoiseTrimDb[i] + ((cc - kNoiseLevelAt[i]) / (kNoiseLevelAt[i + 1] - kNoiseLevelAt[i]) * (kNoiseTrimDb[i + 1] - kNoiseTrimDb[i]))) / 20.0);
}

// osc 1's or 2's shape dial's correction; none where nothing was measured (unison, para, X-PWM)
static double osc_pitch_gain(const tP2Plugin * p, int osc, int shape, bool osc1) {
    if ((shape == 0) || (osc1 && (shape == 3))) {
        return pitch_gain(p, osc, eGainPulse12);
    }
    return (shape == 1) ? pitch_gain(p, osc, eGainSaw12) : ((shape == 2) ? pitch_gain(p, osc, eGainTri12) : 1.0);
}

// notes §52: LEVEL2's depth, nepers per unit of osc 3 - set by osc 3's Level, deeper the lower osc 2 is set
static double level2_swing(const tP2Plugin * p) {
    double l3 = fmin(127.0, fmax(0.0, plain(p, kP2ParamOsc3Level) + p->mod[eModOsc3Level]));
    double l2 = fmin(127.0, fmax(0.0, plain(p, kP2ParamOsc2Level) + p->mod[eModOsc2Level]));

    return LEVEL2_DEPTH_FULL * pow(fmin(1.0, l3 / LEVEL2_DEPTH_FULL_AT), LEVEL2_DEPTH_POWER) * (127.0 - LEVEL2_FROM) / fmax(1.0, l2 - LEVEL2_FROM);
}

// notes §52: how far, in nepers, osc 2 can rise over its own level - about up to Level 127's gain
static double level2_ceiling(const tP2Plugin * p) {
    double l2 = fmin(127.0, fmax(13.0, plain(p, kP2ParamOsc2Level) + p->mod[eModOsc2Level]));

    return LEVEL2_HEADROOM - (0.864 * log((l2 - 12.6) / 114.4));   // the oscillators' own level law (§36)
}

// notes §36: osc 3 IN THE MIX is louder and less tapered than osc 1 and 2; its control routings keep the shared law,
// which their depths were measured with
static double osc3_mix_gain(const tP2Plugin * p) {
    double cc = fmin(127.0, plain(p, kP2ParamOsc3Level) + p->mod[eModOsc3Level]);

    return (cc <= LEVEL_SILENT_BELOW) ? 0.0 : OSC3_LEVEL_FULL * pow((cc - LEVEL_SILENT_BELOW) / (127.0 - LEVEL_SILENT_BELOW), OSC3_LEVEL_EXPONENT);
}

// notes §34: a Butterworth low-pass at NOISE_BANDWIDTH_HZ (RBJ), b = {b0, b1, b0}, a = {a1, a2}
static void noise_band_limit_coefficients(double rate, double c[5]) {
    double w     = 2.0 * M_PI * fmin(NOISE_BANDWIDTH_HZ, 0.45 * rate) / rate;
    double alpha = sin(w) / (2.0 * M_SQRT1_2);
    double a0    = 1.0 + alpha;

    c[0] = (1.0 - cos(w)) / (2.0 * a0);
    c[1] = (1.0 - cos(w)) / a0;
    c[2] = c[0];
    c[3] = -2.0 * cos(w) / a0;
    c[4] = (1.0 - alpha) / a0;
}

static double band_limit(double x, const double c[5], double * z) {
    double y = (c[0] * x) + z[0];

    z[0] = (c[1] * x) - (c[3] * y) + z[1];
    z[1] = (c[2] * x) - (c[4] * y);
    return y;
}

// notes §44: an oscillator's level stage, a little asymmetric; its DC goes no further
static double osc_stage(tP2Plugin * p, int k, double v, double hp) {
    double even = (OSC_EVEN * v * v) - p->oscEvenDc[k];

    p->oscEvenDc[k] += hp * even;
    return v + even;
}

static double white_noise(tP2Plugin * p) {
    p->noise ^= p->noise << 13;
    p->noise ^= p->noise >> 17;
    p->noise ^= p->noise << 5;
    return ((double)p->noise / 2147483648.0) - 1.0;
}

// notes §5
static void build_decimator(tP2Plugin * p) {
    double cutoff = 0.45 / p->oversample;    // of the oversampled rate
    double sum    = 0.0;

    for (int i = 0; i < DECIMATOR_TAPS; i++) {
        double n      = i - ((DECIMATOR_TAPS - 1) / 2.0);
        double sinc   = (n == 0.0) ? (2.0 * cutoff) : (sin(2.0 * M_PI * cutoff * n) / (M_PI * n));
        double window = 0.42 - (0.5 * cos((2.0 * M_PI * i) / (DECIMATOR_TAPS - 1))) + (0.08 * cos((4.0 * M_PI * i) / (DECIMATOR_TAPS - 1)));

        p->decimator[i] = sinc * window;
        sum            += p->decimator[i];
    }

    for (int i = 0; i < DECIMATOR_TAPS; i++) {
        p->decimator[i] /= sum;
    }
}

// notes §33: a new factor rebuilds what depends on the rate; the filter and drive start again from rest
static void apply_oversample(tP2Plugin * p) {
    int factor = 1 << plain_int(p, kP2ParamOversample);

    if (factor == p->oversample) {
        return;
    }
    p->oversample = factor;
    build_decimator(p);
    memset(p->history, 0, sizeof(p->history));
    p2_filter_init(&p->filter, p->sampleRate * p->oversample);
    p2_drive_init(&p->drive, p->sampleRate * p->oversample);
    init_clicks(p);
    update_dcos(p);
}

// notes §47: an invalid or runaway output - the signal path's state logged, then put back to rest
static void recover_signal_path(tP2Plugin * p, double acc) {
    if (p->faults++ == 0) {
        synthlib_log_line("FAULT: output %g; filter %g %g %g %g, slewed %g, mix %g, filterCoupled %g, drive %g/%g/%g, "
                          "noise %g %g, hiss %g %g %g %g, dco %g %g %g, vca %g, cutoff %g, hiss %d, oversample %d",
                          acc, p->filter.stage[0], p->filter.stage[1], p->filter.stage[2], p->filter.stage[3], p->slewed,
                          p->mixCoupled, p->filterCoupled, p->driveOut, p->drive.coupled, p->driveGate,
                          p->noiseLp[0], p->noiseLp[2], p->hissLp[0], p->hissLp[2], p->hissLp[4], p->hissLp[6],
                          p->dco[0].increment, p->dco[1].increment, p->dco[2].increment, p->vca, p->cutoffNow,
                          plain_int(p, kP2ParamHiss), p->oversample);
    } else {
        synthlib_log_line("FAULT again (%u so far)", p->faults);
    }
    p2_filter_reset(&p->filter);
    p2_drive_init(&p->drive, p->sampleRate * p->oversample);
    memset(p->history, 0, sizeof(p->history));
    memset(p->noiseLp, 0, sizeof(p->noiseLp));
    memset(p->hissLp, 0, sizeof(p->hissLp));
    memset(p->oscEvenDc, 0, sizeof(p->oscEvenDc));
    p->slewed      = p->mixCoupled = p->filterCoupled = p->osc3Coupled = p->level2Coupled = p->driveOut = 0.0;
    p->feedCoupled = p->vcaCoupled = p->vcaCoupled2 = p->paraLp = p->noiseColour = p->noiseDark = 0.0;
}

static void update_filter(tP2Plugin * p) {
    p2_filter_set(&p->filter, p->cutoffNow, fmin(127.0, fmax(0.0, p->resonance + p->mod[eModResonance])),
                  (tP2FilterMode)plain_int(p, kP2ParamFilterType));
}

static double highest_note(const tP2Plugin * p) {
    double n = (p->noteCount > 0) ? p->notes[0] : p->lastNote;

    for (int i = 1; i < p->noteCount; i++) {
        n = fmax(n, p->notes[i]);
    }

    return n;
}

static double lowest_note(const tP2Plugin * p) {
    double n = (p->noteCount > 0) ? p->notes[0] : p->lastNote;

    for (int i = 1; i < p->noteCount; i++) {
        n = fmin(n, p->notes[i]);
    }

    return n;
}

// notes §17: the per-millisecond pull towards the note, ×2^17 - fitted to the measured glides
static int64_t glide_pull(double rate) {
    double i = fmin(127.0, fmax(0.0, rate)) + 10.0;

    return (i <= 84.0) ? (int64_t)llround(pow(2.0, 17.129 - (0.12697 * i))) : (int64_t)fmax(1.0, round(265.164 - (2.0916 * i)));
}

static void glide_step(tP2Plugin * p, double dt) {
    int64_t target = (int64_t)llround(p->lastNote * 256.0);
    int64_t pull   = glide_pull(plain(p, kP2ParamGlideRate) + p->mod[eModGlideRate]);

    p->glideClock += dt;

    while (p->glideClock >= 0.001) {
        int64_t x = (target - p->glidePitch) * pull;

        // floor + ceil of x / 2^17: at least one unit a millisecond while not there (the measured slow glides)
        p->glidePitch += (x >> 17) - ((-x) >> 17);
        p->glideClock -= 0.001;
    }
}

// notes §10: one control tick - the envelopes advanced by dt, and the targets the audio then glides to
// notes §55: with a drive curve on, the output follows how much could be coming through - the loudest source's
// Level, the resonance near oscillation, and how far the filter is open - rising at once, falling over 32 ms
static void drive_gate(tP2Plugin * p, double dt) {
    double target = 1.0;

    if ((plain_int(p, kP2ParamDriveCurve) != 0) && (plain_int(p, kP2ParamDriveFade) != 0)) {
        bool   fewer   = (unison_mode(p) != 0) || (para_voices(p) > 0);
        double dial1   = fmin(127.0, fmax(0.0, plain(p, kP2ParamOsc1Level) + p->mod[eModOsc1Level]));
        double dial2   = fewer ? 0.0 : fmin(127.0, fmax(0.0, plain(p, kP2ParamOsc2Level) + p->mod[eModOsc2Level]));
        double dial3   = fewer ? 0.0 : fmin(127.0, fmax(0.0, plain(p, kP2ParamOsc3Level) + p->mod[eModOsc3Level]));
        double noise   = 2.0 * fmin(127.0, fmax(0.0, plain(p, kP2ParamNoiseLevel) + p->mod[eModNoiseLevel]));
        double res     = fmin(128.0, fmax(0.0, 16.0 * (p->resonance + p->mod[eModResonance] - 100.0)));
        double loudest = fmax(fmax(fmax(dial1, dial2), fmax(dial3, noise)), res);
        int    type    = plain_int(p, kP2ParamFilterType);
        double open    = 1.0;

        if (type <= 1) {
            open = fmin(1.0, fmax(0.0, (res / 256.0) + ((p->cutoffTarget - DRIVE_GATE_LP_FROM) / 32.0)));
        } else if (type == 3) {
            open = fmin(1.0, fmax(0.0, (res / 256.0) + ((118.0 - p->cutoffTarget) / 32.0)));
        }
        target = fmin(1.0, fmax(0.0, ((loudest * open) - 8.0) / 16.0));
    }
    p->driveGate = (target > p->driveGate) ? target : (p->driveGate + ((target - p->driveGate) * (1.0 - exp(-dt / DRIVE_GATE_FALL_S))));
}

// notes §28
static void follow_performance(tP2Plugin * p, double dt) {
    const double target[eWheelCount] = {
        p->velocity * SEVEN_BITS,
        plain(p,                 kP2ParamPitchBend),
        SEVEN_BITS * plain(p,    kP2ParamModWheel) / 127.0,
        (plain_int(p,            kP2ParamAftertouch) != 0) ? (SEVEN_BITS * plain(p, kP2ParamPressure) / 127.0) : 0.0, // notes §71
        SEVEN_BITS * plain(p,    kP2ParamBreath) / 127.0,
        SEVEN_BITS * plain(p,    kP2ParamControlXIn) / 127.0                                                          // the CC the Control X setting names
    };
    double       ms                  = dt / CONTROL_TICK_SECONDS;
    double       share               = 1.0 - pow(1.0 - PERFORM_SHARE_PER_MS, ms);

    for (int i = 0; i < eWheelCount; i++) {
        double gap  = target[i] - p->performed[i];
        double step = fmax(fabs(gap) * share, PERFORM_LEAST_PER_MS * ms);

        p->performed[i] = (fabs(gap) <= step) ? target[i] : (p->performed[i] + copysign(step, gap));
    }
}

static double lfo1_step(tP2Plugin * p, const tP2Plugin * dials, double dt) {
    return p2_lfo_step(&p->lfo1, dt, plain(dials, kP2ParamLfo1Speed) + p->mod[eModLfo1Speed], plain_int(dials, kP2ParamLfo1Shape),
                       p->arpTicks / P2_ARP_TICKS_PER_QUARTER);
}

// notes §14: LFO 2 holds at zero through its delay, then starts from the middle going up
static double lfo2_step(tP2Plugin * p, const tP2Plugin * dials, double dt) {
    if (p->lfo2Wait > 0.0) {
        p->lfo2Wait  -= dt;
        p->lfo2.phase = LFO2_START_PHASE;
        return 0.0;
    }
    return p2_lfo2_step(&p->lfo2, dt, plain(dials, kP2ParamLfo2Speed));
}

// notes §70: a sleeping voice's LFOs go on; a synced one stands with the clock it follows
static void lfos_idle(tP2Plugin * p, const tP2Plugin * dials, double seconds) {
    if (plain_int(dials, kP2ParamLfo1Shape) < P2_LFO_SYNCED_FROM) {
        lfo1_step(p, dials, seconds);
    }
    lfo2_step(p, dials, seconds);
}

static void control_tick(tP2Plugin * p, double dt) {
    drift_tick(p, dt);
    follow_performance(p, dt);
    double envF       = p2_env_step(&p->filterEnv, dt, rate_dial(p, kP2ParamEnvFAttack, eModEnvFRates), rate_dial(p, kP2ParamEnvFDecay, eModEnvFRates),
                                    plain(p, kP2ParamEnvFSustain), rate_dial(p, kP2ParamEnvFRelease, eModEnvFRates), (tP2EnvLoop)plain_int(p, kP2ParamEnvFLoop));
    double envA       = p2_env_step(&p->ampEnv, dt, rate_dial(p, kP2ParamEnvAAttack, eModEnvARates), rate_dial(p, kP2ParamEnvADecay, eModEnvARates),
                                    plain(p, kP2ParamEnvASustain), rate_dial(p, kP2ParamEnvARelease, eModEnvARates), (tP2EnvLoop)plain_int(p, kP2ParamEnvALoop));
    double note       = (p->noteCount > 0) ? (double)p->notes[p->noteCount - 1] : p->lastNote;

    glide_step(p, dt);
    double lfo1       = lfo1_step(p, p, dt);
    double lfo2       = lfo2_step(p, p, dt);
    // notes §13: the eight slots, summed per target
    double source[25] = {0};

    double wheel      = p->performed[ePerformWheel];
    double pressure   = p->performed[ePerformPressure];

    source[1]                = lfo1;
    source[2]                = lfo1 * wheel;          // notes §28
    source[3]                = lfo1 * pressure;
    source[11]               = p->performed[ePerformBend];
    source[12]               = wheel;
    source[13]               = pressure;
    source[14]               = p->performed[ePerformBreath];
    source[15]               = p->performed[ePerformControlX];
    source[16]               = p->releaseVelocity;
    source[4]                = lfo2;
    source[5]                = lfo2 * envA;
    source[6]                = envF;
    source[7]                = envA;
    source[8]                = p->performed[ePerformVelocity];
    source[9]                = (note - KEYTRACK_REFERENCE_NOTE) / 64.0;
    // PITCH FLW: KEYTRACK with the glide and the bend in it (the manual), on KEYTRACK's scale
    source[10]               = (((double)p->glidePitch / 256.0) + bend_semitones(p) - KEYTRACK_REFERENCE_NOTE) / 64.0;
    source[23]               = (highest_note(p) - KEYTRACK_REFERENCE_NOTE) / 64.0;
    source[24]               = (lowest_note(p) - KEYTRACK_REFERENCE_NOTE) / 64.0;
    memcpy(p->source, source, sizeof(p->source));

    // notes §18: the math destinations start each tick afresh, except the delay line and the smoother
    double mod1Shift        = p->mod[eModMod1Amount];
    double sum[MOD_TARGETS] = {0};

    p->math[eMathAccu]       = 0.0;
    p->math[eMathProduct]    = 1.0;
    p->math[eMathMin]        = 1.0;
    p->math[eMathMax]        = -1.0;
    p->math[eMathDelay]      = p->delayLine[p->delayAt];
    p->delayLine[p->delayAt] = 0.0;
    memset(p->mod, 0, sizeof(p->mod));

    for (int m = 0; m < MOD_SLOTS; m++) {
        int    src          = plain_int(p, kP2ParamMod1Source + (3 * m));
        int    target       = plain_int(p, kP2ParamMod1Target + (3 * m));
        double d            = plain(p, kP2ParamMod1Amount + (3 * m)) - 64.0 + ((m == 0) ? mod1Shift : 0.0);

        d           = fmin(63.0, fmax(-64.0, d));

        if ((src <= 0) || (src >= 25) || (target < 0) || (target >= MOD_TARGETS)) {
            continue;
        }
        double in           = (src >= 17 && src <= 22) ? p->math[src - 17] : source[src]; // M-ACCU..M-MAX as sources
        double sign         = (d < 0.0) ? -1.0 : 1.0;

        if (target < eModMathFirst) {
            p->mod[target] += in * sign * mod_square(d) * MOD_DEPTH_PER_SQUARE;
            continue;
        }
        // notes §18
        double contribution = in * sign * mod_square(d) / 4096.0;

        // only M-ACCU adds its slots up; the others take each slot on its own
        sum[target] = contribution + ((target == eModMathFirst + eMathAccu) ? sum[target] : 0.0);
        double clipped      = fmin(1.0, fmax(-1.0, sum[target]));

        switch (target - eModMathFirst) {
            case eMathAccu:    p->math[eMathAccu]     = clipped;
                break;
            case eMathProduct: p->math[eMathProduct] *= clipped;
                break;
            case eMathMin:     p->math[eMathMin]      = fmin(p->math[eMathMin], clipped);
                break;
            case eMathMax:     p->math[eMathMax]      = fmax(p->math[eMathMax], clipped);
                break;
            case eMathDelay:
            {
                int ahead = (int)fabs(d) * 16;              // ms
                int at    = (p->delayAt + ahead) % DELAY_LINE_MS;

                p->delayLine[at] = fmin(1.0, fmax(-1.0, p->delayLine[at] + (sign * in)));
                break;
            }
            case eMathSmooth:
            {
                double k = fmax(1.0, fabs(d));

                p->smooth           += ((sign * in) - p->smooth) * fmin(1.0, (k + (k * k / 256.0)) / 2048.0 * (dt / 0.001));
                p->math[eMathSmooth] = p->smooth;
                break;
            }
        }
    }

    p->delayAt      = (p->delayAt + 1) % DELAY_LINE_MS;

    update_dcos(p);

    for (int v = 0; v < PARA_VOICES_MAX; v++) {
        if (p->voice[v].note >= 0) {
            set_voice_pitch(p, &p->voice[v]);
        }
    }

    // notes §15: one VCA curve, of envelope × the volume velocity has moved
    // notes §15a: a sound's Volume gives way to velocity as Amp Velocity rises above 64
    double velAmount = (plain(p, kP2ParamAmpVelocity) - 64.0) / 64.0;
    double volume    = (plain(p, kP2ParamVolume) * (1.0 - (0.5 * fmax(0.0, velAmount)))) + (p->performed[ePerformVelocity] * 128.0 * velAmount) + p->mod[eModVolume];

    double vcaIn     = envA * fmin(127.0, fmax(0.0, volume)) / 127.0 * p->driveGate; // notes §55

    p->vcaTarget    = p2_vca_gain(vcaIn);
    // notes §53: each side's VCA sees envelope x volume x sqrt(its share); a panning mod moves Pan half as far, the other way
    double right     = fmin(1.0, fmax(0.0, (plain(p, kP2ParamPan) + (0.5 * p->mod[eModPanning])) / 128.0));

    p->panTarget[0] = (p->vcaTarget > 0.0) ? (p2_vca_gain(vcaIn * sqrt(2.0 * (1.0 - right))) / p->vcaTarget) : 1.0;
    p->panTarget[1] = (p->vcaTarget > 0.0) ? (p2_vca_gain(vcaIn * sqrt(2.0 * right)) / p->vcaTarget) : 1.0;
    // notes §29: velocity deepens the filter envelope; it is not an offset of its own
    p->cutoffTarget = p->cutoff
                      + (envF * (((plain(p, kP2ParamFilterEnvAmount) - 64.0) * ENV_CUTOFF_PER_UNIT) + p->mod[eModVcfEnvAmount]
                                 + ((plain(p, kP2ParamFilterVelocity) - 64.0) * p->performed[ePerformVelocity])))
                      + p->mod[eModCutoff]
                      + (((plain(p, kP2ParamFilterKeytrack) - 64.0) / 32.0) * (((double)p->glidePitch / 256.0) + bend_semitones(p) - KEYTRACK_REFERENCE_NOTE)); // notes §17: with the glide and the bend
    p->cutoffTarget = fmin(DIAL_TOP, fmax(0.0, p->cutoffTarget));                                                                                               // the instrument stops at its range's ends too
    drive_gate(p, dt);
}

// notes §43: the thump's size and sign by the filter's output and its feedback k - LP12 at k 0 is the measured one
static double thump_through_filter(tP2FilterMode mode, double k) {
    switch (mode) {
        case eP2FilterLp24: return -0.645 / pow(1.0 + (0.92 * k), 1.55);

        case eP2FilterLp12: return 1.0 + (0.64 * k / (1.07 + k));

        case eP2FilterBp12: return 0.78;

        default:            return 0.16;
    }
}

// notes §7
static void glide_controls(tP2Plugin * p, bool jump) {
    double coeff = jump ? 1.0 : (1.0 - exp(-1.0 / (CONTROL_GLIDE_SECONDS * p->sampleRate)));

    p->cutoff    += (plain(p, kP2ParamCutoff) - p->cutoff) * coeff;    // the knob, before any modulation
    p->resonance += (plain(p, kP2ParamResonance) - p->resonance) * coeff;
}

// notes §35: the instrument's oscillators run free, so their phases at a note are anyone's; each instance starts its
// own somewhere (the same each time it is created, so an offline render repeats)
static void free_running_phases(tP2Plugin * p) {
    static uint32_t instances = 0;
    uint32_t        seed      = 0x9E3779B9u * ++instances;
    tP2Dco *        dcos[]    = {&p->dco[0], &p->dco[1], &p->dco[2]};

    for (int i = 0; i < 3; i++) {
        seed           = (seed * 1664525u) + 1013904223u;
        dcos[i]->phase = (double)(seed >> 8) / 16777216.0;
    }

    for (int i = 0; i < UNISON_OSCS; i++) {
        seed               = (seed * 1664525u) + 1013904223u;
        p->unison[i].phase = (double)(seed >> 8) / 16777216.0;
    }
}

// notes §57: an extra voice starts its oscillators where the plug-in's own engine did, so every voice has one timbre
static void same_phases(tP2Plugin * v, const tP2Plugin * p) {
    for (int i = 0; i < DCO_COUNT; i++) {
        v->dco[i].phase = p->dco[i].phase;
    }

    for (int i = 0; i < UNISON_OSCS; i++) {
        v->unison[i].phase = p->unison[i].phase;
    }
}

static _Thread_local bool gMakingVoice;   // notes §57: an extra voice makes no voices of its own

static uint32_t           gRandomInstances = 0;

static void link_tick(void * inst);

static void * p2_create(const tSynthLibPluginDesc * desc) {
    tP2Plugin * p = (tP2Plugin *)calloc(1, sizeof(tP2Plugin));

    if (p == NULL) {
        return NULL;
    }
    p->through.on     = !desc->isInstrument;
    synthlib_cc_in_reset(&p->ccState);
    synthlib_swap_fade_init(&p->fade);
    synthlib_swap_fade_set_hold(&p->fade, 0.015);   // SynthLib synthlibSwapFade notes §2
    p->sampleRate     = 48000.0;
    p->hostTempo      = 120.0;
    p->noise          = 0x9E3779B9u;
    p->oversample     = OVERSAMPLE_DEFAULT;
    free_running_phases(p);
    p->randomSeed     = 0x2545F491u * ++gRandomInstances;        // p2Patch notes §8: each instance its own, the same each run
    snprintf(p->soundName, sizeof(p->soundName), "INIT");
    p2_arp_reset(&p->arp);
    p->hwChannelKnown = -1.0;
    p->hwLock         = -1;
#ifndef P2_NO_EDITOR
    p2_hardware_init();
    synthlib_panel_ui_prefs_init("Pulse2Alike");   // the prefs file, the dial mode and the look
    synthlib_idle_add(p, link_tick);
#endif

    for (uint32_t i = 0; i < kP2ParamCount; i++) {
        p->param[i] = gP2Params[i].defaultNormalized;
    }

    p->oversample     = 1 << plain_int(p, kP2ParamOversample);
    build_decimator(p);
    init_clicks(p);
    (void)p2_presets();
    p->startPreset    = true;
    p2_filter_init(&p->filter, p->sampleRate * p->oversample);
    p2_drive_init(&p->drive, p->sampleRate * p->oversample);
    glide_controls(p, true);
    p->cutoffNow      = p->cutoffTarget = p->cutoff;
    p->lastNote       = KEYTRACK_REFERENCE_NOTE;
    p->driftSeed      = 0x3A7F19u;
    p->glidePitch     = (int64_t)KEYTRACK_REFERENCE_NOTE * 256;        // notes §42: running before the first note
    update_filter(p);

    p->polyLastNote   = -1;

    if (!gMakingVoice) {
        gMakingVoice = true;
        p->busOwned  = (tP2Bus *)calloc(1, sizeof(tP2Bus));

        for (int i = 0; i < POLY_VOICES_MAX; i++) {
            p->poly[i].note = -1;

            if (i > 0) {
                tP2Plugin * v = (tP2Plugin *)p2_create(desc);

                synthlib_idle_remove(v);   // a voice's engine has no link of its own

                if (v != NULL) {
                    v->isVoice     = true;
                    v->startPreset = false;
                    v->noise      ^= 0x51EDu * (uint32_t)i;
                    v->driftSeed  ^= 0x9E3779B9u * (uint32_t)i;
                    same_phases(v, p);   // notes §57
                }
                p->poly[i].engine = v;
                p->poly[i].quiet  = POLY_QUIET_BLOCKS;
            }
        }

        gMakingVoice = false;
    }
    synthlib_log_line("created - Pulse2Alike %s", P2A_VERSION_STRING);
    return p;
}

static void p2_destroy(void * inst) {
    synthlib_idle_remove(inst);
    synthlib_hardware_notes_stop(&((tP2Plugin *)inst)->hwNotes);
    synthlib_through_free(&((tP2Plugin *)inst)->through);

    for (int i = 1; i < POLY_VOICES_MAX; i++) {
        if (((tP2Plugin *)inst)->poly[i].engine != NULL) {
            p2_destroy(((tP2Plugin *)inst)->poly[i].engine);
        }
    }

#ifndef P2_NO_EDITOR
    if (((tP2Plugin *)inst)->backingUp) {
        static uint8_t discard[P2_PATCH_SLOTS][P2_DUMP_LENGTH];

        p2_hardware_backup_cancel();
        (void)p2_hardware_backup_take(discard);
    }
    hardware_link_release(&((tP2Plugin *)inst)->hwLock);
#endif
    free(((tP2Plugin *)inst)->busOwned);
    free(inst);
}

// notes §24: the plug-in's own state, after the parameters - the sound's name, the file, the dump a save keeps and
// (P2S2, notes §48) the preset it came from
#define STATE_MAGIC_V1     "P2S1"
#define STATE_MAGIC        "P2S2"
#define STATE_LENGTH_V1    (4 + (P2_SOUND_NAME_LENGTH + 1) + 1 + P2_DUMP_LENGTH + 1024)
#define STATE_LENGTH       (STATE_LENGTH_V1 + 2)

static size_t p2_get_state(void * inst, void * out, size_t len) {
    tP2Plugin * p = (tP2Plugin *)inst;
    uint8_t *   o = (uint8_t *)out;

    if ((out == NULL) || (len < STATE_LENGTH)) {
        return STATE_LENGTH;
    }
    memcpy(o, STATE_MAGIC, 4);
    memcpy(o + 4, p->soundName, P2_SOUND_NAME_LENGTH + 1);
    o[4 + P2_SOUND_NAME_LENGTH + 1] = p->haveBase ? 1 : 0;
    memcpy(o + 4 + P2_SOUND_NAME_LENGTH + 2, p->baseDump, P2_DUMP_LENGTH);
    memcpy(o + 4 + P2_SOUND_NAME_LENGTH + 2 + P2_DUMP_LENGTH, p->patchPath, 1024);
    o[STATE_LENGTH_V1]              = (uint8_t)(p->preset >> 8);
    o[STATE_LENGTH_V1 + 1]          = (uint8_t)(p->preset & 0xFF);
    return STATE_LENGTH;
}

static void p2_set_state(void * inst, const void * data, size_t len) {
    tP2Plugin *     p  = (tP2Plugin *)inst;
    const uint8_t * d  = (const uint8_t *)data;

    bool            v2 = (data != NULL) && (len >= STATE_LENGTH) && (memcmp(d, STATE_MAGIC, 4) == 0);

    if (!v2 && ((data == NULL) || (len < STATE_LENGTH_V1) || (memcmp(d, STATE_MAGIC_V1, 4) != 0))) {
        return;
    }
    atomic_store(&p->startPreset, false); // a project's sound, not P001
    atomic_store(&p->wantPreset, 0);      // nor a program change still waiting for its fade, which would land on this sound
    synthlib_swap_fade_end(&p->fade);
    p->preset                          = v2 ? ((d[STATE_LENGTH_V1] << 8) | d[STATE_LENGTH_V1 + 1]) : 0;
    p->preset                          = ((p->preset >= 1) && (p->preset <= P2_PATCH_SLOTS)) ? p->preset : 0;
    atomic_store(&p->programShown, p->preset);
    memcpy(p->soundName, d + 4, P2_SOUND_NAME_LENGTH + 1);
    p->soundName[P2_SOUND_NAME_LENGTH] = '\0';
    p->haveBase                        = d[4 + P2_SOUND_NAME_LENGTH + 1] != 0;
    memcpy(p->baseDump, d + 4 + P2_SOUND_NAME_LENGTH + 2, P2_DUMP_LENGTH);
    memcpy(p->patchPath, d + 4 + P2_SOUND_NAME_LENGTH + 2 + P2_DUMP_LENGTH, 1024);
    p->patchPath[1023]                 = '\0';

    // notes §48: a project from before the preset was saved - its file's number, or the slot its dump came from
    if (!v2) {
        int slot = (p->haveBase && (p->baseDump[5] != 0x7F)) ? (((p->baseDump[5] << 7) | p->baseDump[6]) + 1) : 0;

        p->preset = (p2_patch_file_number(p->patchPath) != 0) ? p2_patch_file_number(p->patchPath) : slot;
        p->preset = ((p->preset >= 1) && (p->preset <= P2_PATCH_SLOTS)) ? p->preset : 0;
        atomic_store(&p->programShown, p->preset);
    }
}

static void p2_prepare(void * inst, const tSynthLibSetup * setup) {
    tP2Plugin * p = (tP2Plugin *)inst;

    for (int i = 1; i < POLY_VOICES_MAX; i++) {
        if (p->poly[i].engine != NULL) {
            p2_prepare(p->poly[i].engine, setup);
        }
    }

    p->sampleRate = setup->sampleRate;
    synthlib_tap_init(&p->tap, p->sampleRate);

    if (setup->offline) {
        atomic_store(&p->startPreset, false);   // notes §48: an offline render plays what it is given
    }
    p2_filter_init(&p->filter, p->sampleRate * p->oversample);
    p2_drive_init(&p->drive, p->sampleRate * p->oversample);
    glide_controls(p, true);
    p->cutoffNow  = p->cutoffTarget = p->cutoff;
    p->lastNote   = KEYTRACK_REFERENCE_NOTE;
    p->glidePitch = (int64_t)KEYTRACK_REFERENCE_NOTE * 256;
    update_filter(p);
    update_dcos(p);
    init_clicks(p);
    synthlib_hardware_notes_prepare(&p->hwNotes, setup);
    synthlib_through_prepare(&p->through, setup);
}

static void p2_reset(void * inst) {
    tP2Plugin * p = (tP2Plugin *)inst;

    for (int i = 0; i < POLY_VOICES_MAX; i++) {
        p->poly[i].held = false;
        p->poly[i].note = -1;

        if ((i > 0) && (p->poly[i].engine != NULL)) {
            p2_reset(p->poly[i].engine);
            p->poly[i].quiet = POLY_QUIET_BLOCKS;
        }
    }

    p->queue.count             = 0;
    p->noteCount               = 0;
    p2_lfo_restart_sync(&p->lfo1);
    p->performed[ePerformBend] = plain(p, kP2ParamPitchBend);

    for (int v = 0; v < PARA_VOICES_MAX; v++) {
        p->voice[v] = (tP2Voice){
            .note = -1
        };
    }

    p2_env_reset(&p->ampEnv);
    p2_env_reset(&p->filterEnv);
    p2_arp_reset(&p->arp);
    p->arpActiveSeen           = plain_int(p, kP2ParamArpActive);
    p->voicesSeen              = -1;
    memset(p->sustained, 0, sizeof(p->sustained));
    p->vca                     = p->vcaTarget = 0.0;
    p->pan[0]                  = p->pan[1] = p->panTarget[0] = p->panTarget[1] = 1.0;
    p->driveGate               = 1.0;
    p->cutoffNow               = p->cutoffTarget = p->cutoff;
    p2_filter_reset(&p->filter);
    memset(p->history, 0, sizeof(p->history));
}

static void p2_set_active(void * inst, bool active) {
    (void)active;
    p2_reset(inst);
    synthlib_hardware_notes_stop(&((tP2Plugin *)inst)->hwNotes);
}

// a host may stop without switching off, or ask for silence: no key stays down here or on the linked instrument
static void p2_let_go(void * inst) {
    p2_set_active(inst, false);
}

static void p2_set_processing(void * inst, bool running) {
    (void)running;
    p2_let_go(inst);
}

static void remove_note(tP2Plugin * p, uint8_t note) {
    for (int i = 0; i < p->noteCount; i++) {
        if (p->notes[i] == note) {
            memmove(&p->notes[i], &p->notes[i + 1], (size_t)(p->noteCount - i - 1));
            p->noteCount--;
            return;
        }
    }
}

// notes §3
// notes §11: SNG1/SNG2 trigger on a fresh note only (no other key held), RET1-3 on every new note and RET1/RET2 also
// on a return to a held key; SNG2 and RET2 restart from zero, the others from wherever the envelope is
static bool triggers(tP2Plugin * p, bool first, bool returning);

static bool trigger(tP2Env * e, int mode, bool fresh, bool returning) {
    if (((mode <= 1) && !fresh) || (returning && (mode != 2) && (mode != 3))) {
        return false;
    }

    if ((mode == 1) || (mode == 3)) {
        e->level = 0.0;
    }
    p2_env_gate_on(e);
    return true;
}

static void play_note_on(tP2Plugin * p, uint8_t note, float velocity) {
    remove_note(p, note);
    p->sustained[note & 127] = false;

    if (p->noteCount == NOTE_STACK_SIZE) {
        memmove(&p->notes[0], &p->notes[1], NOTE_STACK_SIZE - 1);
        p->noteCount--;
    }
    bool first = (p->noteCount == 0);

    p->velocity              = velocity;
    p->releaseVelocity       = 0.0;

    if (first) {
        p->performed[ePerformVelocity] = velocity * SEVEN_BITS;   // a note over a held one slides to its velocity
    }
    p->notes[p->noteCount++] = note;
    p->lastNote              = note;

    // notes §17: OFF jumps, NORM always glides, FNGR and FNON glide on a legato press, FNOFF only on a return
    int  mode  = plain_int(p, kP2ParamGlideMode);
    bool glide = p->glideKnown && ((mode == 1) || (((mode == 2) || (mode == 3)) && !first) || p->arpGlide);

    if (!glide) {
        p->glidePitch = (int64_t)note * 256;
    }
    p->glideKnown            = true;
    update_dcos(p);

    if (para_voices(p) > 0) {
        para_note_on(p, note, para_voices(p));
    }

    if (triggers(p, first, false) && osc_reset_on(p)) {   // notes §76: a note the amp envelope starts again
        reset_oscillators(p);
    }
}

// notes §27: the filter envelope's trigger restarts both LFOs, as their Phase says, and LFO 2's delay;
// true when the amp envelope was triggered
static bool triggers(tP2Plugin * p, bool first, bool returning) {
    if (trigger(&p->filterEnv, plain_int(p, kP2ParamEnvFTrigger), first, returning)) {
        p->lfo2Wait = LFO2_DELAY_MS_PER_STEP2 * 0.001 * plain(p, kP2ParamLfo2Delay) * plain(p, kP2ParamLfo2Delay);

        p2_lfo_note(&p->lfo1, (tP2LfoPhase)plain_int(p, kP2ParamLfo1Phase), plain(p, kP2ParamLfo1Speed), plain_int(p, kP2ParamLfo1Shape));
        p2_lfo2_note(&p->lfo2, (tP2LfoPhase)plain_int(p, kP2ParamLfo2Phase));
    }
    return trigger(&p->ampEnv, plain_int(p, kP2ParamEnvATrigger), first, returning);
}

// notes §17: the sounding key let go with others held - back to the newest of them; NORM, FNGR and FNOFF glide there
static void return_to_held(tP2Plugin * p) {
    int mode = plain_int(p, kP2ParamGlideMode);

    p->lastNote        = p->notes[p->noteCount - 1];
    p->releaseVelocity = p->offVelocity * SEVEN_BITS;

    if ((mode != 1) && (mode != 2) && (mode != 4)) {
        p->glidePitch = (int64_t)p->lastNote * 256;
    }
    triggers(p, false, true);
}

static void release_note(tP2Plugin * p, uint8_t note) {
    bool sounding = (p->noteCount > 0) && (p->notes[p->noteCount - 1] == note);

    remove_note(p, note);

    if (sounding && (p->noteCount > 0)) {
        return_to_held(p);
    }
    update_dcos(p);
    para_note_off(p, note);

    if (p->noteCount == 0) {
        p2_env_gate_off(&p->ampEnv);
        p2_env_gate_off(&p->filterEnv);
    }
}

// every note this engine holds let go at once, with no return to any of them (each in turn would retrigger the next)
static void release_all(tP2Plugin * p) {
    for (int i = 0; i < p->noteCount; i++) {
        para_note_off(p, p->notes[i]);
    }

    p->noteCount = 0;
    memset(p->sustained, 0, sizeof(p->sustained));
    p2_env_gate_off(&p->ampEnv);
    p2_env_gate_off(&p->filterEnv);
}

// notes §32: with the arpeggiator on, keys go to it and it plays the voice
static bool arp_on(const tP2Plugin * p) {
    return (plain_int(p, kP2ParamArpActive) != eP2ArpOff) && (plain_int(p, kP2ParamVoices) <= 1);  // notes §57
}

static void arp_settings(const tP2Plugin * p, tP2ArpSettings * s) {
    int    accent  = plain_int(p, kP2ParamArpAccent);

    s->active   = arp_on(p) ? plain_int(p, kP2ParamArpActive) : eP2ArpOff;
    s->mode     = plain_int(p, kP2ParamArpMode);
    s->octaves  = plain_int(p, kP2ParamArpRange) + 1;
    s->clock    = plain_int(p, kP2ParamArpClock);
    s->duration = plain_int(p, kP2ParamArpStep);
    s->swing    = (fmin(114.0, fmax(14.0, plain(p, kP2ParamArpSwing) + p->mod[eModArpSwing])) - 14.0) / 100.0;   // measured: the first of a pair's share
    s->delay    = (plain(p, kP2ParamArpDelay) - 64.0) / 100.0;
    s->length   = plain_int(p, kP2ParamArpLength) + 1;
    s->quirks   = anomalies_on(p);

    for (int i = 0; i < P2_ARP_STEPS; i++) {
        s->steps[i] = (uint8_t)plain_int(p, kP2ParamArpStep1 + (uint32_t)i);
    }

    // notes §32: a bipolar source is centred on 64, a unipolar one runs from 0 (the instrument's own scaling)
    bool   bipolar = (accent == 1) || (accent == 2) || (accent == 4) || (accent == 5) || ((accent >= 9) && (accent <= 11));
    double v       = p->source[(accent > 0) && (accent < 25) ? accent : 0];

    s->accent   = (accent == 0) ? -1.0 : fmin(127.0, fmax(0.0, floor((bipolar ? (64.0 + (64.0 * v)) : (128.0 * v)) + 1e-3)));
}

static void play_note_off(tP2Plugin * p, uint8_t note);

static void arp_note(void * user, int note, int velocity, bool on, bool glide) {
    tP2Plugin * p = (tP2Plugin *)user;

    if (on) {
        p->arpGlide = glide;
        play_note_on(p, (uint8_t)note, (float)velocity / 127.0f);
        p->arpGlide = false;
    } else {
        play_note_off(p, (uint8_t)note);
    }
}

// notes §45: Arp Active changed (by hand or by a program change) - the voice handed between the keys and the arp
static void arp_follow_active(tP2Plugin * p) {
    int active = (arp_on(p) ? plain_int(p, kP2ParamArpActive) : eP2ArpOff);
    int was    = p->arpActiveSeen;

    if (active == was) {
        return;
    }
    p->arpActiveSeen = active;

    if (was == eP2ArpOff) {
        release_all(p);
    }

    if ((active == eP2ArpOn) || ((active == eP2ArpHold) && (was == eP2ArpOff) && !anomalies_on(p))) {
        p2_arp_forget_released(&p->arp);
    }
}

// notes §57: how many voices are playing
static int poly_voices(const tP2Plugin * p) {
    int voices = plain_int(p, kP2ParamVoices);

    return (voices < 1) ? 1 : ((voices > POLY_VOICES_MAX) ? POLY_VOICES_MAX : voices);
}

static tP2Plugin * poly_engine(tP2Plugin * p, int i) {
    return (i == 0) ? p : p->poly[i].engine;
}

// notes §57: a change of voice count (a preset brings its own) - every voice lets go of what it holds. One voice keeps
// every key in a list, the others one each; a key kept by the one way would never be released by the other, and was
// played again when a later key went up
static void release_sustained(tP2Plugin * p);

// notes §77
#define EDIT_OSCS          (1u)
#define EDIT_OVERSAMPLE    (2u)
#define EDIT_PEDAL_UP      (4u)

static void take_edits(tP2Plugin * p) {
    uint32_t edits = atomic_exchange(&p->edits, 0u);

    if ((edits & EDIT_OVERSAMPLE) != 0u) {
        apply_oversample(p);
    }

    if ((edits & EDIT_PEDAL_UP) != 0u) {
        release_sustained(p);
    }

    if ((edits & EDIT_OSCS) != 0u) {
        update_dcos(p);
    }
}

static void voices_follow(tP2Plugin * p) {
    int voices = poly_voices(p);

    take_edits(p);

    if (voices == p->voicesSeen) {
        return;
    }

    if (p->voicesSeen >= 0) {
        for (int i = 0; i < POLY_VOICES_MAX; i++) {
            tP2Plugin * v = poly_engine(p, i);

            if (v != NULL) {
                release_all(v);
            }
            p->poly[i].held = false;
        }
    }
    p->voicesSeen = voices;
}

static void poly_note_off(tP2Plugin * p, int voices, uint8_t note, float velocity);

// notes §57: Same Note Piano gives the key its own voice back; else the longest-free voice (Stack passes over the key's
// own), else the oldest held
static int poly_pick(const tP2Plugin * p, int voices, uint8_t note, bool piano) {
    int pick = -1;

    for (int i = 0; (i < voices) && piano; i++) {
        if (p->poly[i].note == note) {
            return i;
        }
    }

    for (int pass = 0; (pass < 3) && (pick < 0); pass++) {
        for (int i = 0; i < voices; i++) {
            bool usable = (pass == 2) ? p->poly[i].held : (!p->poly[i].held && ((pass == 1) || (p->poly[i].note != note)));

            if (usable && ((pick < 0) || (p->poly[i].order < p->poly[pick].order))) {
                pick = i;
            }
        }
    }

    return pick;
}

static void poly_note_on(tP2Plugin * p, int voices, uint8_t note, float velocity) {
    bool           piano = plain_int(p, kP2ParamSameNote) != 0;

    if (!piano) {
        poly_note_off(p, voices, note, p->offVelocity);   // notes §57: Stack lets the key's voice go on, released
    }
    int            i     = poly_pick(p, voices, note, piano);
    tP2Plugin *    v     = poly_engine(p, i);
    tP2PolyVoice * pv    = &p->poly[i];

    if (pv->held && (pv->note != note)) {
        release_note(v, (uint8_t)pv->note);
    }

    // a key held only by the pedal gives way
    if (!pv->held && (pv->note >= 0) && v->sustained[pv->note & 127]) {
        v->sustained[pv->note & 127] = false;
        release_note(v, (uint8_t)pv->note);
    }

    // notes §57: a glide starts from the last key played, whichever voice had it
    if (p->polyLastNote >= 0) {
        v->glidePitch = (int64_t)p->polyLastNote * 256;
        v->glideKnown = true;
    }
    pv->note        = note;
    pv->held        = true;
    pv->order       = ++p->polyClock;
    pv->quiet       = 0;
    p->polyLastNote = note;
    play_note_on(v, note, velocity);
}

static void poly_note_off(tP2Plugin * p, int voices, uint8_t note, float velocity) {
    for (int i = 0; i < voices; i++) {
        if (p->poly[i].held && (p->poly[i].note == note)) {
            tP2Plugin * v = poly_engine(p, i);

            v->offVelocity  = velocity;
            p->poly[i].held = false;
            play_note_off(v, note);
        }
    }
}

// notes §72: the oscilloscope steadies on the lowest key held
static void note_heard(tP2Plugin * p, uint8_t note, bool on) {
    int lowest = synthlib_held_notes_change(&p->held, note, on);

    if (lowest >= 0) {
        synthlib_tap_note(&p->tap, 440.0 * pow(2.0, (lowest - 69) / 12.0));
    }
}

// The linked instrument plays alone
static bool engine_off(const void * inst) {
    const tP2Plugin * p = (const tP2Plugin *)inst;

    return p->through.on || ((plain_int(p, kP2ParamHwLink) != 0) && !(plain_int(p, kP2ParamHwEngine) != 0));
}

static void p2_note_on(void * inst, uint8_t note, float velocity) {
    tP2Plugin *    p = (tP2Plugin *)inst;
    tP2ArpSettings s;

    note_heard(p, note, true);

    if (engine_off(inst)) {
        return;
    }
    voices_follow(p);
    arp_follow_active(p);
    arp_settings(p, &s);
    p2_arp_key(&p->arp, &s, note, (int)lround(velocity * 127.0f), true);   // notes §45: the arp knows every key

    if (poly_voices(p) > 1) {
        poly_note_on(p, poly_voices(p), note, velocity);
    } else if (!arp_on(p)) {
        p->poly[0].note = note;
        p->poly[0].held = true;
        play_note_on(p, note, velocity);
    }
}

static void play_note_off(tP2Plugin * p, uint8_t note) {
    // notes §28: with the pedal down the note goes on sounding until the pedal is lifted
    if (plain(p, kP2ParamSustain) >= 64.0) {
        p->sustained[note & 127] = true;
        return;
    }
    release_note(p, note);
}

static void p2_note_off(void * inst, uint8_t note, float velocity) {
    tP2Plugin *    p = (tP2Plugin *)inst;

    p->offVelocity = velocity;
    note_heard(p, note, false);
    voices_follow(p);
    arp_follow_active(p);
    tP2ArpSettings s;

    arp_settings(p, &s);
    p2_arp_key(&p->arp, &s, note, 0, false);

    if (poly_voices(p) > 1) {
        poly_note_off(p, poly_voices(p), note, velocity);
    } else {
        // the key is up whoever played it: with the arpeggiator on (switched on while it was held) the voice must
        // not stay marked held
        if (p->poly[0].note == note) {
            p->poly[0].held = false;
        }

        if (!arp_on(p)) {
            play_note_off(p, note);
        }
    }
}

// notes §28: the pedal up - its notes go together; if the sounding one was among them, back to a key still down. One
// at a time, each would have retriggered another the pedal still held, a moment before it went too
static void release_sustained(tP2Plugin * p) {
    int  sounding = (p->noteCount > 0) ? p->notes[p->noteCount - 1] : -1;
    bool any      = false;

    for (int n = 0; n < 128; n++) {
        if (p->sustained[n]) {
            p->sustained[n] = false;
            remove_note(p, (uint8_t)n);
            para_note_off(p, n);
            any             = true;
        }
    }

    if (!any) {
        return;
    }

    if ((p->noteCount > 0) && (p->notes[p->noteCount - 1] != sounding)) {
        return_to_held(p);
    }
    update_dcos(p);

    if (p->noteCount == 0) {
        p2_env_gate_off(&p->ampEnv);
        p2_env_gate_off(&p->filterEnv);
    }
}

// notes §43: the mixer's levels, with their modulation, as of this control tick
static void level_targets(tP2Plugin * p) {
    p->levelTarget[0]  = level_gain(p, kP2ParamOsc1Level);

    // notes §8: in the unison and paraphonic modes osc 1's Level drives osc 3's mixer input, so osc 3's taper
    if ((unison_mode(p) != 0) || (para_voices(p) > 0)) {
        double cc = fmin(127.0, plain(p, kP2ParamOsc1Level) + p->mod[eModOsc1Level]);

        p->levelTarget[0] = (cc <= LEVEL_SILENT_BELOW) ? 0.0 : pow((cc - LEVEL_SILENT_BELOW) / (127.0 - LEVEL_SILENT_BELOW), OSC3_LEVEL_EXPONENT);
    }
    p->levelTarget[1]  = level_gain(p, kP2ParamOsc2Level);
    p->levelTarget[2]  = level_gain(p, kP2ParamOsc3Level);  // notes §65: EXT plays the side-chain at osc 3's Level
    p->levelTarget[3]  = level_gain(p, kP2ParamNoiseLevel);
    p->levelTarget[4]  = LEVEL_FEEDTHROUGH * (p->levelTarget[0] + p->levelTarget[1] + p->levelTarget[2]);
    p->levelTarget[0] *= level_trim(p, kP2ParamOsc1Level, eModOsc1Level, 1.0); // notes §63: the mix, not the feedthrough
    p->levelTarget[1] *= level_trim(p, kP2ParamOsc2Level, eModOsc2Level, 1.0);
    p->levelTarget[3] *= noise_trim(p);                                        // notes §64

    if (!p->levelsSet) {
        memcpy(p->levelNow, p->levelTarget, sizeof(p->levelNow));
        p->levelsSet = true;
    }
}

static void preset_change(tP2Plugin * p, int number);

static void render_engine(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                          uint32_t frames, const tSynthLibTransport * t) {
    tP2Plugin *    p         = (tP2Plugin *)inst;

    if (atomic_exchange(&p->startPreset, false)) {   // notes §48
        preset_change(p, 1);
    }

    if ((atomic_load(&p->wantPreset) != 0) && synthlib_swap_fade_silent(&p->fade)) {
        preset_change(p, atomic_exchange(&p->wantPreset, 0));
        synthlib_swap_fade_end(&p->fade);
    }
    take_edits(p);
    // notes §30: a pulse is quieter than the DCO's saw; the three oscillators' share in the mix
    int32_t        shape1    = plain_int(p, kP2ParamOsc1Shape);
    double         mix1      = (((shape1 == 1) || (shape1 == 2)) ? 1.0 : PULSE_LEVEL) * osc_pitch_gain(p, 0, shape1, true);   // notes §63
    int32_t        shape2    = plain_int(p, kP2ParamOsc2Shape);
    bool           synced    = plain_int(p, kP2ParamOsc3Sync) != 0;
    // notes §39, §22: osc 2's pulse the other way up from osc 1's - and, synced, the way osc 1's is
    double         mix2      = ((shape2 == 0) ? (synced ? PULSE_LEVEL : -PULSE_LEVEL) : ((shape2 >= SHAPE_X3PWM) ? (PULSE_LEVEL * XPWM_SWING) : ((shape2 == 2) ? -1.0 : 1.0)))
                               * osc_pitch_gain(p, 1, shape2, false);   // notes §39: osc 2's pulse and triangle the other way up; §63
    int32_t        shape3    = plain_int(p, kP2ParamOsc3Shape);
    double         gain3     = ((shape3 == 1) ? pitch_gain(p, 2, eGainSaw3) : ((shape3 == 2) ? pitch_gain(p, 2, eGainTri3) : 1.0))
                               * level_trim(p, kP2ParamOsc3Level, eModOsc3Level, OSC3_LEVEL_TRIM_SCALE);   // notes §63
    bool           feedback  = shape3 == 4;
    double         coupling  = 1.0 - exp(-2.0 * M_PI * OSC3_COUPLING_HZ / (p->sampleRate * p->oversample));
    double         coupling2 = 1.0 - exp(-1.0 / (LEVEL2_COUPLING_S * p->sampleRate * p->oversample));
    double         swing2    = level2_swing(p);
    double         ceiling2  = level2_ceiling(p);
    int            routing   = feedback ? 0 : plain_int(p, kP2ParamOsc3Routing);     // notes §25
    double         mixHp     = 1.0 - exp(-2.0 * M_PI * MIX_COUPLING_HZ / (p->sampleRate * p->oversample));

    double         feedHp    = 1.0 - exp(-2.0 * M_PI * FEEDTHROUGH_COUPLING_HZ / (p->sampleRate * p->oversample));
    double         evenHp    = 1.0 - exp(-2.0 * M_PI * OSC_EVEN_COUPLING_HZ / (p->sampleRate * p->oversample));
    double         vcaHp     = 1.0 - exp(-2.0 * M_PI * VCA_COUPLING_HZ / (p->sampleRate * p->oversample));
    double         vcaHp2    = 1.0 - exp(-2.0 * M_PI * VCA_COUPLING2_HZ / (p->sampleRate * p->oversample));
    double         mixGain   = OSC_INTO_FILTER * ((routing != 0) ? ROUTED_MIX_GAIN : 1.0);

    p->filter.leakScale = 1.0 / ((routing != 0) ? ROUTED_MIX_GAIN : 1.0);   // notes §37
    int            curve     = plain_int(p, kP2ParamDriveCurve);
    double         drive     = plain(p, kP2ParamDrive) + p->mod[eModDrive];
    double         rateIn    = p->sampleRate * p->oversample;
    double         noiseRate = NOISE_LEVEL * sqrt(rateIn / NOISE_REFERENCE_RATE);
    double         noiseLp[5];
    double         colour    = 1.0 - exp(-2.0 * M_PI * NOISE_COLOUR_HZ / rateIn);
    double         darkInv   = NOISE_DARK_PER_STEP * fmax(0.0, fmin(127.0, plain(p, kP2ParamNoiseLevel) + p->mod[eModNoiseLevel]) - NOISE_DARK_FROM);
    double         dark      = (darkInv > 0.0) ? (1.0 - exp(-2.0 * M_PI / sqrt(darkInv) / rateIn)) : 1.0;   // notes §64
    double         hiss      = (plain_int(p, kP2ParamHiss) != 0) ? sqrt(rateIn / NOISE_REFERENCE_RATE) : 0.0;
    double         thump     = (plain_int(p, kP2ParamThump) != 0)
                               ? (VCA_FEEDTHROUGH * thump_through_filter((tP2FilterMode)plain_int(p, kP2ParamFilterType),
                                                                         p2_filter_feedback(fmin(127.0, fmax(0.0, p->resonance + p->mod[eModResonance])))))
                               : 0.0;   // notes §43
    int            voices    = para_voices(p);
    bool           unison    = unison_mode(p) != 0;
    bool           osc3Off   = unison || (voices > 0);                                // notes §8: the unison and paraphonic modes take osc 3 (and 2) over
    double         paraGain  = (voices == 8) ? PARA8_VOICE_LEVEL : PARA4_VOICE_LEVEL; // notes §12
    double         paraLp    = 1.0 - exp(-2.0 * M_PI * PARA_LOWPASS_HZ / (p->sampleRate * p->oversample));
    // notes §26: a voice fades in at the amp envelope's attack (Fade does not change it)
    double         fadeStep  = 1.0 / (fmax(1e-4, p2_env_attack_seconds(plain(p, kP2ParamEnvAAttack))) * p->sampleRate * p->oversample);
    // notes §26: a released voice fades only while other keys hold the amp envelope; with every key up, the
    // envelope's own release is the release
    double         fadeOut1  = (p->noteCount > 0) ? voice_fade_out(p, kP2ParamOsc1Fade) : 1.0;
    double         fadeOut2  = (p->noteCount > 0) ? voice_fade_out(p, kP2ParamOsc2Fade) : 1.0;
    bool           steps     = anomalies_on(p);
    double         master    = pow(plain(p, kP2ParamMaster) / 127.0, 2.0);             // notes §19
    double         headroom  = synthlib_headroom_gain(plain_int(p, kP2ParamHeadroom)); // notes §19: GLOBAL's Headroom
    int            tick      = steps ? (int)lround(CONTROL_TICK_SECONDS * p->sampleRate) : 1;
    double         smooth    = 1.0 - exp(-1.0 / (CONTROL_SMOOTH_SECONDS * p->sampleRate));

    noise_band_limit_coefficients(rateIn, noiseLp);
    p->busPeak = 0.0;

    if ((curve == eP2DriveFx) && !steps) {
        curve = eP2DriveNone;      // notes §25: FX is silent on the instrument, a measured quirk
    }
    // notes §65: EXT IN is the side-chain, one mono jack - the average of its channels
    const float *  extL      = ((in != NULL) && (numIn > 0)) ? in[0] : NULL;
    const float *  extR      = ((in != NULL) && (numIn > 1)) ? in[1] : NULL;
    double         extPole   = 1.0 - exp(-2.0 * M_PI * EXT_IN_POLE_HZ / (p->sampleRate * p->oversample));

    tP2ArpSettings arp;
    bool           hostClock = (t != NULL) && t->playing && t->tempoValid && t->musicTimeValid && (t->tempo > 0.0);

    if ((t != NULL) && t->tempoValid && (t->tempo > 0.0)) {
        p->hostTempo = t->tempo;
    }
    double         bpm       = p->hostTempo;    // notes §32
    double         tickStep  = bpm / 60.0 * P2_ARP_TICKS_PER_QUARTER / p->sampleRate;

    arp_follow_active(p);
    arp_settings(p, &arp);

    if (hostClock) {
        double now = t->projectTimeMusic * P2_ARP_TICKS_PER_QUARTER;

        if (!p->hostPlaying || (fabs(now - p->arpTicks) > SONG_JUMP_TICKS)) {
            p2_lfo_restart_sync(&p->lfo1);   // p2Lfo notes §5
        }
        p->arpTicks = now;
    }
    p->hostPlaying = hostClock;

    for (uint32_t i = 0; i < frames; i++) {
        double extNow  = (extL == NULL) ? 0.0 : (EXT_IN_GAIN * ((extR != NULL) ? (0.5 * ((double)extL[i] + (double)extR[i])) : (double)extL[i]));
        double extPrev = p->extLast;

        p->extLast    = extNow;

        if (arp.active != eP2ArpOff || p->arp.running || (p->arp.pendingCount > 0)) {
            p2_arp_run(&p->arp, &arp, p->arpTicks, hostClock, arp_note, p);
        }
        p->arpTicks  += tickStep;
        glide_controls(p, false);

        if (--p->tickCountdown <= 0) {
            control_tick(p, (double)tick / p->sampleRate);
            level_targets(p);
            p->tickCountdown = tick;
        }

        if (!p->levelsSet) {
            level_targets(p);
        }

        for (int k = 0; k < 5; k++) {
            p->levelNow[k] += (p->levelTarget[k] - p->levelNow[k]) * smooth;
        }

        double level1 = p->levelNow[0], level2 = p->levelNow[1], level3 = p->levelNow[2];
        double noise = noiseRate * p->levelNow[3];
        p->vca       += (p->vcaTarget - p->vca) * smooth;
        p->pan[0]    += (p->panTarget[0] - p->pan[0]) * smooth;
        p->pan[1]    += (p->panTarget[1] - p->pan[1]) * smooth;
        p->cutoffNow += (p->cutoffTarget - p->cutoffNow) * smooth;
        update_filter(p);

        for (int o = 0; o < p->oversample; o++) {
            // notes §8: X3-PWM gates osc 2 with osc 3's square, X1-PWM with one at half osc 1's rate
            double gate2   = (shape2 == SHAPE_X3PWM) ? -p2_dco_gate(&p->dco[2], false) : ((shape2 == SHAPE_X1PWM) ? -p2_dco_gate(&p->dco[0], true) : 1.0);
            double osc3    = synthlib_declick_run(&p->click[2], p2_dco_next(&p->dco[2]));   // notes §76

            // notes §65: osc 3 EXT is the side-chain (its DCO runs on for its sync and gates), interpolated to the rate
            if (shape3 == 3) {
                p->extLp += extPole * ((extPrev + ((extNow - extPrev) * (double)(o + 1) / (double)p->oversample)) - p->extLp);
                osc3      = p->extLp;
            }
            bool   sync    = plain_int(p, kP2ParamOsc3Sync) != 0;

            // notes §22: osc 2 starts another cycle only if that cycle's first edge comes before osc 3's next one
            double first2  = (p->dco[1].shape == eP2ShapePulse) ? (1.0 - p->dco[1].pulseFraction) : 0.5;

            p->dco[1].readOffset = sync ? SYNC_READ_OFFSET : 0.0;
            p->dco[1].syncHold   = sync && (((1.0 - p->dco[2].phase) * p->dco[1].increment) < (first2 * p->dco[2].increment));

            if (sync && p->dco[2].wrapped) {          // notes §22: osc 3's edge restarts osc 2
                p2_dco_restart(&p->dco[1]);
            }
            // notes §34: the floor a self-oscillation starts from; band-limited, so the level is the same at any rate
            double white   = band_limit(band_limit((noise + NOISE_FLOOR) * white_noise(p), noiseLp, &p->noiseLp[0]), noiseLp, &p->noiseLp[2]);

            p->noiseColour      += colour * (white - p->noiseColour);
            p->noiseDark        += dark * (p->noiseColour - p->noiseDark); // notes §64
            double sources = p->noiseDark;
            double osc     = 0.0;                                          // the oscillators alone
            double cv3     = osc3 - p->osc3Coupled;                        // notes §25

            p->osc3Coupled      += coupling * cv3;
            double amp2    = level2;

            if (osc3Off) {
                // osc 3 is not there to sound or route
            } else if (feedback) {
                // notes §25: subtracted, as on the instrument; the seed is the noise floor a loop starts from
                sources -= level3 * OSC3_FB_GAIN * p->driveOut;
            } else if (routing == 0) {
                osc += osc_stage(p, 2, osc3_mix_gain(p) * gain3 * osc3 * ((shape3 == 0) ? PULSE_LEVEL : 1.0), evenHp);
            } else if (routing == 1) {
                // notes §52: osc 3 inverted and AC coupled; osc 2's level times exp(swing x it), softly no higher than the ceiling
                double l2 = -osc3 - p->level2Coupled;

                p->level2Coupled += coupling2 * l2;
                amp2              = level2 * exp(-log(exp(-LEVEL2_KNEE * swing2 * l2) + exp(-LEVEL2_KNEE * ceiling2)) / LEVEL2_KNEE);
            } else if (routing == 2) {
                // notes §66: the depth was fitted with the triangle; a square is a pulse, smaller, as in the mix
                double vcf3 = level3 * cv3 * ((shape3 == 0) ? PULSE_LEVEL : 1.0) * OSC3_TO_CUTOFF_STEPS;

                p2_filter_set(&p->filter, fmin(127.0, fmax(0.0, p->cutoffNow + vcf3)),
                              fmin(127.0, fmax(0.0, p->resonance + p->mod[eModResonance])), (tP2FilterMode)plain_int(p, kP2ParamFilterType));
            }

            if (unison) {
                double sum = 0.0;

                for (int u = 0; u < UNISON_OSCS; u++) {
                    sum += p2_dco_next(&p->unison[u]);
                }

                osc += synthlib_declick_run(&p->click[CLICK_UNISON], mix1 * level1 * UNISON_VOICE_GAIN * sum);   // notes §8: osc 2 is not there in unison
                p2_dco_next(&p->dco[1]);

                if (shape2 == SHAPE_X1PWM) {
                    p2_dco_next(&p->dco[0]);          // osc 1's timer still runs for X1-PWM's gate
                }
                idle_clicks(p, 1u << CLICK_UNISON);
            } else if (voices == 0) {
                osc += osc_stage(p, 0, synthlib_declick_run(&p->click[0], mix1 * level1 * p2_dco_next(&p->dco[0])), evenHp)
                       + osc_stage(p, 1, synthlib_declick_run(&p->click[1], mix2 * amp2 * gate2 * p2_dco_next(&p->dco[1])), evenHp);
                idle_clicks(p, 3u);
            } else {
                // notes §12: PARA-8 one pulse per voice, PARA-4 two; each fades on its own
                double paraSum = 0.0;

                for (int v = 0; v < voices; v++) {
                    tP2Voice * pv = &p->voice[v];

                    pv->fade  = pv->held ? fmin(1.0, pv->fade + fadeStep) : ((pv->fade * fadeOut1 < FADE_SILENT) ? 0.0 : pv->fade * fadeOut1);
                    pv->fade2 = pv->held ? fmin(1.0, pv->fade2 + fadeStep) : ((pv->fade2 * fadeOut2 < FADE_SILENT) ? 0.0 : pv->fade2 * fadeOut2);

                    if ((pv->fade > 0.0) || (pv->fade2 > 0.0)) {
                        double pulse = pv->fade * p2_dco_next(&pv->a);

                        if (voices == 4) {
                            pulse += pv->fade2 * p2_dco_next(&pv->b);   // notes §12: at osc 1's Level, whatever osc 2's
                        }
                        paraSum += PULSE_LEVEL * paraGain * level1 * pulse; // both of a voice's pulses
                    }
                }

                p->paraLp += paraLp * (synthlib_declick_run(&p->click[CLICK_PARA], paraSum) - p->paraLp);   // notes §58
                idle_clicks(p, 1u << CLICK_PARA);
                osc       += p->paraLp;
            }
            // notes §6: oscillators and filter run all the time; the amp envelope is the VCA, after the filter
            osc                       = sources - osc; // notes §39: the oscillators' polarity, as the instrument's

            if (hiss > 0.0) {
                osc += band_limit(band_limit(HISS_INTO_FILTER * hiss * white_noise(p), noiseLp, &p->hissLp[0]), noiseLp, &p->hissLp[2]);
            }
            double coupled  = osc - p->mixCoupled;

            p->mixCoupled            += mixHp * coupled;
            double step     = MIX_SLEW_PER_SECOND / rateIn; // notes §40

            double into     = mixGain * coupled;
            p->slewed                += fmax(-step, fmin(step, into - p->slewed));
            double filtered = p2_filter_process(&p->filter, p->slewed) - p->filterCoupled;

            p->filterCoupled         += mixHp * filtered;
            // notes §44: no saturation after the filter - the instrument's open filter is clean at every level

            // notes §43: the level controls' leak, coupled on its own
            double leak     = p->levelNow[4] - p->feedCoupled;

            p->feedCoupled           += feedHp * leak;
            filtered                 += leak;

            if (hiss > 0.0) {
                filtered += band_limit(band_limit(HISS_AFTER_FILTER * hiss * white_noise(p), noiseLp, &p->hissLp[4]), noiseLp, &p->hissLp[6]);
            }
            double driveNow = drive + ((!osc3Off && (routing == 3)) ? (level3 * cv3 * OSC3_TO_DRIVE) : 0.0);
            double vcaLeak1 = (thump * pow(p->vca, VCA_FEEDTHROUGH_POWER)) - p->vcaCoupled; // notes §43: coupled twice
            double vcaLeak  = vcaLeak1 - p->vcaCoupled2;

            p->vcaCoupled            += vcaHp * vcaLeak1;
            p->vcaCoupled2           += vcaHp2 * vcaLeak;
            double y        = vcaLeak;

            if (p->bus != NULL) {
                // notes §60: into the shared drive; this voice's own drive serves only its FB loop
                uint32_t s = p->busAt + (i * (uint32_t)p->oversample) + (uint32_t)o;

                p->bus->sum[s]    += filtered * p->vca;
                p->bus->loudest[s] = fmax(p->bus->loudest[s], p->vca);
                p->bus->gain[s]   += p->vca;
                p->bus->drive[s]  += driveNow * p->vca;
                p->bus->pan[0][s] += p->pan[0] * p->vca;
                p->bus->pan[1][s] += p->pan[1] * p->vca;
                p->busPeak         = fmax(p->busPeak, fabs(OUTPUT_GAIN * master * filtered * p->vca));
                p->driveOut        = feedback ? p2_drive_process(&p->drive, (tP2DriveCurve)curve, driveNow, filtered) : 0.0;
            } else {
                p->driveOut = p2_drive_process(&p->drive, (tP2DriveCurve)curve, driveNow, filtered);
                y          += p->driveOut * p->vca;
            }
            p->history[p->historyPos] = y;
            p->historyPos             = (p->historyPos + 1) % DECIMATOR_TAPS;
        }

        double acc    = 0.0;

        for (int k = 0; (p->oversample > 1) && (k < DECIMATOR_TAPS); k++) {
            acc += p->decimator[k] * p->history[(p->historyPos + DECIMATOR_TAPS - 1 - k) % DECIMATOR_TAPS];
        }

        if (p->oversample == 1) {
            acc = p->history[(p->historyPos + DECIMATOR_TAPS - 1) % DECIMATOR_TAPS];
        }

        if (!isfinite(acc) || (fabs(OUTPUT_GAIN * acc) > FAULT_LEVEL)) {
            recover_signal_path(p, acc);
            acc = 0.0;
        }
        float  sample = (float)(headroom * OUTPUT_GAIN * acc * master);

        for (uint32_t ch = 0; ch < numOut; ch++) {
            if ((out != NULL) && (out[ch] != NULL)) {
                out[ch][i] = (numOut >= 2) && (ch < 2) ? (float)(sample * p->pan[ch]) : sample;
            }
        }
    }

    // notes §60: with the shared drive, the fade goes on the whole mix once it is made
    if ((p->bus == NULL) && (out != NULL) && (numOut > 0) && (out[0] != NULL)) {
        synthlib_swap_fade_apply(&p->fade, out[0], (numOut > 1) ? out[1] : NULL, frames, p->sampleRate);
    }
}

// notes §20: a preset by number - the cached sound, onto every parameter it carries, and the host told of each
static void preset_change(tP2Plugin * p, int number) {
    double  values[kP2ParamCount];
    uint8_t dump[P2_DUMP_LENGTH];
    char    name[P2_SOUND_NAME_LENGTH + 1];

    // notes §20: the sound already loaded is left as it is, edits and all
    if (number == atomic_load(&p->programShown)) {
        return;
    }
    memcpy(values, p->param, sizeof(values));

    // p2Patch notes §8: P500 is the instrument's random generator - a new sound each time it is recalled
    if (number == P2_RANDOM_SLOT) {
        p2_random_sound(&p->randomSeed, p->randomDump);

        if (!p2_patch_from_syx(p->randomDump, P2_DUMP_LENGTH, values, name)) {
            return;
        }
    } else if (!preset_banks_copy(p2_presets(), number, dump) || !p2_patch_from_syx(dump, P2_DUMP_LENGTH, values, name)) {
        return;
    }

    for (uint32_t id = 0; id < kP2ParamCount; id++) {
        if (  (id == kP2ParamVoices) || (id == kP2ParamSameNote) || (id == kP2ParamOversample) || (id == kP2ParamAnomalies) || (id == kP2ParamHiss) || (id == kP2ParamThump) || (id == kP2ParamHeadroom) || (id == kP2ParamAftertouch) || (id == kP2ParamHwLink) || (id == kP2ParamHwEngine) || (id == kP2ParamHwNotes) || (id >= kP2ParamReceiveCc)
           || (id == kP2ParamHwChannel) || (id == kP2ParamMaster) || (id == kP2ParamMasterTune) || (id == kP2ParamTranspose)
           || (id == kP2ParamControlX) || (id == kP2ParamControlXIn)
           || (id == kP2ParamProgram) || (id == kP2ParamBank) || ((id >= kP2ParamPitchBend) && (id <= kP2ParamSustain)) || (values[id] == p->param[id])) {
            continue;
        }
        p->param[id] = values[id];
        synthlib_plugin_param_edited(p, id, values[id]);
    }

    // a preset plays with the voice count stored with it - 1 unless stored with more
    values[kP2ParamVoices] = voices_normalized(preset_banks_extra(p2_presets(), number));

    if (values[kP2ParamVoices] != p->param[kP2ParamVoices]) {
        p->param[kP2ParamVoices] = values[kP2ParamVoices];
        synthlib_plugin_param_edited(p, kP2ParamVoices, values[kP2ParamVoices]);
    }
    update_dcos(p);
    atomic_store(&p->programShown, number);
}

static void program_change(tP2Plugin * p, int program) {
    int number = p2_patch_program_number(plain_int(p, kP2ParamBank), program);

    // notes §20: the sound already loaded is left as it is, edits and all
    if (number != atomic_load(&p->programShown)) {
        atomic_store(&p->wantPreset, number);
        synthlib_swap_fade_start(&p->fade);
    }
}

static void p2_set_param(void * inst, uint32_t id, double normalized);

// notes §75: the instrument's CC map - each controller sets one sound byte to its value (0xFF: none)
static const uint8_t kCcSoundByte[SYNTHLIB_CC_IN_COUNT] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF,   22, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,   24,   25,
    26,     27,   30,   31,   32,   33, 0xFF, 0xFF,   18,   19,   20,   21, 0xFF,   29, 0xFF,   35,
    0xFF, 0xFF,    0,    1,    8,    9,    6,    7,   10,   16,   14,   15,   12,    5,   11,   17,
    51,     45,   42,   46,   44,   47, 0xFF, 0xFF,   43,   52,   53,   50, 0xFF, 0xFF,   23, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,    2,    3,   13,    4,   28,   34,   48,   49, 0xFF,   36,
    37,     38,   39,   41,   87,   88,   89,  106,  107, 0xFF,   66,   67,   68,   69,   70,   71,
    72,     73,   74,   75,   76,   77,   78,   79,   80,   85,   86, 0xFF,   54,   55,   56,   57,
    58,     59,   60,   61,   62,   63,   64, 65
};

static int cc_translate(void * inst, const double * values, int control, int value, uint32_t ids[], double normalized[]) {
    (void)inst;
    (void)values;

    if ((control < 0) || (control >= SYNTHLIB_CC_IN_COUNT) || (kCcSoundByte[control] == 0xFF)) {
        return 0;
    }
    const tP2SoundByte * b    = &gP2SoundBytes[kCcSoundByte[control]];

    if (b->paramId == P2_SOUND_BYTE_UNUSED) {
        return 0;
    }
    double               span = gP2Params[b->paramId].plainMax - gP2Params[b->paramId].plainMin;

    if (span <= 0.0) {
        return 0;
    }
    ids[0]        = b->paramId;
    normalized[0] = fmin(1.0, fmax(0.0, (value - b->rawLow) / span));   // as a sound dump's byte (p2Patch.c)
    return 1;
}

static const tSynthLibCcIn gCcIn = {kP2ParamCcIn, kP2ParamReceiveCc, cc_translate, false};

// notes §57: the extra voices' engines follow the plug-in's parameters a block at a time
static void poly_follow(tP2Plugin * p, tP2Plugin * v) {
    for (uint32_t id = 0; id < kP2ParamCount; id++) {
        if (v->param[id] != p->param[id]) {
            if (id == kP2ParamProgram) {
                v->param[id] = p->param[id];
            } else {
                p2_set_param(v, id, p->param[id]);
            }
        }
    }

    take_edits(v);
}

static void poly_stop(tP2Plugin * p, int i) {
    if (p->poly[i].held) {
        release_note(p->poly[i].engine, (uint8_t)p->poly[i].note);
        p->poly[i].held = false;
    }
}

static void process_own_drives(tP2Plugin * p, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut, uint32_t frames, const tSynthLibTransport * t, int voices);

// notes §60: the drive curve the engines will use, FX standing for NONE where the engine does
static tP2DriveCurve shared_curve(const tP2Plugin * p) {
    int curve = plain_int(p, kP2ParamDriveCurve);

    return ((curve == eP2DriveFx) && !anomalies_on(p)) ? eP2DriveNone : (tP2DriveCurve)curve;
}

// notes §60: the mixed voices through the one drive, then the VCA and pan they share, added to the output
static void bus_render(tP2Plugin * p, float ** out, uint32_t numOut, uint32_t at, uint32_t frames) {
    tP2Bus *      b        = p->busOwned;
    tP2DriveCurve curve    = shared_curve(p);
    double        base     = plain(p, kP2ParamDrive) + p->mod[eModDrive];
    double        master   = pow(plain(p, kP2ParamMaster) / 127.0, 2.0);             // notes §19
    double        headroom = synthlib_headroom_gain(plain_int(p, kP2ParamHeadroom)); // notes §19: GLOBAL's Headroom
    uint32_t      os       = (uint32_t)p->oversample;

    for (uint32_t f = 0; f < frames; f++) {
        uint32_t last   = (f * os) + os - 1;

        for (uint32_t o = 0; o < os; o++) {
            uint32_t s = (f * os) + o;
            double   e = b->loudest[s];
            double   x = (e > 1e-12) ? (b->sum[s] / e) : 0.0;
            double   d = (b->gain[s] > 1e-12) ? (b->drive[s] / b->gain[s]) : base;

            b->history[b->historyPos] = p2_drive_process(&b->driver, curve, d, x) * e;
            b->historyPos             = (b->historyPos + 1) % DECIMATOR_TAPS;
        }

        double   acc    = 0.0;

        for (int k = 0; (os > 1) && (k < DECIMATOR_TAPS); k++) {
            acc += p->decimator[k] * b->history[(b->historyPos + DECIMATOR_TAPS - 1 - k) % DECIMATOR_TAPS];
        }

        if (os == 1) {
            acc = b->history[(b->historyPos + DECIMATOR_TAPS - 1) % DECIMATOR_TAPS];
        }

        if (!isfinite(acc) || (fabs(OUTPUT_GAIN * acc) > FAULT_LEVEL)) {
            synthlib_log_line("FAULT: shared drive output %g", acc);
            p2_drive_init(&b->driver, p->sampleRate * p->oversample);
            memset(b->history, 0, sizeof(b->history));
            acc = 0.0;
        }
        double   sample = headroom * OUTPUT_GAIN * acc * master;
        double   g      = b->gain[last];

        for (uint32_t ch = 0; ch < numOut; ch++) {
            if (out[ch] != NULL) {
                double side = ((numOut >= 2) && (ch < 2) && (g > 1e-12)) ? (b->pan[ch][last] / g) : 1.0;

                out[ch][at + f] += (float)(sample * side);
            }
        }
    }
}

// notes §60: above one voice with a drive curve on - every voice up to its VCA, then one drive for the instance
static void process_shared_drive(tP2Plugin * p, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut, uint32_t frames, const tSynthLibTransport * t, int voices) {
    tP2Bus * b        = p->busOwned;
    double   rate     = p->sampleRate * p->oversample;
    float    headroom = powf((float)voices, -0.25f);   // notes §57, on what each voice adds past the drive

    if (b->driver.rate != rate) {
        p2_drive_init(&b->driver, rate);
        memset(b->history, 0, sizeof(b->history));
    }

    for (int i = 1; i < POLY_VOICES_MAX; i++) {
        if (i >= voices) {
            poly_stop(p, i);
        }

        if (p->poly[i].engine != NULL) {
            poly_follow(p, p->poly[i].engine);
        }
    }

    for (uint32_t ch = 0; ch < numOut; ch++) {
        if (out[ch] != NULL) {
            memset(out[ch], 0, frames * sizeof(float));
        }
    }

    for (uint32_t done = 0; done < frames; done += POLY_CHUNK) {
        uint32_t      n        = ((frames - done) < POLY_CHUNK) ? (frames - done) : POLY_CHUNK;
        size_t        m        = (size_t)n * (size_t)p->oversample;
        const float * chunk[2] = {((in != NULL) && (numIn > 0)) ? (in[0] + done) : NULL, ((in != NULL) && (numIn > 1)) ? (in[1] + done) : NULL};

        memset(b->sum, 0, m * sizeof(double));
        memset(b->loudest, 0, m * sizeof(double));
        memset(b->gain, 0, m * sizeof(double));
        memset(b->drive, 0, m * sizeof(double));
        memset(b->pan[0], 0, m * sizeof(double));
        memset(b->pan[1], 0, m * sizeof(double));

        for (int i = 0; i < POLY_VOICES_MAX; i++) {
            tP2PolyVoice * pv      = &p->poly[i];
            tP2Plugin *    v       = (i == 0) ? p : pv->engine;
            float          l[POLY_CHUNK], r[POLY_CHUNK];
            float *        mine[2] = {l, r};
            float          peak    = 0.0f;

            if ((v == NULL) || ((i > 0) && (pv->quiet >= POLY_QUIET_BLOCKS))) {
                continue;
            }
            // a voice whose oversampling has not caught up keeps its own drive this block
            v->bus   = (v->oversample == p->oversample) ? b : NULL;
            v->busAt = 0;
            render_engine(v, chunk, (in != NULL) ? numIn : 0, mine, 2, n, t);   // notes §65: every voice hears EXT
            v->bus   = NULL;

            for (uint32_t ch = 0; ch < numOut; ch++) {
                if (out[ch] != NULL) {
                    for (uint32_t f = 0; f < n; f++) {
                        out[ch][done + f] += headroom * ((ch == 1) ? r[f] : l[f]);
                    }
                }
            }

            for (uint32_t f = 0; f < n; f++) {
                peak = fmaxf(peak, fabsf(l[f]));
            }

            if (i > 0) {
                pv->quiet = (pv->held || (peak > POLY_QUIET) || (v->busPeak > POLY_QUIET)) ? 0 : (pv->quiet + 1);
            }
        }

        bus_render(p, out, numOut, done, n);
    }

    if (numOut > 0) {
        synthlib_swap_fade_apply(&p->fade, out[0], (numOut > 1) ? out[1] : NULL, frames, p->sampleRate);
    }
}

static void p2_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                       uint32_t frames, const tSynthLibTransport * t) {
    tP2Plugin * p      = (tP2Plugin *)inst;
    int         voices = poly_voices(p);

    voices_follow(p);

    // notes §60
    if ((voices > 1) && (p->busOwned != NULL) && (out != NULL) && (shared_curve(p) != eP2DriveNone)) {
        process_shared_drive(p, in, numIn, out, numOut, frames, t, voices);
    } else {
        if (p->busOwned != NULL) {
            p->busOwned->driver.rate = 0.0;        // what the shared one holds is old when it is next used
        }
        process_own_drives(p, in, numIn, out, numOut, frames, t, voices);
    }

    for (uint32_t ch = 0; (ch < numOut) && (ch < 2) && (out != NULL); ch++) {
        for (uint32_t f = 0; (out[ch] != NULL) && (f < frames); f++) {
            if (fabsf(out[ch][f]) > 1.0f) {
                atomic_store(&p->clipped, true);
                break;
            }
        }
    }

    if ((out != NULL) && (numOut > 0) && (out[0] != NULL)) {   // notes §72
        synthlib_tap_write(&p->tap, out[0], (numOut > 1) ? out[1] : NULL, frames);
    }
}

static void p2_poly_pressure(void * inst, uint8_t note, float pressure);

static void play_event(void * inst, const tNoteEvent * e) {
    if (e->kind == eNoteOn) {
        p2_note_on(inst, e->note, e->value);
    } else if (e->kind == eNoteOff) {
        p2_note_off(inst, e->note, e->value);
    } else if (e->kind == eNoteControl) {
        p2_set_param(inst, e->id, e->value);
    } else {
        p2_poly_pressure(inst, e->note, e->value);
    }
}

static void process_piece(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut, uint32_t frames,
                          const tSynthLibTransport * t) {
    synthlib_through_process(&((tP2Plugin *)inst)->through, p2_process, engine_off, inst, in, numIn, out, numOut, frames, t);
}

static void p2_process_or_mute(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                               uint32_t frames, const tSynthLibTransport * transport) {
    tP2Plugin * p = (tP2Plugin *)inst;

    synthlib_hardware_notes_block(&p->hwNotes, frames);

    if (synthlib_transport_stopped(&p->hostPlays, transport) && arp_on(p)) {   // notes §45: HOLD's chord included
        p2_arp_stop(&p->arp, arp_note, p);
    }
    note_queue_process(&p->queue, play_event, process_piece, inst, p->sampleRate, in, numIn, out, numOut, frames, transport);
}

// notes §70: nothing that could make the plug-in's own engine sound this block
static bool main_idle(tP2Plugin * p, const float *const * in, uint32_t numIn, uint32_t frames) {
    if (  p->poly[0].held || (p->noteCount > 0) || arp_on(p) || p->arp.running || atomic_load(&p->startPreset)
       || (atomic_load(&p->wantPreset) != 0)) {
        return false;
    }

    for (int n = 0; n < 128; n++) {
        if (p->sustained[n]) {
            return false;
        }
    }

    for (uint32_t ch = 0; (in != NULL) && (ch < numIn); ch++) {
        for (uint32_t f = 0; (in[ch] != NULL) && (f < frames); f++) {
            if (fabsf(in[ch][f]) > POLY_QUIET) {
                return false;
            }
        }
    }

    return true;
}

// notes §57: each voice through its own drive, mixed after
static void process_own_drives(tP2Plugin * p, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                               uint32_t frames, const tSynthLibTransport * t, int voices) {
    bool idle = main_idle(p, in, numIn, frames);

    if (idle && (p->mainQuiet >= POLY_QUIET_BLOCKS)) {   // notes §70
        lfos_idle(p, p, frames / p->sampleRate);

        for (uint32_t ch = 0; (ch < numOut) && (out != NULL); ch++) {
            if (out[ch] != NULL) {
                memset(out[ch], 0, frames * sizeof(float));
            }
        }
    } else {
        float peak = 0.0f;

        render_engine(p, in, numIn, out, numOut, frames, t);

        for (uint32_t ch = 0; (ch < numOut) && (out != NULL); ch++) {
            for (uint32_t f = 0; (out[ch] != NULL) && (f < frames); f++) {
                peak = fmaxf(peak, fabsf(out[ch][f]));
            }
        }

        p->mainQuiet = (idle && (peak <= POLY_QUIET)) ? (p->mainQuiet + 1) : 0;
    }

    for (int i = 1; i < POLY_VOICES_MAX; i++) {
        tP2PolyVoice * pv = &p->poly[i];
        tP2Plugin *    v  = pv->engine;

        if (i >= voices) {
            poly_stop(p, i);
        }

        if ((v != NULL) && (pv->quiet >= POLY_QUIET_BLOCKS)) {
            lfos_idle(v, p, frames / p->sampleRate);
        }

        if ((v == NULL) || (pv->quiet >= POLY_QUIET_BLOCKS)) {
            continue;
        }
        poly_follow(p, v);

        for (uint32_t done = 0; done < frames; done += POLY_CHUNK) {
            uint32_t      n        = ((frames - done) < POLY_CHUNK) ? (frames - done) : POLY_CHUNK;
            float         l[POLY_CHUNK], r[POLY_CHUNK];
            float *       mine[2]  = {l, r};
            float         peak     = 0.0f;
            const float * chunk[2] = {((in != NULL) && (numIn > 0)) ? (in[0] + done) : NULL, ((in != NULL) && (numIn > 1)) ? (in[1] + done) : NULL};

            render_engine(v, chunk, (in != NULL) ? numIn : 0, mine, 2, n, t);   // notes §65: every voice hears EXT

            for (uint32_t ch = 0; (ch < numOut) && (out != NULL); ch++) {
                if (out[ch] != NULL) {
                    for (uint32_t f = 0; f < n; f++) {
                        out[ch][done + f] += (ch == 1) ? r[f] : l[f];
                    }
                }
            }

            for (uint32_t f = 0; f < n; f++) {
                peak = fmaxf(peak, fabsf(l[f]));
            }

            pv->quiet = (pv->held || (peak > POLY_QUIET)) ? 0 : (pv->quiet + 1);
        }
    }

    // notes §57
    if (voices > 1) {
        float headroom = powf((float)voices, -0.25f);   // notes §57

        for (uint32_t ch = 0; (ch < numOut) && (out != NULL); ch++) {
            for (uint32_t f = 0; (out[ch] != NULL) && (f < frames); f++) {
                out[ch][f] *= headroom;
            }
        }
    }
}

// The controller the Control X setting names becomes the CONTROL-X mod source, ahead of the table (the manual: that
// CC then serves only Control X, whatever it otherwise does); every other one as the table says. A changed Control X
// reaches an Audio Unit at once; a VST3 host may keep the assignment it read until the project is reopened
static bool p2_midi_mapping(const tSynthLibPluginDesc * desc, void * inst, uint8_t channel, int16_t control, uint32_t * idOut) {
    const tP2Plugin * p        = (const tP2Plugin *)inst;
    int               controlX = (p != NULL) ? plain_int(p, kP2ParamControlX) : 4;
    uint32_t          id       = 0;

    (void)desc;
    (void)channel;

    if ((control >= 1) && (control <= 119) && (control == controlX)) {
        *idOut = kP2ParamControlXIn;
        return true;
    }

    for (id = 0; id < kP2ParamCount; id++) {
        if ((gP2Params[id].midiControl != SYNTHLIB_MIDI_NONE) && (gP2Params[id].midiControl == control)) {
            *idOut = id;
            return true;
        }
    }

    return synthlib_cc_in_mapping(&gCcIn, control, idOut);   // notes §75: every other controller
}

// notes §68: a keyboard sending polyphonic pressure (0xA0) reaches the plug-in as an event, never as the channel pressure
// parameter - the instrument has one pressure, so each key's pressure stands for it
static void p2_poly_pressure(void * inst, uint8_t note, float pressure) {
    tP2Plugin * p        = (tP2Plugin *)inst;
    bool        sounding = (poly_voices(p) <= 1) && (p->noteCount > 0) && (p->notes[p->noteCount - 1] == note);

    // as G2Alike: only a key actually sounding moves it - a key held underneath would fight the one played
    for (int i = 0; (i < POLY_VOICES_MAX) && (poly_voices(p) > 1); i++) {
        sounding = sounding || (p->poly[i].held && (p->poly[i].note == note));
    }

    if (sounding) {
        p2_set_param(inst, kP2ParamPressure, (double)pressure);
    }
}

static void p2_set_param(void * inst, uint32_t id, double normalized) {
    tP2Plugin * p = (tP2Plugin *)inst;

    if (synthlib_cc_in_set(&gCcIn, &p->ccState, p, p->param, id, normalized, p2_set_param)) {   // notes §75
        return;
    }
    p->mainQuiet = 0;   // notes §70

    // notes §77: stored here, worked out by the audio thread
    if ((id == kP2ParamSustain) && (normalized < 0.5) && (p->param[id] >= 0.5)) {
        p->param[id] = normalized;
        atomic_fetch_or(&p->edits, EDIT_PEDAL_UP);
        return;
    }

    if (id == kP2ParamOversample) {
        p->param[id] = normalized;
        atomic_fetch_or(&p->edits, EDIT_OVERSAMPLE);
        return;
    }

    if (id == kP2ParamProgram) {
        p->param[id] = normalized;
        program_change(p, (int)lround(normalized * 127.0));
        return;
    }

    if (id < kP2ParamCount) {
        p->param[id] = normalized;
        atomic_fetch_or(&p->edits, EDIT_OSCS);
    }
}

static double p2_get_param(void * inst, uint32_t id) {
    return (id < kP2ParamCount) ? ((tP2Plugin *)inst)->param[id] : 0.0;
}

// ---- dial values in their units - notes §74 ------------------------------------------------------

static double values_plain(const double * values, uint32_t id) {
    return gP2Params[id].plainMin + (values[id] * (gP2Params[id].plainMax - gP2Params[id].plainMin));
}

// a cycle's length: bars above one, else a note value (a third of the next one up is its triplet, 3/2 its dotted)
static bool beats_text(double beats, char * out, size_t len) {
    double whole = beats / 4.0;

    if (whole >= 1.0) {
        snprintf(out, len, "%.4g bar%s", whole, (whole > 1.0) ? "s" : "");
        return true;
    }

    for (int i = 0; i < 3; i++) {
        double part = 1.0 / (whole / ((i == 0) ? 1.0 : ((i == 1) ? 1.5 : (2.0 / 3.0))));

        if (fabs(exp2(round(log2(part))) - part) < 1e-6) {
            snprintf(out, len, "1/%.0f%s", part, (i == 0) ? "" : ((i == 1) ? "." : "T"));
            return true;
        }
    }

    snprintf(out, len, "%.3g beats", beats);
    return true;
}

// The VCA's level for an envelope x volume, against its level at full (notes §15)
static double vca_db_gain(double x) {
    return p2_vca_gain(x) / p2_vca_gain(1.0);
}

static bool p2_param_units(uint32_t id, const double * values, char * out, size_t len) {
    double dial = round(values_plain(values, id));

    switch (id) {
        case kP2ParamOsc1Semitone:
        case kP2ParamOsc2Semitone:
        case kP2ParamOsc3Semitone:
            return synthlib_signed_text(dial, 0, "st", out, len);

        case kP2ParamOsc1Detune:
        case kP2ParamOsc2Detune:
        case kP2ParamOsc3Detune:      // notes §9: 1/256 semitone units, DETUNE_PITCH_PER_STEP a step
            return synthlib_signed_text((dial - 64.0) * DETUNE_PITCH_PER_STEP * 100.0 / 256.0, 1, "ct", out, len);

        case kP2ParamUnisonDetune:    // notes §21: between neighbouring copies
            snprintf(out, len, "%.1f ct", dial * UNISON_SPACING * 100.0 / 256.0);
            return true;

        case kP2ParamCutoff:
            return synthlib_hz_text(p2_filter_oscillation_hz(dial), out, len);

        case kP2ParamEnvFAttack:
        case kP2ParamEnvAAttack:
            return synthlib_ms_text(1000.0 * p2_env_attack_seconds(dial), out, len);

        case kP2ParamEnvFDecay:
        case kP2ParamEnvFRelease:
        case kP2ParamEnvADecay:
        case kP2ParamEnvARelease:
            return synthlib_ms_text(1000.0 * p2_env_decay_seconds(dial), out, len);

        case kP2ParamEnvFSustain:
            snprintf(out, len, "%.0f %%", 100.0 * p2_env_sustain_level(dial));
            return true;

        case kP2ParamEnvASustain:
            return synthlib_db_text(vca_db_gain(p2_env_sustain_level(dial)), out, len);

        case kP2ParamVolume:
            return synthlib_db_text(vca_db_gain(dial / 127.0), out, len);

        case kP2ParamMaster:          // notes §19: the square
            return synthlib_db_text((dial / 127.0) * (dial / 127.0), out, len);

        case kP2ParamLfo1Speed:

            if (lround(values_plain(values, kP2ParamLfo1Shape)) >= P2_LFO_SYNCED_FROM) {
                return beats_text(p2_lfo_beats(dial), out, len);
            }
            return synthlib_hz_text(p2_lfo_hz(dial), out, len);

        case kP2ParamLfo2Speed:
            return synthlib_hz_text(p2_lfo_hz(dial), out, len);

        case kP2ParamLfo2Delay:       // notes §14
            return synthlib_ms_text(LFO2_DELAY_MS_PER_STEP2 * dial * dial, out, len);

        case kP2ParamBendUp:
        case kP2ParamBendDown:
            snprintf(out, len, "%.0f st", dial);
            return true;

        case kP2ParamMasterTune:
            snprintf(out, len, "%.0f Hz", dial);
            return true;

        default:
            return false;
    }
}

static bool p2_param_text(const tSynthLibPluginDesc * desc, void * inst, uint32_t id, double value, char * out, size_t len) {
    const char *const * names = (id < kP2ParamCount) ? p2_param_names(id) : NULL;

    (void)desc;

    if ((id == kP2ParamProgram) && (inst != NULL)) {   // the stored sound a program change would load (the MPC lists these)
        snprintf(out, len, "%s", preset_banks_name(p2_presets(), p2_patch_program_number(plain_int((const tP2Plugin *)inst, kP2ParamBank), (int)lround(value * 127.0))));
        return true;
    }

    if ((names == NULL) && (id < kP2ParamCount)) {   // notes §74: in its unit
        double values[kP2ParamCount];

        for (uint32_t i = 0; i < kP2ParamCount; i++) {
            values[i] = (inst != NULL) ? ((const tP2Plugin *)inst)->param[i] : gP2Params[i].defaultNormalized;
        }

        values[id] = value;

        if (p2_param_units(id, values, out, len)) {
            return true;
        }
    }

    if (names == NULL) {
        return false;
    }
    long entry = lround(value * (gP2Params[id].plainMax - gP2Params[id].plainMin));

    snprintf(out, len, "%s", names[(entry < 0) ? 0 : entry]);
    return true;
}

#ifndef P2_NO_EDITOR
// ---- the editor ---------------------------------------------------------------------------------

// A dump's name as the panel shows it: the trailing spaces that pad it to 14 dropped
static void set_sound_name(tP2Plugin * p, const char * name) {
    size_t n;

    snprintf(p->soundName, sizeof(p->soundName), "%s", name);
    n = strlen(p->soundName);

    while ((n > 0) && (p->soundName[n - 1] == ' ')) {
        p->soundName[--n] = '\0';
    }
}

static void p2_load_patch(void * user, const char * path);
static bool p2_save_patch(void * user, const char * path);
static void p2_init_patch(void * user);
static void p2_edit_param(void * user, uint32_t id, double normalized);
static const char * p2_sound_name(void * user);
static void p2_rename(void * user, const char * name);
static int p2_send_to_hardware(void * user);
static int p2_store_to_hardware(void * user, int number);
static void p2_load_preset(void * user, int number);
static bool p2_store_preset(void * user, int number);
static int p2_backup_start(void * user);
static void p2_backup_cancel(void * user);

static const tP2PatchHost gPatchHost = {
    .sound  = {
        .loadFile = p2_load_patch, .loadPreset = p2_load_preset, .save   = p2_save_patch, .storePreset = p2_store_preset,
        .init     = p2_init_patch, .name       = p2_sound_name,  .rename = p2_rename,
    },
    .edit   = p2_edit_param, .send = p2_send_to_hardware,
    .backup = p2_backup_start, .cancelBackup = p2_backup_cancel, .storeToHardware = p2_store_to_hardware,
};

static void p2_panel_init(void) {
    p2_draw_init(gP2Pages, gP2PageCount, p2_param_units, NULL);

    for (uint32_t i = 0; i < kP2ParamCount; i++) {
        synthlib_panel_ui_set_default(gP2Params[i].id, gP2Params[i].defaultNormalized);
    }

    synthlib_panel_ui_set_unity(kP2ParamFilterKeytrack, 96, 127);   // draw notes §17

    p2_draw_set_host(&gPatchHost);
}

// What a sound carries: everything but the plug-in's own settings and the program change's two
static bool sound_param(uint32_t id) {
    return (id != kP2ParamVoices) && (id != kP2ParamSameNote) && (id != kP2ParamOversample) && (id != kP2ParamAnomalies) && (id != kP2ParamHiss) && (id != kP2ParamThump) && (id != kP2ParamHeadroom) && (id != kP2ParamAftertouch) && (id != kP2ParamHwLink) && (id != kP2ParamHwEngine) && (id != kP2ParamHwNotes) && (id < kP2ParamReceiveCc)
           && (id != kP2ParamHwChannel) && (id != kP2ParamMaster) && (id != kP2ParamMasterTune) && (id != kP2ParamTranspose)
           && (id != kP2ParamControlX) && (id != kP2ParamControlXIn)
           && (id != kP2ParamProgram) && (id != kP2ParamBank) && ((id < kP2ParamPitchBend) || (id > kP2ParamSustain));
}

// notes §62: a loaded sound's value into the engine now, while the fade holds it silent, as well as to the host - the
// host's copy comes back a block or more later on VST3, and on an Audio Unit only once the main thread is free, so
// waiting for it let the fade open on the old sound and the new values land after it, one by one. A sound
// parameter's setter does nothing more than store it; the audio thread retunes the oscillators each control tick
static void load_value(void * user, uint32_t id, double normalized) {
    ((tP2Plugin *)user)->param[id] = normalized;
    synthlib_plugin_param_edited(user, id, normalized);
}

static void p2_edit_param(void * user, uint32_t id, double normalized) {
    synthlib_plugin_param_edited(user, id, normalized);
}

static const char * p2_sound_name(void * user) {
    return ((tP2Plugin *)user)->soundName;
}

// notes §24: the name only - written to a file at the next save
static void p2_rename(void * user, const char * name) {
    set_sound_name((tP2Plugin *)user, name);
}

// notes §23: every sound parameter to its default; the next save has no dump to keep bytes from
static void p2_init_patch(void * user) {
    tP2Plugin * p = (tP2Plugin *)user;

    synthlib_swap_fade_begin(&p->fade);   // notes §62: Init changes the whole sound too

    for (uint32_t id = 0; id < kP2ParamCount; id++) {
        if (sound_param(id)) {
            load_value(user, id, gP2Params[id].defaultNormalized);
        }
    }

    p->haveBase     = false;
    p->patchPath[0] = '\0';
    p->preset       = 0;
    atomic_store(&p->programShown, 0);
    set_sound_name(p, "INIT");
    synthlib_swap_fade_end(&p->fade);
}

// The sound as it is now, as a dump: the host's values over the dump it came from
static void current_dump(void * user, const char * path, uint8_t dump[P2_DUMP_LENGTH]) {
    tP2Plugin * p = (tP2Plugin *)user;
    double      values[kP2ParamCount];
    char        name[P2_SOUND_NAME_LENGTH + 1];

    for (uint32_t id = 0; id < kP2ParamCount; id++) {
        values[id] = synthlib_plugin_param_value(user, id);
    }

    if (p->soundName[0] != '\0') {
        snprintf(name, sizeof(name), "%s", p->soundName);
    } else {
        pv_dump_name_from_path(path, name, P2_SOUND_NAME_LENGTH);
    }
    p2_patch_to_syx(values, p->haveBase ? p->baseDump : NULL, name, dump);
}

static bool p2_save_patch(void * user, const char * path) {
    tP2Plugin * p = (tP2Plugin *)user;
    char        name[P2_SOUND_NAME_LENGTH + 1];
    uint8_t     dump[P2_DUMP_LENGTH];

    current_dump(user, path, dump);
    memcpy(name, dump + 7 + P2_SOUND_NAME_OFFSET, P2_SOUND_NAME_LENGTH);
    name[P2_SOUND_NAME_LENGTH] = '\0';

    if (!p2_patch_save_file(path, dump)) {
        synthlib_log_line("could not write %s", path);
        return false;
    }
    memcpy(p->baseDump, dump, sizeof(dump));
    p->haveBase                = true;
    snprintf(p->patchPath, sizeof(p->patchPath), "%s", path);
    synthlib_log_line("saved \"%s\" to %s", name, path);
    return true;
}

// notes §16: a .syx chosen on the panel - every parameter the sound carries, through the host, so the change
// is one the host sees (automation, undo) and the processor receives
static void p2_load_patch_now(void * user, const char * path);

static void p2_load_patch(void * user, const char * path) {
    synthlib_undo_label_current("Load Patch");   // SynthLib synthlibUndo notes §5

    tP2Plugin * p = (tP2Plugin *)user;

    synthlib_swap_fade_begin(&p->fade);
    p2_load_patch_now(user, path);
    synthlib_swap_fade_end(&p->fade);
}

static void p2_load_patch_now(void * user, const char * path) {
    double values[kP2ParamCount];
    char   name[P2_SOUND_NAME_LENGTH + 1];

    for (uint32_t id = 0; id < kP2ParamCount; id++) {
        values[id] = synthlib_plugin_param_value(user, id);
    }

    if (!p2_patch_load_file(path, values, name)) {
        synthlib_log_line("not a Pulse 2 sound dump: %s", path);
        return;
    }

    for (uint32_t id = 0; id < kP2ParamCount; id++) {
        if (sound_param(id)) {
            load_value(user, id, values[id]);
        }
    }

    ((tP2Plugin *)user)->haveBase = p2_patch_read_dump(path, ((tP2Plugin *)user)->baseDump);
    snprintf(((tP2Plugin *)user)->patchPath, sizeof(((tP2Plugin *)user)->patchPath), "%s", path);
    set_sound_name((tP2Plugin *)user, name);
    ((tP2Plugin *)user)->preset   = 0; // notes §48: a file is not a preset until it is stored to one
    atomic_store(&((tP2Plugin *)user)->programShown, 0);
    synthlib_log_line("loaded \"%s\" from %s", name, path);
}

// notes §48: a preset chosen on the panel (by number, Prev/Next, Revert) - as a file is, from the cache
static void p2_load_preset_now(void * user, int number);

static void p2_load_preset(void * user, int number) {
    synthlib_undo_label_current("Load Preset");   // SynthLib synthlibUndo notes §5

    tP2Plugin * p = (tP2Plugin *)user;

    synthlib_swap_fade_begin(&p->fade);
    p2_load_preset_now(user, number);
    synthlib_swap_fade_end(&p->fade);
}

static void p2_load_preset_now(void * user, int number) {
    tP2Plugin * p = (tP2Plugin *)user;
    double      values[kP2ParamCount];
    char        name[P2_SOUND_NAME_LENGTH + 1];
    uint8_t     dump[P2_DUMP_LENGTH];

    if ((number < 1) || (number > P2_PATCH_SLOTS)) {
        return;
    }
    preset_banks_refresh(p2_presets());

    if (number == P2_RANDOM_SLOT) {       // p2Patch notes §8
        p2_random_sound(&p->randomSeed, p->randomDump);
        memcpy(dump, p->randomDump, P2_DUMP_LENGTH);
    } else {
        memcpy(dump, preset_banks_single(p2_presets(), number), P2_DUMP_LENGTH);
    }

    for (uint32_t id = 0; id < kP2ParamCount; id++) {
        values[id] = synthlib_plugin_param_value(user, id);
    }

    if (!p2_patch_from_syx(dump, P2_DUMP_LENGTH, values, name)) {
        return;
    }

    for (uint32_t id = 0; id < kP2ParamCount; id++) {
        if (sound_param(id)) {
            load_value(user, id, values[id]);
        }
    }

    load_value(user, kP2ParamVoices, voices_normalized(preset_banks_extra(p2_presets(), number)));
    memcpy(p->baseDump, dump, P2_DUMP_LENGTH);
    p->haveBase     = true;
    p->patchPath[0] = '\0';
    p->preset       = number;
    atomic_store(&p->programShown, number);
    set_sound_name(p, name);
}

// notes §48: the sound as it is now into preset n - the file and the cache, which program changes then play
static bool p2_store_preset(void * user, int number) {
    tP2Plugin * p = (tP2Plugin *)user;
    uint8_t     dump[P2_DUMP_LENGTH];

    current_dump(user, "", dump);

    if (!preset_banks_store_extra(p2_presets(), number, dump, host_voices(user))) {
        synthlib_log_line("could not store P%03d to %s", number, p2_presets_path());
        return false;
    }
    memcpy(p->baseDump, preset_banks_single(p2_presets(), number), P2_DUMP_LENGTH);
    p->haveBase = true;
    p->preset   = number;
    atomic_store(&p->programShown, number);
    synthlib_log_line("stored \"%s\" to P%03d", p->soundName, number);
    return true;
}

// notes §48: edited since its recall or store - the sound's bytes against the preset's, address and checksum aside
static bool preset_edited(tP2Plugin * p, void * user) {
    uint8_t now[P2_DUMP_LENGTH], stored[P2_DUMP_LENGTH];

    if (p->preset == 0) {
        return false;
    }
    current_dump(user, "", now);

    if (p->preset == P2_RANDOM_SLOT) {   // p2Patch notes §8: against the random sound it made, not the slot
        memcpy(stored, p->randomDump, P2_DUMP_LENGTH);
    } else {
        memcpy(stored, preset_banks_single(p2_presets(), p->preset), P2_DUMP_LENGTH);
    }
    return (memcmp(now + 7, stored + 7, P2_DUMP_LENGTH - 9) != 0) || (host_voices(user) != preset_banks_extra(p2_presets(), p->preset));
}

// ---- the instrument, over USB MIDI (notes §41) --------------------------------------------------

#define HW_RETRY_S             (2.0)
#define HW_DUMP_INTERVAL       (0.1) // seconds between dumps while something without a CC is moving
#define HW_CHANGES_FOR_DUMP    (8)   // more changes than this at once (a new sound) go as one dump
#define HW_PROGRAM_SETTLE      (0.4) // seconds the instrument takes to load a program before the dump may follow

// The parameters the instrument takes by CC, as the measurement rig drives it
static const struct {
    uint32_t id;
    uint8_t  cc;
} kHwCc[] = {
    {kP2ParamOsc1Shape,       34}, {kP2ParamOsc1Width,   35}, {kP2ParamOsc1Semitone,     70}, {kP2ParamOsc1Detune,      71},
    {kP2ParamOsc1Keytrack,    73}, {kP2ParamOsc1Level,   45}, {kP2ParamOsc2Shape,        38}, {kP2ParamOsc2Width,       39},
    {kP2ParamOsc2Semitone,    36}, {kP2ParamOsc2Detune,  37}, {kP2ParamOsc2Keytrack,     40}, {kP2ParamOsc2Level,       46},
    {kP2ParamOsc3Shape,       44}, {kP2ParamOsc3Routing, 72}, {kP2ParamOsc3Semitone,     42}, {kP2ParamOsc3Detune,      43},
    {kP2ParamOsc3Sync,        41}, {kP2ParamOsc3Level,   47}, {kP2ParamNoiseLevel,       48}, {kP2ParamCutoff,          50},
    {kP2ParamResonance,       56}, {kP2ParamFilterType,  49}, {kP2ParamFilterEnvAmount,  52}, {kP2ParamFilterKeytrack,  51},
    {kP2ParamFilterVelocity,  53}, {kP2ParamDrive,       76}, {kP2ParamDriveCurve,       77}, {kP2ParamPan,             59},
    {kP2ParamVolume,          57}, {kP2ParamAmpVelocity, 58}, {kP2ParamEnvFAttack,       14}, {kP2ParamEnvFDecay,       15},
    {kP2ParamEnvFSustain,     16}, {kP2ParamEnvFRelease, 17}, {kP2ParamEnvFLoop,         74}, {kP2ParamEnvFTrigger,     29},
    {kP2ParamEnvAAttack,      18}, {kP2ParamEnvADecay,   19}, {kP2ParamEnvASustain,      20}, {kP2ParamEnvARelease,     21},
    {kP2ParamEnvALoop,        75}, {kP2ParamEnvATrigger, 31}, {kP2ParamGlideRate,         5}, {kP2ParamGlideMode,       62},
    {kP2ParamArpActive,       79}, {kP2ParamArpRange,    80}, {kP2ParamArpTempo,         81}, {kP2ParamArpClock,        82},
    {kP2ParamArpMode,         83}, {kP2ParamArpStep,     84}, {kP2ParamArpSwing,         85}, {kP2ParamArpDelay,        86},
    {kP2ParamArpLength,       87}, {kP2ParamArpAccent,   88}, {kP2ParamUnisonDetune,    102}, {kP2ParamOsc1Fade,       103},
    {kP2ParamOsc2Fade,       104},
};

static int hw_cc(uint32_t id) {
    for (size_t i = 0; i < (sizeof(kHwCc) / sizeof(kHwCc[0])); i++) {
        if (kHwCc[i].id == id) {
            return kHwCc[i].cc;
        }
    }

    return -1;
}

#define CLIP_HOLD_S    (1.5)

static int p2_send_to_hardware(void * user) {
    tP2Plugin *     p         = (tP2Plugin *)user;
    bool            temporary = p->hwLock < 0;     // notes §49: a one-off send holds it only while it sends
    uint8_t         dump[P2_DUMP_LENGTH];
    tHardwareResult result;

    if (!hardware_link_claim(&p->hwLock)) {
        return (int)eHardwareBusy;
    }
    current_dump(user, p->patchPath, dump);
    result = p2_hardware_send_to_edit_buffer(dump);

    if (temporary) {
        hardware_link_release(&p->hwLock);
    }
    return (int)result;
}

// Store Sound to Pulse 2 Slot: the sound as it is now, as one dump addressed to P<number> - one flash write on the
// instrument (p2Hardware notes §2; P500 is refused there). Not while a backup is asking; the lock as a one-off send
static int p2_store_to_hardware(void * user, int number) {
    tP2Plugin *     p         = (tP2Plugin *)user;
    bool            temporary = p->hwLock < 0;
    uint8_t         dump[P2_DUMP_LENGTH];
    tHardwareResult result;

    if (p->backingUp || !hardware_link_claim(&p->hwLock)) {
        return (int)eHardwareBusy;
    }
    current_dump(user, p->patchPath, dump);
    result = p2_hardware_store_to_slot(dump, number);

    if (temporary) {
        hardware_link_release(&p->hwLock);
    }

    if (result == eHardwareSent) {
        synthlib_log_line("stored \"%s\" to the Pulse 2's P%03d", p->soundName, number);
    }
    return (int)result;
}

// notes §41: run from the editor's frame - every sound parameter that moved since the last send goes by its CC,
// or, if it has none (or a whole new sound arrived), the sound goes as one edit-buffer dump, at most every 0.1 s
static void hardware_follow(tP2Plugin * p, void * user) {
    tHardwareResult result  = eHardwareSent;
    uint8_t         ccs[kP2ParamCount][3];
    int             ccCount = 0;
    int             changes = 0;
    int             channel = (int)lround(synthlib_plugin_param_value(user, kP2ParamHwChannel) * 15.0);

    if (p->backingUp) {          // notes §50: the instrument is busy answering; Link catches up afterwards
        p->hwValid = false;
        return;
    }

    if (synthlib_plugin_param_value(user, kP2ParamHwLink) < 0.5) {
        p->hwValid   = false;
        p->hwBusy    = false;
        p->hwMissing = false;
        hardware_link_release(&p->hwLock);
        return;
    }
    // notes §49: Link on but the instrument is another instance's - idle until it is free, then all of the sound
    p->hwBusy     = !hardware_link_claim(&p->hwLock);

    if (p->hwBusy) {
        p->hwValid = false;
        return;
    }

    if (p->hwMissing && (synthlib_now_seconds() < p->hwRetryAt)) {
        return;
    }
    p->hwDumpDue |= !p->hwValid;

    // notes §41: a sound from the library goes as its program change too, so the instrument shows its number; the
    // dump follows once the instrument has loaded it, and carries any edits
    int number = p->preset;

    if (!p->hwValid) {
        p->hwProgram = 0;
    }

    if ((number > 0) && (number != p->hwProgram)) {
        uint8_t change[5] = {(uint8_t)(0xB0 | channel), 32, (uint8_t)((number - 1) / 100), (uint8_t)(0xC0 | channel), (uint8_t)((number - 1) % 100)};

        result             = hardware_link_send(change, sizeof(change));
        synthlib_log_line("Link: P%03d as bank %d program %d on channel %d (result %d)", number, change[2], change[4], channel + 1, (int)result);
        p->hwProgram       = number;
        p->hwDumpDue       = true;
        p->hwDumpNotBefore = synthlib_now_seconds() + HW_PROGRAM_SETTLE;
    }

    for (uint32_t id = 0; id < kP2ParamCount; id++) {
        double v    = synthlib_plugin_param_value(user, id);

        if (!sound_param(id) || (p->hwValid && (v == p->hwSent[id]))) {
            continue;
        }
        int    cc   = hw_cc(id);
        int    byte = p2_patch_param_byte(id, v);

        p->hwSent[id] = v;
        changes++;

        if ((cc < 0) || (byte < 0)) {
            p->hwDumpDue = true;
        } else {
            ccs[ccCount][0] = (uint8_t)(0xB0 | channel);
            ccs[ccCount][1] = (uint8_t)cc;
            ccs[ccCount][2] = (uint8_t)byte;
            ccCount++;
        }
    }

    p->hwValid    = true;
    p->hwDumpDue |= (changes > HW_CHANGES_FOR_DUMP);

    if (p->hwDumpDue) {
        if (((synthlib_now_seconds() - p->hwLastDump) >= HW_DUMP_INTERVAL) && (synthlib_now_seconds() >= p->hwDumpNotBefore)) {
            result        = (tHardwareResult)p2_send_to_hardware(user);
            synthlib_log_line("Link: sound dump sent (result %d), sound from %s, file number %d, last program sent %d",
                              (int)result, p->patchPath, number, p->hwProgram);
            p->hwDumpDue  = false;
            p->hwLastDump = synthlib_now_seconds();
        }
    } else if (result == eHardwareSent) {
        for (int i = 0; (i < ccCount) && (result == eHardwareSent); i++) {
            result = hardware_link_send(ccs[i], 3);
        }
    }

    // Link stays on: the instrument may only be switched off, and gets all of the sound when it answers
    if (result != eHardwareSent) {
        synthlib_log_line("Link: no instrument (result %d), again in %g s", (int)result, HW_RETRY_S);
        p->hwValid   = false;
        p->hwRetryAt = synthlib_now_seconds() + HW_RETRY_S;

        if (!p->hwMissing && ((synthlib_now_seconds() - p->panelAt) < 0.5)) {    // told once, and only with the window open
            p2_draw_hardware_problem((int)result);
        }
        p->hwMissing = true;
    } else if (p->hwValid && !p->hwDumpDue) {
        p->hwMissing = false;
    }
}

#define PREF_HW_CHANNEL    "pulse2Channel"    // 1-16

// notes §46: the instrument's channel is the rig's, not the project's - kept in the prefs, given to each instance
static void hardware_channel_pref(tP2Plugin * p, void * user) {
    double value = synthlib_plugin_param_value(user, kP2ParamHwChannel);

    if (p->hwChannelKnown < 0.0) {
        long channel = prefs_get_int(PREF_HW_CHANNEL, 0);

        if ((channel >= 1) && (channel <= 16) && (value != (channel - 1) / 15.0)) {
            value = (channel - 1) / 15.0;
            synthlib_plugin_param_edited(user, kP2ParamHwChannel, value);
        }
        p->hwChannelKnown = value;
    } else if (value != p->hwChannelKnown) {
        p->hwChannelKnown = value;
        prefs_set_int(PREF_HW_CHANNEL, lround(value * 15.0) + 1);
    }
}

// notes §50: Backup Pulse 2 to Presets - the lock for its whole run, then all 500 stored at once
static int p2_backup_start(void * user) {
    tP2Plugin *     p    = (tP2Plugin *)user;
    bool            held = p->hwLock >= 0;
    tHardwareResult result;

    if (p->backingUp) {
        return (int)eHardwareBusy;
    }

    if (!hardware_link_claim(&p->hwLock)) {
        return (int)eHardwareBusy;
    }
    result        = p2_hardware_backup_start();

    if (result != eHardwareSent) {
        if (!held) {
            hardware_link_release(&p->hwLock);
        }
        return (int)result;
    }
    p->backingUp  = true;
    p->backupLock = !held;
    synthlib_log_line("backup started");
    return (int)eHardwareSent;
}

static void p2_backup_cancel(void * user) {
    if (((tP2Plugin *)user)->backingUp) {
        p2_hardware_backup_cancel();
    }
}

static void backup_follow(tP2Plugin * p) {
    static uint8_t dumps[P2_PATCH_SLOTS][P2_DUMP_LENGTH];
    int            asked, found;

    if (!p->backingUp) {
        return;
    }

    if (!p2_hardware_backup_poll(&asked, &found)) {
        p2_draw_set_backup(true, asked, found);
        return;
    }
    found        = p2_hardware_backup_take(dumps);
    p->backingUp = false;

    if (p->backupLock) {
        hardware_link_release(&p->hwLock);
    }
    p2_draw_set_backup(false, asked, found);
    synthlib_log_line("backup finished: %d asked, %d sounds", asked, found);
    p2_draw_backup_done(found, (found > 0) && preset_banks_store_all(p2_presets(), dumps[0], P2_PATCH_SLOTS));
}

// notes: a plain-text channel, off until /tmp/pulse2alike-backdoor exists
static double bd_get(void * user, uint32_t id) {
    return p2_get_param(user, id);
}

static void bd_set(void * user, uint32_t id, double normalized) {
    p2_set_param(user, id, normalized);
    synthlib_plugin_param_edited(user, id, normalized);
}

static bool bd_text(void * user, uint32_t id, double normalized, char * out, size_t len) {
    return p2_param_text(NULL, user, id, normalized, out, len);
}

static bool bd_preset(void * user, int number) {
    p2_load_preset(user, number);
    return true;
}

static const tSynthLibBackdoor gBackdoor = {
    .params = gP2Params,     .count  = kP2ParamCount,
    .get    = bd_get,        .set    = bd_set,       .text  = bd_text,
    .name   = p2_sound_name, .rename = p2_rename,
    .preset = bd_preset,     .save   = p2_save_patch,.init  = p2_init_patch,
};

// a program change: the panel names it, and a save keeps its dump's bytes
static void program_follow(tP2Plugin * p) {
    int number = atomic_load(&p->programShown);

    if ((number != 0) && (number != p->preset)) {
        set_sound_name(p, (number == P2_RANDOM_SLOT) ? "RANDOM" : preset_banks_name(p2_presets(), number));

        if (number == P2_RANDOM_SLOT) {
            memcpy(p->baseDump, p->randomDump, P2_DUMP_LENGTH);
        } else {
            memcpy(p->baseDump, preset_banks_single(p2_presets(), number), P2_DUMP_LENGTH);
        }
        p->haveBase     = true;
        p->patchPath[0] = '\0';
        p->preset       = number;
    }
}

// About 30 times a second, window or not, so a project's sound reaches the instrument as it opens
static void link_tick(void * inst) {
    tP2Plugin * p = (tP2Plugin *)inst;

    if (synthlib_plugin_param_value(inst, kP2ParamAnomalies) < 0.5) {   // notes §80: a project from when it was a switch, Off
        synthlib_plugin_param_edited(p, kP2ParamAnomalyAmount, 0.0);
        synthlib_plugin_param_edited(p, kP2ParamAnomalies, 1.0);
    }
    p->hwTicks = (synthlib_plugin_param_value(inst, kP2ParamHwLink) >= 0.5) ? (p->hwTicks + 1) : 0;

    if ((p->hwTicks > 0) && (p->hwTicks < 5)) {
        return;     // a project's state may still be coming in
    }

    if (p->hwTicks > 0) {
        program_follow(p);
        hardware_channel_pref(p, inst);
    }
    hardware_follow(p, inst);
    synthlib_hardware_notes_tick(&p->hwNotes, (p->hwLock >= 0) && (synthlib_plugin_param_value(inst, kP2ParamHwNotes) >= 0.5),
                                 (int)lround(synthlib_plugin_param_value(inst, kP2ParamHwChannel) * 15.0));
}

static void p2_panel_sync(void * user) {
    synthlib_backdoor_poll("pulse2alike", &gBackdoor, user);
    tP2Plugin * p = (tP2Plugin *)user;

    preset_panel_set_user(user);

    if (atomic_exchange(&p->clipped, false)) {
        p->clipUntil = synthlib_now_seconds() + CLIP_HOLD_S;
    }
    p2_draw_set_clip(synthlib_now_seconds() < p->clipUntil);
    p2_draw_set_taps(&p->tap, &p->tap);

    if (atomic_exchange(&p->startPreset, false)) {   // notes §48: no audio block yet - the editor loads it
        p2_load_preset_now(user, 1);
    }

    // notes §48: another process's store shows within a second
    if ((synthlib_now_seconds() - p->presetsChecked) >= 1.0) {
        p->presetsChecked = synthlib_now_seconds();
        (void)preset_banks_refresh(p2_presets());
    }
    program_follow(p);
    preset_panel_set_file(p->patchPath, 0);      // notes §24: this instance's, every sync
    preset_panel_set_preset(p->preset, preset_edited(p, user));
    hardware_channel_pref(p, user);
    backup_follow(p);
    p2_draw_set_link_busy(p->hwBusy);
    synthlib_panel_ui_set_effect(p->through.on, kP2ParamHwEngine);
    p2_draw_set_link_missing(p->hwMissing);
    p->panelAt = synthlib_now_seconds();

    synthlib_panel_ui_sync(user);
}

static const tSynthLibPanel gPanel = {
    .canvasWidth  = P2_CANVAS_W,
    .init         = p2_panel_init,
    .sync         = p2_panel_sync,
    .frame        = synthlib_panel_ui_frame,
    .press        = synthlib_panel_ui_press,
    .dragBy       = synthlib_panel_ui_drag_by,
    .keepsPointer = synthlib_panel_ui_keeps_pointer,
    .dragTo       = synthlib_panel_ui_drag_to,
    .release      = synthlib_panel_ui_release,
    .scroll       = synthlib_panel_ui_scroll,
    .key          = synthlib_panel_ui_key,
    .pointer      = p2_draw_set_mouse,
    .menuActive   = synthlib_panel_ui_menu_active,
};

static void * p2_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height) {
    (void)desc;
    return synthlib_panel_view_create(&gPanel, inst, width, height);
}

#endif // P2_NO_EDITOR

// notes §78: what the host plays, to the plug-in and to the linked instrument
static void p2_host_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    synthlib_hardware_notes_key(&((tP2Plugin *)inst)->hwNotes, note, velocity, sampleOffset);
    (void)channel;
    note_queue_add(&((tP2Plugin *)inst)->queue, inst, play_event, (tNoteEvent){eNoteOn, note, velocity, sampleOffset, 0u});
}

static void p2_host_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    synthlib_hardware_notes_key(&((tP2Plugin *)inst)->hwNotes, note, 0.0f, sampleOffset);
    (void)channel;
    note_queue_add(&((tP2Plugin *)inst)->queue, inst, play_event, (tNoteEvent){eNoteOff, note, velocity, sampleOffset, 0u});
}

static void p2_host_set_param(void * inst, uint32_t id, double normalized) {
    if (id < kP2ParamCount) {
        synthlib_hardware_notes_control(&((tP2Plugin *)inst)->hwNotes, &gP2Params[id], normalized);
    }
    p2_set_param(inst, id, normalized);
}

// Shared noteQueue notes §4: the performance controllers at their own frames, the rest at once
static void p2_host_param_points(void * inst, uint32_t id, const tSynthLibParamPoint * points, uint32_t count) {
    tP2Plugin * p = (tP2Plugin *)inst;

    if ((count == 0u) || (id >= kP2ParamCount)) {
        return;
    }
    synthlib_hardware_notes_points(&p->hwNotes, &gP2Params[id], points, count);

    if ((id >= kP2ParamPitchBend) && (id <= kP2ParamSustain)) {
        note_queue_points(&p->queue, inst, play_event, id, points, count);
    } else {
        p2_set_param(inst, id, points[count - 1u].value);
    }
}

static void p2_host_poly_pressure(void * inst, uint8_t channel, uint8_t note, float pressure, uint32_t sampleOffset) {
    synthlib_hardware_notes_pressure(&((tP2Plugin *)inst)->hwNotes, note, pressure, sampleOffset);
    (void)channel;
    note_queue_add(&((tP2Plugin *)inst)->queue, inst, play_event, (tNoteEvent){eNotePressure, note, pressure, sampleOffset, 0u});
}

static const tSynthLibBus        gOutputs[1] = {{"Out", 2, false, true}};
static const tSynthLibBus        gInputs[1]  = {{"Side-chain (EXT IN)", 2, true, false}};   // notes §65

static const tSynthLibPluginDesc gDescriptor = {
    .name               = "Pulse2Alike",
    .vendor             = "Chris Purusha",
    .url                = "https://github.com/chrispurusha/AllAlike",
    .email              = "",
    .version            = P2A_VERSION_STRING,

    .isInstrument       = true,
    .vst3SubCategory    = "Instrument|Synth",
    .inputs             = gInputs,
    .numInputs          =                                          1,
    .outputs            = gOutputs,
    .numOutputs         =                                          1,
    .wantsMidiIn        = true,
    .wantsTransport     = true,   // notes §73: the host tempo and song position
    .wantsBypass        = true,

    .vst3ProcessorUid   = gProcessorUid,
    .vst3ControllerUid  = gControllerUid,
    .auType             = P2A_AU_TYPE,
    .auSubType          = P2A_AU_SUBTYPE,
    .auManufacturer     = P2A_AU_MANUFACTURER,
    .auVersion          = P2A_AU_VERSION,
    .auBundleId         = P2A_AU_BUNDLE_ID,

    .params             = gP2Params,
    .numParams          = kP2ParamCount,
#ifndef P2_NO_EDITOR
    .editorDefaultWidth = P2_CANVAS_W,
    .editorMinWidth     = P2_CANVAS_W * 0.75,
    .editorMaxWidth     = P2_CANVAS_W * 2.0,
    .editorAspect       = P2_CANVAS_W / P2_CANVAS_H,
#endif

    .cb                 = {
        .create        = p2_create,
        .destroy       = p2_destroy,
        .prepare       = p2_prepare,
        .setActive     = p2_set_active,
        .setProcessing = p2_set_processing,
        .reset         = p2_let_go,
        .process       = p2_process_or_mute,
        .noteOn        = p2_host_note_on,
        .noteOff       = p2_host_note_off,
        .polyPressure  = p2_host_poly_pressure,
        .setParam      = p2_host_set_param,
        .paramPoints   = p2_host_param_points,
        .getParam      = p2_get_param,
        .midiMapping   = p2_midi_mapping,
        .getState      = p2_get_state,
        .setState      = p2_set_state,
        .paramText     = p2_param_text,
#ifndef P2_NO_EDITOR
        .createView    = p2_create_view,
#endif
    }
};

SYNTHLIB_THROUGH_REGISTER(gDescriptor, "Pulse2Alike FX", gFxProcessorUid, gFxControllerUid, P2A_AU_FX_SUBTYPE, "pulse2alike")
