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
    kZ1ParamSameNote,       // z1Voices notes §21: Stack or Piano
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
    kZ1ParamArpOn,        // z1Arp: the arpeggiator, a plug-in setting the sound does not carry
    kZ1ParamArpPattern,
    kZ1ParamArpOctave,
    kZ1ParamArpLatch,
    kZ1ParamArpKeySync,
    kZ1ParamArpVelCtrl,    // z1Arp notes §8: OFF, bender, aftertouch, CC#0-95
    kZ1ParamArpGateCtrl,
    kZ1ParamArpResolution, // z1Arp notes §2: the selected pattern, edited in place - not saved as parameters,
    kZ1ParamArpSort,       // the patterns themselves are
    kZ1ParamArpScanBottom,
    kZ1ParamArpScanTop,
    kZ1ParamArpVelocity,
    kZ1ParamArpVelInt,
    kZ1ParamArpGate,
    kZ1ParamArpGateInt,
    kZ1ParamArpType,
    kZ1ParamArpOctMotion,
    kZ1ParamArpStep,         // which step the four below edit
    kZ1ParamArpStepTone,
    kZ1ParamArpStepVelocity,
    kZ1ParamArpStepGate,
    kZ1ParamArpStepOffset,
    kZ1ParamStdSineLevel,    // stdOsc notes §6: the Z1's Sine Level, OSC 1 and OSC 2
    kZ1ParamStd2SineLevel,
    kZ1ParamAmpStartFrom,    // voices notes §48: GLOBAL, a retriggered amp EG goes on from where it is
    kZ1ParamCount
};

// z1Params notes §21: the panel's controllers, as every factory program assigns them
#define kZ1ParamWheel3Up      (kZ1ParamFirstHostCc + 0)  // CC#2
#define kZ1ParamWheel3Down    (kZ1ParamFirstHostCc + 1)  // CC#3
#define kZ1ParamRibbonX       (kZ1ParamFirstHostCc + 10) // CC#16
#define kZ1ParamRibbonZ       (kZ1ParamFirstHostCc + 11) // CC#17
#define kZ1ParamFootPedal     (kZ1ParamFirstHostCc + 12) // CC#18

#define Z1_ARP_CONTROLLERS    (98)                       // z1Arp notes §8

// The arpeggiator's lists and dials as text, for the host and the panel; false for any other parameter
bool z1_arp_text(uint32_t id, double normalized, char * out, size_t len);

// notes §20: the oscillator models an OSC Set puts in its two slots
typedef enum {
    kZ1ModelAny = 0,
    kZ1ModelStd,
    kZ1ModelComb,
    kZ1ModelVpm,
    kZ1ModelMod,
    kZ1ModelBrass,
    kZ1ModelReed,
    kZ1ModelPluck
} tZ1Model;

// z1Patch notes §9: where a parameter sits in a program
typedef struct {
    uint32_t paramId;
    uint16_t at;      // byte
    uint8_t  shift;   // bit field: lowest bit and width (8 for the whole byte)
    uint8_t  width;
    int16_t  low;     // the value stored as 0 is this (negative: a signed field)
    uint8_t  slot;    // 0 every program; 1 or 2 only while the OSC Set puts model in that slot
    uint8_t  model;   // tZ1Model
} tZ1Field;

typedef struct {
    const tZ1Section * section;
    uint8_t            slot;
    uint8_t            model;
} tZ1ModelSection;

extern const tSynthLibParam  gZ1Params[kZ1ParamCount];
extern const uint8_t         gZ1HostCcs[Z1_HOST_CCS];
extern const tZ1Field        gZ1Fields[];
extern const uint32_t        gZ1FieldCount;
extern const tZ1ModelSection gZ1ModelSections[];
extern const uint32_t        gZ1ModelSectionCount;

// notes §20: the model an OSC Set (0-11) puts in slot 1 or 2, kZ1ModelAny for none
tZ1Model z1_osc_set_model(int oscSet, int slot);

// notes §19: the host's text for one of the Prophecy's program parameters; false for any other
bool z1_program_text(uint32_t paramId, double normalized, char * out, size_t len);

extern const tZ1Page         gZ1Pages[];
extern const uint32_t        gZ1PageCount;

// The effects as the engine takes them, from normalised parameters
tZ1EffectsSound z1_effects_sound(const double * values, double tempo);

// Bend, the wheel and their routes, from normalised parameters
void z1_controls_sound(const double * values, tZ1Sound * sound);

// Draw notes §17: an envelope stage's time in seconds and its level, from its dial
double z1_env_view_seconds(uint32_t paramId, double normalized, void * user);
double z1_env_view_level(uint32_t paramId, double normalized, void * user);

#endif // __TI_PARAMS_H__
