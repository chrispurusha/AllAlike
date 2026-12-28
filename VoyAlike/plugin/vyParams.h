/*
 * VoyAlike - every parameter of the instrument, and the panel pages that show them.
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
// Notes: Docs/code-notes/vyParams.md - "// notes §k" refers there.

#ifndef __P2_PARAMS_H__
#define __P2_PARAMS_H__

#include "synthlibPlugin.h"
#include "vyDraw.h"

// notes §1: appended to, never inserted into - ids are what projects save
enum {
    kVyParamOsc1Shape = 0,
    kVyParamOsc1Width,
    kVyParamOsc1Level,
    kVyParamOsc2Shape,
    kVyParamOsc2Width,
    kVyParamOsc2Semitone,
    kVyParamOsc2Level,
    kVyParamVolume,
    kVyParamCutoff,
    kVyParamResonance,
    kVyParamFilterType,
    kVyParamOsc1Semitone,
    kVyParamOsc1Detune,
    kVyParamOsc1Keytrack,
    kVyParamOsc2Detune,
    kVyParamOsc2Keytrack,
    kVyParamOsc3Shape,
    kVyParamOsc3Routing,
    kVyParamOsc3Semitone,
    kVyParamOsc3Detune,
    kVyParamOsc3Sync,
    kVyParamOsc3Level,
    kVyParamNoiseLevel,
    kVyParamGlideRate,
    kVyParamGlideMode,
    kVyParamUnisonDetune,
    kVyParamFilterEnvAmount,
    kVyParamFilterKeytrack,
    kVyParamFilterVelocity,
    kVyParamDrive,
    kVyParamDriveCurve,
    kVyParamPan,
    kVyParamAmpVelocity,
    kVyParamEnvFAttack,
    kVyParamEnvFDecay,
    kVyParamEnvFSustain,
    kVyParamEnvFRelease,
    kVyParamEnvFLoop,
    kVyParamEnvFTrigger,
    kVyParamEnvAAttack,
    kVyParamEnvADecay,
    kVyParamEnvASustain,
    kVyParamEnvARelease,
    kVyParamEnvALoop,
    kVyParamEnvATrigger,
    kVyParamLfo1Speed,
    kVyParamLfo1Shape,
    kVyParamLfo1Phase,
    kVyParamLfo2Speed,
    kVyParamLfo2Delay,
    kVyParamLfo2Phase,
    kVyParamMod1Source,
    kVyParamMod1Amount,
    kVyParamMod1Target,
    kVyParamMod2Source,
    kVyParamMod2Amount,
    kVyParamMod2Target,
    kVyParamMod3Source,
    kVyParamMod3Amount,
    kVyParamMod3Target,
    kVyParamMod4Source,
    kVyParamMod4Amount,
    kVyParamMod4Target,
    kVyParamMod5Source,
    kVyParamMod5Amount,
    kVyParamMod5Target,
    kVyParamMod6Source,
    kVyParamMod6Amount,
    kVyParamMod6Target,
    kVyParamMod7Source,
    kVyParamMod7Amount,
    kVyParamMod7Target,
    kVyParamMod8Source,
    kVyParamMod8Amount,
    kVyParamMod8Target,
    kVyParamArpActive,
    kVyParamArpRange,
    kVyParamArpTempo,
    kVyParamArpClock,
    kVyParamArpPattern,
    kVyParamArpMode,
    kVyParamArpStep,
    kVyParamArpSwing,
    kVyParamArpDelay,
    kVyParamArpLength,
    kVyParamBendUp,
    kVyParamBendDown,
    kVyParamOsc1Fade,
    kVyParamOsc2Fade,
    kVyParamOversample,
    kVyParamAnomalies,
    kVyParamMaster,
    kVyParamProgram,
    kVyParamBank,
    kVyParamPitchBend,
    kVyParamModWheel,
    kVyParamPressure,
    kVyParamBreath,
    kVyParamSustain,
    kVyParamArpStep1,
    kVyParamArpStep2,
    kVyParamArpStep3,
    kVyParamArpStep4,
    kVyParamArpStep5,
    kVyParamArpStep6,
    kVyParamArpStep7,
    kVyParamArpStep8,
    kVyParamArpStep9,
    kVyParamArpStep10,
    kVyParamArpStep11,
    kVyParamArpStep12,
    kVyParamArpStep13,
    kVyParamArpStep14,
    kVyParamArpStep15,
    kVyParamArpStep16,
    kVyParamArpAccent,
    kVyParamHiss,
    kVyParamHwLink,
    kVyParamHwChannel,
    kVyParamMasterTune,
    kVyParamTranspose,
    kVyParamVoices,
    kVyParamSameNote,   // vyPlugin notes §57: Stack or Piano, with Voices above 1
    kVyParamControlX,   // the instrument's global CONTROL X: which CC is the CONTROL-X mod source
    kVyParamControlXIn, //   that controller's value, as it arrives
    kVyParamThump,      // the VCA's control leaking into the output (vyPlugin notes §43); appended, so nothing renumbers
    kVyParamHeadroom,   // GLOBAL: the output 6 dB down or at the instrument's level (vyPlugin notes §19); appended
    kVyParamAftertouch, // GLOBAL: Off ignores pressure (vyPlugin notes §71); appended
    kVyParamSpacing,    // the Voyager's filter Spacing (vyFilter notes §9); appended
    // vyPlugin notes §79: the Voyager's own controls, from its preset dump's fields; appended
    kVyParamMwSource,
    kVyParamMwDest,
    kVyParamMwShaping,
    kVyParamMwAmount,
    kVyParamPedSource,
    kVyParamPedDest,
    kVyParamPedShaping,
    kVyParamPedAmount,
    kVyParamPgmMwSource,
    kVyParamPgmMwDest,
    kVyParamPgmPedSource,
    kVyParamPgmPedDest,
    kVyParamPedal,      // the pedal input, CC 4; full with no pedal, as on the instrument
    kVyParamGlideOn,
    kVyParamVoyGlideMode,
    kVyParamKbMode,
    kVyParamReleaseOn,
    kVyParamLfoSync,
    // vyPlugin notes §81: the four Pot Maps; appended
    kVyParamPot1Source,
    kVyParamPot1Dest,
    kVyParamPot1Invert,
    kVyParamPot1Amount,
    kVyParamPot2Source,
    kVyParamPot2Dest,
    kVyParamPot2Invert,
    kVyParamPot2Amount,
    kVyParamPot3Source,
    kVyParamPot3Dest,
    kVyParamPot3Invert,
    kVyParamPot3Amount,
    kVyParamPot4Source,
    kVyParamPot4Dest,
    kVyParamPot4Invert,
    kVyParamPot4Amount,
    kVyParamReceiveCc,    // GLOBAL: the Voyager's panel controllers move the plug-in (vyPlugin notes §83); appended
    kVyParamCcIn,         //   controller 0's value as it arrives; one per controller, to 119
    kVyParamCcInLast = kVyParamCcIn + 119,
    kVyParamFilterAPoles, // vyPlugin notes §84: the pole switches, 0-3 = 1-4 poles; appended
    kVyParamFilterBPoles,
    kVyParamOsc3Wave,     // vyPlugin notes §85: osc 3's own continuous Wave; appended
    kVyParamOsc3Keytrack, // vyPlugin notes §87: osc 3's KB Track and Freq Range switches; appended
    kVyParamOsc3Range,
    kVyParamTouchX,       // vyPlugin notes §88: the Touch Surface - where each axis is, then each axis's settings; appended
    kVyParamTouchY,
    kVyParamTouchA,
    kVyParamTsxDest,
    kVyParamTsxCtrl,
    kVyParamTsxDir,
    kVyParamTsxAmount,
    kVyParamTsyDest,
    kVyParamTsyCtrl,
    kVyParamTsyDir,
    kVyParamTsyAmount,
    kVyParamTsaDest,
    kVyParamTsaCtrl,
    kVyParamTsaDir,
    kVyParamTsaAmount,
    kVyParamOutput,       // vyPlugin notes §93: STEREO, LEFT or RIGHT; appended
    kVyParamExtLevel,     // vyPlugin notes §95: the Voyager's EXTERNAL mixer channel, 0 when off; appended
    kVyParamOscSync,      // vyPlugin notes §101: 1-2 SYNC, osc 1 restarts osc 2; appended
    kVyParamOscFm,        // vyPlugin notes §101: 3-1 FM, osc 3 modulates osc 1's pitch; appended
    kVyParamTouchGate,    // vyPlugin notes §107: the pad is touched; appended
    kVyParamTsGateSwitch, // the switch a touch turns over, 0 none
    kVyParamTsGateCtrl,   // the controller the Voyager sends the gate on, 0 none
    kVyParamTsGatePolarity,
    kVyParamTsGateLfo,
    kVyParamTsMemory,        // a destination keeps its touched value on release
    kVyParamTsMemModBus,     // T.S. X and Y keep theirs
    kVyParamTsGateLevel,     // the turned-over mixer channel's own level, whatever its switch
    kVyParamOsc2Octave,      // vyPlugin notes §108: osc 2's and osc 3's octave switches, so the Frequency knob's place is known; appended
    kVyParamOsc3Octave,
    kVyParamPgmShape1Source, // vyPlugin notes §116: the two programmable shapers; a value follows its source; appended
    kVyParamPgmShape1Value,
    kVyParamPgmShape2Source,
    kVyParamPgmShape2Value,
    kVyParamOscReset,      // GLOBAL: a new note starts the oscillators at one phase (vyPlugin notes §126); appended
    kVyParamHwEngine,      // GLOBAL: Off leaves the sound to the linked instrument; appended
    kVyParamHwNotes,       // GLOBAL: the host's notes to the linked instrument too; appended
    kVyParamAnomalyAmount, // GLOBAL: how much of the instrument's own unsteadiness (vyPlugin notes §131); appended
    kVyParamCount
};

enum {
    eVyOutputStereo = 0,
    eVyOutputLeft,
    eVyOutputRight
};                                                             // vyPlugin notes §93

extern const tSynthLibParam gVyParams[kVyParamCount];
extern const tVyPage        gVyPages[];
extern const uint32_t       gVyPageCount;

// The instrument's 128 sound bytes (a sound dump's data), mapped onto the parameters
#define VY_SOUND_BYTES          (128)
#define VY_SOUND_BYTE_UNUSED    (0xFFFFFFFFu)
#define VY_SOUND_NAME_OFFSET    (113)
#define VY_DUMP_NAME_LENGTH     (14)
#define VY_SOUND_NAME_LENGTH    (25)     // vyVoyager notes §1: the Voyager's two 12-character lines and a space
typedef struct {
    uint32_t paramId;
    int32_t  rawLow;
} tVySoundByte;
extern const tVySoundByte   gVySoundBytes[VY_SOUND_BYTES];

// The entry names of a list parameter, NULL for a dial.
const char * const * vy_param_names(uint32_t id);

// vyPlugin notes §125: a Pulse 2 parameter the Voyager has no counterpart for, held at its default
bool vy_param_retired(uint32_t id);

// Draw notes §19: an envelope stage's time in seconds and its level, from its dial
double vy_env_view_seconds(uint32_t paramId, double normalized, void * user);
double vy_env_view_level(uint32_t paramId, double normalized, void * user);

#endif // __P2_PARAMS_H__
