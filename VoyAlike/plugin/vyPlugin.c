/*
 * VoyAlike - a synthesizer inspired by the Moog Voyager, as a plug-in.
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
// Notes: Docs/code-notes/vyPlugin.md - "// notes §k" refers there.

#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "synthlibHeadroom.h"
#include "synthlibHardwareNotes.h"
#include "synthlibThrough.h"
#include "synthlibIdle.h"
#include "synthlibDeclick.h"
#include "synthlibUndo.h"
#include "synthlibPlugin.h"
#include "synthlibBackdoor.h"
#include "synthlibLog.h"
#include "synthlibSwapFade.h"
#include "synthlibSynthParts.h"
#include "vyDco.h"
#include "pvDump.h"
#include "vyVco.h"
#include "vyDrive.h"
#include "vyArp.h"
#include "vyFilter.h"
#include "vyEnv.h"
#include "vyLfo.h"
#include "vyDraw.h"
#include "vyParams.h"
#include "vyVoyager.h"
#include <unistd.h>
#include "synthlibCcIn.h"
#include "vyPatch.h"
#include "presetPanel.h"
#include "noteQueue.h"
#include "vyHardware.h"
#include "hardwareLinkMenu.h"
#include "synthlibPanelUi.h"
#include "synthlibTap.h"
#ifndef VY_NO_EDITOR
#include "synthlibPanelView.h"
#include "prefs.h"
#endif

// touch /tmp/voyalike-log, read /tmp/voyalike.log - see SynthLib's plugin/synthlibLog.h.

#ifndef VYA_VERSION_STRING
#define VYA_VERSION_STRING    "0.1.0"
#endif

#ifndef VYA_AU_VERSION
#define VYA_AU_VERSION    (0x00000100)
#endif

// THESE MAY NEVER CHANGE: a saved project finds the plug-in by them.
static const uint8_t gProcessorUid[16]    = {0xF2, 0xB1, 0xD0, 0xEE, 0x9F, 0x8B, 0x45, 0x1D, 0x82, 0x21, 0x8D, 0x58, 0xCE, 0x95, 0x44, 0x24};
static const uint8_t gControllerUid[16]   = {0xF0, 0x64, 0xDB, 0x4B, 0x38, 0x07, 0x43, 0x15, 0x92, 0x5F, 0x12, 0x53, 0xBD, 0x5B, 0x8B, 0x8F};
static const uint8_t gFxProcessorUid[16]  = {0x2A, 0x08, 0x05, 0x5A, 0xA2, 0xBF, 0x46, 0xEA, 0x92, 0x26, 0xAB, 0x0F, 0xED, 0xDA, 0x3A, 0x49};  // the effect: SynthLib's synthlibThrough
static const uint8_t gFxControllerUid[16] = {0x79, 0x76, 0x78, 0x1F, 0x5E, 0xB1, 0x44, 0x5D, 0xB9, 0x41, 0xCA, 0x9F, 0xB8, 0x9D, 0x5B, 0x0A};

#define FOUR_CC(a, b, c, d)    (((uint32_t)(a) << 24) | ((uint32_t)(b) << 16) | ((uint32_t)(c) << 8) | (uint32_t)(d))
#define VYA_AU_TYPE                      FOUR_CC('a', 'u', 'm', 'u')
#define VYA_AU_SUBTYPE                   FOUR_CC('V', 'y', 'A', 'l')
#define VYA_AU_FX_SUBTYPE                FOUR_CC('V', 'y', 'A', 'x')
#define VYA_AU_MANUFACTURER              FOUR_CC('C', 'P', 'u', 'r')
#define VYA_AU_BUNDLE_ID                 "com.chrispurusha.voyalike.au"

#define DCO_COUNT                        (3)
#define LEVEL_SILENT_BELOW               (4.42)  // notes §94: 570 of the Voyager's 16383 steps
#define ANOMALY_INSTRUMENT               (50.0)  // notes §131: the dial's middle, the instrument as measured
#define DRIFT_SECONDS                    (3.0)   // how long an oscillator takes to wander somewhere else
#define DRIFT_CENTS                      (0.3)   // how far, on a warm instrument
#define DRIFT_COLD_CENTS                 (9.0)   // and with the dial at its top
#define DRIFT_COLD_SPREAD                (5.0)
#define OSC2_TOP_STEPS                   (140.0) // vyVco notes §2
#define FM_FLOOR                         (-0.19) // notes §101: the FM goes no lower, in osc 1's own rate
#define FM_COUPLING_SECONDS              (0.16)
#define FM_MEAN_POINTS                   (128)
#define OSC_GAIN                         (1.059) // notes §63: osc 1 and 2, the same at every pitch
#define OSC3_VOYAGER_GAIN                (0.904) // notes §91: osc 3's cycle is in osc 1's units already
#define OSC3_LEVEL_FULL                  (1.20)  // notes §36: +1.6 dB at level 127
#define OSC3_LEVEL_EXPONENT              (1.0)   // notes §94
#define LEVEL_EXPONENT                   (1.0)   // notes §94
#define DETUNE_PITCH_PER_STEP            (2)     // 1/256 semitone units
#define NOTE_STACK_SIZE                  (16)
#define OVERSAMPLE_DEFAULT               (4)     // notes §33: the Oversampling setting picks 1, 2 or 4
#define DECIMATOR_TAPS                   (256)   // notes §5: the most, at 4x
#define DECIMATOR_TAPS_PER_FACTOR        (64)
// notes §79: the busses' depths at full amount - pitch measured (design §10), the rest the dial's half range until measured
#define GLIDE_SEMITONES_PER_S_AT_8192    (123.6) // notes §80
#define GLIDE_OCTAVES_PER_2048           (1.06)
#define GLIDE_EASE_SEMITONES             (0.67)  // notes §80: the rate is that law x tanh(distance / this)
#define BUS_PITCH_SEMITONES              (47.8)  // notes §79: peak, at full amount above the dead zone
#define BUS_SHAPE_LEAST                  (0.433) // notes §116: a shaping's gain - the least, how fast it grows, its limit
#define BUS_SHAPE_RATE                   (1.778)
#define BUS_SHAPE_SQUEEZE                (1.6)   // notes §109
#define BUS_SHAPE_ENV_FROM               (0.095) // the filter envelope's place on it, at nothing and over its whole height
#define BUS_SHAPE_ENV_SPAN               (0.899)
#define BUS_WHEEL_GAIN                   (0.90)  // notes §116: the Mod Wheel bus against the Pedal's
#define BUS_SQUARE_LEVEL                 (1.32)  // the LFO's square, up from nothing
#define BUS_SPACING_UNITS                (8826.0)
#define BUS_DEAD_ZONE                    (737.0) // notes §79: the amount below which a bus does nothing
#define OWN_WAVE_FROM                    (-2.0)  // notes §121: the voltages osc 3's bus can settle between, and how closely
#define OWN_WAVE_TO                      (1.5)
#define OWN_WAVE_STEP                    (0.02)
#define OWN_WAVE_CLOSE                   (0.002)
#define OWN_WAVE_TRIES                   (14)
#define BUS_ENV_CURVE                    (1.55)  // notes §100: an envelope as PGM source reads 1 - (1 - E)^this
#define BUS_ON_LEVEL                     (1.70)  // notes §100: On, and a full envelope, against the LFO's peak
#define POT_KEY_LOW                      (0.0)   // notes §81: the key source is the note over MIDI's range
#define POT_KEY_SPAN                     (127.0)
#define BUS_DIAL_UNITS                   (63.5)
#define BUS_PITCH_SINGLE                 (1.03)    // notes §79: osc 2 alone, against all three
#define BUS_PITCH_FLOOR                  (-1.036)  // notes §130: a bus moves a pitch no further, in units
#define BUS_PITCH_TOP                    (1.0)
#define BUS_WAVE_UNITS                   (102.4)   // notes §104: Wave's dial units for each unit of bus
#define BUS_LFO_UNITS                    (64.8)    // notes §104: LFO Rate's, and the most the bus takes it to
#define BUS_LFO_TOP                      (113.3)
#define BUS_LEVEL_GAIN                   (0.577)   // notes §104: a level destination's most, as a share of its dial
#define BUS_LEVEL_KNEE                   (0.232)
#define BUS_RESO_UNITS                   (34.6)    // notes §104: Resonance's dial units for each unit of bus
#define BUS_PAN_UP_DB                    (5.08)    // notes §104: the side the bus turns towards, and its knee
#define BUS_PAN_UP_KNEE                  (0.357)
#define BUS_PAN_DOWN_DB                  (-14.08)  // and the other side
#define BUS_PAN_DOWN_KNEE                (0.687)
#define BUS_CUTOFF_STEPS                 (49.8)    // notes §89, §98: peak, at full amount above the dead zone
#define BUS_CUTOFF_FLOOR                 (-58.8)   // notes §89: a bus pushes the cutoff no further: -4.0 octaves
#define BUS_CUTOFF_TOP                   (50.6)    // and +3.45
#define SMOOTH_SH_SECONDS                (0.05)
#define CONTROL_GLIDE_SECONDS            (0.015)   // notes §7
#define WAVE_MOD_SMOOTH_SECONDS          (0.001)   // notes §77: the Wave's modulation, across the 1 ms control ticks
#define CONTROL_TICK_SECONDS             (0.001)   // notes §10
#define LFO2_DELAY_MS_PER_STEP2          (2.0)     // notes §14: the wait is 2 x Delay^2 ms
#define LFO2_START_PHASE                 (0.5)
#define LFO2_NOTE_PHASE                  (0.25)    // notes §14: the triangle's bottom, going up
#define CONTROL_SMOOTH_SECONDS           (0.0003)
#define KEYTRACK_REFERENCE_NOTE          (64.0)    // measured: keytrack changes nothing at note 64
#define KEYTRACK_STEPS_PER_NOTE          (1.0755)  // notes §98: full KB Amount (96) is an octave per octave at the law's middle
#define ENV_CUTOFF_PER_UNIT              (1.349)   // notes §90, §98: cutoff steps per filter-env amount step from 64
#define OSC_INTO_FILTER                  (0.384)   // notes §4, §92, §96
#define SPACING_CV                       (0.676)   // notes §93: DUAL LP, Filter B's cutoff against A's, per step of Spacing
#define FILTER_OUT_TRIM                  (0.781)   // notes §92: 0.3 / OSC_INTO_FILTER, so what follows the filter sees the old levels
// notes §25: osc 3 as a control - AC coupled, then into the cutoff, osc 2's level or the drive
#define OSC3_TO_CUTOFF_STEPS             (125.0)   // per unit of osc 3 (+-1) at full level, fitted to P002
#define OSC3_TO_DRIVE                    (30.0)    // drive units per unit at full level, measured
#define OSC3_FB_GAIN                     (5.7)     // the drive's output back into the mixer, at full level: measured with a saw
#define FEEDTHROUGH_COUPLING_HZ          (3)       // notes §43
#define OSC_EVEN_COUPLING_HZ             (20.0)    // notes §44: the asymmetry's DC goes no further
#define OSC_EVEN                         (0.0)     // notes §44, §94: the Voyager's level stages add none
#define HW_UNITS                         (0.888)   // the engine's pre-VCA level in the instrument's output units at Volume 40
#define VOLUME_LAW_POWER                 (2.0)     // notes §99: Volume's gain, ((dial/127 - offset) / (1 - offset))^2
#define VOLUME_LAW_OFFSET                (0.07)
#define THUMP_LEAK                       (0.00552) // notes §103: the VCA's control in its output
#define THUMP_LOWPASS                    (0.00624)
#define THUMP_SECONDS                    (0.0563)
#define THUMP_ENV_POWER                  (1.25)
#define VCA_KICK                         (0.276)   // notes §102: the VCA's overshoot, per unit it rises
#define VCA_KICK_SECONDS                 (0.0076)
#define LEVEL_FEEDTHROUGH                (0.0)     // notes §43: osc level modulation leaking into the mix as DC
#define ROUTED_MIX_GAIN                  (1.8)     // notes §37: osc 3 routed away from the mix
#define MIX_SLEW_PER_SECOND              (15000.0) // notes §40: the filter input's slew, fitted to saws
#define CUTOFF_SUM_TOP                   (149.0)   // notes §86, §98: the summed cutoff goes past the dial's top, to 27 kHz
#define MIX_COUPLING_HZ                  (5.0)     // notes §37: the mix reaches the filter AC-coupled
#define LEVEL2_DEPTH_FULL                (4.02)    // notes §52: nepers per unit of osc 3, from osc 3's Level LEVEL2_DEPTH_FULL_AT up
#define LEVEL2_DEPTH_FULL_AT             (59.1)
#define LEVEL2_DEPTH_POWER               (2.73)    //   below it, (Level / LEVEL2_DEPTH_FULL_AT)^LEVEL2_DEPTH_POWER of it
#define LEVEL2_FROM                      (50.0)    //   and x (127 - it) / (osc 2's Level - it): a lower osc 2 swings further
#define LEVEL2_COUPLING_S                (0.0274)  //   the path's AC coupling, a time constant
#define LEVEL2_HEADROOM                  (-0.075)  //   nepers over Level 127's gain osc 2 can rise to,
#define LEVEL2_KNEE                      (3.94)    //   reached through a soft minimum this sharp
#define SYNC_READ_OFFSET                 (0.88)    // notes §22: synced, osc 2's wave read this far round its cycle
#define OSC3_COUPLING_HZ                 (14.0)
#define EXT_IN_GAIN                      (3.59)    // notes §65: the side-chain into osc 3's place, as EXT IN at INPUT GAIN 0, measured
#define EXT_IN_POLE_HZ                   (4800.0)  // notes §65: the EXT input rolls off, one pole, measured with noise
#define OUTPUT_GAIN                      (4.497)   // notes §19: the instrument's own level
#define FAULT_LEVEL                      (16.0)    // notes §47: 24 dB over full scale, far past any sound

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
#define MOD_SLOTS               (0)          // notes §124: the Pulse 2's matrix, no longer offered
#define MOD_DEPTH_PER_SQUARE    (1.0 / 32.0) // ±(amount − 64)² / 32 per unit of source, in the target's units: measured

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
#define eModMathFirst             (25)
#define DELAY_LINE_MS             (1024)

#define PARA8_VOICE_LEVEL         (0.29)     // notes §12: one voice against the same pulse played mono, measured
#define PARA4_VOICE_LEVEL         (0.243)
#define PARA_LOWPASS_HZ           (9000.0)   // notes §58
#define NOISE_FLOOR               (1e-5)     // about -100 dB: the analogue floor
#define NOISE_LEVEL               (46.3)     // notes §97: against the triangle, as on the Voyager
#define NOISE_REFERENCE_RATE      (768000.0) // notes §34: the internal rate NOISE_LEVEL was measured at
#define NOISE_BANDWIDTH_HZ        (22000.0)
#define NOISE_HIGH_PASS_HZ        (107.4)    // notes §97: the Voyager's noise colour
#define HISS_INTO_FILTER          (1.19e-3)  // notes §38: the instrument's hiss, measured against a saw
#define HISS_AFTER_FILTER         (2.03e-4)
#define FILTER_ENV_TIME_SCALE     (1.08)     // vyEnv notes §6
#define PULSE_LEVEL               (0.525)    // notes §30: a pulse against the saw, measured
#define DRIVE_GATE_FALL_S         (0.032)
#define DRIVE_GATE_LP_FROM        (4.0)      // notes §55: the cutoff the low-passes' gate opens from, measured
#define XPWM_SWING                (1.11)     // notes §8: X1/X3-PWM swing against osc 2's own pulse, measured
#define LFO_SLOW_SHAPES_FROM      (5)        // sSIN on: free-running, never restarted by a note

// notes §21: unison - 8 oscillators, detune × 1.25 / 256 semitone apart, symmetric about the note
#define UNISON_OSCS               (8)
#define UNISON_SPACING            (1.25)               // 1/256-semitone units per step of Unison Detune
#define UNISON_VOICE_GAIN         (0.27)               // each oscillator, so the eight sum near the measured level (notes §21)
#define UNISON_RESET_SPREAD       (0.6180339887498949) // notes §126: the unison oscillators' starts, a golden-ratio step apart
#define CLICK_UNISON              (3)                  // notes §126: declicks 0-2 are osc 1-3
#define CLICK_PARA                (4)
#define CLICK_COUNT               (5)
#define CLICK_HEARD_VCA           (1e-3)               // notes §126: below this a jump is left undeclicked

// notes §12: a paraphonic voice - one pulse (PARA-8) or two (PARA-4), fading on its own into the shared filter
#define PARA_VOICES_MAX           (8)
// notes §26: a released voice decays as a release stage of R - 5.5 - 0.61 (127 - Fade)
#define FADE_RELEASE_OFFSET       (5.5)
#define FADE_RELEASE_SLOPE        (0.61)
#define FADE_SILENT               (1e-4)
#define SHAPE_PARA8               (8)
#define KEYTRACK_OFF_NOTE         (60.0)     // notes §31
#define OSC3_KEYTRACK_OFF_NOTE    (61.3)     // notes §87
#define OSC3_FREQ_SWING           (57.4)     // notes §87: semitones over osc 3's whole Freq, KB Track off
#define OSC3_FREQ_SWING_KB        (14.52)    // notes §113: and on
#define FREQ_KNOB_MIDDLE          (0.065)    // notes §113
#define OSC2_FREQ_SWING           (14.52)    // notes §113
#define SHAPE_PARA4               (9)

typedef struct {
    int      note;          // -1 when free
    bool     held;
    double   fade;          // 0..1, osc 1's part
    double   fade2;         // osc 2's part, in PARA-4
    uint32_t order;         // when it was allocated
    tVyDco   a, b;
} tVyVoice;

#define POLY_VOICES_MAX      (32)         // notes §57
#define POLY_CHUNK           (512u)
#define POLY_QUIET           (1e-6f)
#define POLY_QUIET_BLOCKS    (50)
#define WAKE_FRAMES          (256u)       // notes §120

struct tVyPlugin_;

typedef struct {
    struct tVyPlugin_ * engine;    // NULL for the first, which is the plug-in's own
    int                 note;      // -1 when free
    bool                held;
    uint64_t            order;
    int                 quiet;     // blocks without sound or a held key
} tVyPolyVoice;

#define BUS_SAMPLES    (POLY_CHUNK * 4u)       // a chunk at the highest oversampling

// notes §60: the one drive every voice goes through above one voice, per oversampled sample of a chunk
typedef struct {
    double   sum[BUS_SAMPLES];    // each voice's filter output x its VCA gain
    double   loudest[BUS_SAMPLES];
    double   gain[BUS_SAMPLES];   // the VCA gains summed, for the weighted means below
    double   drive[BUS_SAMPLES];  // the drive amounts, weighted by VCA gain
    double   pan[2][BUS_SAMPLES]; // each side's pan ratio, weighted by VCA gain
    double   sumB[BUS_SAMPLES];   // notes §93: the left side's, the same as sum for a voice playing one side
    bool     stereo, wasStereo;   // some voice played both sides this chunk; the last chunk's
    tVyDrive driverB;
    double   historyB[DECIMATOR_TAPS];
    tVyDrive driver;
    double   history[DECIMATOR_TAPS];
    uint32_t historyPos;
} tVyBus;

typedef struct tVyPlugin_ {
    double                 sampleRate;
    double                 param[kVyParamCount]; // normalized
    bool                   isVoice;              // notes §57: an extra voice's engine
    tVyPolyVoice           poly[POLY_VOICES_MAX];
    tVyBus *               busOwned;             // notes §60: the plug-in's own engine only
    tVyBus *               bus;                  // where this engine's signal goes before the drive, NULL for its own drive
    uint32_t               busAt;                // this call's first oversampled sample in the bus
    double                 busPeak;              // the loudest it sent there this call, in output units
    uint64_t               polyClock;
    int                    polyLastNote;
    tVyDco                 dco[DCO_COUNT];
    tVyVoice               voice[PARA_VOICES_MAX];
    tVyDco                 unison[UNISON_OSCS]; // notes §21
    tSynthLibDeclick       click[CLICK_COUNT];  // notes §126: Osc Reset's jumps, per oscillator path
    tVyDrive               drive;
    tVyArp                 arp;                 // notes §32
    double                 arpTicks;            // its own clock, when no host is playing
    double                 hostTempo;           // notes §32: the last the host gave, 120 before
    int                    arpActiveSeen;       // notes §45: Arp Active as the engine last followed it
    int                    voicesSeen;          // notes §57: Voices as the engine last followed it, -1 not yet
    bool                   arpGlide;            // the arp step now starting glides
    double                 source[25];          // the mod sources at the last control tick (the arp\'s accent)
    double                 driveOut;            // notes §25: the last drive output, which osc 3\'s FB shape feeds back
    double                 releaseVelocity;     // notes §28: the last note-off\'s
    bool                   sustained[128];      // notes §28: released while the pedal was down
    double                 mixCoupled;          // notes §37
    double                 filterCoupled;
    double                 osc3Coupled;         // notes §25: the coupling capacitor on osc 3\'s control path
    double                 level2Coupled;       // notes §52: osc 3 on LEVEL2, its own coupling
    uint32_t               voiceClock;          // allocation order, for stealing the most recent

    uint8_t                notes[NOTE_STACK_SIZE];
    int                    noteCount;
    int64_t                glidePitch;             // notes §17: the glided note, 1/256 semitone units
    bool                   glideKnown;             // a note has sounded, so there is somewhere to glide from
    double                 glideCarry;             // glide not yet moved, in 1/256 semitone
    tVyLfo                 lfo1, lfo2;
    double                 math[MATH_COUNT];       // notes §18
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
    uint8_t                baseDump[VY_DUMP_LENGTH];            // notes §23: main thread; the bytes a save keeps
    char                   soundName[VY_SOUND_NAME_LENGTH + 1]; // notes §24: main thread, as the panel shows and a save writes it
    char                   patchPath[1024];                     // the file it came from or went to; "" for none
    double                 lfo2Wait;                            // LFO 2's delay: seconds left before it moves
    double                 velocity;                            // the last note's, 0..1
    double                 mod[MOD_TARGETS];                    // what the mod matrix adds to each target, at the last tick
    tVyEnv                 ampEnv;
    tVyEnv                 filterEnv;
    int                    tickCountdown;        // host samples to the next control tick
    double                 vcaTarget;            // what the last tick asked for
    double                 vca;                  // smoothed, applied to the audio
    double                 vcaKick;              // notes §102: the overshoot a rise leaves on it
    double                 pan[2], panTarget[2]; // notes §53: each side against the centre's VCA gain
    double                 driveGate;            // notes §55
    double                 cutoffTarget;
    double                 cutoffNow;            // the cutoff the filter is set to, smoothed
    double                 spacingCv;            // notes §93: what Spacing adds to Filter B's cutoff, on the dial's scale
    bool                   leftOnly;             // the one filter plays Filter B

    tVyFilter              filter;               // the right output's (Filter A), or the one side an Output of LEFT or RIGHT keeps
    tVyFilter              filterB;              // notes §93: DUAL LP's left output (Filter B), when both sides play
    tVyDrive               driveB;
    double                 historyB[DECIMATOR_TAPS];
    double                 filterCoupledB;
    bool                   stereo; // notes §93: the second side is running
    double                 cutoff; // gliding towards the parameter, in steps
    double                 resonance;
    double                 lastNote;
    int                    oversample; // notes §33: 1, 2 or 4
    double                 decimator[DECIMATOR_TAPS];
    double                 history[DECIMATOR_TAPS];
    uint32_t               historyPos;
    uint32_t               noise;                              // xorshift state
    double                 noiseLp[4];                         // notes §34: the band limit, two biquad states
    double                 noiseColour[4][2];                  // notes §97: each section's last input and output
    double                 extLast;                            // notes §65: the side-chain's previous sample, for the oversampling
    double                 extRing[DECIMATOR_TAPS_PER_FACTOR]; // notes §95: the side-chain at the host rate, for the External channel
    uint32_t               extRingPos;
    double                 extLp;                              // notes §65: the EXT input's pole
    double                 levelTarget[5];                     // notes §43: osc 1-3, noise, the feedthrough - set per control tick
    double                 levelNow[5];                        //   and glided per sample
    bool                   levelsSet;
    double                 feedCoupled;
    double                 oscEvenDc[3];
    double                 thumpCoupled;          // notes §103
    double                 thumpLp;
    double                 volumeTarget;          // the Volume stage's gain, apart from the envelope's
    double                 paraLp;                // the paraphonic voices' own low-pass
    double                 hwSent[kVyParamCount]; // notes §41: what the instrument's edit buffer was last given
    bool                   hwValid;
    bool                   hwDumpDue;
    double                 hwLastDump;
    int                    hwProgram;                       // notes §41: the library number the instrument was last sent, 0 none
    uint8_t                hwBase[VY_VOYAGER_PANEL_LENGTH]; // notes §41: the Voyager's own Panel Dump, what a dump is written over
    bool                   hwHaveBase;
    bool                   hwAsked;
    double                 hwAskAt, hwAskedAt;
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
    double                 slewed;         // notes §40
    double                 hissLp[8];      // notes §38: the same, for the two hiss sources
    uint32_t               faults;         // notes §47
    tSynthLibSwapFade      fade;
    _Atomic int            wantPreset;     // a program change waiting for the fade
    _Atomic uint32_t       edits;          // notes §127: what a dial changed, for the audio thread to work out
    // notes §79: the Voyager's busses - the sample and hold, its smoothed copy, osc 3 as a source, the PGM Spacing
    double                 shHeld, shSmooth, lfoPhaseWas, osc3Last, spacingMod, mod2;
    double                 busPan;                   // notes §104: the PGM bus into PAN, On's units
    bool                   glideSwitch, glideFlag;   // notes §82
    bool                   touched[3];               // notes §88: each touch axis, once moved
    double                 touchNow[3], touchMid[3]; // notes §117: where each axis has glided to, 0..1
    bool                   touchFollows[3];
    bool                   touchWas;                 // notes §107: the Touch Gate at the last control tick
    double                 envDial[8];               // notes §108: the Pot Maps' and touch axes' push on each envelope dial, F then A
    double                 busTouch[2];              // T.S. X and Y as a bus source, -1 to 1
    uint32_t               gateFlipId;               // the parameter a touch has turned over, kVyParamCount for none
    double                 gateFlipValue;            // and what it reads while turned over
    int                    mainQuiet;                // notes §70: blocks the plug-in's own engine has been silent with nothing to wake it
    tSynthLibTap           tap;                      // notes §72: what leaves the plug-in, for the panel's meters and oscilloscope
    tSynthLibHeldNotes     held;
    double                 waveTarget[3];            // notes §77: the oscillators' Wave dials, 0-16383
    double                 waveNow[3];               // gliding to it every sample
    double                 waveMod[3];               // its modulation, in the same steps
    double                 waveModNow[3];            // smoothed across the control ticks
    double                 busWave;                  // notes §104: the busses into WAVE, dial units, all three oscillators
    int                    audioDest[2];             // notes §115: a bus fed by an oscillator - its destination, or -1
    int                    audioOsc[2];              // and which oscillator
    double                 ownBus;                   // notes §121: osc 3's bus voltage where its own Wave agrees with it
    double                 osc3At;                   // its place in the cycle for the sample just made
    double                 audioGain[2], audioGainNow[2];
    double                 osc3Level;                // notes §111: osc 3 over its trough
    bool                   audioWave, audioCutoff;   // what the busses reach every sample
    double                 audioPitch3;              // osc 3's own rate, from the sample before
    double                 waveDc[3];                // notes §115: the oscillators' slow mean under such a Wave
    double                 busLfo;                   // and into LFO RATE
    bool                   waveSet;
    double                 fmMean, fmTrack;          // notes §101
    bool                   fmSet;
    double                 wander[3];                // notes §131: each oscillator's drift, of its usual size
    double                 driftMul[3];              // and what the drift makes of its rate
    uint32_t               driftSeed;
    tVyVoyagerCc           cc;                       // notes §83: what the Voyager's panel controllers have said
    tSynthLibCcInState     ccState;
} tVyPlugin;

static double plain(const tVyPlugin * p, uint32_t id) {
    if (id == p->gateFlipId) {   // notes §107
        return p->gateFlipValue;
    }
    return gVyParams[id].plainMin + (p->param[id] * (gVyParams[id].plainMax - gVyParams[id].plainMin));
}

static int32_t plain_int(const tVyPlugin * p, uint32_t id) {
    return (int32_t)lround(plain(p, id));
}

#ifndef VY_NO_EDITOR

// Main thread: the Voices parameter as the host holds it
static int host_voices(void * user) {
    return (int)lround(gVyParams[kVyParamVoices].plainMin
                       + (synthlib_plugin_param_value(user, kVyParamVoices) * (gVyParams[kVyParamVoices].plainMax - gVyParams[kVyParamVoices].plainMin)));
}
#endif

// A preset's voice count as the Voices parameter's normalized value
static double voices_normalized(int voices) {
    return (voices - gVyParams[kVyParamVoices].plainMin) / (gVyParams[kVyParamVoices].plainMax - gVyParams[kVyParamVoices].plainMin);
}

// notes §75: the Voyager's 14-bit dials onto the engine's 0-127 scale, fractions kept
#define WAVE_TOP_FROM       (5540.0)    // notes §115: the flat top starts here; under it the fixed level goes down
#define WAVE_FIXED_AT       (2.6)
#define WAVE_FIXED_FALL     (1.44)
#define WAVE_FIXED_BEND     (1.5)
#define WAVE_FIXED_BELOW    (0.4)       // a thousand steps under 0
#define TOUCH_GLIDE_S       (0.012)     // notes §117: each of two stages
#define WAVE_CLOSED         (17200.0)
#define VOYAGER_STEPS       (16383.0 / 127.0)

static double dial14(const tVyPlugin * p, uint32_t id) {
    return plain(p, id) / VOYAGER_STEPS;
}

// notes §78: both of the Voyager's modes are the ladder's low-pass; HP/LP adds the high-pass (vyFilter notes §9)
static tVyFilterMode filter_mode(const tVyPlugin * p) {
    (void)p;
    return eVyFilterLp24;
}

// notes §2
static int32_t width_from_dial(int32_t dial) {
    return dial << 8;
}

// notes §8: osc 2's X3-PWM and X1-PWM play its pulse, gated by osc 3 or osc 1
#define SHAPE_X3PWM    (3)
#define SHAPE_X1PWM    (4)

// notes §8: the shapes the DCO plays so far; every other entry of the list plays a saw until it is built
static tVyShape dco_shape(int32_t listIndex) {
    return ((listIndex >= 0) && (listIndex < eVyShapeCount)) ? (tVyShape)listIndex : eVyShapeSaw;
}

// notes §28: the wheel, -1..+1, scaled by Bend Up or Bend Down
static double bend_semitones(const tVyPlugin * p) {
    double b = plain(p, kVyParamPitchBend);

    return b * ((b >= 0.0) ? plain(p, kVyParamBendUp) : plain(p, kVyParamBendDown));
}

// notes §9
static double freq_position(const tVyPlugin * p, uint32_t semi, uint32_t detune, uint32_t switchId, double span);

// notes §119: with 1-2 Sync on, osc 2's Freq knob reaches much further up, from the same lowest pitch
#define SYNC_FREQ_SEMITONES    (26.7)     // either side of its middle
#define SYNC_FREQ_MIDDLE       (19.7)     // above where the middle is without it

static double synced_freq(const tVyPlugin * p) {
    double half = 0.5 * OSC2_FREQ_SWING;

    if (plain_int(p, kVyParamOscSync) == 0) {
        return 0.0;
    }
    return SYNC_FREQ_MIDDLE + ((SYNC_FREQ_SEMITONES - half) * ((2.0 * freq_position(p, kVyParamOsc2Semitone, kVyParamOsc2Detune, kVyParamOsc2Octave, half)) - 1.0));
}

static int32_t osc_pitch(const tVyPlugin * p, double note, uint32_t semiId, uint32_t detuneId) {
    int      which  = (semiId == kVyParamOsc1Semitone) ? eModOsc1Pitch : ((semiId == kVyParamOsc2Semitone) ? eModOsc2Pitch : eModOsc3Pitch);
    double   mod    = p->mod[eModPitch] + p->mod[which] + bend_semitones(p) + ((which == eModOsc2Pitch) ? synced_freq(p) : 0.0);
    uint32_t keyId  = (semiId == kVyParamOsc1Semitone) ? kVyParamOsc1Keytrack : ((semiId == kVyParamOsc2Semitone) ? kVyParamOsc2Keytrack : kVyParamOsc3Keytrack);
    bool     osc3   = semiId == kVyParamOsc3Semitone;

    // notes §31: Keytrack OFF holds the oscillator at note 60, its offsets and modulation still applied
    if ((keyId != UINT32_MAX) && (plain_int(p, keyId) == 0) && (plain_int(p, kVyParamOsc1Shape) < 4)) {   // not in unison or para
        note = osc3 ? OSC3_KEYTRACK_OFF_NOTE : KEYTRACK_OFF_NOTE;
    }
    // notes §87: Freq Range LO is six octaves down
    note -= (osc3 && (plain_int(p, kVyParamOsc3Range) == 0)) ? 72.0 : 0.0;
    // notes §59: the instrument's global Master Tune and Transpose
    double   global = (double)plain_int(p, kVyParamTranspose) + (12.0 * log2((double)plain_int(p, kVyParamMasterTune) / 440.0));

    return vy_pitch_from_midi_note(note + global + plain(p, semiId) + mod) + ((plain_int(p, detuneId) - 64) * DETUNE_PITCH_PER_STEP);
}

static void set_unison(tVyPlugin * p);

// notes §85: osc 3's shape for its level and pulse, the one its Wave is nearest; EXT and FB as set
static int32_t osc3_shape(const tVyPlugin * p) {
    static const double kOsc3Wave[3] = {11776.0, 6144.0, 0.0};   // SQR, SAW, TRI (notes §76)
    int32_t             set          = plain_int(p, kVyParamOsc3Shape);
    double              wave         = plain(p, kVyParamOsc3Wave);
    int32_t             nearest      = 0;

    if (set >= 3) {
        return set;
    }

    for (int32_t i = 1; i < 3; i++) {
        nearest = (fabs(wave - kOsc3Wave[i]) < fabs(wave - kOsc3Wave[nearest])) ? i : nearest;
    }

    return nearest;
}

// notes §77: the Wave the oscillator plays
static double wave_with_mod(double dial, double mod) {
    return fmin(WAVE_CLOSED, dial + mod);   // notes §115: the pulse closes a little above the dial, and below it vyVco notes §6
}

// notes §131: 0 to 1 as far as the instrument's own, and from there 0 to 1 to one not yet warm
static double anomaly_amount(const tVyPlugin * p, double * beyond) {
    double a = (plain_int(p, kVyParamAnomalies) != 0) ? (plain(p, kVyParamAnomalyAmount) / ANOMALY_INSTRUMENT) : 0.0;

    *beyond = fmax(0.0, a - 1.0);
    return fmin(1.0, a);
}

static double drift_noise(tVyPlugin * p) {   // about normal, of its own so nothing else's noise moves
    double sum = 0.0;

    for (int i = 0; i < 4; i++) {
        p->driftSeed = (p->driftSeed * 1664525u) + 1013904223u;
        sum         += ((double)(p->driftSeed >> 8) / 8388608.0) - 1.0;
    }

    return 0.866 * sum;
}

// notes §131: each oscillator's rate against exactly in tune
static void drift_tick(tVyPlugin * p, double dt) {
    static const double kSpread[3] = {0.5, -0.45, 0.0};    // cents an octave
    double              beyond, amount = anomaly_amount(p, &beyond);
    double              keep = exp(-dt / DRIFT_SECONDS), kick = sqrt(1.0 - (keep * keep));
    double              octaves    = ((double)p->glidePitch / (256.0 * 12.0)) - 5.0;

    for (int k = 0; k < 3; k++) {
        if (amount <= 0.0) {
            p->driftMul[k] = 1.0;
            continue;
        }
        p->wander[k]   = (keep * p->wander[k]) + (kick * drift_noise(p));
        double cents = (p->wander[k] * ((amount * DRIFT_CENTS) + (beyond * beyond * DRIFT_COLD_CENTS)))
                       + (kSpread[k] * octaves * amount * (1.0 + (DRIFT_COLD_SPREAD * beyond)));

        p->driftMul[k] = exp2(cents / 1200.0);
    }
}

// vyVco notes §2: osc 2's flat top opens a little sooner than osc 1's; its triangle is the same
static double osc2_wave(double dial) {
    return dial + (OSC2_TOP_STEPS * fmin(1.0, fmax(0.0, (dial - 5200.0) / 800.0)));
}

static void update_dcos(tVyPlugin * p) {
    // notes §42: pitch and its modulation go on through the release, and the oscillators run from the start
    double  note   = (double)p->glidePitch / 256.0;
    double  rate   = p->sampleRate * p->oversample;
    int32_t shape3 = osc3_shape(p);
    int     i      = 0;

    // notes §123: the toggle flip is a DCO's, not the Voyager's
    for (i = 0; i < 3; i++) {
        p->dco[i].anomalies = false;
        p->dco[i].flipSeed  = (p->dco[i].flipSeed != 0) ? p->dco[i].flipSeed : (0x51ED27u * (uint32_t)(i + 1));
    }

    vy_dco_set(&p->dco[0], osc_pitch(p, note, kVyParamOsc1Semitone, kVyParamOsc1Detune), width_from_dial((int32_t)lround(fmin(127.0, fmax(0.0, dial14(p, kVyParamOsc1Width) + p->mod[eModPulseWidth1])))),
               dco_shape(plain_int(p, kVyParamOsc1Shape)), rate);
    int32_t shape2 = plain_int(p, kVyParamOsc2Shape);

    vy_dco_set(&p->dco[1], osc_pitch(p, note, kVyParamOsc2Semitone, kVyParamOsc2Detune), width_from_dial((int32_t)lround(fmin(127.0, fmax(0.0, dial14(p, kVyParamOsc2Width) + p->mod[eModPulseWidth2])))),
               (shape2 >= SHAPE_X3PWM) ? eVyShapePulse : dco_shape(shape2), rate);
    // osc 3: SQR is an exact square (vyDco notes §4); SAW and TRI as the others
    vy_dco_set(&p->dco[2], osc_pitch(p, note, kVyParamOsc3Semitone, kVyParamOsc3Detune), PV_WIDTH_SQUARE,
               (shape3 == 0) ? eVyShapePulse : dco_shape(shape3), rate);

    for (i = 0; i < 3; i++) {   // notes §131
        p->dco[i].increment = fmin(0.45, p->dco[i].increment * ((p->driftMul[i] > 0.0) ? p->driftMul[i] : 1.0));
    }

    // vyDco notes §13: the Voyager's Wave for the plain shapes; unison, para and the gated pulses stay as they were
    int32_t shape1 = plain_int(p, kVyParamOsc1Shape);

    p->dco[0].voyager = shape1 < 4;
    p->waveTarget[0]  = plain(p, kVyParamOsc1Width);
    p->waveMod[0]     = VOYAGER_STEPS * p->mod[eModPulseWidth1];
    p->dco[1].voyager = shape2 < SHAPE_X3PWM;
    p->waveTarget[1]  = osc2_wave(plain(p, kVyParamOsc2Width));
    p->waveMod[1]     = VOYAGER_STEPS * p->mod[eModPulseWidth2];
    p->dco[2].voyager = (shape3 >= 0) && (shape3 < 3);
    p->waveTarget[2]  = p->dco[2].voyager ? plain(p, kVyParamOsc3Wave) : 0.0;   // notes §85
    p->waveMod[2]     = p->dco[2].voyager ? (VOYAGER_STEPS * p->busWave) : 0.0;

    for (int k = 0; k < 3; k++) {
        if (!p->waveSet) {   // the first time, straight there
            p->waveNow[k]    = p->waveTarget[k];
            p->waveModNow[k] = p->waveMod[k];
        }

        if (!p->audioWave) {
            vy_vco_shape(&p->dco[k].vco, wave_with_mod(p->waveNow[k], p->waveModNow[k]));
        }
    }

    p->waveSet        = true;
    set_unison(p);
}

// 0 off, 1 UNISON-M, 2 UNISON-P, 3 UNIAPW-M, 4 UNIAPW-P
static int unison_mode(const tVyPlugin * p) {
    int shape = plain_int(p, kVyParamOsc1Shape);

    return ((shape >= 4) && (shape <= 7)) ? (shape - 3) : 0;
}

// notes §21: the eight oscillators' pitches - all on the newest note (M), or shared between the held notes (P)
static void set_unison(tVyPlugin * p) {
    int    mode  = unison_mode(p);
    int    notes = ((mode == 2) || (mode == 4)) ? ((p->noteCount < UNISON_OSCS) ? p->noteCount : UNISON_OSCS) : 1;
    double rate  = p->sampleRate * p->oversample;
    double step  = fmin(127.0, fmax(0.0, plain(p, kVyParamUnisonDetune) + p->mod[eModUnisonDetune])) * UNISON_SPACING;   // notes §21

    if ((mode == 0) || (p->noteCount == 0)) {
        return;
    }

    for (int i = 0; i < UNISON_OSCS; i++) {
        int    group = i % notes;
        int    size  = (UNISON_OSCS / notes) + ((group < (UNISON_OSCS % notes)) ? 1 : 0);
        int    k     = i / notes;                       // its place within the group
        double note  = (notes == 1) ? ((double)p->glidePitch / 256.0) : (double)p->notes[p->noteCount - 1 - group];
        double off   = (k - ((size - 1) / 2.0)) * step;

        vy_dco_set(&p->unison[i], osc_pitch(p, note, kVyParamOsc1Semitone, kVyParamOsc1Detune) + (int32_t)lround(off),
                   width_from_dial((int32_t)lround(fmin(127.0, fmax(0.0, dial14(p, kVyParamOsc1Width) + p->mod[eModPulseWidth1])))),
                   (mode >= 3) ? eVyShapeApw : eVyShapePulse, rate);
    }
}

// notes §26: the per-sample multiplier of a released voice - a release stage, shortened by Fade
static double voice_fade_out(const tVyPlugin * p, uint32_t fadeParam) {
    double fade    = fmin(127.0, fmax(0.0, plain(p, fadeParam) + p->mod[(fadeParam == kVyParamOsc1Fade) ? eModParaFade1 : eModParaFade2]));
    double value   = plain(p, kVyParamEnvARelease) - FADE_RELEASE_OFFSET - (FADE_RELEASE_SLOPE * (127.0 - fade));
    double seconds = (value <= 0.0) ? 0.0 : vy_env_decay_seconds(value);   // to -40 dB

    return (seconds <= 0.0) ? 0.0 : exp(-log(100.0) / (seconds * p->sampleRate * p->oversample));
}

static int para_voices(const tVyPlugin * p) {
    int shape = plain_int(p, kVyParamOsc1Shape);

    return (shape == SHAPE_PARA8) ? 8 : ((shape == SHAPE_PARA4) ? 4 : 0);
}

static void set_voice_pitch(tVyPlugin * p, tVyVoice * v) {
    double rate = p->sampleRate * p->oversample;

    vy_dco_set(&v->a, osc_pitch(p, v->note, kVyParamOsc1Semitone, kVyParamOsc1Detune), width_from_dial((int32_t)lround(fmin(127.0, fmax(0.0, dial14(p, kVyParamOsc1Width) + p->mod[eModPulseWidth1])))),
               eVyShapePulse, rate);
    vy_dco_set(&v->b, osc_pitch(p, v->note, kVyParamOsc2Semitone, kVyParamOsc2Detune), width_from_dial((int32_t)lround(fmin(127.0, fmax(0.0, dial14(p, kVyParamOsc2Width) + p->mod[eModPulseWidth2])))),
               eVyShapePulse, rate);
}

// notes §12: the same note again reuses its voice; otherwise a free one, otherwise the most recent is stolen
// notes §126: Osc Reset - a new note starts the oscillators at fixed phases, each jump declicked
static bool osc_reset_on(const tVyPlugin * p) {
    return plain_int(p, kVyParamOscReset) != 0;
}

static void init_clicks(tVyPlugin * p) {
    for (int k = 0; k < CLICK_COUNT; k++) {
        synthlib_declick_init(&p->click[k], p->sampleRate * p->oversample, SYNTHLIB_DECLICK_SECONDS);
    }
}

// notes §126: the paths not sounding (osc 3's always runs) go on at 0, so a reset that brings one in starts from silence
static void idle_clicks(tVyPlugin * p, unsigned sounding) {
    for (int k = 0; k < CLICK_COUNT; k++) {
        if ((k != 2) && !(sounding & (1u << k))) {
            (void)synthlib_declick_run(&p->click[k], 0.0);
        }
    }
}

// notes §126: an oscillator's sample through its declick; the busses read the declicked value too
static double declicked(tVyPlugin * p, int k, double raw) {
    double out = synthlib_declick_run(&p->click[k], raw);

    p->dco[k].lastOut += out - raw;
    return out;
}

static void reset_oscillators(tVyPlugin * p) {
    bool heard = p->vca > CLICK_HEARD_VCA;

    for (int i = 0; i < DCO_COUNT; i++) {
        vy_dco_reset(&p->dco[i], 0.0);

        if (heard) {
            synthlib_declick_mark(&p->click[i]);
        }
    }

    for (int i = 0; i < UNISON_OSCS; i++) {
        vy_dco_reset(&p->unison[i], fmod(i * UNISON_RESET_SPREAD, 1.0));
    }

    if (heard) {
        synthlib_declick_mark(&p->click[CLICK_UNISON]);
    }
}

static void para_note_on(tVyPlugin * p, int note, int count) {
    tVyVoice * pick = NULL;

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

    if (osc_reset_on(p)) {   // notes §126
        if (((pick->fade > 0.0) || (pick->fade2 > 0.0)) && (p->vca > CLICK_HEARD_VCA)) {
            synthlib_declick_mark(&p->click[CLICK_PARA]);
        }
        vy_dco_reset(&pick->a, 0.0);
        vy_dco_reset(&pick->b, 0.0);
    }
}

static void para_note_off(tVyPlugin * p, int note) {
    for (int i = 0; i < PARA_VOICES_MAX; i++) {
        if (p->voice[i].note == note) {
            p->voice[i].held = false;
        }
    }
}

// notes §54: ENVF RATES / ENVA RATES move that envelope's Attack, Decay and Release dials (not Sustain)
// notes §108: which envelope dial an id is, 0-3 the filter's ADSR, 4-7 the amplifier's, -1 neither
static int env_stage(uint32_t id) {
    return ((id >= kVyParamEnvFAttack) && (id <= kVyParamEnvFRelease)) ? (int)(id - kVyParamEnvFAttack)
           : (((id >= kVyParamEnvAAttack) && (id <= kVyParamEnvARelease)) ? (4 + (int)(id - kVyParamEnvAAttack)) : -1);
}

static double sustain_dial(const tVyPlugin * p, uint32_t id) {
    return fmin(127.0, fmax(0.0, plain(p, id) + p->envDial[env_stage(id)]));
}

static double rate_dial(const tVyPlugin * p, uint32_t id, int target) {
    int stage = env_stage(id);

    return fmin(127.0, fmax(0.0, plain(p, id) + p->mod[target] + ((stage >= 0) ? p->envDial[stage] : 0.0)));
}

static double level_gain(const tVyPlugin * p, uint32_t id) {
    int    target = (id == kVyParamOsc1Level) ? eModOsc1Level : ((id == kVyParamOsc2Level) ? eModOsc2Level :
                                                                 ((id == kVyParamOsc3Level) ? eModOsc3Level : eModNoiseLevel));
    double cc     = fmin(127.0, plain(p, id) + p->mod[target]);

    if (cc <= LEVEL_SILENT_BELOW) {
        return 0.0;
    }
    double x      = (cc - LEVEL_SILENT_BELOW) / (127.0 - LEVEL_SILENT_BELOW);

    // notes §36: osc 3 is louder than osc 1 and 2, and less tapered
    return pow(x, LEVEL_EXPONENT);
}

// notes §63: the mix squeezes loud oscillator levels more than the engine's law: dB off at Levels 64..127, by 8s
// (127 last), measured on osc 1 (law_level/ and shapes/); osc 3's is the same curve, deeper
static const double kLevelTrimDb[10] = {-0.8, -0.8, -0.8, -0.8, -0.8, -0.8, -0.8, -0.8, -0.8, -0.8};               // notes §94: no squeeze, full level kept
#define OSC3_LEVEL_TRIM_SCALE    (1.25)

static double level_trim(const tVyPlugin * p, uint32_t id, int target, double scale) {
    double cc = fmin(127.0, fmax(0.0, plain(p, id) + p->mod[target]));
    double at = fmin(8.0, fmax(0.0, (cc - 64.0) / 8.0));
    int    i  = (int)fmin(7.0, floor(at));
    double db = (cc >= 127.0) ? kLevelTrimDb[9] : (kLevelTrimDb[i] + ((at - i) * (kLevelTrimDb[i + 1] - kLevelTrimDb[i])));

    return pow(10.0, scale * db / 20.0);
}

// notes §97: the noise colour's sections after the high-pass, pole and zero (0: none)
static const double kNoisePoleHz[3]  = {107.4, 434.1, 9393.5};
static const double kNoiseZeroHz[3]  = {258.4, 5151.4, 0.0};

// notes §97: a high-pass, then each pole-zero section, bilinear with each corner prewarped
static void noise_colour_coefficients(double rate, double c[4][3]) {
    double k = 2.0 * rate;

    for (int i = 0; i < 4; i++) {
        double poleHz = (i == 0) ? NOISE_HIGH_PASS_HZ : kNoisePoleHz[i - 1];
        double zeroHz = (i == 0) ? 0.0 : kNoiseZeroHz[i - 1];
        double d1     = 1.0 / (k * tan(M_PI * fmin(poleHz, 0.45 * rate) / rate));
        double n1     = (i == 0) ? d1 : ((zeroHz > 0.0) ? (1.0 / (k * tan(M_PI * fmin(zeroHz, 0.45 * rate) / rate))) : 0.0);
        double n0     = (i == 0) ? 0.0 : 1.0;
        double a0     = (d1 * k) + 1.0;

        c[i][0] = ((n1 * k) + n0) / a0;
        c[i][1] = (n0 - (n1 * k)) / a0;
        c[i][2] = (1.0 - (d1 * k)) / a0;
    }
}

// notes §63: osc 1's or 2's level; none where nothing was measured (unison, para, X-PWM)
static double osc_gain(int shape, bool osc1) {
    return ((shape <= 2) || (osc1 && (shape == 3))) ? OSC_GAIN : 1.0;
}

// notes §52: LEVEL2's depth, nepers per unit of osc 3 - set by osc 3's Level, deeper the lower osc 2 is set
static double level2_swing(const tVyPlugin * p) {
    double l3 = fmin(127.0, fmax(0.0, plain(p, kVyParamOsc3Level) + p->mod[eModOsc3Level]));
    double l2 = fmin(127.0, fmax(0.0, plain(p, kVyParamOsc2Level) + p->mod[eModOsc2Level]));

    return LEVEL2_DEPTH_FULL * pow(fmin(1.0, l3 / LEVEL2_DEPTH_FULL_AT), LEVEL2_DEPTH_POWER) * (127.0 - LEVEL2_FROM) / fmax(1.0, l2 - LEVEL2_FROM);
}

// notes §52: how far, in nepers, osc 2 can rise over its own level - about up to Level 127's gain
static double level2_ceiling(const tVyPlugin * p) {
    double l2 = fmin(127.0, fmax(13.0, plain(p, kVyParamOsc2Level) + p->mod[eModOsc2Level]));

    return LEVEL2_HEADROOM - (0.864 * log((l2 - 12.6) / 114.4));   // the oscillators' own level law (§36)
}

// notes §36: osc 3 IN THE MIX is louder and less tapered than osc 1 and 2; its control routings keep the shared law,
// which their depths were measured with
static double osc3_mix_gain(const tVyPlugin * p) {
    double cc = fmin(127.0, plain(p, kVyParamOsc3Level) + p->mod[eModOsc3Level]);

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
static double osc_stage(tVyPlugin * p, int k, double v, double hp) {
    double even = (OSC_EVEN * v * v) - p->oscEvenDc[k];

    p->oscEvenDc[k] += hp * even;
    return v + even;
}

// notes §95: EXTERNAL's gain against its dial, dB re 8192, every 2048 steps (measured at Mixer Out)
static const double kExternalDb[9] = {0.0, -17.3, -8.1, -3.5, 0.0, 3.5, 7.8, 14.9, 26.5};

static double external_gain(const tVyPlugin * p) {
    double at = fmin(8.0, fmax(0.0, plain(p, kVyParamExtLevel) * VOYAGER_STEPS / 2048.0));
    int    i  = (int)fmin(7.0, floor(at));

    if (at < 1.0) {
        return at * pow(10.0, kExternalDb[1] / 20.0);
    }
    return pow(10.0, (kExternalDb[i] + ((at - i) * (kExternalDb[i + 1] - kExternalDb[i]))) / 20.0);
}

// notes §95: EXTERNAL clips at one filter unit, z / (1 + z^12)^(1/12)
static double external_clip(double z) {
    double z2 = z * z, z4 = z2 * z2;

    return z / sqrt(sqrt(cbrt(1.0 + (z4 * z4 * z4))));
}

static double white_noise(tVyPlugin * p) {
    p->noise ^= p->noise << 13;
    p->noise ^= p->noise >> 17;
    p->noise ^= p->noise << 5;
    return ((double)p->noise / 2147483648.0) - 1.0;
}

// notes §5
static void build_decimator(tVyPlugin * p) {
    double cutoff = 0.45 / p->oversample;    // of the oversampled rate
    int    taps   = DECIMATOR_TAPS_PER_FACTOR * p->oversample;
    double sum    = 0.0;

    memset(p->decimator, 0, sizeof(p->decimator));

    for (int i = 0; i < taps; i++) {
        double n      = i - ((taps - 1) / 2.0);
        double sinc   = (n == 0.0) ? (2.0 * cutoff) : (sin(2.0 * M_PI * cutoff * n) / (M_PI * n));
        double window = 0.42 - (0.5 * cos((2.0 * M_PI * i) / (taps - 1))) + (0.08 * cos((4.0 * M_PI * i) / (taps - 1)));

        p->decimator[i] = sinc * window;
        sum            += p->decimator[i];
    }

    for (int i = 0; i < taps; i++) {
        p->decimator[i] /= sum;
    }
}

// notes §33: a new factor rebuilds what depends on the rate; the filter and drive start again from rest
static void apply_oversample(tVyPlugin * p) {
    int factor = 1 << plain_int(p, kVyParamOversample);

    if (factor == p->oversample) {
        return;
    }
    p->oversample = factor;
    build_decimator(p);
    init_clicks(p);
    memset(p->history, 0, sizeof(p->history));
    memset(p->historyB, 0, sizeof(p->historyB));
    vy_filter_init(&p->filter, p->sampleRate * p->oversample);
    vy_filter_init(&p->filterB, p->sampleRate * p->oversample);
    vy_drive_init(&p->drive, p->sampleRate * p->oversample);
    vy_drive_init(&p->driveB, p->sampleRate * p->oversample);
    update_dcos(p);
}

// notes §47: an invalid or runaway output - the signal path's state logged, then put back to rest
static void recover_signal_path(tVyPlugin * p, double acc) {
    if (p->faults++ == 0) {
        synthlib_log_line("FAULT: output %g; filter %g %g %g %g, slewed %g, mix %g, filterCoupled %g, drive %g/%g/%g, "
                          "noise %g %g, hiss %g %g %g %g, dco %g %g %g, vca %g, cutoff %g, hiss %d, oversample %d",
                          acc, p->filter.stage[0], p->filter.stage[1], p->filter.stage[2], p->filter.stage[3], p->slewed,
                          p->mixCoupled, p->filterCoupled, p->driveOut, p->drive.coupled, p->driveGate,
                          p->noiseLp[0], p->noiseLp[2], p->hissLp[0], p->hissLp[2], p->hissLp[4], p->hissLp[6],
                          p->dco[0].increment, p->dco[1].increment, p->dco[2].increment, p->vca, p->cutoffNow,
                          plain_int(p, kVyParamHiss), p->oversample);
    } else {
        synthlib_log_line("FAULT again (%u so far)", p->faults);
    }
    vy_filter_reset(&p->filter);
    vy_filter_reset(&p->filterB);
    vy_drive_init(&p->drive, p->sampleRate * p->oversample);
    vy_drive_init(&p->driveB, p->sampleRate * p->oversample);
    memset(p->history, 0, sizeof(p->history));
    memset(p->historyB, 0, sizeof(p->historyB));
    memset(p->noiseLp, 0, sizeof(p->noiseLp));
    memset(p->hissLp, 0, sizeof(p->hissLp));
    memset(p->oscEvenDc, 0, sizeof(p->oscEvenDc));
    p->slewed      = p->mixCoupled = p->filterCoupled = p->osc3Coupled = p->level2Coupled = p->driveOut = p->filterCoupledB = 0.0;
    p->feedCoupled = p->thumpCoupled = p->thumpLp = p->paraLp = 0.0;
    memset(p->noiseColour, 0, sizeof(p->noiseColour));
}

// notes §93: both filters at a cutoff; Filter B's corner is offset by Spacing
static void set_cutoff(tVyPlugin * p, double cutoff) {
    cutoff = fmin(CUTOFF_SUM_TOP, fmax(0.0, cutoff));

    double resonance = fmin(127.0, fmax(0.0, p->resonance + p->mod[eModResonance]));
    double cutoffB   = fmin(CUTOFF_SUM_TOP, fmax(0.0, cutoff + p->spacingCv));

    vy_filter_set(&p->filter, p->leftOnly ? cutoffB : cutoff, resonance, filter_mode(p));

    if (p->stereo) {
        vy_filter_set(&p->filterB, cutoffB, resonance, filter_mode(p));
    }
}

static double decimate(const tVyPlugin * p, const double * history, uint32_t historyPos) {
    double acc = 0.0;

    if (p->oversample == 1) {
        return history[(historyPos + DECIMATOR_TAPS - 1) % DECIMATOR_TAPS];
    }

    for (int k = 0; k < DECIMATOR_TAPS_PER_FACTOR * p->oversample; k++) {
        acc += p->decimator[k] * history[(historyPos + DECIMATOR_TAPS - 1 - k) % DECIMATOR_TAPS];
    }

    return acc;
}

// notes §95: the External channel's side-chain brought up to the oversampled rate through the decimator's own low-pass
static double ext_upsampled(const tVyPlugin * p, int phase) {
    double acc = 0.0;

    if (p->oversample == 1) {
        return p->extRing[p->extRingPos];
    }

    for (int j = 0; j < DECIMATOR_TAPS_PER_FACTOR; j++) {
        acc += p->decimator[phase + (j * p->oversample)] * p->extRing[(p->extRingPos + DECIMATOR_TAPS_PER_FACTOR - j) % DECIMATOR_TAPS_PER_FACTOR];
    }

    return acc * p->oversample;
}

static void update_filter(tVyPlugin * p) {
    double spacing  = fmin(16383.0, fmax(0.0, plain(p, kVyParamSpacing) + p->spacingMod));
    bool   highPass = plain_int(p, kVyParamFilterType) == 1;
    int    output   = plain_int(p, kVyParamOutput);
    bool   leftOnly = !highPass && (output == eVyOutputLeft);   // notes §93: the one filter plays Filter B
    bool   stereo   = !highPass && (output == eVyOutputStereo);

    if (stereo && !p->stereo) {
        p->filterB        = p->filter;   // notes §93: the left side starts where the one filter was, without a click
        p->driveB         = p->drive;
        p->filterCoupledB = p->filterCoupled;
        memcpy(p->historyB, p->history, sizeof(p->history));
    }
    p->stereo    = stereo;
    vy_filter_set_poles(&p->filter, plain_int(p, leftOnly ? kVyParamFilterBPoles : kVyParamFilterAPoles) + 1);   // notes §84
    vy_filter_set_spacing(&p->filter, spacing, highPass);
    vy_filter_set_poles(&p->filterB, plain_int(p, kVyParamFilterBPoles) + 1);
    vy_filter_set_spacing(&p->filterB, spacing, false);
    p->spacingCv = highPass ? 0.0 : (SPACING_CV * (spacing - 8192.0) * 127.0 / 16383.0);
    p->leftOnly  = leftOnly;
    set_cutoff(p, p->cutoffNow);
}

static double highest_note(const tVyPlugin * p) {
    double n = (p->noteCount > 0) ? p->notes[0] : p->lastNote;

    for (int i = 1; i < p->noteCount; i++) {
        n = fmax(n, p->notes[i]);
    }

    return n;
}

static double lowest_note(const tVyPlugin * p) {
    double n = (p->noteCount > 0) ? p->notes[0] : p->lastNote;

    for (int i = 1; i < p->noteCount; i++) {
        n = fmin(n, p->notes[i]);
    }

    return n;
}

// notes §17: the per-millisecond pull towards the note, ×2^17 - fitted to the measured glides
// notes §80: the Voyager glides at a constant rate in pitch, halving every 1.06 x 2048 steps of the Rate
static void glide_step(tVyPlugin * p, double dt) {
    int64_t target = (int64_t)llround(p->lastNote * 256.0);
    int64_t gap    = target - p->glidePitch;
    double  v      = fmin(16383.0, fmax(0.0, (plain(p, kVyParamGlideRate) + p->mod[eModGlideRate]) * (16383.0 / 127.0)));
    double  ease   = tanh((double)llabs(gap) / (256.0 * GLIDE_EASE_SEMITONES));
    double  units  = (GLIDE_SEMITONES_PER_S_AT_8192 * pow(2.0, -GLIDE_OCTAVES_PER_2048 * (v - 8192.0) / 2048.0) * 256.0 * dt * ease) + p->glideCarry;
    int64_t step   = (int64_t)units;

    p->glideCarry = units - (double)step;

    if (llabs(gap) <= step) {
        p->glidePitch = target;
        p->glideCarry = 0.0;
    } else {
        p->glidePitch += (gap > 0) ? step : -step;
    }
}

// notes §79: the Release switch off still follows the dial, on a shorter law
static double release_dial(const tVyPlugin * p, uint32_t id, int target) {
    double dial = rate_dial(p, id, target);

    return (plain_int(p, kVyParamReleaseOn) != 0) ? dial : vy_voyager_release_off(dial);
}

// notes §79: the note the Voyager plays among those held, as KB Mode says
static double priority_note(const tVyPlugin * p) {
    switch (plain_int(p, kVyParamKbMode)) {
        case 0:  return lowest_note(p);

        case 1:  return highest_note(p);

        default: return (p->noteCount > 0) ? p->notes[p->noteCount - 1] : p->lastNote;
    }
}

// notes §79: Glide off jumps; Normal glides on every note; the legato modes glide only from a held note
static void glide_switch(tVyPlugin * p, int flag, bool on) {
    if (flag >= 0) {
        p->glideFlag = (flag != 0);
    }
    p->glideSwitch = on;
}

// notes §82: the Voyager's glide modes - run at every key change, over "a key held" and "a second key held" and a flag,
// switching the glide circuit in or out for what follows
static void glide_hook(tVyPlugin * p) {
    bool k1 = (p->noteCount >= 1), k2 = (p->noteCount >= 2), f = p->glideFlag;

    switch (plain_int(p, kVyParamVoyGlideMode)) {
        case 1:

            if (k2) {
                glide_switch(p, -1, true);
            } else if (!k1) {
                glide_switch(p, 0, false);
            }
            break;

        case 2:
            glide_switch(p, -1, k2);
            break;

        case 3:

            if (!k1) {
                glide_switch(p, 0, false);
            } else if (k2 || !f) {
                glide_switch(p, 1, false);
            } else {
                glide_switch(p, -1, true);
            }
            break;

        case 4:

            if (!k1) {
                glide_switch(p, -1, true);
            } else if (k2) {
                glide_switch(p, -1, false);
            }
            break;

        case 5:
            glide_switch(p, -1, !k2);
            break;

        case 6:

            if (!k1) {
                glide_switch(p, -1, true);
            } else if (k2) {
                glide_switch(p, 1, true);
            } else if (f) {
                glide_switch(p, 0, false);
            }
            break;

        case 7:

            if (k2) {
                glide_switch(p, !f, !f);
            }
            break;

        default:
            glide_switch(p, -1, true);
            break;
    }
}

static bool glide_now(const tVyPlugin * p) {
    return (plain_int(p, kVyParamGlideOn) != 0) && p->glideSwitch;
}

static double bus_env(double e) {
    return 1.0 - pow(1.0 - fmin(1.0, fmax(0.0, e)), BUS_ENV_CURVE);
}

// notes §79: a bus - source x shaping x amount (x the wheel or the pedal) into its destination
// notes §101: osc 1's rate, of its own, by that voltage
static double fm_rate(double v) {
    return 0.8112 + (v * (-1.0604 + (v * (-0.1532 - (0.3305 * v)))));
}

// notes §101: over osc 3's normal range the FM is AC coupled, so osc 1 keeps its own rate on average
static double fm_mean(const tVyPlugin * p) {
    double sum = 0.0;

    for (int i = 0; i < FM_MEAN_POINTS; i++) {
        double at = (i + 0.5) / FM_MEAN_POINTS;

        sum += fmax(FM_FLOOR, fm_rate(vy_vco_volts(&p->dco[2].vco, vy_vco_sample(&p->dco[2].vco, at, p->dco[2].increment) + p->dco[2].vco.over)));
    }

    return sum / FM_MEAN_POINTS;
}

static double fm_coupled(tVyPlugin * p, double v) {
    if ((plain_int(p, kVyParamOsc3Range) == 0) || !p->dco[2].voyager) {   // its low range is not
        p->fmSet = false;
        return fmax(0.0, fm_rate(v));
    }
    double rate = fmax(FM_FLOOR, fm_rate(v));

    if (!p->fmSet) {
        p->fmMean = fm_mean(p);
        p->fmSet  = true;
    }
    p->fmMean += (rate - p->fmMean) * p->fmTrack;
    return fmax(0.0, 1.0 + rate - p->fmMean);
}

static double osc3_bus(const tVyPlugin * p) {
    return p->dco[2].voyager ? vy_vco_volts(&p->dco[2].vco, p->osc3Level) : -p->osc3Last;
}

// how far the bus would be above v, with v moving osc 3's own Wave
static double own_wave_error(const tVyPlugin * p, double units, double v) {
    tVyVcoShape s = {.third = true};

    vy_vco_shape_fast(&s, wave_with_mod(p->waveNow[2], p->waveModNow[2] + (VOYAGER_STEPS * BUS_WAVE_UNITS * units * v)));
    return vy_vco_volts(&s, vy_vco_sample(&s, p->osc3At, p->dco[2].increment) + s.over) - v;
}

// notes §121: osc 3 on a bus into Wave moves its own Wave too - the voltage at which the two agree
static double osc3_own_bus(tVyPlugin * p, double units) {
    double lo = p->ownBus - OWN_WAVE_STEP, hi = p->ownBus + OWN_WAVE_STEP, step = OWN_WAVE_STEP;

    while ((lo > OWN_WAVE_FROM) && (own_wave_error(p, units, lo) < 0.0)) {
        hi    = lo;
        step *= 3.0;
        lo    = fmax(OWN_WAVE_FROM, lo - step);
    }

    while ((hi < OWN_WAVE_TO) && (own_wave_error(p, units, hi) > 0.0)) {
        lo    = hi;
        step *= 3.0;
        hi    = fmin(OWN_WAVE_TO, hi + step);
    }

    for (int i = 0; (i < OWN_WAVE_TRIES) && ((hi - lo) > OWN_WAVE_CLOSE); i++) {
        double mid = 0.5 * (lo + hi);

        if (own_wave_error(p, units, mid) > 0.0) {
            lo = mid;
        } else {
            hi = mid;
        }
    }

    p->ownBus = 0.5 * (lo + hi);
    return p->ownBus;
}

// notes §115: the oscillator a bus plays at audio rate, or -1
static int audio_source(int source, int pgm) {
    return (source == 2) ? 2 : (((source == 5) && ((pgm == 4) || (pgm == 5))) ? (pgm - 4) : -1);
}

static double bus_source(tVyPlugin * p, int source, int pgm, double tri, double sqr, double envF, double envA) {
    switch (source) {
        case 0: return tri;

        case 1: return sqr;

        case 2: return osc3_bus(p);

        case 3: return p->shHeld;

        case 4: return BUS_ON_LEVEL * p->mod2;       // On, or MOD 2; notes §100

        default: break;
    }

    switch (pgm) {
        case 1:  return BUS_ON_LEVEL * bus_env(envF);   // notes §100

        case 2:  return BUS_ON_LEVEL * bus_env(envA);

        case 3:  return p->shSmooth;

        case 4:  return p->dco[0].lastOut;

        case 5:  return p->dco[1].lastOut;

        case 6:  return p->busTouch[0];               // notes §107

        case 7:  return p->busTouch[1];

        default: return white_noise(p);
    }
}

// notes §104: a level as a PGM destination - the bus scales the dial, so a level at nothing stays silent
static double bus_level(const tVyPlugin * p, uint32_t id, double v) {
    return plain(p, id) * BUS_LEVEL_GAIN * tanh(v / BUS_ON_LEVEL / BUS_LEVEL_KNEE);
}

// notes §130
static double bus_pitch(double v) {
    return fmin(BUS_PITCH_TOP, fmax(BUS_PITCH_FLOOR, v));
}

static void bus_into(tVyPlugin * p, int dest, int pgm, double v) {
    switch (dest) {
        case 0: p->mod[eModPitch]       += BUS_PITCH_SEMITONES * bus_pitch(v);
            return;

        case 1: p->mod[eModOsc2Pitch]   += BUS_PITCH_SINGLE * BUS_PITCH_SEMITONES * bus_pitch(v);
            return;

        case 2: p->mod[eModOsc3Pitch]   += BUS_PITCH_SEMITONES * bus_pitch(v);
            return;

        case 3: p->mod[eModCutoff]      += fmin(BUS_CUTOFF_TOP, fmax(BUS_CUTOFF_FLOOR, BUS_CUTOFF_STEPS * v));
            return;

        case 4: p->mod[eModPulseWidth1] += BUS_WAVE_UNITS * v;   // notes §104: all three oscillators
            p->mod[eModPulseWidth2]     += BUS_WAVE_UNITS * v;
            p->busWave                  += BUS_WAVE_UNITS * v;
            return;

        default: break;
    }

    switch (pgm) {
        case 0: p->busLfo               += BUS_LFO_UNITS * v;    // notes §104
            return;

        case 1: p->mod[eModResonance]   += BUS_RESO_UNITS * v;   // notes §104
            return;

        case 2: p->spacingMod           += BUS_SPACING_UNITS * v;   // notes §104
            return;

        case 3: p->busPan               += v / BUS_ON_LEVEL;     // notes §104
            return;

        case 4: p->mod[eModOsc1Level]   += bus_level(p, kVyParamOsc1Level, v);   // notes §104
            return;

        case 5: p->mod[eModOsc2Level]   += bus_level(p, kVyParamOsc2Level, v);
            return;

        case 6: p->mod[eModOsc3Level]   += bus_level(p, kVyParamOsc3Level, v);
            return;

        default: p->mod[eModNoiseLevel] += bus_level(p, kVyParamNoiseLevel, v);
            return;
    }
}

// notes §110: the semitones over osc 3's whole Freq knob, which KB Track changes
static double osc3_swing(const tVyPlugin * p) {
    return (plain_int(p, kVyParamOsc3Keytrack) != 0) ? OSC3_FREQ_SWING_KB : OSC3_FREQ_SWING;
}

// notes §108: where the Frequency knob stands, 0..1, for the pitch the oscillator has from its Octave switch
static double freq_position(const tVyPlugin * p, uint32_t semi, uint32_t detune, uint32_t switchId, double span) {
    double total  = plain(p, semi) + ((plain(p, detune) - 64.0) / 128.0) - FREQ_KNOB_MIDDLE;
    double octave = plain(p, switchId) - 3.0;

    if (fabs(total - (12.0 * octave)) > (span + 0.1)) {
        octave = fmin(2.0, fmax(-3.0, round(total / 12.0)));
    }
    return fmin(1.0, fmax(0.0, 0.5 + ((total - (12.0 * octave)) / (2.0 * span))));
}

// notes §81: a Pot Map source, 0..1 - a performance control, or a panel dial where its position is meant
static double pot_source(const tVyPlugin * p, int source, double wheel, double pressure) {
    static const uint32_t kDial[40] = {
        [8]  = kVyParamLfo1Speed,       [9]  = kVyParamGlideRate,  [10] = kVyParamMwAmount,    [11] = kVyParamPedAmount,
        [13] = kVyParamOsc1Width,       [16] = kVyParamOsc2Width,  [19] = kVyParamOsc3Wave,    [20] = kVyParamExtLevel,
        [21] = kVyParamOsc1Level,       [22] = kVyParamOsc2Level,  [23] = kVyParamOsc3Level,   [24] = kVyParamNoiseLevel,
        [25] = kVyParamCutoff,          [26] = kVyParamSpacing,    [27] = kVyParamResonance,   [28] = kVyParamFilterKeytrack,
        [29] = kVyParamEnvFAttack,      [30] = kVyParamEnvFDecay,  [31] = kVyParamEnvFSustain, [32] = kVyParamEnvFRelease,
        [33] = kVyParamFilterEnvAmount, [34] = kVyParamEnvAAttack, [35] = kVyParamEnvADecay,   [36] = kVyParamEnvASustain,
        [37] = kVyParamEnvARelease,     [38] = kVyParamVolume,
    };

    switch (source) {
        case 0: return 0.5 * (plain(p, kVyParamPitchBend) + 1.0);

        case 1: return wheel;

        case 2: return pressure;

        case 3: return p->velocity;

        case 5: return plain(p, kVyParamPedal) / 127.0;

        case 6: return 1.0;                          // MOD 2 with nothing plugged in

        case 7: return fmin(1.0, fmax(0.0, (p->lastNote - POT_KEY_LOW) / POT_KEY_SPAN));

        default: break;
    }

    if ((source == 14) || (source == 17)) {      // notes §108: a Frequency knob, where it stands for the pitch it gives
        return freq_position(p, (source == 14) ? kVyParamOsc2Semitone : kVyParamOsc3Semitone, (source == 14) ? kVyParamOsc2Detune : kVyParamOsc3Detune,
                             (source == 14) ? kVyParamOsc2Octave : kVyParamOsc3Octave,
                             0.5 * ((source == 14) ? OSC2_FREQ_SWING : osc3_swing(p)));
    }

    if ((source < 0) || (source >= 40) || (kDial[source] == 0)) {
        return 0.0;
    }
    double                 time = vy_voyager_time_position(kDial[source], plain(p, kDial[source]));   // notes §116

    if (time >= 0.0) {
        return fmin(1.0, time);
    }
    const tSynthLibParam * d    = &gVyParams[kDial[source]];

    return (plain(p, kDial[source]) - d->plainMin) / (d->plainMax - d->plainMin);
}

// notes §81: each map in turn sets its destination from its dial (mid-range at 100%) plus the source about its middle
static void pot_maps(tVyPlugin * p, double * wheel, double * pressure, double * mod1, double * mod2, double busAmount[2]) {
    static const double kSwing[4] = {0.0, 0.25, 0.5, 1.0};
    double              live[40], base[40];
    bool                known[40] = {false}, written[40] = {false};
    double              w = *wheel, pr = *pressure;

    for (int m = 0; m < 4; m++) {
        uint32_t first  = kVyParamPot1Source + (uint32_t)(4 * m);
        double   swing  = kSwing[plain_int(p, first + 3) & 3];
        int      source = plain_int(p, first), dest = plain_int(p, first + 1);

        if ((swing <= 0.0) || (source < 0) || (source >= 40) || (dest < 0) || (dest >= 40)) {
            continue;
        }

        for (int k = 0; k < 2; k++) {
            int i = k ? dest : source;

            if (!known[i]) {
                base[i]  = live[i] = pot_source(p, i, w, pr);
                known[i] = true;
            }
        }

        double   offset = (live[source] - 0.5) * swing * ((plain_int(p, first + 2) != 0) ? -1.0 : 1.0);

        live[dest]    = fmin(1.0, fmax(0.0, ((swing >= 1.0) ? 0.5 : base[dest]) + offset));
        written[dest] = true;
    }

    // notes §88: the touch axes, after the maps and in the same way, once each has been moved
    for (int a = 0; a < 3; a++) {
        uint32_t first  = kVyParamTsxDest + (uint32_t)(4 * a);
        double   swing  = kSwing[plain_int(p, first + 3) & 3];
        int      to     = plain_int(p, first);
        int      dest   = (to >= 31) ? 7 : (to + 8);

        if (!(p->touched[a] || p->touchWas) || (swing <= 0.0) || (to < 0) || (to > 31)) {   // notes §107: while touched, or held
            continue;
        }

        if (!known[dest]) {
            base[dest]  = live[dest] = pot_source(p, dest, w, pr);
            known[dest] = true;
        }
        double   offset = (p->touchNow[a] - 0.5) * swing * ((plain_int(p, first + 2) != 0) ? -1.0 : 1.0);

        live[dest]    = fmin(1.0, fmax(0.0, ((swing >= 1.0) ? 0.5 : base[dest]) + offset));
        written[dest] = true;
    }

    *mod1        = plain(p, kVyParamPedal) / 127.0;
    *mod2        = 1.0;
    memset(p->envDial, 0, sizeof(p->envDial));
    busAmount[0] = busAmount[1] = 0.0;

    for (int d = 0; d < 40; d++) {
        if (!written[d]) {
            continue;
        }
        double v = live[d], delta = live[d] - base[d];

        switch (d) {
            case 1:  *wheel                                             = v;
                break;
            case 2:  *pressure                                          = v;
                break;
            case 5:  *mod1                                              = v;
                break;
            case 6:  *mod2                                              = v;
                break;
            case 8:  p->mod[eModLfo1Speed]                             += 127.0 * delta;
                break;
            case 9:  p->mod[eModGlideRate]                             += 127.0 * delta;
                break;
            case 10: busAmount[0]                                      += 16383.0 * delta;
                break;
            case 11: busAmount[1]                                      += 16383.0 * delta;
                break;
            case 13: p->mod[eModPulseWidth1]                           += 127.0 * delta;
                break;
            case 14: p->mod[eModOsc2Pitch]                             += ((plain_int(p, kVyParamOscSync) != 0) ? (2.0 * SYNC_FREQ_SEMITONES) : OSC2_FREQ_SWING) * delta;
                break;
            case 16: p->mod[eModPulseWidth2]                           += 127.0 * delta;
                break;
            case 17: p->mod[eModOsc3Pitch]                             += osc3_swing(p) * delta;
                break;
            case 19: p->busWave                                        += 127.0 * delta;   // osc 3's Wave
                break;
            case 21: p->mod[eModOsc1Level]                             += 127.0 * delta;
                break;
            case 22: p->mod[eModOsc2Level]                             += 127.0 * delta;
                break;
            case 23: p->mod[eModOsc3Level]                             += 127.0 * delta;
                break;
            case 24: p->mod[eModNoiseLevel]                            += 127.0 * delta;
                break;
            case 25: p->mod[eModCutoff]                                += 127.0 * delta;
                break;
            case 26: p->spacingMod                                     += 16383.0 * delta;
                break;
            case 27: p->mod[eModResonance]                             += 127.0 * delta;
                break;
            case 33: p->mod[eModVcfEnvAmount]                          += 127.0 * delta;
                break;
            case 29: case 30: case 31: case 32: p->envDial[d - 29]     += 127.0 * delta;   // notes §108
                break;
            case 34: case 35: case 36: case 37: p->envDial[4 + d - 34] += 127.0 * delta;
                break;
            case 38: p->mod[eModVolume]                                += 127.0 * delta;
                break;
            default: break;                                  // not modelled yet
        }
    }
}

// notes §116: how far a programmable shaper's source stands, 0..1
static double shaper_source(const tVyPlugin * p, uint32_t id, double wheel, double pressure) {
    static const int kPot[11] = {-1, 0, 1, 4, 2, 7, -1, -1, -1, 5, 6};
    int              source   = plain_int(p, id);

    switch (source) {
        case 0: return plain(p, id + 1) / 131072.0;

        case 6: return p->touchNow[0];

        case 7: return p->touchNow[1];

        case 8: return p->touchNow[2];

        default: return pot_source(p, (source < 11) ? kPot[source] : (source - 3), wheel, pressure);
    }
}

// notes §116: every shaping sets the bus's gain through one exponential; On/PGM is both programmable shapers' mean
static double bus_shaping(const tVyPlugin * p, int shape, double envF, double wheel, double pressure) {
    double s = 0.0;

    switch (shape) {
        case 0: s  = BUS_SHAPE_ENV_FROM + (BUS_SHAPE_ENV_SPAN * envF);
            break;

        case 1: s  = p->velocity;
            break;

        case 2: s  = pressure;
            break;

        default: s = 0.5 * (shaper_source(p, kVyParamPgmShape1Source, wheel, pressure) + shaper_source(p, kVyParamPgmShape2Source, wheel, pressure));
            break;
    }
    return BUS_SHAPE_LEAST * exp(BUS_SHAPE_RATE * fmin(1.0, fmax(0.0, s)));
}

// notes §115: the cycle's mean over the level that stands still as the Wave moves - the flat top
static double wave_offset(const tVyVcoShape * s) {
    if (s->third) {   // its voltage is known outright
        return s->over - (VY_THIRD_PER_VOLT * s->low);
    }
    double below = fmin(1.0, fmax(0.0, 1.0 - (s->wave / WAVE_TOP_FROM)));
    double fixed = (below > 0.0) ? (WAVE_FIXED_AT - (WAVE_FIXED_FALL * pow(below, WAVE_FIXED_BEND))) : s->top;

    return s->over - fixed + (WAVE_FIXED_BELOW * fmin(4.9, fmax(0.0, -s->wave / 1000.0)));
}

static void voyager_busses(tVyPlugin * p, double dt, double envF, double envA, double wheel, double pressure) {
    double phase   = p->lfo1.phase;
    double tri     = (phase < 0.5) ? ((4.0 * phase) - 1.0) : (3.0 - (4.0 * phase));
    double sqr     = (phase < 0.5) ? BUS_SQUARE_LEVEL : 0.0;    // notes §116: from nothing up

    if (phase < p->lfoPhaseWas) {                    // the LFO's cycle starts: the sample and hold takes the noise
        p->shHeld = white_noise(p);
    }
    p->lfoPhaseWas = phase;
    p->spacingMod  = 0.0;
    p->busPan      = 0.0;
    p->busWave     = 0.0;
    p->busLfo      = 0.0;

    double mod1, mod2, busAmount[2];

    pot_maps(p, &wheel, &pressure, &mod1, &mod2, busAmount);
    p->mod2        = mod2;
    p->shSmooth   += (p->shHeld - p->shSmooth) * fmin(1.0, dt / SMOOTH_SH_SECONDS);

    bool   hadWave = p->audioWave;

    p->audioWave   = p->audioCutoff = false;

    for (int b = 0; b < 2; b++) {
        uint32_t base   = b ? kVyParamPedSource : kVyParamMwSource;
        int      shape  = plain_int(p, base + 2);
        double   amount = fmax(0.0, fmin(16383.0, plain(p, base + 3) + busAmount[b]) - BUS_DEAD_ZONE) / 16383.0 * (b ? mod1 : (BUS_WHEEL_GAIN * wheel));
        double   by     = bus_shaping(p, shape, envF, wheel, pressure);
        double   v      = bus_source(p, plain_int(p, base), plain_int(p, b ? kVyParamPgmPedSource : kVyParamPgmMwSource), tri, sqr, envF, envA);

        double   gain   = BUS_SHAPE_SQUEEZE * tanh(by * amount / BUS_SHAPE_SQUEEZE);   // notes §109

        int      dest   = plain_int(p, base + 1);
        int      osc    = audio_source(plain_int(p, base), plain_int(p, b ? kVyParamPgmPedSource : kVyParamPgmMwSource));
        bool     audio  = (osc >= 0) && (dest <= 4) && (amount > 0.0);

        p->audioDest[b] = audio ? dest : -1;                       // notes §115
        p->audioOsc[b]  = osc;
        p->audioGain[b] = audio ? gain : 0.0;
        p->audioWave    = p->audioWave || (audio && (dest == 4));
        p->audioCutoff  = p->audioCutoff || (audio && (dest == 3));

        if ((amount > 0.0) && !audio) {
            bus_into(p, plain_int(p, base + 1), plain_int(p, b ? kVyParamPgmPedDest : kVyParamPgmMwDest), v * gain);
        }
    }

    if (p->audioWave && !hadWave) {
        for (int k = 0; k < 3; k++) {
            p->waveDc[k] = wave_offset(&p->dco[k].vco);
        }
    }
}

// notes §115: the busses an oscillator feeds, worked out for this sample - into Wave and the pitches here, the
// cutoff's part handed back
static double audio_busses(tVyPlugin * p, double smooth) {
    double wave = 0.0, cutoff = 0.0, pitch[3] = {0.0, 0.0, 0.0}, ownUnits = 0.0;

    for (int b = 0; b < 2; b++) {
        ownUnits += ((p->audioDest[b] == 4) && (p->audioOsc[b] == 2)) ? p->audioGainNow[b] : 0.0;
    }

    double osc3 = ((ownUnits > 0.0) && p->dco[2].voyager) ? osc3_own_bus(p, ownUnits) : osc3_bus(p);

    for (int b = 0; b < 2; b++) {
        p->audioGainNow[b] += (p->audioGain[b] - p->audioGainNow[b]) * smooth;

        if (p->audioDest[b] < 0) {
            continue;
        }
        double v = p->audioGainNow[b] * ((p->audioOsc[b] == 2) ? osc3 : p->dco[p->audioOsc[b]].lastOut);

        switch (p->audioDest[b]) {
            case 0: pitch[0] += bus_pitch(v);
                pitch[1]     += bus_pitch(v);
                pitch[2]     += bus_pitch(v);
                break;

            case 1: pitch[1] += BUS_PITCH_SINGLE * bus_pitch(v);
                break;

            case 2: pitch[2] += bus_pitch(v);
                break;

            case 3: cutoff   += fmin(BUS_CUTOFF_TOP, fmax(BUS_CUTOFF_FLOOR, BUS_CUTOFF_STEPS * v));
                break;

            default: wave    += VOYAGER_STEPS * BUS_WAVE_UNITS * v;
                break;
        }
    }

    for (int k = 0; k < 3; k++) {
        if (p->audioWave && p->dco[k].voyager) {
            vy_vco_shape_fast(&p->dco[k].vco, wave_with_mod(p->waveNow[k], p->waveModNow[k] + wave));
        }
        double by = (pitch[k] == 0.0) ? 1.0 : exp2(BUS_PITCH_SEMITONES * pitch[k] / 12.0);

        if (k == 2) {
            p->audioPitch3 = by;
        } else {
            p->dco[k].increment = fmin(0.45, p->dco[k].increment * by);
        }
    }

    return cutoff;
}

// notes §115: the cycle between fixed levels while the Wave moves this fast - only its slow mean is taken off
static double audio_wave_level(tVyPlugin * p, int k, double hp) {
    if (!p->audioWave || !p->dco[k].voyager) {
        return 0.0;
    }
    double dc = wave_offset(&p->dco[k].vco) - p->waveDc[k];

    p->waveDc[k] += hp * dc;
    return dc;
}

// notes §10: one control tick - the envelopes advanced by dt, and the targets the audio then glides to
// notes §55: with a drive curve on, the output follows how much could be coming through - the loudest source's
// Level, the resonance near oscillation, and how far the filter is open - rising at once, falling over 32 ms
static void drive_gate(tVyPlugin * p, double dt) {
    double target = 1.0;

    if (plain_int(p, kVyParamDriveCurve) != 0) {
        bool   fewer   = (unison_mode(p) != 0) || (para_voices(p) > 0);
        double dial1   = fmin(127.0, fmax(0.0, plain(p, kVyParamOsc1Level) + p->mod[eModOsc1Level]));
        double dial2   = fewer ? 0.0 : fmin(127.0, fmax(0.0, plain(p, kVyParamOsc2Level) + p->mod[eModOsc2Level]));
        double dial3   = fewer ? 0.0 : fmin(127.0, fmax(0.0, plain(p, kVyParamOsc3Level) + p->mod[eModOsc3Level]));
        double noise   = 2.0 * fmin(127.0, fmax(0.0, plain(p, kVyParamNoiseLevel) + p->mod[eModNoiseLevel]));
        double res     = fmin(128.0, fmax(0.0, 16.0 * (p->resonance + p->mod[eModResonance] - 100.0)));
        double loudest = fmax(fmax(fmax(dial1, dial2), fmax(dial3, noise)), res);
        int    type    = plain_int(p, kVyParamFilterType);
        double open    = 1.0;

        if (type == 0) {   // DUAL LP; HP/LP gates as the band-pass it stands in for (notes §78)
            open = fmin(1.0, fmax(0.0, (res / 256.0) + ((p->cutoffTarget - DRIVE_GATE_LP_FROM) / 32.0)));
        } else if (type == 3) {
            open = fmin(1.0, fmax(0.0, (res / 256.0) + ((118.0 - p->cutoffTarget) / 32.0)));
        }
        target = fmin(1.0, fmax(0.0, ((loudest * open) - 8.0) / 16.0));
    }
    p->driveGate = (target > p->driveGate) ? target : (p->driveGate + ((target - p->driveGate) * (1.0 - exp(-dt / DRIVE_GATE_FALL_S))));
}

// notes §99: the Voyager's Volume, a stage of its own after the envelope's VCA
static double volume_gain(double x) {
    return (x <= VOLUME_LAW_OFFSET) ? 0.0 : pow((fmin(1.0, x) - VOLUME_LAW_OFFSET) / (1.0 - VOLUME_LAW_OFFSET), VOLUME_LAW_POWER);
}

// notes §107: what a touch turns over, restarts and leaves behind
static const uint32_t kTouchSwitch[14] = {
    kVyParamCount,    kVyParamGlideOn,   kVyParamReleaseOn, kVyParamOscSync,   kVyParamOscFm,      kVyParamOsc3Keytrack, kVyParamOsc3Range,
    kVyParamExtLevel, kVyParamOsc1Level, kVyParamOsc2Level, kVyParamOsc3Level, kVyParamNoiseLevel, kVyParamFilterType,   kVyParamCount
};

// notes §117: the axes glide between the positions that arrive; a new touch starts where it lands
static void touch_glide(tVyPlugin * p, double dt, bool on) {
    double by = 1.0 - exp(-dt / TOUCH_GLIDE_S);

    for (int a = 0; a < 3; a++) {
        double to      = plain(p, kVyParamTouchX + (uint32_t)a) / 16383.0;
        bool   follows = p->touched[a] && (p->touchWas || !on);

        if (follows && p->touchFollows[a]) {
            p->touchMid[a] += (to - p->touchMid[a]) * by;
            p->touchNow[a] += (p->touchMid[a] - p->touchNow[a]) * by;
        } else {
            p->touchMid[a] = p->touchNow[a] = to;
        }
        p->touchFollows[a] = follows;
    }
}

static void touch_gate(tVyPlugin * p, double dt) {
    bool on = plain_int(p, kVyParamTouchGate) != 0;

    touch_glide(p, dt, on);

    if (on && !p->touchWas && (plain_int(p, kVyParamTsGateLfo) != 0)) {
        p->lfo1.phase  = 0.0;
        p->lfoPhaseWas = 0.0;
    }

    if (!on && p->touchWas) {
        if (plain_int(p, kVyParamTsMemory) == 0) {   // back to the dials
            p->touched[0] = p->touched[1] = p->touched[2] = false;
        }

        if (plain_int(p, kVyParamTsMemModBus) == 0) {
            p->busTouch[0] = p->busTouch[1] = 0.0;
        }
    }
    p->touchWas   = on;

    if (on) {
        p->busTouch[0] = (2.0 * p->touchNow[0]) - 1.0;
        p->busTouch[1] = (2.0 * p->touchNow[1]) - 1.0;
    }
    p->gateFlipId = kVyParamCount;
    int      which = plain_int(p, kVyParamTsGateSwitch);
    uint32_t id    = ((which > 0) && (which < 14)) ? kTouchSwitch[which] : kVyParamCount;

    if (!on || (id == kVyParamCount)) {
        return;
    }
    double   now   = plain(p, id);

    if ((which >= 7) && (which <= 11)) {   // a mixer switch: its level, or nothing
        p->gateFlipValue = (now > 0.0) ? 0.0 : plain(p, kVyParamTsGateLevel);
    } else {
        p->gateFlipValue = (now >= 0.5) ? 0.0 : 1.0;
    }
    p->gateFlipId = id;
}

static double lfo1_step(tVyPlugin * p, const tVyPlugin * dials, double dt) {
    double rate   = plain(dials, kVyParamLfo1Speed) + p->mod[eModLfo1Speed];
    double bussed = fmin(rate + p->busLfo, fmax(rate, BUS_LFO_TOP));   // notes §104: the bus takes it no further

    return vy_lfo_step(&p->lfo1, dt, fmin(127.0, fmax(0.0, bussed)), plain_int(dials, kVyParamLfo1Shape));
}

// notes §14: LFO 2 holds at zero through its delay, then starts from the middle going up
static double lfo2_step(tVyPlugin * p, const tVyPlugin * dials, double dt) {
    if (p->lfo2Wait > 0.0) {
        p->lfo2Wait  -= dt;
        p->lfo2.phase = LFO2_START_PHASE;
        return 0.0;
    }
    return vy_lfo_step(&p->lfo2, dt, plain(dials, kVyParamLfo2Speed), 1);
}

static void lfos_idle(tVyPlugin * p, const tVyPlugin * dials, double seconds) {   // notes §70: a sleeping voice's LFOs go on
    lfo1_step(p, dials, seconds);
    lfo2_step(p, dials, seconds);
}

static void control_tick(tVyPlugin * p, double dt) {
    drift_tick(p, dt);
    touch_gate(p, dt);
    double envF       = vy_env_step(&p->filterEnv, dt, rate_dial(p, kVyParamEnvFAttack, eModEnvFRates), rate_dial(p, kVyParamEnvFDecay, eModEnvFRates),
                                    sustain_dial(p, kVyParamEnvFSustain), release_dial(p, kVyParamEnvFRelease, eModEnvFRates), (tVyEnvLoop)plain_int(p, kVyParamEnvFLoop));
    double envA       = vy_env_step(&p->ampEnv, dt, rate_dial(p, kVyParamEnvAAttack, eModEnvARates), rate_dial(p, kVyParamEnvADecay, eModEnvARates),
                                    sustain_dial(p, kVyParamEnvASustain), release_dial(p, kVyParamEnvARelease, eModEnvARates), (tVyEnvLoop)plain_int(p, kVyParamEnvALoop));
    double note       = p->lastNote;   // notes §79: the note KB Mode plays

    glide_step(p, dt);
    double lfo1       = lfo1_step(p, p, dt);
    double lfo2       = lfo2_step(p, p, dt);
    // notes §13: the eight slots, summed per target
    double source[25] = {0};

    double wheel      = plain(p, kVyParamModWheel) / 127.0;
    double pressure   = (plain_int(p, kVyParamAftertouch) != 0) ? (plain(p, kVyParamPressure) / 127.0) : 0.0;   // notes §71

    source[1]                = lfo1;
    source[2]                = lfo1 * wheel;          // notes §28
    source[3]                = lfo1 * pressure;
    source[11]               = plain(p, kVyParamPitchBend);
    source[12]               = wheel;
    source[13]               = pressure;
    source[14]               = plain(p, kVyParamBreath) / 127.0;
    source[15]               = plain(p, kVyParamControlXIn) / 127.0;   // CONTROL-X: the CC the Control X setting names
    source[16]               = p->releaseVelocity;
    source[4]                = lfo2;
    source[5]                = lfo2 * envA;
    source[6]                = envF;
    source[7]                = envA;
    source[8]                = p->velocity;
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
        int    src          = plain_int(p, kVyParamMod1Source + (3 * m));
        int    target       = plain_int(p, kVyParamMod1Target + (3 * m));
        double d            = plain(p, kVyParamMod1Amount + (3 * m)) - 64.0 + ((m == 0) ? mod1Shift : 0.0);

        d            = fmin(63.0, fmax(-64.0, d));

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

        sum[target] += contribution;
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

    p->delayAt       = (p->delayAt + 1) % DELAY_LINE_MS;
    voyager_busses(p, dt, envF, envA, wheel, pressure);

    update_dcos(p);

    for (int v = 0; v < PARA_VOICES_MAX; v++) {
        if (p->voice[v].note >= 0) {
            set_voice_pitch(p, &p->voice[v]);
        }
    }

    // notes §15: one VCA curve, of envelope × the volume velocity has moved
    // notes §15a: a sound's Volume gives way to velocity as Amp Velocity rises above 64
    double velAmount = (plain(p, kVyParamAmpVelocity) - 64.0) / 64.0;
    double volume    = (plain(p, kVyParamVolume) * (1.0 - (0.5 * fmax(0.0, velAmount)))) + (p->velocity * 127.0 * velAmount) + p->mod[eModVolume];

    double vcaIn     = envA * p->driveGate; // notes §55
    double envGain   = vy_vca_gain(vcaIn);

    p->volumeTarget  = volume_gain(volume / 127.0);
    p->vcaTarget     = envGain * p->volumeTarget;  // notes §99
    // notes §53: each side's VCA sees envelope x volume x sqrt(its share); a panning mod moves Pan half as far, the other way
    double right     = fmin(1.0, fmax(0.0, (plain(p, kVyParamPan) + (0.5 * p->mod[eModPanning])) / 128.0));

    p->panTarget[0]  = (envGain > 0.0) ? (vy_vca_gain(vcaIn * sqrt(2.0 * (1.0 - right))) / envGain) : 1.0;
    p->panTarget[1]  = (envGain > 0.0) ? (vy_vca_gain(vcaIn * sqrt(2.0 * right)) / envGain) : 1.0;
    // notes §104: the PGM bus into PAN turns the two outputs apart, positive towards the left
    double panUp     = pow(10.0, BUS_PAN_UP_DB * tanh(fabs(p->busPan) / BUS_PAN_UP_KNEE) / 20.0);
    double panDown   = pow(10.0, BUS_PAN_DOWN_DB * tanh(fabs(p->busPan) / BUS_PAN_DOWN_KNEE) / 20.0);

    p->panTarget[0] *= (p->busPan >= 0.0) ? panUp : panDown;
    p->panTarget[1] *= (p->busPan >= 0.0) ? panDown : panUp;

    if (plain_int(p, kVyParamOutput) != eVyOutputStereo) {   // notes §93: one output in both channels, its level with it
        int side = (plain_int(p, kVyParamOutput) == eVyOutputLeft) ? 0 : 1;

        p->panTarget[1 - side] = p->panTarget[side];
    }
    // notes §29: velocity deepens the filter envelope; it is not an offset of its own
    p->cutoffTarget  = p->cutoff
                       + (envF * (((plain(p, kVyParamFilterEnvAmount) - 64.0 + p->mod[eModVcfEnvAmount]) * ENV_CUTOFF_PER_UNIT)
                                  + ((plain(p, kVyParamFilterVelocity) - 64.0) * p->velocity * 127.0 / 128.0)))
                       + p->mod[eModCutoff]
                       + (((plain(p, kVyParamFilterKeytrack) - 64.0) / 32.0) * KEYTRACK_STEPS_PER_NOTE * (((double)p->glidePitch / 256.0) - KEYTRACK_REFERENCE_NOTE));   // notes §80a

    if (!p->audioCutoff) {                                                  // notes §115: else held to its range with the bus in it
        p->cutoffTarget = fmin(CUTOFF_SUM_TOP, fmax(0.0, p->cutoffTarget)); // notes §86
    }
    drive_gate(p, dt);
}

static bool anomalies_on(const tVyPlugin * p) {
    double beyond;

    return anomaly_amount(p, &beyond) > 0.0;
}

// notes §7
static void glide_controls(tVyPlugin * p, bool jump) {
    double coeff    = jump ? 1.0 : (1.0 - exp(-1.0 / (CONTROL_GLIDE_SECONDS * p->sampleRate)));

    p->cutoff    += (dial14(p, kVyParamCutoff) - p->cutoff) * coeff;    // the knob, before any modulation
    p->resonance += (dial14(p, kVyParamResonance) - p->resonance) * coeff;

    double modCoeff = jump ? 1.0 : (1.0 - exp(-1.0 / (WAVE_MOD_SMOOTH_SECONDS * p->sampleRate)));

    for (int i = 0; i < 3; i++) {   // notes §77
        p->waveNow[i]    += (p->waveTarget[i] - p->waveNow[i]) * coeff;
        p->waveModNow[i] += (p->waveMod[i] - p->waveModNow[i]) * modCoeff;

        if (!p->audioWave) {   // notes §115
            vy_vco_shape(&p->dco[i].vco, wave_with_mod(p->waveNow[i], p->waveModNow[i]));
        }
    }
}

// notes §35: the instrument's oscillators run free, so their phases at a note are anyone's; each instance starts its
// own somewhere (the same each time it is created, so an offline render repeats)
static void free_running_phases(tVyPlugin * p) {
    vy_vco_table_init();
    p->dco[2].vco.third = true;   // vyVco notes §8
    p->audioDest[0]     = p->audioDest[1] = -1;
    p->audioPitch3      = 1.0;

    static uint32_t instances = 0;
    uint32_t        seed      = 0x9E3779B9u * ++instances;
    tVyDco *        dcos[]    = {&p->dco[0], &p->dco[1], &p->dco[2]};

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
static void same_phases(tVyPlugin * v, const tVyPlugin * p) {
    for (int i = 0; i < DCO_COUNT; i++) {
        v->dco[i].phase = p->dco[i].phase;
    }

    for (int i = 0; i < UNISON_OSCS; i++) {
        v->unison[i].phase = p->unison[i].phase;
    }
}

static _Thread_local bool gMakingVoice;   // notes §57: an extra voice makes no voices of its own

static void link_tick(void * inst);

static void * vy_create(const tSynthLibPluginDesc * desc) {
    tVyPlugin * p = (tVyPlugin *)calloc(1, sizeof(tVyPlugin));

    if (p == NULL) {
        return NULL;
    }
    p->through.on          = !desc->isInstrument;
    p->gateFlipId          = kVyParamCount; // notes §107: nothing turned over
    vy_voyager_cc_reset(&p->cc);
    synthlib_cc_in_reset(&p->ccState);
    synthlib_swap_fade_init(&p->fade);
    p->sampleRate          = 48000.0;
    p->hostTempo           = 120.0;
    p->noise               = 0x9E3779B9u;
    p->oversample          = OVERSAMPLE_DEFAULT;
    free_running_phases(p);
    snprintf(p->soundName, sizeof(p->soundName), "INIT");
    vy_arp_reset(&p->arp);
    p->hwChannelKnown      = -1.0;
    p->hwLock              = -1;
#ifndef VY_NO_EDITOR
    vy_hardware_init();
    synthlib_panel_ui_prefs_init("VoyAlike");   // the prefs file, the dial mode and the look
    hardware_link_menu_init("voyagerPort", NULL);
    synthlib_idle_add(p, link_tick);
#endif
    p->filterEnv.timeScale = FILTER_ENV_TIME_SCALE;
    p->ampEnv.timeScale    = 1.0;

    for (uint32_t i = 0; i < kVyParamCount; i++) {
        p->param[i] = gVyParams[i].defaultNormalized;
    }

    p->oversample          = 1 << plain_int(p, kVyParamOversample);
    build_decimator(p);
    (void)vy_presets();
    p->startPreset         = true;
    vy_filter_init(&p->filter, p->sampleRate * p->oversample);
    vy_filter_init(&p->filterB, p->sampleRate * p->oversample);
    vy_drive_init(&p->drive, p->sampleRate * p->oversample);
    vy_drive_init(&p->driveB, p->sampleRate * p->oversample);
    init_clicks(p);   // notes §126
    glide_controls(p, true);
    p->cutoffNow           = p->cutoffTarget = p->cutoff;
    p->lastNote            = KEYTRACK_REFERENCE_NOTE;
    p->glidePitch          = (int64_t)KEYTRACK_REFERENCE_NOTE * 256;   // notes §42: running before the first note
    update_filter(p);

    p->polyLastNote        = -1;

    if (!gMakingVoice) {
        gMakingVoice = true;
        p->busOwned  = (tVyBus *)calloc(1, sizeof(tVyBus));

        for (int i = 0; i < POLY_VOICES_MAX; i++) {
            p->poly[i].note = -1;

            if (i > 0) {
                tVyPlugin * v = (tVyPlugin *)vy_create(desc);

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
    synthlib_log_line("created - VoyAlike %s", VYA_VERSION_STRING);
    return p;
}

static void vy_destroy(void * inst) {
    synthlib_idle_remove(inst);
    synthlib_hardware_notes_stop(&((tVyPlugin *)inst)->hwNotes);
    synthlib_through_free(&((tVyPlugin *)inst)->through);

    for (int i = 1; i < POLY_VOICES_MAX; i++) {
        if (((tVyPlugin *)inst)->poly[i].engine != NULL) {
            vy_destroy(((tVyPlugin *)inst)->poly[i].engine);
        }
    }

#ifndef VY_NO_EDITOR
    hardware_link_release(&((tVyPlugin *)inst)->hwLock);
#endif
    free(((tVyPlugin *)inst)->busOwned);
    free(inst);
}

// notes §24: the plug-in's own state, after the parameters - the sound's name, the file, the dump a save keeps and
// (VYS2, notes §48) the preset it came from
#define STATE_MAGIC_V1     "VYS1"
#define STATE_MAGIC        "VYS4"   // the whole sound in its dump since 2026-12-17
#define STATE_MAGIC_V3     "VYS3"   // 137-byte dumps: the name and the preset are kept
#define STATE_LENGTH_V1    (4 + (VY_SOUND_NAME_LENGTH + 1) + 1 + VY_DUMP_LENGTH + 1024)
#define STATE_LENGTH       (STATE_LENGTH_V1 + 2)

static size_t vy_get_state(void * inst, void * out, size_t len) {
    tVyPlugin * p = (tVyPlugin *)inst;
    uint8_t *   o = (uint8_t *)out;

    if ((out == NULL) || (len < STATE_LENGTH)) {
        return STATE_LENGTH;
    }
    memcpy(o, STATE_MAGIC, 4);
    memcpy(o + 4, p->soundName, VY_SOUND_NAME_LENGTH + 1);
    o[4 + VY_SOUND_NAME_LENGTH + 1] = p->haveBase ? 1 : 0;
    memcpy(o + 4 + VY_SOUND_NAME_LENGTH + 2, p->baseDump, VY_DUMP_LENGTH);
    memcpy(o + 4 + VY_SOUND_NAME_LENGTH + 2 + VY_DUMP_LENGTH, p->patchPath, 1024);
    o[STATE_LENGTH_V1]              = (uint8_t)(p->preset >> 8);
    o[STATE_LENGTH_V1 + 1]          = (uint8_t)(p->preset & 0xFF);
    return STATE_LENGTH;
}

#define STATE_DUMP_V3      (137)
#define STATE_LENGTH_V3    (4 + (VY_SOUND_NAME_LENGTH + 1) + 1 + STATE_DUMP_V3 + 1024 + 2)

static void vy_set_state(void * inst, const void * data, size_t len) {
    tVyPlugin *     p  = (tVyPlugin *)inst;
    const uint8_t * d  = (const uint8_t *)data;

    if ((data != NULL) && (len >= STATE_LENGTH_V3) && (memcmp(d, STATE_MAGIC_V3, 4) == 0)) {
        int number = (d[STATE_LENGTH_V3 - 2] << 8) | d[STATE_LENGTH_V3 - 1];

        atomic_store(&p->startPreset, false);
        atomic_store(&p->wantPreset, 0);
        synthlib_swap_fade_end(&p->fade);
        p->preset                          = ((number >= 1) && (number <= VY_PRESETS_MAX)) ? number : 0;
        atomic_store(&p->programShown, p->preset);
        memcpy(p->soundName, d + 4, VY_SOUND_NAME_LENGTH + 1);
        p->soundName[VY_SOUND_NAME_LENGTH] = '\0';
        p->haveBase                        = false;
        return;
    }
    bool            v2 = (data != NULL) && (len >= STATE_LENGTH) && (memcmp(d, STATE_MAGIC, 4) == 0);

    if (!v2 && ((data == NULL) || (len < STATE_LENGTH_V1) || (memcmp(d, STATE_MAGIC_V1, 4) != 0))) {
        return;
    }
    atomic_store(&p->startPreset, false); // a project's sound, not P001
    atomic_store(&p->wantPreset, 0);      // nor a program change still waiting for its fade, which would land on this sound
    synthlib_swap_fade_end(&p->fade);
    p->preset                          = v2 ? ((d[STATE_LENGTH_V1] << 8) | d[STATE_LENGTH_V1 + 1]) : 0;
    p->preset                          = ((p->preset >= 1) && (p->preset <= VY_PRESETS_MAX)) ? p->preset : 0;
    atomic_store(&p->programShown, p->preset);
    memcpy(p->soundName, d + 4, VY_SOUND_NAME_LENGTH + 1);
    p->soundName[VY_SOUND_NAME_LENGTH] = '\0';
    p->haveBase                        = d[4 + VY_SOUND_NAME_LENGTH + 1] != 0;
    memcpy(p->baseDump, d + 4 + VY_SOUND_NAME_LENGTH + 2, VY_DUMP_LENGTH);
    memcpy(p->patchPath, d + 4 + VY_SOUND_NAME_LENGTH + 2 + VY_DUMP_LENGTH, 1024);
    p->patchPath[1023]                 = '\0';

    // notes §48: a project from before the preset was saved - its file's number, or the slot its dump came from
    if (!v2) {
        int slot = (p->haveBase && (p->baseDump[5] != 0x7F)) ? (((p->baseDump[5] << 7) | p->baseDump[6]) + 1) : 0;

        p->preset = (vy_patch_file_number(p->patchPath) != 0) ? vy_patch_file_number(p->patchPath) : slot;
        p->preset = ((p->preset >= 1) && (p->preset <= VY_PRESETS_MAX)) ? p->preset : 0;
        atomic_store(&p->programShown, p->preset);
    }
}

static void vy_prepare(void * inst, const tSynthLibSetup * setup) {
    tVyPlugin * p = (tVyPlugin *)inst;

    for (int i = 1; i < POLY_VOICES_MAX; i++) {
        if (p->poly[i].engine != NULL) {
            vy_prepare(p->poly[i].engine, setup);
        }
    }

    p->sampleRate = setup->sampleRate;
    synthlib_tap_init(&p->tap, p->sampleRate);

    if (setup->offline) {
        atomic_store(&p->startPreset, false);   // notes §48: an offline render plays what it is given
    }
    vy_filter_init(&p->filter, p->sampleRate * p->oversample);
    vy_filter_init(&p->filterB, p->sampleRate * p->oversample);
    vy_drive_init(&p->drive, p->sampleRate * p->oversample);
    vy_drive_init(&p->driveB, p->sampleRate * p->oversample);
    init_clicks(p);   // notes §126
    glide_controls(p, true);
    p->cutoffNow  = p->cutoffTarget = p->cutoff;
    p->lastNote   = KEYTRACK_REFERENCE_NOTE;
    p->glidePitch = (int64_t)KEYTRACK_REFERENCE_NOTE * 256;
    update_filter(p);
    update_dcos(p);
    synthlib_hardware_notes_prepare(&p->hwNotes, setup);
    synthlib_through_prepare(&p->through, setup);
}

static void vy_reset(void * inst) {
    tVyPlugin * p = (tVyPlugin *)inst;

    for (int i = 0; i < POLY_VOICES_MAX; i++) {
        p->poly[i].held = false;
        p->poly[i].note = -1;

        if ((i > 0) && (p->poly[i].engine != NULL)) {
            vy_reset(p->poly[i].engine);
            p->poly[i].quiet = POLY_QUIET_BLOCKS;
        }
    }

    p->queue.count   = 0;
    p->noteCount     = 0;

    for (int v = 0; v < PARA_VOICES_MAX; v++) {
        p->voice[v] = (tVyVoice){
            .note = -1
        };
    }

    vy_env_reset(&p->ampEnv);
    vy_env_reset(&p->filterEnv);
    vy_arp_reset(&p->arp);
    p->arpActiveSeen = plain_int(p, kVyParamArpActive);
    p->voicesSeen    = -1;
    memset(p->sustained, 0, sizeof(p->sustained));
    p->vca           = p->vcaTarget = p->vcaKick = 0.0;
    p->pan[0]        = p->pan[1] = p->panTarget[0] = p->panTarget[1] = 1.0;
    p->driveGate     = 1.0;
    p->cutoffNow     = p->cutoffTarget = p->cutoff;
    vy_filter_reset(&p->filter);
    vy_filter_reset(&p->filterB);
    memset(p->history, 0, sizeof(p->history));
    memset(p->historyB, 0, sizeof(p->historyB));
}

static void vy_set_active(void * inst, bool active) {
    (void)active;
    vy_reset(inst);
    synthlib_hardware_notes_stop(&((tVyPlugin *)inst)->hwNotes);
}

// a host may stop without switching off, or ask for silence: no key stays down here or on the linked instrument
static void vy_let_go(void * inst) {
    vy_set_active(inst, false);
}

static void vy_set_processing(void * inst, bool running) {
    (void)running;
    vy_let_go(inst);
}

static void remove_note(tVyPlugin * p, uint8_t note) {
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
static bool triggers(tVyPlugin * p, bool first, bool returning);
static bool arp_on(const tVyPlugin * p);

static bool trigger(tVyEnv * e, int mode, bool fresh, bool returning) {
    if (((mode <= 1) && !fresh) || (returning && (mode != 2) && (mode != 3))) {
        return false;
    }

    if ((mode == 1) || (mode == 3)) {
        e->level = 0.0;
    }
    vy_env_gate_on(e);
    return true;
}

static void play_note_on(tVyPlugin * p, uint8_t note, float velocity) {
    remove_note(p, note);
    p->sustained[note & 127] = false;

    if (p->noteCount == NOTE_STACK_SIZE) {
        memmove(&p->notes[0], &p->notes[1], NOTE_STACK_SIZE - 1);
        p->noteCount--;
    }
    bool   first = (p->noteCount == 0);

    p->velocity              = velocity;

    double was   = first ? -1.0 : priority_note(p);

    p->notes[p->noteCount++] = note;
    p->lastNote              = priority_note(p);   // notes §79: KB Mode picks the note among those held
    glide_hook(p);

    if (!first && (p->lastNote == was) && (para_voices(p) == 0) && !arp_on(p)) {
        return;                                    // the note playing stays, as on the Voyager
    }
    bool   glide = p->glideKnown && (glide_now(p) || p->arpGlide);   // notes §82

    if (!glide) {
        p->glidePitch = (int64_t)llround(p->lastNote * 256.0);
    }
    p->glideKnown            = true;
    update_dcos(p);

    if (para_voices(p) > 0) {
        para_note_on(p, note, para_voices(p));
    }

    if (triggers(p, first, false) && osc_reset_on(p)) {   // notes §126: a note the amp envelope starts again
        reset_oscillators(p);
    }
}

// notes §27: the filter envelope's trigger restarts LFO 2 (and its delay) unless it is FREE and a fast-shaped LFO 1;
// true when the amp envelope was triggered
static bool triggers(tVyPlugin * p, bool first, bool returning) {
    int sync = plain_int(p, kVyParamLfoSync);

    // notes §79: KB sync restarts the LFO at every key, Env Gate at a new gate; it starts at the bottom, rising
    if (!returning && ((sync == 2) || ((sync == 3) && first))) {
        p->lfo1.phase  = 0.0;
        p->lfoPhaseWas = 0.0;
    }

    if (trigger(&p->filterEnv, plain_int(p, kVyParamEnvFTrigger), first, returning)) {
        p->lfo2Wait = LFO2_DELAY_MS_PER_STEP2 * 0.001 * plain(p, kVyParamLfo2Delay) * plain(p, kVyParamLfo2Delay);

        if (plain_int(p, kVyParamLfo2Phase) != eVyLfoPhaseFree) {
            p->lfo2.phase = LFO2_NOTE_PHASE;
        }

        if (plain_int(p, kVyParamLfo1Shape) < LFO_SLOW_SHAPES_FROM) {
            vy_lfo_note(&p->lfo1, (tVyLfoPhase)plain_int(p, kVyParamLfo1Phase));
        }
    }
    return trigger(&p->ampEnv, plain_int(p, kVyParamEnvATrigger), first, returning);
}

// notes §17: the sounding key let go with others held - back to the newest of them; NORM, FNGR and FNOFF glide there
static void return_to_held(tVyPlugin * p) {
    p->lastNote = priority_note(p);

    if (!glide_now(p)) {                           // notes §82
        p->glidePitch = (int64_t)llround(p->lastNote * 256.0);
    }
    triggers(p, false, true);
}

static void release_note(tVyPlugin * p, uint8_t note) {
    bool sounding = (p->noteCount > 0) && (priority_note(p) == note);

    remove_note(p, note);
    glide_hook(p);

    if (sounding && (p->noteCount > 0)) {
        return_to_held(p);
    }
    update_dcos(p);
    para_note_off(p, note);

    if (p->noteCount == 0) {
        vy_env_gate_off(&p->ampEnv);
        vy_env_gate_off(&p->filterEnv);
    }
}

// every note this engine holds let go at once, with no return to any of them (each in turn would retrigger the next)
static void release_all(tVyPlugin * p) {
    for (int i = 0; i < p->noteCount; i++) {
        para_note_off(p, p->notes[i]);
    }

    p->noteCount = 0;
    memset(p->sustained, 0, sizeof(p->sustained));
    glide_hook(p);
    vy_env_gate_off(&p->ampEnv);
    vy_env_gate_off(&p->filterEnv);
}

// notes §32: with the arpeggiator on, keys go to it and it plays the voice
static bool arp_on(const tVyPlugin * p) {
    (void)p;
    return false;                                  // the Voyager has no arpeggiator
}

static void arp_settings(const tVyPlugin * p, tVyArpSettings * s) {
    int    accent  = plain_int(p, kVyParamArpAccent);

    s->active   = arp_on(p) ? plain_int(p, kVyParamArpActive) : eVyArpOff;
    s->mode     = plain_int(p, kVyParamArpMode);
    s->octaves  = plain_int(p, kVyParamArpRange) + 1;
    s->clock    = plain_int(p, kVyParamArpClock);
    s->duration = plain_int(p, kVyParamArpStep);
    s->swing    = (fmin(114.0, fmax(14.0, plain(p, kVyParamArpSwing) + p->mod[eModArpSwing])) - 14.0) / 100.0;   // measured: the first of a pair's share
    s->delay    = (plain(p, kVyParamArpDelay) - 64.0) / 100.0;
    s->length   = plain_int(p, kVyParamArpLength) + 1;
    s->quirks   = false;   // notes §123

    for (int i = 0; i < VY_ARP_STEPS; i++) {
        s->steps[i] = (uint8_t)plain_int(p, kVyParamArpStep1 + (uint32_t)i);
    }

    // notes §32: a bipolar source is centred on 64, a unipolar one runs from 0 (the instrument's own scaling)
    bool   bipolar = (accent == 1) || (accent == 2) || (accent == 4) || (accent == 5) || ((accent >= 9) && (accent <= 11));
    double v       = p->source[(accent > 0) && (accent < 25) ? accent : 0];

    s->accent   = (accent == 0) ? -1.0 : fmin(127.0, fmax(0.0, bipolar ? (64.0 + (63.0 * v)) : (127.0 * v)));
}

static void play_note_off(tVyPlugin * p, uint8_t note);

static void arp_note(void * user, int note, int velocity, bool on, bool glide) {
    tVyPlugin * p = (tVyPlugin *)user;

    if (on) {
        p->arpGlide = glide;
        play_note_on(p, (uint8_t)note, (float)velocity / 127.0f);
        p->arpGlide = false;
    } else {
        play_note_off(p, (uint8_t)note);
    }
}

// notes §45: Arp Active changed (by hand or by a program change) - the voice handed between the keys and the arp
static void arp_follow_active(tVyPlugin * p) {
    int active = (arp_on(p) ? plain_int(p, kVyParamArpActive) : eVyArpOff);
    int was    = p->arpActiveSeen;

    if (active == was) {
        return;
    }
    p->arpActiveSeen = active;

    if (was == eVyArpOff) {
        release_all(p);
    }

    if ((active == eVyArpOn) || ((active == eVyArpHold) && (was == eVyArpOff))) {   // notes §123
        vy_arp_forget_released(&p->arp);
    }
}

// notes §57: how many voices are playing
static int poly_voices(const tVyPlugin * p) {
    int voices = plain_int(p, kVyParamVoices);

    return (voices < 1) ? 1 : ((voices > POLY_VOICES_MAX) ? POLY_VOICES_MAX : voices);
}

static tVyPlugin * poly_engine(tVyPlugin * p, int i) {
    return (i == 0) ? p : p->poly[i].engine;
}

// notes §57: a change of voice count (a preset brings its own) - every voice lets go of what it holds. One voice keeps
// every key in a list, the others one each; a key kept by the one way would never be released by the other, and was
// played again when a later key went up
static void release_sustained(tVyPlugin * p);

// notes §127
#define EDIT_OSCS          (1u)
#define EDIT_OVERSAMPLE    (2u)
#define EDIT_PEDAL_UP      (4u)

static void take_edits(tVyPlugin * p) {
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

static void voices_follow(tVyPlugin * p) {
    int voices = poly_voices(p);

    take_edits(p);

    if (voices == p->voicesSeen) {
        return;
    }

    if (p->voicesSeen >= 0) {
        for (int i = 0; i < POLY_VOICES_MAX; i++) {
            tVyPlugin * v = poly_engine(p, i);

            if (v != NULL) {
                release_all(v);
            }
            p->poly[i].held = false;
        }
    }
    p->voicesSeen = voices;
}

static void poly_note_off(tVyPlugin * p, int voices, uint8_t note, float velocity);

// notes §57: Same Note Piano gives the key its own voice back; else the longest-free voice (Stack passes over the key's
// own), else the oldest held
static int poly_pick(const tVyPlugin * p, int voices, uint8_t note, bool piano) {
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

static void poly_follow(tVyPlugin * p, tVyPlugin * v);
static void render_engine(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut, uint32_t frames, const tSynthLibTransport * t);

// notes §120: a voice that has been asleep starts with its coupling capacitors charged, as the plug-in's own engine
// (which never sleeps) has them, and its controls already where the sound puts them
static void voice_wake(tVyPlugin * p, tVyPlugin * v) {
    poly_follow(p, v);
    same_phases(v, p);

    v->cutoff         = p->cutoff;
    v->resonance      = p->resonance;
    v->mixCoupled     = p->mixCoupled;
    v->filterCoupled  = p->filterCoupled;
    v->filterCoupledB = p->filterCoupledB;
    v->osc3Coupled    = p->osc3Coupled;
    v->level2Coupled  = p->level2Coupled;
    v->feedCoupled    = p->feedCoupled;
    memcpy(v->oscEvenDc, p->oscEvenDc, sizeof(v->oscEvenDc));
    memcpy(v->waveDc, p->waveDc, sizeof(v->waveDc));
    memcpy(v->waveNow, p->waveNow, sizeof(v->waveNow));
    vy_filter_reset(&v->filter);
    vy_filter_reset(&v->filterB);
    v->slewed         = 0.0;

    control_tick(v, 0.0);
    memcpy(v->waveModNow, v->waveMod, sizeof(v->waveModNow));
    v->cutoffNow      = v->cutoffTarget;
    v->levelsSet      = false;
    v->tickCountdown  = 0;

    float   l[WAKE_FRAMES], r[WAKE_FRAMES];
    float * unheard[2] = {l, r};

    render_engine(v, NULL, 0, unheard, 2, WAKE_FRAMES, NULL);
}

static void poly_note_on(tVyPlugin * p, int voices, uint8_t note, float velocity) {
    bool           piano = plain_int(p, kVyParamSameNote) != 0;

    if (!piano) {
        poly_note_off(p, voices, note, p->releaseVelocity);   // notes §57: Stack lets the key's voice go on, released
    }
    int            i     = poly_pick(p, voices, note, piano);
    tVyPlugin *    v     = poly_engine(p, i);
    tVyPolyVoice * pv    = &p->poly[i];

    if (pv->held && (pv->note != note)) {
        release_note(v, (uint8_t)pv->note);
    }

    // a key held only by the pedal gives way
    if (!pv->held && (pv->note >= 0) && v->sustained[pv->note & 127]) {
        v->sustained[pv->note & 127] = false;
        release_note(v, (uint8_t)pv->note);
    }

    if ((i > 0) && (pv->quiet >= POLY_QUIET_BLOCKS)) {
        voice_wake(p, v);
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

static void poly_note_off(tVyPlugin * p, int voices, uint8_t note, float velocity) {
    for (int i = 0; i < voices; i++) {
        if (p->poly[i].held && (p->poly[i].note == note)) {
            tVyPlugin * v = poly_engine(p, i);

            v->releaseVelocity = velocity;
            p->poly[i].held    = false;
            play_note_off(v, note);
        }
    }
}

// notes §72: the oscilloscope steadies on the lowest key held
static void note_heard(tVyPlugin * p, uint8_t note, bool on) {
    int lowest = synthlib_held_notes_change(&p->held, note, on);

    if (lowest >= 0) {
        synthlib_tap_note(&p->tap, 440.0 * pow(2.0, (lowest - 69) / 12.0));
    }
}

// The linked instrument plays alone
static bool engine_off(const void * inst) {
    const tVyPlugin * p = (const tVyPlugin *)inst;

    return p->through.on || ((plain_int(p, kVyParamHwLink) != 0) && !(plain_int(p, kVyParamHwEngine) != 0));
}

static void vy_note_on(void * inst, uint8_t note, float velocity) {
    tVyPlugin *    p = (tVyPlugin *)inst;
    tVyArpSettings s;

    note_heard(p, note, true);

    if (engine_off(inst)) {
        return;
    }
    voices_follow(p);
    arp_follow_active(p);
    arp_settings(p, &s);
    vy_arp_key(&p->arp, &s, note, (int)lround(velocity * 127.0f), true);   // notes §45: the arp knows every key

    if (poly_voices(p) > 1) {
        poly_note_on(p, poly_voices(p), note, velocity);
    } else if (!arp_on(p)) {
        p->poly[0].note = note;
        p->poly[0].held = true;
        play_note_on(p, note, velocity);
    }
}

static void play_note_off(tVyPlugin * p, uint8_t note) {
    // notes §28: with the pedal down the note goes on sounding until the pedal is lifted
    if (plain(p, kVyParamSustain) >= 64.0) {
        p->sustained[note & 127] = true;
        return;
    }
    release_note(p, note);
}

static void vy_note_off(void * inst, uint8_t note, float velocity) {
    tVyPlugin *    p = (tVyPlugin *)inst;

    p->releaseVelocity = velocity;
    note_heard(p, note, false);
    voices_follow(p);
    arp_follow_active(p);
    tVyArpSettings s;

    arp_settings(p, &s);
    vy_arp_key(&p->arp, &s, note, 0, false);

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
static void release_sustained(tVyPlugin * p) {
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
    glide_hook(p);

    if ((p->noteCount > 0) && (p->notes[p->noteCount - 1] != sounding)) {
        return_to_held(p);
    }
    update_dcos(p);

    if (p->noteCount == 0) {
        vy_env_gate_off(&p->ampEnv);
        vy_env_gate_off(&p->filterEnv);
    }
}

// notes §43: the mixer's levels, with their modulation, as of this control tick
static void level_targets(tVyPlugin * p) {
    p->levelTarget[0]  = level_gain(p, kVyParamOsc1Level);

    // notes §8: in the unison and paraphonic modes osc 1's Level drives osc 3's mixer input, so osc 3's taper
    if ((unison_mode(p) != 0) || (para_voices(p) > 0)) {
        double cc = fmin(127.0, plain(p, kVyParamOsc1Level) + p->mod[eModOsc1Level]);

        p->levelTarget[0] = (cc <= LEVEL_SILENT_BELOW) ? 0.0 : pow((cc - LEVEL_SILENT_BELOW) / (127.0 - LEVEL_SILENT_BELOW), OSC3_LEVEL_EXPONENT);
    }
    p->levelTarget[1]  = level_gain(p, kVyParamOsc2Level);
    p->levelTarget[2]  = level_gain(p, kVyParamOsc3Level);  // notes §65: EXT plays the side-chain at osc 3's Level
    p->levelTarget[3]  = level_gain(p, kVyParamNoiseLevel);
    p->levelTarget[4]  = LEVEL_FEEDTHROUGH * (p->levelTarget[0] + p->levelTarget[1] + p->levelTarget[2]);
    p->levelTarget[0] *= level_trim(p, kVyParamOsc1Level, eModOsc1Level, 1.0); // notes §63: the mix, not the feedthrough
    p->levelTarget[1] *= level_trim(p, kVyParamOsc2Level, eModOsc2Level, 1.0);

    if (!p->levelsSet) {
        memcpy(p->levelNow, p->levelTarget, sizeof(p->levelNow));
        p->levelsSet = true;
    }
}

// notes §114: what a sound carries - every parameter but the settings, the performance controls and the touch itself
static bool sound_param(uint32_t id) {
    return vy_patch_carries(id) && !vy_param_retired(id);   // notes §125
}

static void preset_change(tVyPlugin * p, int number);

static void render_engine(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                          uint32_t frames, const tSynthLibTransport * t) {
    tVyPlugin *    p         = (tVyPlugin *)inst;

    if (atomic_exchange(&p->startPreset, false)) {   // notes §48
        preset_change(p, 1);
    }

    if ((atomic_load(&p->wantPreset) != 0) && synthlib_swap_fade_silent(&p->fade)) {
        preset_change(p, atomic_exchange(&p->wantPreset, 0));
        synthlib_swap_fade_end(&p->fade);
    }
    take_edits(p);
    // notes §30: a pulse is quieter than the DCO's saw; the three oscillators' share in the mix
    int32_t        shape1    = plain_int(p, kVyParamOsc1Shape);
    double         mix1      = (((shape1 == 1) || (shape1 == 2)) ? 1.0 : PULSE_LEVEL) * osc_gain(shape1, true);   // notes §63
    int32_t        shape2    = plain_int(p, kVyParamOsc2Shape);
    bool           synced    = plain_int(p, kVyParamOsc3Sync) != 0;
    bool           sync12    = plain_int(p, kVyParamOscSync) != 0;   // notes §101
    bool           fm31      = plain_int(p, kVyParamOscFm) != 0;
    // notes §39, §22: osc 2's pulse the other way up from osc 1's - and, synced, the way osc 1's is
    double         mix2      = ((shape2 == 0) ? (synced ? PULSE_LEVEL : -PULSE_LEVEL) : ((shape2 >= SHAPE_X3PWM) ? (PULSE_LEVEL * XPWM_SWING) : ((shape2 == 2) ? -1.0 : 1.0)))
                               * osc_gain(shape2, false);                                    // notes §39: osc 2's pulse and triangle the other way up; §63
    int32_t        shape3    = osc3_shape(p);
    double         gain3     = (p->dco[2].voyager ? OSC3_VOYAGER_GAIN : 1.0)
                               * level_trim(p, kVyParamOsc3Level, eModOsc3Level, OSC3_LEVEL_TRIM_SCALE); // notes §63
    bool           feedback  = shape3 == 4;
    double         coupling  = 1.0 - exp(-2.0 * M_PI * OSC3_COUPLING_HZ / (p->sampleRate * p->oversample));
    double         coupling2 = 1.0 - exp(-1.0 / (LEVEL2_COUPLING_S * p->sampleRate * p->oversample));
    double         swing2    = level2_swing(p);
    double         ceiling2  = level2_ceiling(p);
    int            routing   = feedback ? 0 : plain_int(p, kVyParamOsc3Routing);     // notes §25
    double         mixHp     = 1.0 - exp(-2.0 * M_PI * MIX_COUPLING_HZ / (p->sampleRate * p->oversample));

    double         feedHp    = 1.0 - exp(-2.0 * M_PI * FEEDTHROUGH_COUPLING_HZ / (p->sampleRate * p->oversample));
    double         evenHp    = 1.0 - exp(-2.0 * M_PI * OSC_EVEN_COUPLING_HZ / (p->sampleRate * p->oversample));
    double         thumpPole = 1.0 - exp(-1.0 / (THUMP_SECONDS * p->sampleRate));
    double         mixGain   = OSC_INTO_FILTER * ((routing != 0) ? ROUTED_MIX_GAIN : 1.0);

    int            curve     = plain_int(p, kVyParamDriveCurve);
    double         drive     = plain(p, kVyParamDrive) + p->mod[eModDrive];
    double         rateIn    = p->sampleRate * p->oversample;
    double         noiseRate = NOISE_LEVEL * sqrt(rateIn / NOISE_REFERENCE_RATE);
    double         noiseLp[5];
    double         noiseColour[4][3];
    double         hiss      = 0.0;   // notes §123: Hiss is no longer offered
    bool           thumpOn   = plain_int(p, kVyParamThump) != 0;
    int            voices    = para_voices(p);
    bool           unison    = unison_mode(p) != 0;
    bool           osc3Off   = unison || (voices > 0);                                // notes §8: the unison and paraphonic modes take osc 3 (and 2) over
    double         paraGain  = (voices == 8) ? PARA8_VOICE_LEVEL : PARA4_VOICE_LEVEL; // notes §12
    double         paraLp    = 1.0 - exp(-2.0 * M_PI * PARA_LOWPASS_HZ / (p->sampleRate * p->oversample));
    // notes §26: a voice fades in at the amp envelope's attack (Fade does not change it)
    double         fadeStep  = 1.0 / (fmax(1e-4, vy_env_attack_seconds(plain(p, kVyParamEnvAAttack))) * p->sampleRate * p->oversample);
    // notes §26: a released voice fades only while other keys hold the amp envelope; with every key up, the
    // envelope's own release is the release
    double         fadeOut1  = (p->noteCount > 0) ? voice_fade_out(p, kVyParamOsc1Fade) : 1.0;
    double         fadeOut2  = (p->noteCount > 0) ? voice_fade_out(p, kVyParamOsc2Fade) : 1.0;
    bool           steps     = anomalies_on(p);
    double         master    = pow(plain(p, kVyParamMaster) / 127.0, 2.0);             // notes §19
    double         headroom  = synthlib_headroom_gain(plain_int(p, kVyParamHeadroom)); // notes §19: GLOBAL's Headroom
    int            tick      = steps ? (int)lround(CONTROL_TICK_SECONDS * p->sampleRate) : 1;
    double         smooth    = 1.0 - exp(-1.0 / (CONTROL_SMOOTH_SECONDS * p->sampleRate));
    double         kickFall  = exp(-1.0 / (VCA_KICK_SECONDS * p->sampleRate));

    noise_band_limit_coefficients(rateIn, noiseLp);
    noise_colour_coefficients(rateIn, noiseColour);
    p->busPeak = 0.0;

    if (curve == eVyDriveFx) {
        curve = eVyDriveNone;      // notes §123: FX drives as NONE
    }
    // notes §65: EXT IN is the side-chain, one mono jack - the average of its channels
    const float *  extL      = ((in != NULL) && (numIn > 0)) ? in[0] : NULL;
    const float *  extR      = ((in != NULL) && (numIn > 1)) ? in[1] : NULL;
    double         extPole   = 1.0 - exp(-2.0 * M_PI * EXT_IN_POLE_HZ / (p->sampleRate * p->oversample));
    double         external  = (extL == NULL) ? 0.0 : (external_gain(p) / EXT_IN_GAIN);   // notes §95: from the side-chain as extNow holds it

    tVyArpSettings arp;
    bool           hostClock = (t != NULL) && t->playing && t->tempoValid && t->musicTimeValid && (t->tempo > 0.0);

    if ((t != NULL) && t->tempoValid && (t->tempo > 0.0)) {
        p->hostTempo = t->tempo;
    }
    double         bpm       = p->hostTempo;    // notes §32
    double         tickStep  = bpm / 60.0 * VY_ARP_TICKS_PER_QUARTER / p->sampleRate;

    arp_follow_active(p);
    arp_settings(p, &arp);

    if (hostClock) {
        p->arpTicks = t->projectTimeMusic * VY_ARP_TICKS_PER_QUARTER;
    }
    p->fmTrack = 1.0 - exp(-1.0 / (FM_COUPLING_SECONDS * p->sampleRate * p->oversample));
    p->fmSet   = p->fmSet && fm31;

    for (uint32_t i = 0; i < frames; i++) {
        double extNow  = (extL == NULL) ? 0.0 : (EXT_IN_GAIN * ((extR != NULL) ? (0.5 * ((double)extL[i] + (double)extR[i])) : (double)extL[i]));
        double extPrev = p->extLast;

        p->extLast                = extNow;
        p->extRingPos             = (p->extRingPos + 1) % DECIMATOR_TAPS_PER_FACTOR;
        p->extRing[p->extRingPos] = extNow;

        if (arp.active != eVyArpOff || p->arp.running) {
            vy_arp_run(&p->arp, &arp, p->arpTicks, hostClock, arp_note, p);
        }
        p->arpTicks              += tickStep;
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
        double noise   = noiseRate * p->levelNow[3];
        double vcaWas  = p->vca;

        p->vca          += (p->vcaTarget - p->vca) * smooth;
        p->vcaKick       = (p->vcaKick * kickFall) + (VCA_KICK * fmax(0.0, p->vca - vcaWas));            // notes §102
        double vca     = p->vca + p->vcaKick;
        // notes §103: the envelope's part to a power, Volume's as it is, coupled out and low-passed
        double thumpIn = (thumpOn && (p->volumeTarget > 0.0)) ? (vca * pow(fmin(2.0, vca / p->volumeTarget), THUMP_ENV_POWER - 1.0)) : 0.0;
        double thumpHp = thumpIn - p->thumpCoupled;

        p->thumpCoupled += thumpPole * thumpHp;
        p->thumpLp      += thumpPole * (thumpHp - p->thumpLp);
        double thump   = (THUMP_LOWPASS * p->thumpLp) - (THUMP_LEAK * thumpHp);
        p->pan[0]       += (p->panTarget[0] - p->pan[0]) * smooth;
        p->pan[1]       += (p->panTarget[1] - p->pan[1]) * smooth;
        p->cutoffNow    += (p->cutoffTarget - p->cutoffNow) * smooth;
        update_filter(p);

        for (int o = 0; o < p->oversample; o++) {
            // notes §8: X3-PWM gates osc 2 with osc 3's square, X1-PWM with one at half osc 1's rate
            double gate2   = (shape2 == SHAPE_X3PWM) ? -vy_dco_gate(&p->dco[2], false) : ((shape2 == SHAPE_X1PWM) ? -vy_dco_gate(&p->dco[0], true) : 1.0);
            double inc1 = p->dco[0].increment, inc2 = p->dco[1].increment, inc3 = p->dco[2].increment;
            bool   busses  = (p->audioDest[0] >= 0) || (p->audioDest[1] >= 0);

            p->dco[2].increment  = busses ? fmin(0.45, inc3 * p->audioPitch3) : inc3;
            p->osc3At            = p->dco[2].phase;
            double osc3    = declicked(p, 2, vy_dco_next(&p->dco[2]));   // notes §126

            p->osc3Level         = osc3 + p->dco[2].vco.over;
            osc3                += audio_wave_level(p, 2, mixHp);

            p->osc3Last          = osc3;
            double cutBus  = busses ? audio_busses(p, smooth / p->oversample) : 0.0;   // notes §115

            // notes §65: osc 3 EXT is the side-chain (its DCO runs on for its sync and gates), interpolated to the rate
            if (shape3 == 3) {
                p->extLp += extPole * ((extPrev + ((extNow - extPrev) * (double)(o + 1) / (double)p->oversample)) - p->extLp);
                osc3      = p->extLp;
            }
            bool   sync    = plain_int(p, kVyParamOsc3Sync) != 0;

            // notes §22: osc 2 starts another cycle only if that cycle's first edge comes before osc 3's next one
            double first2  = (p->dco[1].shape == eVyShapePulse) ? (1.0 - p->dco[1].pulseFraction) : 0.5;

            p->dco[1].readOffset = sync ? SYNC_READ_OFFSET : 0.0;
            p->dco[1].syncHold   = sync && (((1.0 - p->dco[2].phase) * p->dco[1].increment) < (first2 * p->dco[2].increment));

            if (sync && p->dco[2].wrapped) {          // notes §22: osc 3's edge restarts osc 2
                vy_dco_restart(&p->dco[1]);
            }
            // notes §34: the floor a self-oscillation starts from; band-limited, so the level is the same at any rate
            double white   = band_limit(band_limit((noise + NOISE_FLOOR) * white_noise(p), noiseLp, &p->noiseLp[0]), noiseLp, &p->noiseLp[2]);

            for (int c = 0; c < 4; c++) {   // notes §97
                double y = (noiseColour[c][0] * white) + (noiseColour[c][1] * p->noiseColour[c][0]) - (noiseColour[c][2] * p->noiseColour[c][1]);

                p->noiseColour[c][0] = white;
                p->noiseColour[c][1] = y;
                white                = y;
            }

            double sources = white;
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
                osc += osc_stage(p, 2, osc3_mix_gain(p) * gain3 * osc3 * (((shape3 == 0) && !p->dco[2].voyager) ? PULSE_LEVEL : 1.0), evenHp);
            } else if (routing == 1) {
                // notes §52: osc 3 inverted and AC coupled; osc 2's level times exp(swing x it), softly no higher than the ceiling
                double l2 = -osc3 - p->level2Coupled;

                p->level2Coupled += coupling2 * l2;
                amp2              = level2 * exp(-log(exp(-LEVEL2_KNEE * swing2 * l2) + exp(-LEVEL2_KNEE * ceiling2)) / LEVEL2_KNEE);
            } else if (routing == 2) {
                // notes §66: the depth was fitted with the triangle; a square is a pulse, smaller, as in the mix
                double vcf3 = level3 * cv3 * ((shape3 == 0) ? PULSE_LEVEL : 1.0) * OSC3_TO_CUTOFF_STEPS;

                cutBus += vcf3;
            }

            if ((cutBus != 0.0) || p->audioCutoff) {
                set_cutoff(p, p->cutoffNow + cutBus);
            }

            if (unison) {
                double sum = 0.0;

                for (int u = 0; u < UNISON_OSCS; u++) {
                    sum += vy_dco_next(&p->unison[u]);
                }

                osc += synthlib_declick_run(&p->click[CLICK_UNISON], mix1 * level1 * UNISON_VOICE_GAIN * sum);   // notes §8: osc 2 is not there in unison
                vy_dco_next(&p->dco[1]);

                if (shape2 == SHAPE_X1PWM) {
                    vy_dco_next(&p->dco[0]);          // osc 1's timer still runs for X1-PWM's gate
                }
                idle_clicks(p, 1u << CLICK_UNISON);
            } else if (voices == 0) {
                double inc  = p->dco[0].increment;

                if (fm31) {   // notes §101: from the voltage osc 3 gives the busses, held at zero
                    double v = osc3_bus(p);

                    p->dco[0].increment = inc * fm_coupled(p, v);
                }
                double out1 = declicked(p, 0, vy_dco_next(&p->dco[0])) + audio_wave_level(p, 0, mixHp);

                if (sync12 && p->dco[0].wrapped && (p->dco[0].increment > 0.0)) {   // notes §101: osc 1's edge restarts osc 2
                    vy_dco_sync(&p->dco[1], p->dco[0].phase / p->dco[0].increment);
                }
                p->dco[0].increment = inc;
                double out2 = declicked(p, 1, vy_dco_next(&p->dco[1])) + audio_wave_level(p, 1, mixHp);

                osc                += osc_stage(p, 0, mix1 * level1 * out1, evenHp) + osc_stage(p, 1, mix2 * amp2 * gate2 * out2, evenHp);
                idle_clicks(p, 3u);
            } else {
                // notes §12: PARA-8 one pulse per voice, PARA-4 two; each fades on its own
                double paraSum = 0.0;

                for (int v = 0; v < voices; v++) {
                    tVyVoice * pv = &p->voice[v];

                    pv->fade  = pv->held ? fmin(1.0, pv->fade + fadeStep) : ((pv->fade * fadeOut1 < FADE_SILENT) ? 0.0 : pv->fade * fadeOut1);
                    pv->fade2 = pv->held ? fmin(1.0, pv->fade2 + fadeStep) : ((pv->fade2 * fadeOut2 < FADE_SILENT) ? 0.0 : pv->fade2 * fadeOut2);

                    if ((pv->fade > 0.0) || (pv->fade2 > 0.0)) {
                        double pulse = pv->fade * vy_dco_next(&pv->a);

                        if (voices == 4) {
                            pulse += pv->fade2 * vy_dco_next(&pv->b);   // notes §12: at osc 1's Level, whatever osc 2's
                        }
                        paraSum += PULSE_LEVEL * paraGain * level1 * pulse; // both of a voice's pulses
                    }
                }

                p->paraLp += paraLp * (synthlib_declick_run(&p->click[CLICK_PARA], paraSum) - p->paraLp);   // notes §58
                idle_clicks(p, 1u << CLICK_PARA);
                osc       += p->paraLp;
            }
            p->dco[0].increment = inc1;   // notes §115: the tick's own rates again
            p->dco[1].increment = inc2;
            p->dco[2].increment = inc3;
            // notes §6: oscillators and filter run all the time; the amp envelope is the VCA, after the filter
            osc                 = sources - osc;       // notes §39: the oscillators' polarity, as the instrument's

            if (hiss > 0.0) {
                osc += band_limit(band_limit(HISS_INTO_FILTER * hiss * white_noise(p), noiseLp, &p->hissLp[0]), noiseLp, &p->hissLp[2]);
            }
            double coupled   = osc - p->mixCoupled;

            p->mixCoupled      += mixHp * coupled;
            double step      = MIX_SLEW_PER_SECOND / FILTER_OUT_TRIM / rateIn; // notes §40, §92

            double into      = mixGain * coupled;

            if (external > 0.0) {
                into += external_clip(external * ext_upsampled(p, o));
            }
            p->slewed          += fmax(-step, fmin(step, into - p->slewed));
            double filtered  = (FILTER_OUT_TRIM * vy_filter_process(&p->filter, p->slewed)) - p->filterCoupled;

            p->filterCoupled   += mixHp * filtered;
            double filteredB = filtered;   // notes §93

            if (p->stereo) {
                filteredB          = (FILTER_OUT_TRIM * vy_filter_process(&p->filterB, p->slewed)) - p->filterCoupledB;
                p->filterCoupledB += mixHp * filteredB;
            }
            // notes §44: no saturation after the filter - the instrument's open filter is clean at every level

            // notes §43: the level controls' leak, coupled on its own
            double leak      = p->levelNow[4] - p->feedCoupled;

            p->feedCoupled     += feedHp * leak;
            filtered           += leak;
            filteredB          += leak;

            if (hiss > 0.0) {
                double after = band_limit(band_limit(HISS_AFTER_FILTER * hiss * white_noise(p), noiseLp, &p->hissLp[4]), noiseLp, &p->hissLp[6]);

                filtered  += after;
                filteredB += after;
            }
            double driveNow  = drive + ((!osc3Off && (routing == 3)) ? (level3 * cv3 * OSC3_TO_DRIVE) : 0.0);
            double y         = thump;
            double yB        = thump;

            if (p->bus != NULL) {
                // notes §60: into the shared drive; this voice's own drive serves only its FB loop
                uint32_t s = p->busAt + (i * (uint32_t)p->oversample) + (uint32_t)o;

                p->bus->sum[s]    += filtered * vca;
                p->bus->sumB[s]   += filteredB * vca;
                p->bus->stereo    |= p->stereo;
                p->bus->loudest[s] = fmax(p->bus->loudest[s], vca);
                p->bus->gain[s]   += vca;
                p->bus->drive[s]  += driveNow * vca;
                p->bus->pan[0][s] += p->pan[0] * vca;
                p->bus->pan[1][s] += p->pan[1] * vca;
                p->busPeak         = fmax(p->busPeak, fabs(OUTPUT_GAIN * master * filtered * vca));
                p->driveOut        = feedback ? vy_drive_process(&p->drive, (tVyDriveCurve)curve, driveNow, filtered) : 0.0;
            } else {
                p->driveOut = vy_drive_process(&p->drive, (tVyDriveCurve)curve, driveNow, filtered);
                y          += p->driveOut * vca;

                if (p->stereo) {
                    yB += vy_drive_process(&p->driveB, (tVyDriveCurve)curve, driveNow, filteredB) * vca;
                }
            }
            p->history[p->historyPos]  = y;
            p->historyB[p->historyPos] = yB;
            p->historyPos              = (p->historyPos + 1) % DECIMATOR_TAPS;
        }

        double acc     = decimate(p, p->history, p->historyPos);
        double accB    = p->stereo ? decimate(p, p->historyB, p->historyPos) : acc;

        if (!isfinite(acc + accB) || (fmax(fabs(OUTPUT_GAIN * acc), fabs(OUTPUT_GAIN * accB)) > FAULT_LEVEL)) {
            recover_signal_path(p, isfinite(acc) ? accB : acc);
            acc = accB = 0.0;
        }
        float  sample  = (float)(headroom * OUTPUT_GAIN * acc * master);
        float  sampleB = (float)(headroom * OUTPUT_GAIN * accB * master);   // notes §93: the left output, the mono one

        for (uint32_t ch = 0; ch < numOut; ch++) {
            if ((out != NULL) && (out[ch] != NULL)) {
                float side = (ch == 0) ? sampleB : sample;

                out[ch][i] = (numOut >= 2) && (ch < 2) ? (float)(side * p->pan[ch]) : side;
            }
        }
    }

    // notes §60: with the shared drive, the fade goes on the whole mix once it is made
    if ((p->bus == NULL) && (out != NULL) && (numOut > 0) && (out[0] != NULL)) {
        synthlib_swap_fade_apply(&p->fade, out[0], (numOut > 1) ? out[1] : NULL, frames, p->sampleRate);
    }
}

// notes §118: no sound carries where the finger was, so a new one finds the pad at rest
static void touch_rest(tVyPlugin * p) {
    for (int a = 0; a < 3; a++) {
        uint32_t id   = kVyParamTouchX + (uint32_t)a;
        double   rest = gVyParams[id].defaultNormalized;

        if (p->param[id] != rest) {
            p->param[id] = rest;
            synthlib_plugin_param_edited(p, id, rest);
        }
        p->touched[a] = false;
    }

    p->busTouch[0] = p->busTouch[1] = 0.0;
}

// notes §20: a preset by number - the cached sound, onto every parameter it carries, and the host told of each
static void preset_change(tVyPlugin * p, int number) {
    double values[kVyParamCount];
    char   name[VY_SOUND_NAME_LENGTH + 1];

    // notes §20: the sound already loaded is left as it is, edits and all
    if (number == atomic_load(&p->programShown)) {
        return;
    }
    memcpy(values, p->param, sizeof(values));

    if (!vy_presets_values(number, values, name)) {
        return;
    }

    for (uint32_t id = 0; id < kVyParamCount; id++) {
        if (!sound_param(id) || (values[id] == p->param[id])) {
            continue;
        }
        p->param[id] = values[id];
        synthlib_plugin_param_edited(p, id, values[id]);
    }

    // a preset plays with the voice count stored with it - 1 unless stored with more
    values[kVyParamVoices] = voices_normalized(preset_banks_extra(vy_presets(), number));

    if (values[kVyParamVoices] != p->param[kVyParamVoices]) {
        p->param[kVyParamVoices] = values[kVyParamVoices];
        synthlib_plugin_param_edited(p, kVyParamVoices, values[kVyParamVoices]);
    }
    touch_rest(p);
    update_dcos(p);
    atomic_store(&p->programShown, number);
}

static void program_change(tVyPlugin * p, int program) {
    int number = vy_patch_program_number(plain_int(p, kVyParamBank), program);

    // notes §20: the sound already loaded is left as it is, edits and all
    if (number != atomic_load(&p->programShown)) {
        atomic_store(&p->wantPreset, number);
        synthlib_swap_fade_start(&p->fade);
    }
}

static void vy_set_param(void * inst, uint32_t id, double normalized);

// notes §83: a controller from the Voyager's panel, as the parameters it moves
static int cc_translate(void * inst, const double * values, int control, int value, uint32_t ids[], double normalized[]) {
    int n = vy_voyager_cc(&((tVyPlugin *)inst)->cc, values, control, value, ids, normalized);

    // notes §88: a touch axis listens on its own controller
    for (int a = 0; (a < 3) && (n < SYNTHLIB_CC_IN_MAX_MOVES); a++) {
        if ((control > 0) && (control == (int)lround(values[kVyParamTsxCtrl + (uint32_t)(4 * a)] * 127.0))) {
            ids[n]        = kVyParamTouchX + (uint32_t)a;
            normalized[n] = value / 127.0;
            n++;
        }
    }

    // notes §107: and the Touch Gate on the gate's, the Voyager sending 127 for a touch
    if ((n < SYNTHLIB_CC_IN_MAX_MOVES) && (control > 0) && (control == (int)lround(values[kVyParamTsGateCtrl] * 127.0))) {
        ids[n]        = kVyParamTouchGate;
        normalized[n] = ((value >= 64) != (values[kVyParamTsGatePolarity] >= 0.5)) ? 1.0 : 0.0;
        n++;
    }
    return n;
}

static const tSynthLibCcIn gCcIn = {kVyParamCcIn, kVyParamReceiveCc, cc_translate, false};

// notes §57: the extra voices' engines follow the plug-in's parameters a block at a time
static void poly_follow(tVyPlugin * p, tVyPlugin * v) {
    for (uint32_t id = 0; id < kVyParamCount; id++) {
        if (v->param[id] != p->param[id]) {
            if (id == kVyParamProgram) {
                v->param[id] = p->param[id];
            } else {
                vy_set_param(v, id, p->param[id]);
            }
        }
    }

    take_edits(v);
}

static void poly_stop(tVyPlugin * p, int i) {
    if (p->poly[i].held) {
        release_note(p->poly[i].engine, (uint8_t)p->poly[i].note);
        p->poly[i].held = false;
    }
}

static void process_own_drives(tVyPlugin * p, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut, uint32_t frames, const tSynthLibTransport * t, int voices);

// notes §60: the drive curve the engines will use, FX standing for NONE where the engine does
static tVyDriveCurve shared_curve(const tVyPlugin * p) {
    int curve = plain_int(p, kVyParamDriveCurve);

    return (curve == eVyDriveFx) ? eVyDriveNone : (tVyDriveCurve)curve;   // notes §123
}

// notes §60: the mixed voices through the one drive, then the VCA and pan they share, added to the output
static void bus_render(tVyPlugin * p, float ** out, uint32_t numOut, uint32_t at, uint32_t frames) {
    tVyBus *      b        = p->busOwned;
    tVyDriveCurve curve    = shared_curve(p);
    double        base     = plain(p, kVyParamDrive) + p->mod[eModDrive];
    double        master   = pow(plain(p, kVyParamMaster) / 127.0, 2.0);             // notes §19
    double        headroom = synthlib_headroom_gain(plain_int(p, kVyParamHeadroom)); // notes §19: GLOBAL's Headroom
    uint32_t      os       = (uint32_t)p->oversample;

    if (b->stereo && !b->wasStereo) {
        b->driverB = b->driver;   // notes §93
        memcpy(b->historyB, b->history, sizeof(b->history));
    }
    b->wasStereo = b->stereo;

    for (uint32_t f = 0; f < frames; f++) {
        uint32_t last    = (f * os) + os - 1;

        for (uint32_t o = 0; o < os; o++) {
            uint32_t s = (f * os) + o;
            double   e = b->loudest[s];
            double   x = (e > 1e-12) ? (b->sum[s] / e) : 0.0;
            double   d = (b->gain[s] > 1e-12) ? (b->drive[s] / b->gain[s]) : base;

            b->history[b->historyPos]  = vy_drive_process(&b->driver, curve, d, x) * e;
            b->historyB[b->historyPos] = b->stereo ? (vy_drive_process(&b->driverB, curve, d, (e > 1e-12) ? (b->sumB[s] / e) : 0.0) * e) : 0.0;
            b->historyPos              = (b->historyPos + 1) % DECIMATOR_TAPS;
        }

        double   acc     = decimate(p, b->history, b->historyPos);
        double   accB    = b->stereo ? decimate(p, b->historyB, b->historyPos) : acc;

        if (!isfinite(acc + accB) || (fmax(fabs(OUTPUT_GAIN * acc), fabs(OUTPUT_GAIN * accB)) > FAULT_LEVEL)) {
            synthlib_log_line("FAULT: shared drive output %g %g", acc, accB);
            vy_drive_init(&b->driver, p->sampleRate * p->oversample);
            vy_drive_init(&b->driverB, p->sampleRate * p->oversample);
            memset(b->history, 0, sizeof(b->history));
            memset(b->historyB, 0, sizeof(b->historyB));
            acc = accB = 0.0;
        }
        double   sample  = headroom * OUTPUT_GAIN * acc * master;
        double   sampleB = headroom * OUTPUT_GAIN * accB * master;   // notes §93: the left output
        double   g       = b->gain[last];

        for (uint32_t ch = 0; ch < numOut; ch++) {
            if (out[ch] != NULL) {
                double side = ((numOut >= 2) && (ch < 2) && (g > 1e-12)) ? (b->pan[ch][last] / g) : 1.0;

                out[ch][at + f] += (float)(((ch == 0) ? sampleB : sample) * side);
            }
        }
    }
}

// notes §60: above one voice with a drive curve on - every voice up to its VCA, then one drive for the instance
static void process_shared_drive(tVyPlugin * p, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut, uint32_t frames, const tSynthLibTransport * t, int voices) {
    tVyBus * b        = p->busOwned;
    double   rate     = p->sampleRate * p->oversample;
    float    headroom = powf((float)voices, -0.25f);   // notes §57, on what each voice adds past the drive

    if (b->driver.rate != rate) {
        vy_drive_init(&b->driver, rate);
        vy_drive_init(&b->driverB, rate);
        memset(b->history, 0, sizeof(b->history));
        memset(b->historyB, 0, sizeof(b->historyB));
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
        memset(b->sumB, 0, m * sizeof(double));
        b->stereo = false;
        memset(b->loudest, 0, m * sizeof(double));
        memset(b->gain, 0, m * sizeof(double));
        memset(b->drive, 0, m * sizeof(double));
        memset(b->pan[0], 0, m * sizeof(double));
        memset(b->pan[1], 0, m * sizeof(double));

        for (int i = 0; i < POLY_VOICES_MAX; i++) {
            tVyPolyVoice * pv      = &p->poly[i];
            tVyPlugin *    v       = (i == 0) ? p : pv->engine;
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

static void vy_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                       uint32_t frames, const tSynthLibTransport * t) {
    tVyPlugin * p      = (tVyPlugin *)inst;
    int         voices = poly_voices(p);

    voices_follow(p);

    // notes §60
    if ((voices > 1) && (p->busOwned != NULL) && (out != NULL) && (shared_curve(p) != eVyDriveNone)) {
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

static void vy_poly_pressure(void * inst, uint8_t note, float pressure);

static void play_event(void * inst, const tNoteEvent * e) {
    if (e->kind == eNoteOn) {
        vy_note_on(inst, e->note, e->value);
    } else if (e->kind == eNoteOff) {
        vy_note_off(inst, e->note, e->value);
    } else if (e->kind == eNoteControl) {
        vy_set_param(inst, e->id, e->value);
    } else {
        vy_poly_pressure(inst, e->note, e->value);
    }
}

static void process_piece(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut, uint32_t frames,
                          const tSynthLibTransport * t) {
    synthlib_through_process(&((tVyPlugin *)inst)->through, vy_process, engine_off, inst, in, numIn, out, numOut, frames, t);
}

static void vy_process_or_mute(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                               uint32_t frames, const tSynthLibTransport * transport) {
    tVyPlugin * p = (tVyPlugin *)inst;

    synthlib_hardware_notes_block(&p->hwNotes, frames);
    note_queue_process(&p->queue, play_event, process_piece, inst, p->sampleRate, in, numIn, out, numOut, frames, transport);
}

// notes §70: nothing that could make the plug-in's own engine sound this block
static bool main_idle(tVyPlugin * p, const float *const * in, uint32_t numIn, uint32_t frames) {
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
static void process_own_drives(tVyPlugin * p, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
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
        tVyPolyVoice * pv = &p->poly[i];
        tVyPlugin *    v  = pv->engine;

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
static bool vy_midi_mapping(const tSynthLibPluginDesc * desc, void * inst, uint8_t channel, int16_t control, uint32_t * idOut) {
    const tVyPlugin * p        = (const tVyPlugin *)inst;
    int               controlX = (p != NULL) ? plain_int(p, kVyParamControlX) : 4;
    uint32_t          id       = 0;

    (void)desc;
    (void)channel;

    if ((control >= 1) && (control <= 119) && (control == controlX)) {
        *idOut = kVyParamControlXIn;
        return true;
    }

    for (id = 0; id < kVyParamCount; id++) {
        if ((gVyParams[id].midiControl != SYNTHLIB_MIDI_NONE) && (gVyParams[id].midiControl == control)) {
            *idOut = id;
            return true;
        }
    }

    return synthlib_cc_in_mapping(&gCcIn, control, idOut);   // notes §83: every other controller
}

// notes §68: a keyboard sending polyphonic pressure (0xA0) reaches the plug-in as an event, never as the channel pressure
// parameter - the instrument has one pressure, so each key's pressure stands for it
static void vy_poly_pressure(void * inst, uint8_t note, float pressure) {
    tVyPlugin * p        = (tVyPlugin *)inst;
    bool        sounding = (poly_voices(p) <= 1) && (p->noteCount > 0) && (p->notes[p->noteCount - 1] == note);

    // as G2Alike: only a key actually sounding moves it - a key held underneath would fight the one played
    for (int i = 0; (i < POLY_VOICES_MAX) && (poly_voices(p) > 1); i++) {
        sounding = sounding || (p->poly[i].held && (p->poly[i].note == note));
    }

    if (sounding) {
        vy_set_param(inst, kVyParamPressure, (double)pressure);
    }
}

static void vy_set_param(void * inst, uint32_t id, double normalized) {
    tVyPlugin * p = (tVyPlugin *)inst;

    p->mainQuiet = 0;   // notes §70

    if ((id < kVyParamCount) && vy_param_retired(id)) {
        normalized = gVyParams[id].defaultNormalized;   // notes §125
    }

    if ((id >= kVyParamTouchX) && (id <= kVyParamTouchA) && (normalized != p->param[id])) {   // notes §88
        // notes §118: the host giving back the pad at rest is no touch
        p->touched[id - kVyParamTouchX] = p->touchWas || (fabs(normalized - gVyParams[id].defaultNormalized) > 1.0e-5);
    }

    // notes §127: stored here, worked out by the audio thread
    if ((id == kVyParamSustain) && (normalized < 0.5) && (p->param[id] >= 0.5)) {
        p->param[id] = normalized;
        atomic_fetch_or(&p->edits, EDIT_PEDAL_UP);
        return;
    }

    if (id == kVyParamOversample) {
        p->param[id] = normalized;
        atomic_fetch_or(&p->edits, EDIT_OVERSAMPLE);
        return;
    }

    if (id == kVyParamProgram) {
        p->param[id] = normalized;
        program_change(p, (int)lround(normalized * 127.0));
        return;
    }

    if (synthlib_cc_in_set(&gCcIn, &p->ccState, p, p->param, id, normalized, vy_set_param)) {   // notes §83
        return;
    }

    if (id < kVyParamCount) {
        p->param[id] = normalized;
        atomic_fetch_or(&p->edits, EDIT_OSCS);
    }
}

static double vy_get_param(void * inst, uint32_t id) {
    return (id < kVyParamCount) ? ((tVyPlugin *)inst)->param[id] : 0.0;
}

// ---- dial values in their units - notes §74 ------------------------------------------------------

static double values_plain(const double * values, uint32_t id) {
    return gVyParams[id].plainMin + (values[id] * (gVyParams[id].plainMax - gVyParams[id].plainMin));
}

// The VCA's level for an envelope x volume, against its level at full (notes §15)
static double vca_db_gain(double x) {
    return vy_vca_gain(x) / vy_vca_gain(1.0);
}

static bool vy_param_units(uint32_t id, const double * values, char * out, size_t len) {
    double dial = round(values_plain(values, id));

    switch (id) {
        case kVyParamOsc1Semitone:
        case kVyParamOsc2Semitone:
        case kVyParamOsc3Semitone:
            return synthlib_signed_text(dial, 0, "st", out, len);

        case kVyParamOsc1Detune:
        case kVyParamOsc2Detune:
        case kVyParamOsc3Detune:      // notes §9: 1/256 semitone units, DETUNE_PITCH_PER_STEP a step
            return synthlib_signed_text((dial - 64.0) * DETUNE_PITCH_PER_STEP * 100.0 / 256.0, 1, "ct", out, len);

        case kVyParamUnisonDetune:    // notes §21: between neighbouring copies
            snprintf(out, len, "%.1f ct", dial * UNISON_SPACING * 100.0 / 256.0);
            return true;

        case kVyParamCutoff:
            return synthlib_hz_text(vy_filter_oscillation_hz(values_plain(values, id) / VOYAGER_STEPS), out, len);

        case kVyParamEnvFAttack:
        case kVyParamEnvAAttack:
            return synthlib_ms_text(1000.0 * vy_env_attack_seconds(dial), out, len);

        case kVyParamEnvFDecay:
        case kVyParamEnvFRelease:
        case kVyParamEnvADecay:
        case kVyParamEnvARelease:
            return synthlib_ms_text(1000.0 * vy_env_decay_seconds(dial), out, len);

        case kVyParamEnvFSustain:
            snprintf(out, len, "%.0f %%", 100.0 * vy_env_sustain_level(dial));
            return true;

        case kVyParamEnvASustain:
            return synthlib_db_text(vca_db_gain(vy_env_sustain_level(dial)), out, len);

        case kVyParamVolume:
            return synthlib_db_text(volume_gain(dial / 127.0), out, len);

        case kVyParamMaster:          // notes §19: the square
            return synthlib_db_text((dial / 127.0) * (dial / 127.0), out, len);

        case kVyParamLfo1Speed:
        case kVyParamLfo2Speed:
            return synthlib_hz_text(vy_lfo_hz(dial), out, len);

        case kVyParamLfo2Delay:       // notes §14
            return synthlib_ms_text(LFO2_DELAY_MS_PER_STEP2 * dial * dial, out, len);

        case kVyParamBendUp:
        case kVyParamBendDown:
            snprintf(out, len, "%.0f st", dial);
            return true;

        case kVyParamMasterTune:
            snprintf(out, len, "%.0f Hz", dial);
            return true;

        default:
            return false;
    }
}

static bool vy_param_text(const tSynthLibPluginDesc * desc, void * inst, uint32_t id, double value, char * out, size_t len) {
    const char *const * names = (id < kVyParamCount) ? vy_param_names(id) : NULL;

    (void)desc;

    if ((id == kVyParamProgram) && (inst != NULL)) {   // the stored sound a program change would load (the MPC lists these)
        snprintf(out, len, "%s", vy_presets_name(vy_patch_program_number(plain_int((const tVyPlugin *)inst, kVyParamBank), (int)lround(value * 127.0))));
        return true;
    }

    if ((names == NULL) && (id < kVyParamCount)) {   // notes §74: in its unit
        double values[kVyParamCount];

        for (uint32_t i = 0; i < kVyParamCount; i++) {
            values[i] = (inst != NULL) ? ((const tVyPlugin *)inst)->param[i] : gVyParams[i].defaultNormalized;
        }

        values[id] = value;

        if (vy_param_units(id, values, out, len)) {
            return true;
        }
    }

    if (names == NULL) {
        return false;
    }
    long entry = lround(value * (gVyParams[id].plainMax - gVyParams[id].plainMin));

    snprintf(out, len, "%s", names[(entry < 0) ? 0 : entry]);
    return true;
}

#ifndef VY_NO_EDITOR
// ---- the editor ---------------------------------------------------------------------------------

// A dump's name as the panel shows it: the trailing spaces that pad it to 14 dropped
static void set_sound_name(tVyPlugin * p, const char * name) {
    size_t n;

    snprintf(p->soundName, sizeof(p->soundName), "%s", name);
    n = strlen(p->soundName);

    while ((n > 0) && (p->soundName[n - 1] == ' ')) {
        p->soundName[--n] = '\0';
    }
}

static void vy_load_patch(void * user, const char * path);
static bool vy_save_patch(void * user, const char * path);
static void vy_init_patch(void * user);
static void vy_edit_param(void * user, uint32_t id, double normalized);
static const char * vy_sound_name(void * user);
static void vy_rename(void * user, const char * name);
static int vy_send_to_hardware(void * user);
static void vy_load_preset(void * user, int number);
static bool vy_store_preset(void * user, int number);

static const tVyPatchHost gPatchHost = {
    .sound = {
        .loadFile = vy_load_patch, .loadPreset = vy_load_preset, .save   = vy_save_patch, .storePreset = vy_store_preset,
        .init     = vy_init_patch, .name       = vy_sound_name,  .rename = vy_rename,
    },
    .edit  = vy_edit_param, .send = vy_send_to_hardware,
};

static void vy_panel_init(void) {
    vy_draw_init(gVyPages, gVyPageCount, vy_param_units, NULL);

    for (uint32_t i = 0; i < kVyParamCount; i++) {
        synthlib_panel_ui_set_default(gVyParams[i].id, gVyParams[i].defaultNormalized);
    }

    synthlib_panel_ui_set_unity(kVyParamFilterKeytrack, 96, 127);   // draw notes §17

    vy_draw_set_host(&gPatchHost);
}

// What a sound carries: everything but the plug-in's own settings and the program change's two

// notes §62: a loaded sound's value into the engine now, while the fade holds it silent, as well as to the host - the
// host's copy comes back a block or more later on VST3, and on an Audio Unit only once the main thread is free, so
// waiting for it let the fade open on the old sound and the new values land after it, one by one. A sound
// parameter's setter does nothing more than store it; the audio thread retunes the oscillators each control tick
static void load_value(void * user, uint32_t id, double normalized) {
    normalized                     = vy_param_retired(id) ? gVyParams[id].defaultNormalized : normalized;   // notes §125
    ((tVyPlugin *)user)->param[id] = normalized;
    synthlib_plugin_param_edited(user, id, normalized);
}

static void vy_edit_param(void * user, uint32_t id, double normalized) {
    synthlib_plugin_param_edited(user, id, normalized);
}

static const char * vy_sound_name(void * user) {
    return ((tVyPlugin *)user)->soundName;
}

// notes §24: the name only - written to a file at the next save
static void vy_rename(void * user, const char * name) {
    set_sound_name((tVyPlugin *)user, name);
}

// notes §23: every sound parameter to its default; the next save has no dump to keep bytes from
static void vy_init_patch(void * user) {
    tVyPlugin * p = (tVyPlugin *)user;

    synthlib_swap_fade_begin(&p->fade);   // notes §62: Init changes the whole sound too

    for (uint32_t id = 0; id < kVyParamCount; id++) {
        if (sound_param(id)) {
            load_value(user, id, gVyParams[id].defaultNormalized);
        }
    }

    touch_rest(p);
    p->haveBase     = false;
    p->patchPath[0] = '\0';
    p->preset       = 0;
    atomic_store(&p->programShown, 0);
    set_sound_name(p, "INIT");
    synthlib_swap_fade_end(&p->fade);
}

// The sound as it is now, as a dump: the host's values over the dump it came from
static void current_dump(void * user, const char * path, uint8_t dump[VY_DUMP_LENGTH]) {
    tVyPlugin * p = (tVyPlugin *)user;
    double      values[kVyParamCount];
    char        name[VY_SOUND_NAME_LENGTH + 1];

    for (uint32_t id = 0; id < kVyParamCount; id++) {
        values[id] = synthlib_plugin_param_value(user, id);
    }

    if (p->soundName[0] != '\0') {
        snprintf(name, sizeof(name), "%s", p->soundName);
    } else {
        pv_dump_name_from_path(path, name, VY_SOUND_NAME_LENGTH);
    }
    vy_patch_to_syx(values, p->haveBase ? p->baseDump : NULL, name, dump);
}

static bool vy_save_patch(void * user, const char * path) {
    tVyPlugin * p = (tVyPlugin *)user;
    uint8_t     dump[VY_DUMP_LENGTH];

    current_dump(user, path, dump);

    if (!vy_patch_save_file(path, dump)) {
        synthlib_log_line("could not write %s", path);
        return false;
    }
    memcpy(p->baseDump, dump, sizeof(dump));
    p->haveBase = true;
    snprintf(p->patchPath, sizeof(p->patchPath), "%s", path);
    synthlib_log_line("saved \"%s\" to %s", p->soundName, path);
    return true;
}

// notes §16: a .syx chosen on the panel - every parameter the sound carries, through the host, so the change
// is one the host sees (automation, undo) and the processor receives
static void vy_load_patch_now(void * user, const char * path);

static void vy_load_patch(void * user, const char * path) {
    synthlib_undo_label_current("Load Patch");   // SynthLib synthlibUndo notes §5

    tVyPlugin * p = (tVyPlugin *)user;

    synthlib_swap_fade_begin(&p->fade);
    vy_load_patch_now(user, path);
    synthlib_swap_fade_end(&p->fade);
}

static void vy_load_patch_now(void * user, const char * path) {
    double values[kVyParamCount];
    char   name[VY_SOUND_NAME_LENGTH + 1];

    for (uint32_t id = 0; id < kVyParamCount; id++) {
        values[id] = synthlib_plugin_param_value(user, id);
    }

    if (!vy_patch_load_file(path, values, name)) {
        synthlib_log_line("not a VoyAlike or Voyager sound: %s", path);
        return;
    }

    for (uint32_t id = 0; id < kVyParamCount; id++) {
        if (sound_param(id)) {
            load_value(user, id, values[id]);
        }
    }

    touch_rest((tVyPlugin *)user);
    ((tVyPlugin *)user)->haveBase = vy_patch_read_dump(path, ((tVyPlugin *)user)->baseDump);
    snprintf(((tVyPlugin *)user)->patchPath, sizeof(((tVyPlugin *)user)->patchPath), "%s", path);
    set_sound_name((tVyPlugin *)user, name);
    ((tVyPlugin *)user)->preset   = 0; // notes §48: a file is not a preset until it is stored to one
    atomic_store(&((tVyPlugin *)user)->programShown, 0);
    synthlib_log_line("loaded \"%s\" from %s", name, path);
}

// notes §48: a preset chosen on the panel (by number, Prev/Next, Revert) - as a file is, from the cache
static void vy_load_preset_now(void * user, int number);

static void vy_load_preset(void * user, int number) {
    synthlib_undo_label_current("Load Preset");   // SynthLib synthlibUndo notes §5

    tVyPlugin * p = (tVyPlugin *)user;

    synthlib_swap_fade_begin(&p->fade);
    vy_load_preset_now(user, number);
    synthlib_swap_fade_end(&p->fade);
}

static void vy_load_preset_now(void * user, int number) {
    tVyPlugin * p = (tVyPlugin *)user;
    double      values[kVyParamCount];
    char        name[VY_SOUND_NAME_LENGTH + 1];
    uint8_t     dump[VY_DUMP_LENGTH];

    if ((number < 1) || (number > vy_presets_count())) {
        return;
    }
    preset_banks_refresh(vy_presets());

    vy_presets_dump(number, dump);

    for (uint32_t id = 0; id < kVyParamCount; id++) {
        values[id] = synthlib_plugin_param_value(user, id);
    }

    if (!vy_presets_values(number, values, name)) {   // vyPatch notes §10: full resolution
        return;
    }

    for (uint32_t id = 0; id < kVyParamCount; id++) {
        if (sound_param(id)) {
            load_value(user, id, values[id]);
        }
    }

    load_value(user, kVyParamVoices, voices_normalized(preset_banks_extra(vy_presets(), number)));
    touch_rest(p);
    memcpy(p->baseDump, dump, VY_DUMP_LENGTH);
    p->haveBase     = true;
    p->patchPath[0] = '\0';
    p->preset       = number;
    atomic_store(&p->programShown, number);
    set_sound_name(p, name);
}

// notes §48: the sound as it is now into preset n - the file and the cache, which program changes then play
static bool vy_store_preset(void * user, int number) {
    tVyPlugin * p = (tVyPlugin *)user;
    uint8_t     dump[VY_DUMP_LENGTH];

    current_dump(user, "", dump);

    if (!preset_banks_store_extra(vy_presets(), number, dump, host_voices(user))) {
        synthlib_log_line("could not store P%03d to %s", number, vy_presets_path());
        return false;
    }
    vy_presets_dump(number, p->baseDump);
    p->haveBase = true;
    p->preset   = number;
    atomic_store(&p->programShown, number);
    synthlib_log_line("stored \"%s\" to P%03d", p->soundName, number);
    return true;
}

// notes §48: edited since its recall or store - the sound's bytes against the preset's, address and checksum aside
static bool preset_edited(tVyPlugin * p, void * user) {
    uint8_t now[VY_DUMP_LENGTH], stored[VY_DUMP_LENGTH];

    if (p->preset == 0) {
        return false;
    }
    current_dump(user, "", now);

    vy_presets_dump(p->preset, stored);
    return !vy_patch_same_sound(now, stored) || (host_voices(user) != preset_banks_extra(vy_presets(), p->preset));
}

// ---- the instrument, over USB MIDI (notes §41) --------------------------------------------------

#define HW_RETRY_S             (2.0)
#define HW_DUMP_INTERVAL       (0.1) // seconds between dumps while something without a CC is moving
#define HW_CHANGES_FOR_DUMP    (8)   // more changes than this at once (a new sound) go as one dump
#define HW_PROGRAM_SETTLE      (0.4) // seconds the instrument takes to load a program before its panel is asked for

#define CLIP_HOLD_S            (1.5)

// notes §41: the Voyager's Panel Dump asked for and awaited, so that what the plug-in does not model stays as it is
static tHardwareResult hardware_base(uint8_t panel[VY_VOYAGER_PANEL_LENGTH]) {
    tHardwareResult result = vy_hardware_panel_request();

    for (int i = 0; (result == eHardwareSent) && (i < 200); i++) {
        if (vy_hardware_panel_poll(panel)) {
            return eHardwareSent;
        }
        usleep(5000);
    }

    return (result == eHardwareSent) ? eHardwareNoReply : result;
}

static void current_values(void * user, double values[kVyParamCount]) {
    for (uint32_t id = 0; id < kVyParamCount; id++) {
        values[id] = synthlib_plugin_param_value(user, id);
    }
}

static int vy_send_to_hardware(void * user) {
    tVyPlugin *     p         = (tVyPlugin *)user;
    bool            temporary = p->hwLock < 0;     // notes §49: a one-off send holds it only while it sends
    uint8_t         panel[VY_VOYAGER_PANEL_LENGTH];
    double          values[kVyParamCount];
    tHardwareResult result;

    if (!hardware_link_claim(&p->hwLock)) {
        return (int)eHardwareBusy;
    }
    result     = hardware_base(panel);

    if (result == eHardwareSent) {
        current_values(user, values);
        vy_voyager_to_panel(values, p->soundName, panel);
        result = vy_hardware_send_panel(panel);
    }

    if (temporary) {
        hardware_link_release(&p->hwLock);
    }
    p->hwValid = false;   // Link starts again from what the Voyager has now
    return (int)result;
}

#define HW_REPLY_TIMEOUT    (1.0) // seconds to wait for the Voyager's Panel Dump

// notes §41: run from the editor's frame. A preset of the Voyager's own bank goes as its program change; the
// Voyager's Panel Dump is then read, so the plug-in knows what it plays, and from then on each change goes by the
// panel's own controller, or, without one (or many at once), as a Panel Dump written over the Voyager's, at most
// every 0.1 s
static void hardware_follow(tVyPlugin * p, void * user) {
    tHardwareResult result  = eHardwareSent;
    uint8_t         ccs[64][3];
    uint32_t        ccIds[64];
    int             ccCount = 0;
    int             changes = 0;
    int             channel = (int)lround(synthlib_plugin_param_value(user, kVyParamHwChannel) * 15.0);
    double          now     = synthlib_now_seconds();
    double          values[kVyParamCount];

    if (synthlib_plugin_param_value(user, kVyParamHwLink) < 0.5) {
        p->hwValid   = false;
        p->hwBusy    = false;
        p->hwMissing = false;
        hardware_link_release(&p->hwLock);
        return;
    }
    // notes §49: Link on but the instrument is another instance's - idle until it is free, then all of the sound
    p->hwBusy = !hardware_link_claim(&p->hwLock);

    if (p->hwBusy) {
        p->hwValid = false;
        return;
    }

    if (p->hwMissing && (synthlib_now_seconds() < p->hwRetryAt)) {
        return;
    }

    if (!p->hwValid) {
        p->hwValid    = true;
        p->hwProgram  = 0;
        p->hwHaveBase = false;
        p->hwAsked    = false;
        p->hwAskAt    = now;
        p->hwDumpDue  = false;
    }
    int number = p->preset;

    if ((number >= 1) && (number <= VY_PATCH_SLOTS) && (number != p->hwProgram)) {
        uint8_t change[2] = {(uint8_t)(0xC0 | channel), (uint8_t)(number - 1)};

        result        = hardware_link_send(change, sizeof(change));
        synthlib_log_line("Link: program %d on channel %d (result %d)", number, channel + 1, (int)result);
        p->hwProgram  = number;
        p->hwHaveBase = false;
        p->hwAsked    = false;
        p->hwAskAt    = now + HW_PROGRAM_SETTLE;
    }

    if ((result == eHardwareSent) && !p->hwHaveBase) {
        char name[VY_SOUND_NAME_LENGTH + 1];

        if (!p->hwAsked) {
            if (now >= p->hwAskAt) {
                result       = vy_hardware_panel_request();
                p->hwAsked   = true;
                p->hwAskedAt = now;
            }
        } else if (vy_hardware_panel_poll(p->hwBase) && vy_voyager_from_panel(p->hwBase, VY_VOYAGER_PANEL_LENGTH, p->hwSent, name)) {
            p->hwHaveBase = true;
            p->hwDumpDue  = false;
            synthlib_log_line("Link: the Voyager plays \"%s\"", name);
        } else if ((now - p->hwAskedAt) > HW_REPLY_TIMEOUT) {
            result = eHardwareNoReply;
        }
    }

    if ((result == eHardwareSent) && p->hwHaveBase) {
        current_values(user, values);

        for (uint32_t id = 0; id < kVyParamCount; id++) {
            uint8_t out[VY_VOYAGER_CC_OUT_MAX][3];
            int     k = 0;

            if (!vy_voyager_carries(id) || (values[id] == p->hwSent[id])) {
                continue;
            }
            changes++;
            k = vy_voyager_cc_out(values, id, channel, out);

            if ((k == 0) || ((ccCount + k) > 64)) {
                p->hwDumpDue = true;
            }

            for (int i = 0; (i < k) && (ccCount < 64); i++) {
                memcpy(ccs[ccCount], out[i], 3);
                ccIds[ccCount++] = id;
            }
        }

        p->hwDumpDue |= (changes > HW_CHANGES_FOR_DUMP);

        if (p->hwDumpDue) {
            if ((now - p->hwLastDump) >= HW_DUMP_INTERVAL) {
                vy_voyager_to_panel(values, p->soundName, p->hwBase);
                result        = vy_hardware_send_panel(p->hwBase);
                synthlib_log_line("Link: Panel Dump sent (result %d), %d changes", (int)result, changes);
                memcpy(p->hwSent, values, sizeof(values));
                p->hwDumpDue  = false;
                p->hwLastDump = now;
            }
        } else {
            for (int i = 0; (i < ccCount) && (result == eHardwareSent); i++) {
                result              = hardware_link_send(ccs[i], 3);
                p->hwSent[ccIds[i]] = values[ccIds[i]];
            }
        }
    }

    // Link stays on: the instrument may only be switched off, and gets all of the sound when it answers
    if (result != eHardwareSent) {
        synthlib_log_line("Link: no instrument (result %d), again in %g s", (int)result, HW_RETRY_S);
        p->hwValid   = false;
        p->hwRetryAt = synthlib_now_seconds() + HW_RETRY_S;

        if (!p->hwMissing && ((synthlib_now_seconds() - p->panelAt) < 0.5)) {    // told once, and only with the window open
            vy_draw_hardware_problem((int)result);
        }
        p->hwMissing = true;
    } else if (p->hwHaveBase) {
        p->hwMissing = false;
    }
}

#define PREF_HW_CHANNEL    "voyagerChannel"    // 1-16

// notes §46: the instrument's channel is the rig's, not the project's - kept in the prefs, given to each instance
static void hardware_channel_pref(tVyPlugin * p, void * user) {
    double value = synthlib_plugin_param_value(user, kVyParamHwChannel);

    if (p->hwChannelKnown < 0.0) {
        long channel = prefs_get_int(PREF_HW_CHANNEL, 0);

        if ((channel >= 1) && (channel <= 16) && (value != (channel - 1) / 15.0)) {
            value = (channel - 1) / 15.0;
            synthlib_plugin_param_edited(user, kVyParamHwChannel, value);
        }
        p->hwChannelKnown = value;
    } else if (value != p->hwChannelKnown) {
        p->hwChannelKnown = value;
        prefs_set_int(PREF_HW_CHANNEL, lround(value * 15.0) + 1);
    }
}

// notes: a plain-text channel, off until /tmp/voyalike-backdoor exists
static double bd_get(void * user, uint32_t id) {
    return vy_get_param(user, id);
}

static void bd_set(void * user, uint32_t id, double normalized) {
    vy_set_param(user, id, normalized);
    synthlib_plugin_param_edited(user, id, normalized);
}

static bool bd_text(void * user, uint32_t id, double normalized, char * out, size_t len) {
    return vy_param_text(NULL, user, id, normalized, out, len);
}

static bool bd_preset(void * user, int number) {
    vy_load_preset(user, number);
    return true;
}

static const tSynthLibBackdoor gBackdoor = {
    .params = gVyParams,     .count  = kVyParamCount,
    .get    = bd_get,        .set    = bd_set,       .text  = bd_text,
    .name   = vy_sound_name, .rename = vy_rename,
    .preset = bd_preset,     .save   = vy_save_patch,.init  = vy_init_patch,
};

// a program change: the panel names it, and a save keeps its dump's bytes
static void program_follow(tVyPlugin * p) {
    int number = atomic_load(&p->programShown);

    if ((number != 0) && (number != p->preset)) {
        set_sound_name(p, vy_presets_name(number));
        vy_presets_dump(number, p->baseDump);
        p->haveBase     = true;
        p->patchPath[0] = '\0';
        p->preset       = number;
    }
}

// About 30 times a second, window or not, so a project's sound reaches the instrument as it opens
static void link_tick(void * inst) {
    tVyPlugin * p = (tVyPlugin *)inst;

    if (synthlib_plugin_param_value(inst, kVyParamAnomalies) < 0.5) {   // notes §131: a project from when it was a switch, Off
        synthlib_plugin_param_edited(p, kVyParamAnomalyAmount, 0.0);
        synthlib_plugin_param_edited(p, kVyParamAnomalies, 1.0);
    }
    p->hwTicks = (synthlib_plugin_param_value(inst, kVyParamHwLink) >= 0.5) ? (p->hwTicks + 1) : 0;

    if ((p->hwTicks > 0) && (p->hwTicks < 5)) {
        return;     // a project's state may still be coming in
    }

    if (p->hwTicks > 0) {
        program_follow(p);
        hardware_channel_pref(p, inst);
    }
    hardware_follow(p, inst);
    synthlib_hardware_notes_tick(&p->hwNotes, (p->hwLock >= 0) && (synthlib_plugin_param_value(inst, kVyParamHwNotes) >= 0.5),
                                 (int)lround(synthlib_plugin_param_value(inst, kVyParamHwChannel) * 15.0));
}

static void vy_panel_sync(void * user) {
    synthlib_backdoor_poll("voyalike", &gBackdoor, user);
    tVyPlugin * p = (tVyPlugin *)user;

    preset_panel_set_user(user);

    if (atomic_exchange(&p->clipped, false)) {
        p->clipUntil = synthlib_now_seconds() + CLIP_HOLD_S;
    }
    vy_draw_set_clip(synthlib_now_seconds() < p->clipUntil);
    vy_draw_set_taps(&p->tap, &p->tap);

    if (atomic_exchange(&p->startPreset, false)) {   // notes §48: no audio block yet - the editor loads it
        vy_load_preset_now(user, 1);
    }

    // notes §48: another process's store shows within a second
    if ((synthlib_now_seconds() - p->presetsChecked) >= 1.0) {
        p->presetsChecked = synthlib_now_seconds();
        (void)preset_banks_refresh(vy_presets());
    }
    program_follow(p);
    preset_panel_set_file(p->patchPath, 0);      // notes §24: this instance's, every sync
    preset_panel_set_preset(p->preset, preset_edited(p, user));
    hardware_channel_pref(p, user);
    vy_draw_set_link_busy(p->hwBusy);
    synthlib_panel_ui_set_effect(p->through.on, kVyParamHwEngine);
    vy_draw_set_link_missing(p->hwMissing);
    p->panelAt = synthlib_now_seconds();

    synthlib_panel_ui_sync(user);
}

// notes §88: a press on the touch pad is the pad's until released; anything else is the panel's
static bool panel_press(void * user, double x, double y) {
    if (!synthlib_panel_ui_menu_active() && vy_draw_pad_press(user, x, y)) {
        synthlib_undo_open(user);
        synthlib_panel_ui_edit(user, kVyParamTouchGate, 1.0);   // notes §107
        return true;
    }
    return synthlib_panel_ui_press(user, x, y);
}

static bool panel_keeps_pointer(void * user) {
    return vy_draw_pad_held() || synthlib_panel_ui_keeps_pointer(user);
}

static void panel_drag_to(void * user, double x, double y) {
    if (vy_draw_pad_held()) {
        vy_draw_pad_drag(user, x, y);
    } else {
        synthlib_panel_ui_drag_to(user, x, y);
    }
}

static void panel_release(void * user, double x, double y) {
    if (vy_draw_pad_held()) {
        vy_draw_pad_drag(user, x, y);
        vy_draw_pad_release();
        synthlib_panel_ui_edit(user, kVyParamTouchGate, 0.0);   // notes §107
        synthlib_undo_commit(user);
    } else {
        synthlib_panel_ui_release(user, x, y);
    }
}

static const tSynthLibPanel gPanel = {
    .canvasWidth  = VY_CANVAS_W,
    .init         = vy_panel_init,
    .sync         = vy_panel_sync,
    .frame        = synthlib_panel_ui_frame,
    .press        = panel_press,
    .dragBy       = synthlib_panel_ui_drag_by,
    .keepsPointer = panel_keeps_pointer,
    .dragTo       = panel_drag_to,
    .release      = panel_release,
    .scroll       = synthlib_panel_ui_scroll,
    .key          = synthlib_panel_ui_key,
    .pointer      = vy_draw_set_mouse,
    .menuActive   = synthlib_panel_ui_menu_active,
};

static void * vy_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height) {
    (void)desc;
    return synthlib_panel_view_create(&gPanel, inst, width, height);
}

#endif // VY_NO_EDITOR

// notes §128: what the host plays, to the plug-in and to the linked instrument
static void vy_host_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    synthlib_hardware_notes_key(&((tVyPlugin *)inst)->hwNotes, note, velocity, sampleOffset);
    (void)channel;
    note_queue_add(&((tVyPlugin *)inst)->queue, inst, play_event, (tNoteEvent){eNoteOn, note, velocity, sampleOffset, 0u});
}

static void vy_host_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    synthlib_hardware_notes_key(&((tVyPlugin *)inst)->hwNotes, note, 0.0f, sampleOffset);
    (void)channel;
    note_queue_add(&((tVyPlugin *)inst)->queue, inst, play_event, (tNoteEvent){eNoteOff, note, velocity, sampleOffset, 0u});
}

static void vy_host_set_param(void * inst, uint32_t id, double normalized) {
    if (id < kVyParamCount) {
        synthlib_hardware_notes_control(&((tVyPlugin *)inst)->hwNotes, &gVyParams[id], normalized);
    }
    vy_set_param(inst, id, normalized);
}

// Shared noteQueue notes §4: the performance controllers at their own frames, the rest at once
static void vy_host_param_points(void * inst, uint32_t id, const tSynthLibParamPoint * points, uint32_t count) {
    tVyPlugin * p = (tVyPlugin *)inst;

    if ((count == 0u) || (id >= kVyParamCount)) {
        return;
    }
    synthlib_hardware_notes_points(&p->hwNotes, &gVyParams[id], points, count);

    if ((id >= kVyParamPitchBend) && (id <= kVyParamSustain)) {
        note_queue_points(&p->queue, inst, play_event, id, points, count);
    } else {
        vy_set_param(inst, id, points[count - 1u].value);
    }
}

static void vy_host_poly_pressure(void * inst, uint8_t channel, uint8_t note, float pressure, uint32_t sampleOffset) {
    synthlib_hardware_notes_pressure(&((tVyPlugin *)inst)->hwNotes, note, pressure, sampleOffset);
    (void)channel;
    note_queue_add(&((tVyPlugin *)inst)->queue, inst, play_event, (tNoteEvent){eNotePressure, note, pressure, sampleOffset, 0u});
}

static const tSynthLibBus gOutputs[1] = {{"Out", 2, false, true}};
static const tSynthLibBus gInputs[1]  = {{"Side-chain (EXT IN)", 2, true, false}}; // notes §65

#ifdef VY_NO_EDITOR                                                                // the MPC lists every parameter that is not hidden, so what does nothing is hidden from it
static tSynthLibParam     gOffered[kVyParamCount];
#define OFFERED    gOffered

__attribute__((constructor)) static void hide_retired(void) {
    for (uint32_t id = 0; id < kVyParamCount; id++) {
        gOffered[id]        = gVyParams[id];
        gOffered[id].flags |= vy_param_retired(id) ? SYNTHLIB_PARAM_HIDDEN : 0u;
    }
}
#else
#define OFFERED    gVyParams
#endif

static const tSynthLibPluginDesc gDescriptor = {
    .name               = "VoyAlike",
    .vendor             = "Chris Purusha",
    .url                = "https://github.com/chrispurusha/AllAlike",
    .email              = "",
    .version            = VYA_VERSION_STRING,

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
    .auType             = VYA_AU_TYPE,
    .auSubType          = VYA_AU_SUBTYPE,
    .auManufacturer     = VYA_AU_MANUFACTURER,
    .auVersion          = VYA_AU_VERSION,
    .auBundleId         = VYA_AU_BUNDLE_ID,

    .params             = OFFERED,
    .numParams          = kVyParamCount,
#ifndef VY_NO_EDITOR
    .editorDefaultWidth = VY_CANVAS_W,
    .editorMinWidth     = VY_CANVAS_W * 0.75,
    .editorMaxWidth     = VY_CANVAS_W * 2.0,
    .editorAspect       = VY_CANVAS_W / VY_CANVAS_H,
#endif

    .cb                 = {
        .create        = vy_create,
        .destroy       = vy_destroy,
        .prepare       = vy_prepare,
        .setActive     = vy_set_active,
        .setProcessing = vy_set_processing,
        .reset         = vy_let_go,
        .process       = vy_process_or_mute,
        .noteOn        = vy_host_note_on,
        .noteOff       = vy_host_note_off,
        .polyPressure  = vy_host_poly_pressure,
        .setParam      = vy_host_set_param,
        .paramPoints   = vy_host_param_points,
        .getParam      = vy_get_param,
        .midiMapping   = vy_midi_mapping,
        .getState      = vy_get_state,
        .setState      = vy_set_state,
        .paramText     = vy_param_text,
#ifndef VY_NO_EDITOR
        .createView    = vy_create_view,
#endif
    }
};

SYNTHLIB_THROUGH_REGISTER(gDescriptor, "VoyAlike FX", gFxProcessorUid, gFxControllerUid, VYA_AU_FX_SUBTYPE, "voyalike")
