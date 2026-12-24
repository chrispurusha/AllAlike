/*
 * ProphAlike - the parameters and the panel pages.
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
// Notes: Docs/code-notes/prophParams.md - "// notes §k" refers there.

#ifndef __TI_PARAMS_H__
#define __TI_PARAMS_H__

#include "synthlibPlugin.h"
#include "prophDraw.h"
#include "prophEffects.h"
#include "prophVoices.h"

// The ids are what host projects save; few users yet, so a new one goes where it belongs (owner 2026-11-17)
#define PROPH_HOST_CCS    (26)   // prophVoices notes §28

enum {
    kProphParamVoiceLimit = 0,
    kProphParamVolume,
    kProphParamOscShape,
    kProphParamPulseWidth,
    kProphParamCutoff,
    kProphParamResonance,
    kProphParamFilterType,
    kProphParamFilterSlope,
    kProphParamAmpAttack,
    kProphParamAmpDecay,
    kProphParamAmpSustain,
    kProphParamAmpSustainTime,
    kProphParamAmpRelease,
    kProphParamProgram,
    kProphParamBank,
    kProphParamOscSoften,
    kProphParamOscLevel,
    kProphParamOsc2Shape,
    kProphParamOsc2Width,
    kProphParamOsc2Soften,
    kProphParamOsc2Level,
    kProphParamOsc3Shape,
    kProphParamOsc3Width,
    kProphParamOsc3Soften,
    kProphParamOsc3Level,
    kProphParamOsc1Octave,
    kProphParamOsc1Semitone,
    kProphParamOsc1Fine,
    kProphParamOsc2Octave,
    kProphParamOsc2Semitone,
    kProphParamOsc2Fine,
    kProphParamOsc3Octave,
    kProphParamOsc3Semitone,
    kProphParamOsc3Fine,
    kProphParamFilterTrack,
    kProphParamFilterDrive,
    kProphParamAmpVelocity,
    kProphParamEnv2Attack,
    kProphParamEnv2Decay,
    kProphParamEnv2Sustain,
    kProphParamEnv2Release,
    kProphParamEnv2Velocity,
    kProphParamEnv3Attack,
    kProphParamEnv3Decay,
    kProphParamEnv3Sustain,
    kProphParamEnv3Release,
    kProphParamEnv3Velocity,
    kProphParamEnv2Cutoff,
    kProphParamEnv3Cutoff,
    kProphParamNoiseLevel,
    kProphParamNoiseSoften,
    kProphParamRing13,
    kProphParamRing23,
    kProphParamFilterQ,
    kProphParamEffectsDry,
    kProphParamChorusSend,
    kProphParamChorusSpeed,
    kProphParamChorusDepth,
    kProphParamChorusFeedback,
    kProphParamChorusType,
    kProphParamDelayOn,
    kProphParamReverbOn,
    kProphParamDelaySend,
    kProphParamDelayTime,
    kProphParamDelayFeedback,
    kProphParamDelayDamp,
    kProphParamDelayWidth,
    kProphParamDelayRatio,
    kProphParamDelaySync,
    kProphParamGlideTime,
    kProphParamGlideStyle,
    kProphParamGlideCurve,
    kProphParamGlideType,
    kProphParamReverbSend,
    kProphParamReverbDecay,
    kProphParamReverbDamp,
    kProphParamReverbType,
    kProphParamEffectsOrder,
    kProphParamOscTrigger,
    kProphParamDistLevel,
    kProphParamDistComp,
    kProphParamDistOutput,
    kProphParamEqBass,
    kProphParamEqTreble,
    kProphParamPitchBend,
    kProphParamModWheel,
    kProphParamOsc1BendRange,
    kProphParamOsc2BendRange,
    kProphParamOsc3BendRange,
    kProphParamOsc1WheelPitch,
    kProphParamOsc2WheelPitch,
    kProphParamOsc3WheelPitch,
    kProphParamOsc1WheelLevel,
    kProphParamOsc2WheelLevel,
    kProphParamOsc3WheelLevel,
    kProphParamWheelCutoff,
    kProphParamWheelResonance,
    kProphParamPolyMode,
    kProphParamEnvTrigger,
    kProphParamMaster,
    kProphParamEffectsBypass,
    kProphParamSustainPedal,
    kProphParamLfo1Shape,
    kProphParamLfo1Speed,
    kProphParamLfo1Range,
    kProphParamLfo1Delay,
    kProphParamLfo1Offset,
    kProphParamLfo1Trigger,
    kProphParamLfo1Cutoff,
    kProphParamOsc1Lfo1Pitch,
    kProphParamOsc1Lfo1Width,
    kProphParamOsc2Lfo1Pitch,
    kProphParamOsc2Lfo1Width,
    kProphParamOsc3Lfo1Pitch,
    kProphParamOsc3Lfo1Width,
    kProphParamLfo2Shape,
    kProphParamLfo2Speed,
    kProphParamLfo2Range,
    kProphParamLfo2Delay,
    kProphParamLfo2Offset,
    kProphParamLfo2Trigger,
    kProphParamLfo2Cutoff,
    kProphParamOsc1Lfo2Pitch,
    kProphParamOsc1Lfo2Width,
    kProphParamOsc2Lfo2Pitch,
    kProphParamOsc2Lfo2Width,
    kProphParamOsc3Lfo2Pitch,
    kProphParamOsc3Lfo2Width,
    kProphParamLfo1Fade,
    kProphParamLfo2Fade,
    kProphParamHwLink,
    kProphParamHwChannel,
    kProphParamHwDevice,
    kProphParamPan,
    kProphParamPanSpeed,
    kProphParamPanDepth,
    kProphParamPanEffects,
    kProphParamAntiAlias,      // prophVoices notes §17
    kProphParamSameNote,       // prophVoices notes §21: Stack or Piano
    kProphParamFm13,           // prophVoices notes §18: Osc 1 frequency-modulates Osc 3, at the 1x3 level
    kProphParamFm23,           // Osc 2 does
    kProphParamFmNoise,        // the noise does, at the noise level
    kProphParamAmpSustainRate, // prophEnvelope notes §8
    kProphParamEnv2SustainTime,
    kProphParamEnv2SustainRate,
    kProphParamEnv3SustainTime,
    kProphParamEnv3SustainRate,
    kProphParamOneShot,          // prophEnvelope notes §9
    kProphParamOscsBypass,       // prophVoices notes §20
    kProphParamRing13WheelLevel, // prophVoices notes §19: the mixer levels' own routes
    kProphParamRing23WheelLevel,
    kProphParamNoiseWheelLevel,
    kProphParamOsc1Env2Level,
    kProphParamOsc2Env2Level,
    kProphParamOsc3Env2Level,
    kProphParamRing13Env2Level,
    kProphParamRing23Env2Level,
    kProphParamNoiseEnv2Level,
    kProphParamOsc1Env3Level,
    kProphParamOsc2Env3Level,
    kProphParamOsc3Env3Level,
    kProphParamRing13Env3Level,
    kProphParamRing23Env3Level,
    kProphParamNoiseEnv3Level,
    kProphParamOsc1Lfo1Level,
    kProphParamOsc2Lfo1Level,
    kProphParamOsc3Lfo1Level,
    kProphParamRing13Lfo1Level,
    kProphParamRing23Lfo1Level,
    kProphParamNoiseLfo1Level,
    kProphParamOsc1Lfo2Level,
    kProphParamOsc2Lfo2Level,
    kProphParamOsc3Lfo2Level,
    kProphParamRing13Lfo2Level,
    kProphParamRing23Lfo2Level,
    kProphParamNoiseLfo2Level,
    kProphParamArithmetic,     // filter notes §8: the instrument's fixed point or floating point
    kProphParamAmpStart,       // envelope notes §10: the amp EG's levels and segments
    kProphParamAmpAttackLevel,
    kProphParamAmpBreak,
    kProphParamAmpSlope,
    kProphParamHeadroom, // GLOBAL: the output 6 dB down or at the instrument's level, after the rest so no saved id moves
    kProphParamTails,    // prophPlugin notes §18: GLOBAL, the old sound plays out across a change of sound
    kProphParamStdWave,  // stdOsc notes §2: OSC 1, the Standard oscillator
    kProphParamStdEdge,
    kProphParamStdWaveLevel,
    kProphParamStdRampLevel,
    kProphParamStdWaveForm,
    kProphParamOsc1Mix,      // the mixer's OSC 1 level into the filter
    kProphParamFilterTrim,   // Filter 1 Input Trim
    kProphParamFirstProgram, // notes §19: the Prophecy's program parameters ProphAlike had not yet, after every earlier id
    kProphParamFirstProgramPlaceholder = kProphParamFirstProgram - 1,
#include "prophProgramIds.inc"
    kProphParamAftertouch,   // prophVoices notes §28: the host's controllers as the program's mod sources
    kProphParamFirstHostCc,
    kProphParamLastHostCc = kProphParamFirstHostCc + PROPH_HOST_CCS - 1,
    kProphParamArpOn,        // prophArp: the arpeggiator, a plug-in setting the sound does not carry
    kProphParamArpPattern,
    kProphParamArpOctave,
    kProphParamArpLatch,
    kProphParamArpKeySync,
    kProphParamArpVelCtrl,    // prophArp notes §8: OFF, bender, aftertouch, CC#0-95
    kProphParamArpGateCtrl,
    kProphParamArpResolution, // prophArp notes §2: the selected pattern, edited in place - not saved as parameters,
    kProphParamArpSort,       // the patterns themselves are
    kProphParamArpScanBottom,
    kProphParamArpScanTop,
    kProphParamArpVelocity,
    kProphParamArpVelInt,
    kProphParamArpGate,
    kProphParamArpGateInt,
    kProphParamArpType,
    kProphParamArpOctMotion,
    kProphParamArpStep,         // which step the four below edit
    kProphParamArpStepTone,
    kProphParamArpStepVelocity,
    kProphParamArpStepGate,
    kProphParamArpStepOffset,
    kProphParamAmpStartFrom, // voices notes §47: GLOBAL, a retriggered amp EG starts where it is
    kProphParamOscReset,     // voices notes §49: GLOBAL, a retriggered voice's oscillators restart, sounding or not
    kProphParamReceiveCc,    // HARDWARE: the instrument's panel edits move the plug-in (hardware notes §5)
    kProphParamMasterTune,   // GLOBAL: A4 in hertz (voices notes §51)
    kProphParamUserScale0,   // GLOBAL: the user scale's twelve notes, in cents (voices notes §39)
    kProphParamUserScale11 = kProphParamUserScale0 + 11,
    kProphParamHwEngine,     // GLOBAL: Off leaves the sound to the linked instrument; appended
    kProphParamHwNotes,      // GLOBAL: the host's notes to the linked instrument too; appended
    kProphParamCount
};

// prophParams notes §21: the panel's controllers, as every factory program assigns them
#define kProphParamWheel3Up      (kProphParamFirstHostCc + 0)  // CC#2
#define kProphParamWheel3Down    (kProphParamFirstHostCc + 1)  // CC#3
#define kProphParamRibbonX       (kProphParamFirstHostCc + 10) // CC#16
#define kProphParamRibbonZ       (kProphParamFirstHostCc + 11) // CC#17
#define kProphParamFootPedal     (kProphParamFirstHostCc + 12) // CC#18
#define kProphParamKnobCc        (kProphParamFirstHostCc + 13) // CC#19-23, prophPlugin notes §26

#define PROPH_ARP_CONTROLLERS    (98)                          // prophArp notes §8

// The arpeggiator's lists and dials as text, for the host and the panel; false for any other parameter
bool proph_arp_text(uint32_t id, double normalized, char * out, size_t len);

// notes §20: the oscillator models an OSC Set puts in its two slots
typedef enum {
    kProphModelAny = 0,
    kProphModelStd,
    kProphModelComb,
    kProphModelVpm,
    kProphModelMod,
    kProphModelBrass,
    kProphModelReed,
    kProphModelPluck
} tProphModel;

// prophPatch notes §9: where a parameter sits in a program
typedef struct {
    uint32_t paramId;
    uint16_t at;      // byte
    uint8_t  shift;   // bit field: lowest bit and width (8 for the whole byte)
    uint8_t  width;
    int16_t  low;     // the value stored as 0 is this (negative: a signed field)
    uint8_t  slot;    // 0 every program; 1 or 2 only while the OSC Set puts model in that slot
    uint8_t  model;   // tProphModel
} tProphField;

typedef struct {
    const tProphSection * section;
    uint8_t               slot;
    uint8_t               model;
} tProphModelSection;

extern const tSynthLibParam     gProphParams[kProphParamCount];
extern const uint8_t            gProphHostCcs[PROPH_HOST_CCS];
extern const tProphField        gProphFields[];
extern const uint32_t           gProphFieldCount;
extern const tProphModelSection gProphModelSections[];
extern const uint32_t           gProphModelSectionCount;

// notes §20: the model an OSC Set (0-11) puts in slot 1 or 2, kProphModelAny for none
tProphModel proph_osc_set_model(int oscSet, int slot);

// notes §19: the host's text for one of the Prophecy's program parameters; false for any other
bool proph_program_text(uint32_t paramId, double normalized, char * out, size_t len);

extern const tProphPage         gProphPages[];
extern const uint32_t           gProphPageCount;

// The effects as the engine takes them, from normalised parameters
tProphEffectsSound proph_effects_sound(const double * values, double tempo);

// Bend, the wheel and their routes, from normalised parameters
void proph_controls_sound(const double * values, tProphSound * sound);

// Draw notes §17: an envelope stage's time in seconds and its level, from its dial
double proph_env_view_seconds(uint32_t paramId, double normalized, void * user);
double proph_env_view_level(uint32_t paramId, double normalized, void * user);

#endif // __TI_PARAMS_H__
