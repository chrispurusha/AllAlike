/*
 * Z1Alike - the parameters and the panel pages.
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
// Notes: Docs/code-notes/z1Params.md - "// notes §k" refers there.

#ifndef __TI_PARAMS_H__
#define __TI_PARAMS_H__

#include "synthlibPlugin.h"
#include "z1Draw.h"
#include "z1Effects.h"
#include "z1Voices.h"

// The ids are what host projects save; few users yet, so a new one goes where it belongs (owner 2026-11-17)
#define Z1_HOST_CCS    (26)   // z1Voices notes §28

enum {
    kZ1ParamVoiceLimit = 0,
    kZ1ParamVolume,
    kZ1ParamOscShape,
    kZ1ParamPulseWidth,
    kZ1ParamCutoff,
    kZ1ParamResonance,
    kZ1ParamFilterType,
    kZ1ParamFilterSlope,
    kZ1ParamAmpAttack,
    kZ1ParamAmpDecay,
    kZ1ParamAmpSustain,
    kZ1ParamAmpSustainTime,
    kZ1ParamAmpRelease,
    kZ1ParamProgram,
    kZ1ParamBank,
    kZ1ParamOscSoften,
    kZ1ParamOscLevel,
    kZ1ParamOsc2Shape,
    kZ1ParamOsc2Width,
    kZ1ParamOsc2Soften,
    kZ1ParamOsc2Level,
    kZ1ParamOsc3Shape,
    kZ1ParamOsc3Width,
    kZ1ParamOsc3Soften,
    kZ1ParamOsc3Level,
    kZ1ParamOsc1Octave,
    kZ1ParamOsc1Semitone,
    kZ1ParamOsc1Fine,
    kZ1ParamOsc2Octave,
    kZ1ParamOsc2Semitone,
    kZ1ParamOsc2Fine,
    kZ1ParamOsc3Octave,
    kZ1ParamOsc3Semitone,
    kZ1ParamOsc3Fine,
    kZ1ParamFilterTrack,
    kZ1ParamFilterDrive,
    kZ1ParamAmpVelocity,
    kZ1ParamEnv2Attack,
    kZ1ParamEnv2Decay,
    kZ1ParamEnv2Sustain,
    kZ1ParamEnv2Release,
    kZ1ParamEnv2Velocity,
    kZ1ParamEnv3Attack,
    kZ1ParamEnv3Decay,
    kZ1ParamEnv3Sustain,
    kZ1ParamEnv3Release,
    kZ1ParamEnv3Velocity,
    kZ1ParamEnv2Cutoff,
    kZ1ParamEnv3Cutoff,
    kZ1ParamNoiseLevel,
    kZ1ParamNoiseSoften,
    kZ1ParamRing13,
    kZ1ParamRing23,
    kZ1ParamFilterQ,
    kZ1ParamEffectsDry,
    kZ1ParamChorusSend,
    kZ1ParamChorusSpeed,
    kZ1ParamChorusDepth,
    kZ1ParamChorusFeedback,
    kZ1ParamChorusType,
    kZ1ParamDelayOn,
    kZ1ParamReverbOn,
    kZ1ParamDelaySend,
    kZ1ParamDelayTime,
    kZ1ParamDelayFeedback,
    kZ1ParamDelayDamp,
    kZ1ParamDelayWidth,
    kZ1ParamDelayRatio,
    kZ1ParamDelaySync,
    kZ1ParamGlideTime,
    kZ1ParamGlideStyle,
    kZ1ParamGlideCurve,
    kZ1ParamGlideType,
    kZ1ParamReverbSend,
    kZ1ParamReverbDecay,
    kZ1ParamReverbDamp,
    kZ1ParamReverbType,
    kZ1ParamEffectsOrder,
    kZ1ParamOscTrigger,
    kZ1ParamDistLevel,
    kZ1ParamDistComp,
    kZ1ParamDistOutput,
    kZ1ParamEqBass,
    kZ1ParamEqTreble,
    kZ1ParamPitchBend,
    kZ1ParamModWheel,
    kZ1ParamOsc1BendRange,
    kZ1ParamOsc2BendRange,
    kZ1ParamOsc3BendRange,
    kZ1ParamOsc1WheelPitch,
    kZ1ParamOsc2WheelPitch,
    kZ1ParamOsc3WheelPitch,
    kZ1ParamOsc1WheelLevel,
    kZ1ParamOsc2WheelLevel,
    kZ1ParamOsc3WheelLevel,
    kZ1ParamWheelCutoff,
    kZ1ParamWheelResonance,
    kZ1ParamPolyMode,
    kZ1ParamEnvTrigger,
    kZ1ParamMaster,
    kZ1ParamEffectsBypass,
    kZ1ParamSustainPedal,
    kZ1ParamLfo1Shape,
    kZ1ParamLfo1Speed,
    kZ1ParamLfo1Range,
    kZ1ParamLfo1Delay,
    kZ1ParamLfo1Offset,
    kZ1ParamLfo1Trigger,
    kZ1ParamLfo1Cutoff,
    kZ1ParamOsc1Lfo1Pitch,
    kZ1ParamOsc1Lfo1Width,
    kZ1ParamOsc2Lfo1Pitch,
    kZ1ParamOsc2Lfo1Width,
    kZ1ParamOsc3Lfo1Pitch,
    kZ1ParamOsc3Lfo1Width,
    kZ1ParamLfo2Shape,
    kZ1ParamLfo2Speed,
    kZ1ParamLfo2Range,
    kZ1ParamLfo2Delay,
    kZ1ParamLfo2Offset,
    kZ1ParamLfo2Trigger,
    kZ1ParamLfo2Cutoff,
    kZ1ParamOsc1Lfo2Pitch,
    kZ1ParamOsc1Lfo2Width,
    kZ1ParamOsc2Lfo2Pitch,
    kZ1ParamOsc2Lfo2Width,
    kZ1ParamOsc3Lfo2Pitch,
    kZ1ParamOsc3Lfo2Width,
    kZ1ParamLfo1Fade,
    kZ1ParamLfo2Fade,
    kZ1ParamHwLink,
    kZ1ParamHwChannel,
    kZ1ParamHwDevice,
    kZ1ParamPan,
    kZ1ParamPanSpeed,
    kZ1ParamPanDepth,
    kZ1ParamPanEffects,
    kZ1ParamAntiAlias,      // z1Voices notes §17
    kZ1ParamSameNote,       // z1Voices notes §65: Stack or Piano
    kZ1ParamFm13,           // z1Voices notes §18: Osc 1 frequency-modulates Osc 3, at the 1x3 level
    kZ1ParamFm23,           // Osc 2 does
    kZ1ParamFmNoise,        // the noise does, at the noise level
    kZ1ParamAmpSustainRate, // z1Envelope notes §8
    kZ1ParamEnv2SustainTime,
    kZ1ParamEnv2SustainRate,
    kZ1ParamEnv3SustainTime,
    kZ1ParamEnv3SustainRate,
    kZ1ParamOneShot,          // z1Envelope notes §9
    kZ1ParamOscsBypass,       // z1Voices notes §20
    kZ1ParamRing13WheelLevel, // z1Voices notes §19: the mixer levels' own routes
    kZ1ParamRing23WheelLevel,
    kZ1ParamNoiseWheelLevel,
    kZ1ParamOsc1Env2Level,
    kZ1ParamOsc2Env2Level,
    kZ1ParamOsc3Env2Level,
    kZ1ParamRing13Env2Level,
    kZ1ParamRing23Env2Level,
    kZ1ParamNoiseEnv2Level,
    kZ1ParamOsc1Env3Level,
    kZ1ParamOsc2Env3Level,
    kZ1ParamOsc3Env3Level,
    kZ1ParamRing13Env3Level,
    kZ1ParamRing23Env3Level,
    kZ1ParamNoiseEnv3Level,
    kZ1ParamOsc1Lfo1Level,
    kZ1ParamOsc2Lfo1Level,
    kZ1ParamOsc3Lfo1Level,
    kZ1ParamRing13Lfo1Level,
    kZ1ParamRing23Lfo1Level,
    kZ1ParamNoiseLfo1Level,
    kZ1ParamOsc1Lfo2Level,
    kZ1ParamOsc2Lfo2Level,
    kZ1ParamOsc3Lfo2Level,
    kZ1ParamRing13Lfo2Level,
    kZ1ParamRing23Lfo2Level,
    kZ1ParamNoiseLfo2Level,
    kZ1ParamArithmetic,     // filter notes §8: the instrument's fixed point or floating point
    kZ1ParamAmpStart,       // envelope notes §10: the amp EG's levels and segments
    kZ1ParamAmpAttackLevel,
    kZ1ParamAmpBreak,
    kZ1ParamAmpSlope,
    kZ1ParamHeadroom, // GLOBAL: the output 6 dB down or at the instrument's level, after the rest so no saved id moves
    kZ1ParamTails,    // z1Plugin notes §18: GLOBAL, the old sound plays out across a change of sound
    kZ1ParamStdWave,  // stdOsc notes §2: OSC 1, the Standard oscillator
    kZ1ParamStdEdge,
    kZ1ParamStdWaveLevel,
    kZ1ParamStdRampLevel,
    kZ1ParamStdWaveForm,
    kZ1ParamOsc1Mix,      // the mixer's OSC 1 level into the filter
    kZ1ParamFilterTrim,   // Filter 1 Input Trim
    kZ1ParamFirstProgram, // notes §19: the Prophecy's program parameters Z1Alike had not yet, after every earlier id
    kZ1ParamFirstProgramPlaceholder = kZ1ParamFirstProgram - 1,
#include "z1ProgramIds.inc"
    kZ1ParamAftertouch,   // z1Voices notes §28: the host's controllers as the program's mod sources
    kZ1ParamFirstHostCc,
    kZ1ParamLastHostCc = kZ1ParamFirstHostCc + Z1_HOST_CCS - 1,
    kZ1ParamArpOn,        // z1Arp notes §1: the program's arpeggiator settings
    kZ1ParamArpPattern,
    kZ1ParamArpOctave,
    kZ1ParamArpLatch,
    kZ1ParamArpKeySync,
    kZ1ParamArpVelKnob,    // z1Arp notes §8: the Velocity and Gate knobs, -127..127
    kZ1ParamArpGateKnob,
    kZ1ParamArpResolution,
    kZ1ParamArpSort,       // z1Arp notes §2: the selected pattern, edited in place - not saved as parameters,
    kZ1ParamArpScanBottom, // the patterns themselves are
    kZ1ParamArpScanTop,
    kZ1ParamArpVelocity,
    kZ1ParamArpSwing,
    kZ1ParamArpGate,
    kZ1ParamArpLength,
    kZ1ParamArpType,
    kZ1ParamArpOctMotion,
    kZ1ParamArpStep,         // which step the step edits show
    kZ1ParamArpStepFlam,
    kZ1ParamArpStepVelocity,
    kZ1ParamArpStepGate,
    kZ1ParamArpStepPitch,
    kZ1ParamStdSineLevel,    // stdOsc notes §6: the Z1's Sine Level, OSC 1 and OSC 2
    kZ1ParamStd2SineLevel,
    kZ1ParamAmpStartFrom,    // voices notes §48: GLOBAL, a retriggered amp EG goes on from where it is
    kZ1ParamFirstOwn,        // notes §33: the Z1's settings the first parameters left out
    kZ1ParamFirstOwnPlaceholder = kZ1ParamFirstOwn - 1,
#include "z1OwnIds.inc"
#include "z1BlockIds.inc"     // notes §23
    kZ1ParamOsc1Type,         // notes §24: the Z1's oscillator types, one a slot
    kZ1ParamOsc2Type,
#include "z1LateIds.inc"      // notes §25: added after the rest, so earlier ids keep their place
#include "z1BlockLateIds.inc" // notes §25, §26
    kZ1ParamSw1Function,      // notes §27: the program's controllers, added after the rest
    kZ1ParamSw1Mode,
    kZ1ParamSw2Function,
    kZ1ParamSw2Mode,
    kZ1ParamFootSwFunction,
    kZ1ParamFootSwMode,
    kZ1ParamPedalFunction,
    kZ1ParamPadHold,
    kZ1ParamSw1,                  // notes §27: the switches themselves, CC#80-82
    kZ1ParamSw2,
    kZ1ParamFootSw,
#include "z1BlockLate2Ids.inc"      // notes §29: the Z1's own stages after the Reed, Brass and Pluck, after the rest
    kZ1ParamStdTriPhase,            // notes §30: the Z1's Triangle Phase Shift, OSC 1 and OSC 2
    kZ1ParamStd2TriPhase,
    kZ1POsc1VPMOSCCarrierShapeType, // notes §31: the Z1's VPM Wave Shape Type, OSC 1 and OSC 2
    kZ1POsc2VPMOSCCarrierShapeType,
    kZ1ParamFxSend,                 // notes §32: the Z1's effects - the send to the Master Effect, and each slot's type
    kZ1ParamFxSendModSource,
    kZ1ParamFxSendModIntensity,
    kZ1ParamFx1Type,
    kZ1ParamFx2Type,
    kZ1ParamMasterFxType,
    kZ1ParamFilterLink,             // notes §34: Filter 2 takes Filter 1's settings
    kZ1ParamCcPortamento,           // notes §35: the controllers a switch's function sends, CC#65, 66, 75, 92, 94, 95
    kZ1ParamCcSostenuto,
    kZ1ParamCcUnison,
    kZ1ParamCcMasterFx,
    kZ1ParamCcFx1,
    kZ1ParamCcFx2,
    kZ1ParamCcVolume,                  // notes §35: CC#7 and CC#11, each a level of its own
    kZ1ParamCcExpression,
    kZ1POSC1WaveShapeBalanceModSource, // notes §36: the Standard oscillator's Wave Shape Balance modulation, OSC 1 and OSC 2
    kZ1POSC1WaveShapeBalanceModIntensity,
    kZ1POSC2WaveShapeBalanceModSource,
    kZ1POSC2WaveShapeBalanceModIntensity,
    kZ1POsc1VPMOSCCarrierLevelMod2Source,   // notes §37: the Z1's second modulation of the VPM oscillator and of the Reed and Brass pressure
    kZ1POsc1VPMOSCCarrierLevelMod2Intensity,
    kZ1POsc1VPMOSCCarrierTableShapeMod2Source,
    kZ1POsc1VPMOSCCarrierTableShapeMod2Intensity,
    kZ1POsc1VPMOSCModulatorPitchMod2Source,
    kZ1POsc1VPMOSCModulatorPitchMod2Intensity,
    kZ1POsc1VPMOSCModulatorLevelMod2Source,
    kZ1POsc1VPMOSCModulatorLevelMod2Intensity,
    kZ1POsc2VPMOSCCarrierLevelMod2Source,
    kZ1POsc2VPMOSCCarrierLevelMod2Intensity,
    kZ1POsc2VPMOSCCarrierTableShapeMod2Source,
    kZ1POsc2VPMOSCCarrierTableShapeMod2Intensity,
    kZ1POsc2VPMOSCModulatorPitchMod2Source,
    kZ1POsc2VPMOSCModulatorPitchMod2Intensity,
    kZ1POsc2VPMOSCModulatorLevelMod2Source,
    kZ1POsc2VPMOSCModulatorLevelMod2Intensity,
    kZ1POsc1ReedOSCPressureMod2Source,
    kZ1POsc1ReedOSCPressureMod2Intensity,
    kZ1POsc1BrassOSCPressureMod2Source,
    kZ1POsc1BrassOSCPressureMod2Intensity,
    kZ1ParamRetriggerController, // voices notes §42a: the Z1's Retrigger Controller and its Threshold
    kZ1ParamRetriggerThreshold,
    kZ1ParamOscReset,            // voices notes §70: GLOBAL, a retriggered voice's oscillators restart, sounding or not
    kZ1ParamArpKeyboard,         // z1Arp notes §1: the keys sound too
    kZ1ParamArpAuto,             // z1Arp notes §1: a program brings its arpeggiator settings
    kZ1ParamArpTone0,            // z1Arp notes §2: the selected step's tones, 0-9
    kZ1ParamArpTone9    = kZ1ParamArpTone0 + 9,
    kZ1ParamArpTiming,           // z1Arp notes §12: exact, or the instrument's latency and jitter
    kZ1ParamMasterTune,          // GLOBAL: A4 in hertz (voices notes §73)
    kZ1ParamUserScale0,          // GLOBAL: the user scale's twelve notes, in cents (voices notes §39)
    kZ1ParamUserScale11 = kZ1ParamUserScale0 + 11,
    kZ1ParamHwEngine,            // GLOBAL: Off leaves the sound to the linked instrument; appended
    kZ1ParamHwNotes,             // GLOBAL: the host's notes to the linked instrument too; appended
    kZ1ParamCount
};

// z1Params notes §21: the panel's controllers, as every factory program assigns them
#define kZ1ParamWheel3Up      (kZ1ParamFirstHostCc + 0)  // CC#2
#define kZ1ParamWheel3Down    (kZ1ParamFirstHostCc + 1)  // CC#3
#define kZ1ParamFootPedal     (kZ1ParamFirstHostCc + 2)  // CC#4
#define kZ1ParamPadX          (kZ1ParamFirstHostCc + 10) // CC#16
#define kZ1ParamPadY          (kZ1ParamFirstHostCc + 11) // CC#17
#define kZ1ParamKnob1         (kZ1ParamFirstHostCc + 13) // CC#19, Knob 2-5 the next four


// The arpeggiator's lists and dials as text, for the host and the panel; false for any other parameter
bool z1_arp_text(uint32_t id, double normalized, char * out, size_t len);

// notes §24: the oscillator models; Mod is the Ring
typedef enum {
    kZ1ModelAny = 0,
    kZ1ModelStd,
    kZ1ModelComb,
    kZ1ModelVpm,
    kZ1ModelMod,
    kZ1ModelBrass,
    kZ1ModelReed,
    kZ1ModelPluck,
    kZ1ModelReson,
    kZ1ModelCross,
    kZ1ModelSync,
    kZ1ModelOrgan,
    kZ1ModelEPiano,
    kZ1ModelBowed
} tZ1Model;

#define Z1_OSC_TYPES     (13)   // notes §24: Standard .. Bowed, the Z1's own numbering
#define Z1_OSC2_TYPES    (9)    // OSC 2 has none of the physical models but Organ and E.Piano

// notes §23: a block parameter - a setting of one oscillator type or effect, at its place in the program
typedef struct {
    uint32_t paramId;
    uint16_t at;      // byte
    uint8_t  shift;
    uint8_t  width;
    bool     sign;
    uint8_t  slot;    // 1, 2 the oscillators; 3, 4 the insert effects, 5 the master effect
    uint8_t  model;   // tZ1Model for an oscillator, the effect's type for an effect
    uint8_t  index;   // where the engine finds it among its block's settings
    int16_t  low;     // the value stored as 0
} tZ1BlockField;

extern const tZ1BlockField   gZ1BlockFields[];
extern const uint32_t        gZ1BlockFieldCount;

typedef struct {
    const tZ1Section * section;
    uint8_t            slot;
    uint8_t            model;
} tZ1ModelSection;

extern const tSynthLibParam  gZ1Params[kZ1ParamCount];
extern const uint8_t         gZ1HostCcs[Z1_HOST_CCS];
extern const tZ1ModelSection gZ1ModelSections[];
extern const uint32_t        gZ1ModelSectionCount;

// notes §24: the model a slot (1 or 2) plays, from its type
tZ1Model z1_slot_model(const double * values, int slot);

// notes §24: whether the engine has a model yet; one it has not plays as a Standard saw
bool z1_model_built(tZ1Model model);

// notes §24: a Z1 type (0-12) as the model that plays it
tZ1Model z1_type_model(int type);

// notes §23: a Z1 modulation source (0-48) as the engine's source number; 0 for one it does not have
int z1_engine_source(int z1Source);

// notes §23: whether the engine plays a block parameter yet
bool z1_block_played(uint32_t paramId);

// notes §23: a block parameter's plain value, from normalised values
double z1_block_plain(const double * values, uint32_t paramId);

// notes §19: the host's text for one of the Prophecy's program parameters; false for any other
bool z1_program_text(uint32_t paramId, double normalized, char * out, size_t len);

extern const tZ1Page  gZ1Pages[];
extern const uint32_t gZ1PageCount;

// The effects as the engine takes them, from normalised parameters
tZ1EffectsSound z1_effects_sound(const double * values, double tempo);

// Bend, the wheel and their routes, from normalised parameters
void z1_controls_sound(const double * values, tZ1Sound * sound);

// notes §35: what a SW1, SW2 or Foot SW can be set to do, and the pedal
typedef enum {
    eZ1FnMod,
    eZ1FnMasterFx,
    eZ1FnFx1,
    eZ1FnFx2,
    eZ1FnOctaveUp,
    eZ1FnOctaveDown,
    eZ1FnMono,
    eZ1FnUnison,
    eZ1FnDamper,
    eZ1FnPortamento,
    eZ1FnSostenuto,
    eZ1FnArpeggio,
    eZ1FnPadHold,
    eZ1Functions
} tZ1Function;

// whether the function is on - from a switch set to it and on, or from its own controller
bool z1_function_on(const double * values, tZ1Function fn);
// an effect slot (0 Effect 1, 1 Effect 2, 2 the Master Effect) as the switches and CC#94/95/92 leave it
bool z1_effect_on(const double * values, int slot);
// semitones the octave switches move the keyboard: -12, 0 or +12
int z1_octave_shift(const double * values);
// the pedal as volume or expression, a gain; 1 when it is neither
double z1_pedal_level(const double * values);
// the pedal as panpot: true, with the pan 0..127
bool z1_pedal_pan(const double * values, double * pan);
// where a controller rests when a sound loads (normalised): a switch set to an effect is on, a volume pedal full
double z1_control_rest(const double * values, uint32_t id);

// Draw notes §17: an envelope stage's time in seconds and its level, from its dial
double z1_env_view_seconds(uint32_t paramId, double normalized, void * user);
double z1_env_view_level(uint32_t paramId, double normalized, void * user);

#endif // __TI_PARAMS_H__
