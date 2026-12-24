/*
 * Sn2Alike - the parameters and the panel pages.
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
// Notes: Docs/code-notes/sn2Params.md - "// notes §k" refers there.

#ifndef __TI_PARAMS_H__
#define __TI_PARAMS_H__

#include "synthlibPlugin.h"
#include "sn2Draw.h"
#include "sn2Effects.h"
#include "sn2Voices.h"

// The ids are what host projects save; few users yet, so a new one goes where it belongs (owner 2026-11-17)
enum {
    kSn2ParamVoiceLimit = 0,
    kSn2ParamVolume,
    kSn2ParamOscShape,
    kSn2ParamPulseWidth,
    kSn2ParamCutoff,
    kSn2ParamResonance,
    kSn2ParamFilterType,
    kSn2ParamFilterSlope,
    kSn2ParamAmpAttack,
    kSn2ParamAmpDecay,
    kSn2ParamAmpSustain,
    kSn2ParamAmpSustainTime,
    kSn2ParamAmpRelease,
    kSn2ParamProgram,
    kSn2ParamBank,
    kSn2ParamOscSoften,
    kSn2ParamOscSync,        // sn2Osc notes §5: each oscillator synced to a slave Sync/2 semitones above it
    kSn2ParamOscLevel,
    kSn2ParamOsc2Shape,
    kSn2ParamOsc2Width,
    kSn2ParamOsc2Soften,
    kSn2ParamOsc2Sync,
    kSn2ParamOsc2Level,
    kSn2ParamOsc3Shape,
    kSn2ParamOsc3Width,
    kSn2ParamOsc3Soften,
    kSn2ParamOsc3Sync,
    kSn2ParamOsc3Level,
    kSn2ParamOsc1Octave,
    kSn2ParamOsc1Semitone,
    kSn2ParamOsc1Fine,
    kSn2ParamOsc2Octave,
    kSn2ParamOsc2Semitone,
    kSn2ParamOsc2Fine,
    kSn2ParamOsc3Octave,
    kSn2ParamOsc3Semitone,
    kSn2ParamOsc3Fine,
    kSn2ParamFilterTrack,
    kSn2ParamFilterDrive,
    kSn2ParamAmpVelocity,
    kSn2ParamEnv2Attack,
    kSn2ParamEnv2Decay,
    kSn2ParamEnv2Sustain,
    kSn2ParamEnv2Release,
    kSn2ParamEnv2Velocity,
    kSn2ParamEnv3Attack,
    kSn2ParamEnv3Decay,
    kSn2ParamEnv3Sustain,
    kSn2ParamEnv3Release,
    kSn2ParamEnv3Velocity,
    kSn2ParamEnv2Cutoff,
    kSn2ParamEnv3Cutoff,
    kSn2ParamNoiseLevel,
    kSn2ParamNoiseSoften,
    kSn2ParamRing13,
    kSn2ParamRing23,
    kSn2ParamFilterQ,
    kSn2ParamEffectsDry,
    kSn2ParamChorusSend,
    kSn2ParamChorusSpeed,
    kSn2ParamChorusDepth,
    kSn2ParamChorusFeedback,
    kSn2ParamChorusType,
    kSn2ParamDelayOn,
    kSn2ParamReverbOn,
    kSn2ParamDelaySend,
    kSn2ParamDelayTime,
    kSn2ParamDelayFeedback,
    kSn2ParamDelayDamp,
    kSn2ParamDelayWidth,
    kSn2ParamDelayRatio,
    kSn2ParamDelaySync,
    kSn2ParamGlideTime,
    kSn2ParamGlideStyle,
    kSn2ParamGlideCurve,
    kSn2ParamGlideType,
    kSn2ParamReverbSend,
    kSn2ParamReverbDecay,
    kSn2ParamReverbDamp,
    kSn2ParamReverbType,
    kSn2ParamEffectsOrder,
    kSn2ParamOscTrigger,
    kSn2ParamDistLevel,
    kSn2ParamDistComp,
    kSn2ParamDistOutput,
    kSn2ParamEqBass,
    kSn2ParamEqTreble,
    kSn2ParamPitchBend,
    kSn2ParamModWheel,
    kSn2ParamOsc1BendRange,
    kSn2ParamOsc2BendRange,
    kSn2ParamOsc3BendRange,
    kSn2ParamOsc1WheelPitch,
    kSn2ParamOsc2WheelPitch,
    kSn2ParamOsc3WheelPitch,
    kSn2ParamOsc1WheelLevel,
    kSn2ParamOsc2WheelLevel,
    kSn2ParamOsc3WheelLevel,
    kSn2ParamWheelCutoff,
    kSn2ParamWheelResonance,
    kSn2ParamPolyMode,
    kSn2ParamEnvTrigger,
    kSn2ParamMaster,
    kSn2ParamEffectsBypass,
    kSn2ParamSustainPedal,
    kSn2ParamLfo1Shape,
    kSn2ParamLfo1Speed,
    kSn2ParamLfo1Range,
    kSn2ParamLfo1Delay,
    kSn2ParamLfo1Offset,
    kSn2ParamLfo1Trigger,
    kSn2ParamLfo1Cutoff,
    kSn2ParamOsc1Lfo1Pitch,
    kSn2ParamOsc1Lfo1Width,
    kSn2ParamOsc2Lfo1Pitch,
    kSn2ParamOsc2Lfo1Width,
    kSn2ParamOsc3Lfo1Pitch,
    kSn2ParamOsc3Lfo1Width,
    kSn2ParamLfo2Shape,
    kSn2ParamLfo2Speed,
    kSn2ParamLfo2Range,
    kSn2ParamLfo2Delay,
    kSn2ParamLfo2Offset,
    kSn2ParamLfo2Trigger,
    kSn2ParamLfo2Cutoff,
    kSn2ParamOsc1Lfo2Pitch,
    kSn2ParamOsc1Lfo2Width,
    kSn2ParamOsc2Lfo2Pitch,
    kSn2ParamOsc2Lfo2Width,
    kSn2ParamOsc3Lfo2Pitch,
    kSn2ParamOsc3Lfo2Width,
    kSn2ParamLfo1Fade,
    kSn2ParamLfo2Fade,
    kSn2ParamHwLink,
    kSn2ParamHwChannel,
    kSn2ParamHwDevice,
    kSn2ParamPan,
    kSn2ParamPanSpeed,
    kSn2ParamPanDepth,
    kSn2ParamPanEffects,
    kSn2ParamAntiAlias,      // sn2Voices notes §17
    kSn2ParamSameNote,       // sn2Voices notes §21: Stack or Piano
    kSn2ParamFm13,           // sn2Voices notes §18: Osc 1 frequency-modulates Osc 3, at the 1x3 level
    kSn2ParamFm23,           // Osc 2 does
    kSn2ParamFmNoise,        // the noise does, at the noise level
    kSn2ParamAmpSustainRate, // sn2Envelope notes §3
    kSn2ParamEnv2SustainTime,
    kSn2ParamEnv2SustainRate,
    kSn2ParamEnv3SustainTime,
    kSn2ParamEnv3SustainRate,
    kSn2ParamOneShot,          // sn2Envelope notes §3
    kSn2ParamOscsBypass,       // sn2Voices notes §20
    kSn2ParamRing13WheelLevel, // sn2Voices notes §19: the mixer levels' own routes
    kSn2ParamRing23WheelLevel,
    kSn2ParamNoiseWheelLevel,
    kSn2ParamOsc1Env2Level,
    kSn2ParamOsc2Env2Level,
    kSn2ParamOsc3Env2Level,
    kSn2ParamRing13Env2Level,
    kSn2ParamRing23Env2Level,
    kSn2ParamNoiseEnv2Level,
    kSn2ParamOsc1Env3Level,
    kSn2ParamOsc2Env3Level,
    kSn2ParamOsc3Env3Level,
    kSn2ParamRing13Env3Level,
    kSn2ParamRing23Env3Level,
    kSn2ParamNoiseEnv3Level,
    kSn2ParamOsc1Lfo1Level,
    kSn2ParamOsc2Lfo1Level,
    kSn2ParamOsc3Lfo1Level,
    kSn2ParamRing13Lfo1Level,
    kSn2ParamRing23Lfo1Level,
    kSn2ParamNoiseLfo1Level,
    kSn2ParamOsc1Lfo2Level,
    kSn2ParamOsc2Lfo2Level,
    kSn2ParamOsc3Lfo2Level,
    kSn2ParamRing13Lfo2Level,
    kSn2ParamRing23Lfo2Level,
    kSn2ParamNoiseLfo2Level,
    kSn2ParamArithmetic,     // Plugin notes §20a: Maths - FLOAT; kept so that saved projects read as before
    kSn2ParamFilterWidth,    // sn2Filter notes §7: Special Filter Width - the two sections apart
    kSn2ParamOsc1SyncEnv2,   // sn2Osc notes §5: what moves each oscillator's Sync, from the program
    kSn2ParamOsc2SyncEnv2,
    kSn2ParamOsc3SyncEnv2,
    kSn2ParamOsc1SyncLfo1,
    kSn2ParamOsc2SyncLfo1,
    kSn2ParamOsc3SyncLfo1,
    kSn2ParamOsc1SyncLfo2,
    kSn2ParamOsc2SyncLfo2,
    kSn2ParamOsc3SyncLfo2,
    kSn2ParamOsc1PitchEnv2,   // sn2Voices notes §22: envelope to pitch, from the program
    kSn2ParamOsc2PitchEnv2,
    kSn2ParamOsc3PitchEnv2,
    kSn2ParamOsc1PitchEnv3,
    kSn2ParamOsc2PitchEnv3,
    kSn2ParamOsc3PitchEnv3,
    kSn2ParamOsc1SyncSkew,   // sn2Osc notes §6, §7: new parameters go at the end, so that no id moves
    kSn2ParamOsc2SyncSkew,
    kSn2ParamOsc3SyncSkew,
    kSn2ParamOsc1SyncFormant,
    kSn2ParamOsc2SyncFormant,
    kSn2ParamOsc3SyncFormant,
    kSn2ParamOsc1SyncEnv3,
    kSn2ParamOsc2SyncEnv3,
    kSn2ParamOsc3SyncEnv3,
    kSn2ParamOsc1SyncWheel,
    kSn2ParamOsc2SyncWheel,
    kSn2ParamOsc3SyncWheel,
    kSn2ParamOsc1SoftenEnv2,
    kSn2ParamOsc1HardEnv3,
    kSn2ParamOsc1HardLfo1,
    kSn2ParamOsc1HardLfo2,
    kSn2ParamOsc1HardWheel,
    kSn2ParamOsc2SoftenEnv2,
    kSn2ParamOsc2HardEnv3,
    kSn2ParamOsc2HardLfo1,
    kSn2ParamOsc2HardLfo2,
    kSn2ParamOsc2HardWheel,
    kSn2ParamOsc3SoftenEnv2,
    kSn2ParamOsc3HardEnv3,
    kSn2ParamOsc3HardLfo1,
    kSn2ParamOsc3HardLfo2,
    kSn2ParamOsc3HardWheel,
    kSn2ParamResEnv2,
    kSn2ParamResEnv3,
    kSn2ParamResLfo1,
    kSn2ParamResLfo2,
    kSn2ParamEnv2Delay,
    kSn2ParamEnv3Delay,
    kSn2ParamLfo1Sync,
    kSn2ParamLfo2Sync,
    kSn2ParamOsc1WidthWheel,
    kSn2ParamOsc1WidthEnv2,
    kSn2ParamOsc1WidthEnv3,
    kSn2ParamOsc2WidthWheel,
    kSn2ParamOsc2WidthEnv2,
    kSn2ParamOsc2WidthEnv3,
    kSn2ParamOsc3WidthWheel,
    kSn2ParamOsc3WidthEnv2,
    kSn2ParamOsc3WidthEnv3,
    kSn2ParamAmpKeyTime,
    kSn2ParamEnv2KeyTime,
    kSn2ParamEnv3KeyTime,
    kSn2ParamAmpRepeats,
    kSn2ParamEnv2Repeats,
    kSn2ParamEnv3Repeats,
    kSn2ParamLfo1Soften,
    kSn2ParamLfo2Soften,
    kSn2ParamOsc1KeySync,
    kSn2ParamOsc2KeySync,
    kSn2ParamOsc3KeySync,
    kSn2ParamUnison,          // sn2Voices notes §24: 0 off, else voices to a key
    kSn2ParamUnisonDetune,
    kSn2ParamNoiseHardEnv2,
    kSn2ParamNoiseHardEnv3,
    kSn2ParamNoiseHardLfo1,
    kSn2ParamNoiseHardLfo2,
    kSn2ParamNoiseHardWheel,
    kSn2ParamHeadroom, // GLOBAL: the output 6 dB down or at the instrument's level, after the rest so no saved id moves
    kSn2ParamTails,    // sn2Plugin notes §18: GLOBAL, the old sound plays out across a change of sound
    kSn2ParamArpOn,    // sn2Arp notes §1: the arpeggiator, after the rest so no saved id moves
    kSn2ParamArpBank,
    kSn2ParamArpPattern,
    kSn2ParamArpSync,
    kSn2ParamArpGate,
    kSn2ParamArpOctaves,
    kSn2ParamArpFill,
    kSn2ParamArpVelocity,
    kSn2ParamArpKeysync,
    kSn2ParamArpQuantise,
    kSn2ParamArpLatch,
    kSn2ParamArpLatchType,
    kSn2ParamReceiveCc,  // GLOBAL: the instrument's own controllers move the plug-in (sn2Plugin notes §24); appended
    kSn2ParamCcIn,       //   controller 0's value as it arrives; one per controller, to 119
    kSn2ParamCcInLast = kSn2ParamCcIn + 119,
    kSn2ParamMasterTune, // GLOBAL: A4 in hertz (sn2Voices notes §27)
    kSn2ParamDistWheel,  // the rest of the effects' own (sn2Effects notes); appended
    kSn2ParamCombFrequency,
    kSn2ParamCombBoost,
    kSn2ParamCombSpread,
    kSn2ParamCombSpeed,
    kSn2ParamCombDepth,
    kSn2ParamCombFrequencyWheel,
    kSn2ParamCombBoostWheel,
    kSn2ParamChorusWheel,
    kSn2ParamChorusWheelMode,
    kSn2ParamChorusSpeed2,
    kSn2ParamChorusInertia,
    kSn2ParamChorusDelay,
    kSn2ParamChorusWave,
    kSn2ParamChorusWidth,
    kSn2ParamChorusSync,
    kSn2ParamDelayWheel,
    kSn2ParamReverbWheel,
    kSn2ParamReverbEarly,
    kSn2ParamPanType,
    kSn2ParamPanSync,
    kSn2ParamEffectsMorph,
    kSn2ParamPressure,
    kSn2ParamOsc1Lfo1Wheel,
    kSn2ParamOsc2Lfo1Wheel,
    kSn2ParamOsc3Lfo1Wheel,
    kSn2ParamOsc1Lfo1Pressure,
    kSn2ParamOsc2Lfo1Pressure,
    kSn2ParamOsc3Lfo1Pressure,
    kSn2ParamLfo1SpeedEnv3,
    kSn2ParamLfo1SpeedWheel,
    kSn2ParamLfo1SpeedPressure,
    kSn2ParamLfo2SpeedEnv3,
    kSn2ParamLfo2SpeedWheel,
    kSn2ParamLfo2SpeedPressure,
    kSn2ParamAmpWheel,
    kSn2ParamAmpPressure,
    kSn2ParamPressureCutoff,
    kSn2ParamPressureResonance,
    kSn2ParamLfo2CutoffWheel,
    kSn2ParamLfo2CutoffPressure,
    kSn2ParamLfo2ResWheel,
    kSn2ParamLfo2ResPressure,
    kSn2ParamLfo1DelayTrigger,
    kSn2ParamLfo2DelayTrigger,
    kSn2ParamOscStartPhase,
    kSn2ParamSameVoice,
    kSn2ParamConstantGate, // sn2Plugin notes §27
    kSn2ParamArpConstant,  // sn2Arp notes §7
    kSn2ParamArpMute,
    kSn2ParamArpTranspose, // sn2Arp notes §8
    kSn2ParamArpZone,
    kSn2ParamArpZoneLow,
    kSn2ParamArpZoneHigh,
    kSn2ParamArpZoneTune,
    kSn2ParamOscReset,     // GLOBAL: a new note starts the oscillators at one phase (sn2Voices notes §29)
    kSn2ParamOsc1Track,    // sn2Voices notes §30
    kSn2ParamOsc2Track,
    kSn2ParamOsc3Track,
    kSn2ParamHwEngine, // GLOBAL: Off leaves the sound to the linked instrument; appended
    kSn2ParamHwNotes,  // GLOBAL: the host's notes to the linked instrument too; appended
    kSn2ParamCount
};

extern const tSynthLibParam gSn2Params[kSn2ParamCount];
extern const tSn2Page       gSn2Pages[];
extern const uint32_t       gSn2PageCount;

// The effects as the engine takes them, from normalised parameters
tSn2EffectsSound sn2_effects_sound(const double * values, double tempo);

// Bend, the wheel and their routes, from normalised parameters
void sn2_controls_sound(const double * values, double tempo, tSn2Sound * sound);

// A value in its unit, from every parameter's normalised value; false where its number says it best
bool sn2_param_units(uint32_t id, const double * values, char * out, size_t len);

// Draw notes §17: an envelope stage's time in seconds and its level, from its dial
double sn2_env_view_seconds(uint32_t paramId, double normalized, void * user);
double sn2_env_view_level(uint32_t paramId, double normalized, void * user);

#endif // __TI_PARAMS_H__
