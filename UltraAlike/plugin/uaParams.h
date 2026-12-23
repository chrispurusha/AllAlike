// Notes: Docs/code-notes/uaParams.md - "// notes §k" refers there.
#ifndef __UA_PARAMS_H__
#define __UA_PARAMS_H__

#include "synthlibPlugin.h"
#include "uaDraw.h"
#include "samplerEnvelope.h"

// notes §9: four layers, each with every parameter below; layer n's ids are n x UA_LAYER_STRIDE + the id here, so
// layer 1's are the ids a one-layer project saved
#define UA_LAYERS          (1)   // uaPlugin notes §13: one preset or sample an instance
#define UA_LAYER_STRIDE    (256)

// APPENDED TO, NEVER INSERTED INTO: the ids are what host projects save
enum {
    kUaParamVolume = 0,
    kUaParamPan,
    kUaParamTune,
    kUaParamFine,
    kUaParamVelocity,
    kUaParamKeyTrack,
    kUaParamRootKey,
    kUaParamMode,
    kUaParamVoices,
    kUaParamEnvMode,
    kUaParamAttack,
    kUaParamHold,
    kUaParamDecay,
    kUaParamSustain,
    kUaParamRelease,
    kUaParamAttackCurve,
    kUaParamDecayCurve,
    kUaParamReleaseCurve,
    kUaParamStart,
    kUaParamSnap,
    kUaParamReverse,
    kUaParamStretch,
    kUaParamSync,
    kUaParamBaseTempo,
    kUaParamProtect,
    kUaParamEnd,
    kUaParamDelay,
    kUaParamProtectSnap,
    kUaParamLowKey,
    kUaParamHighKey,
    kUaParamMute,
    kUaParamFilter,
    kUaParamLowCut,
    kUaParamHighCut,
    kUaParamSlope,
    kUaParamSaturate,
    kUaParamSatMode,
    kUaParamSatGain,
    kUaParamSatOutput,
    kUaParamSatWarmth,
    kUaParamSatHf,
    kUaParamAntiAlias,
    kUaParamPolarity,
    kUaParamTranspose,       // notes §14: the E5000's controls from here
    kUaParamSolo,
    kUaParamEnvDepth,
    kUaParamAtk1Rate,
    kUaParamAtk2Rate,
    kUaParamDcy1Rate,
    kUaParamDcy2Rate,
    kUaParamRls1Rate,
    kUaParamRls2Rate,
    kUaParamAtk1Level,
    kUaParamAtk2Level,
    kUaParamDcy1Level,
    kUaParamDcy2Level,
    kUaParamRls1Level,
    kUaParamRls2Level,
    kUaParamSustainPedal,    // notes §15: CC 64, not on the panel, not saved
    kUaParamPitchBend,       // notes §16: the wheel, not on the panel, not saved
    kUaParamModWheel,        // notes §16: CC 1
    kUaParamBendRange,
    kUaParamVoiceLimit,      // uaBankVoice notes §11: voices at most, the steal rule and Same Note
    kUaParamSteal,
    kUaParamSameNote,
    kUaParamHeadroom,     // notes §18: GLOBAL, the output 0 to 30 dB under the instrument's level; appended
    kUaParamPressure,     // notes §16: channel pressure, not on the panel, not saved; appended
    kUaParamPanBug,       // notes §17: EOS 4.70's half-range pan; appended
    // notes §18: a bank voice's modulation, in blocks the code steps through - keep each block's order
    kUaParamFilterType,
    kUaParamFilterFreq,
    kUaParamFilterQ,
    kUaParamFEnvRateAtk1,
    kUaParamFEnvRateAtk2,
    kUaParamFEnvRateDcy1,
    kUaParamFEnvRateDcy2,
    kUaParamFEnvRateRls1,
    kUaParamFEnvRateRls2,
    kUaParamFEnvLevelAtk1,
    kUaParamFEnvLevelAtk2,
    kUaParamFEnvLevelDcy1,
    kUaParamFEnvLevelDcy2,
    kUaParamFEnvLevelRls1,
    kUaParamFEnvLevelRls2,
    kUaParamAEnvRateAtk1,
    kUaParamAEnvRateAtk2,
    kUaParamAEnvRateDcy1,
    kUaParamAEnvRateDcy2,
    kUaParamAEnvRateRls1,
    kUaParamAEnvRateRls2,
    kUaParamAEnvLevelAtk1,
    kUaParamAEnvLevelAtk2,
    kUaParamAEnvLevelDcy1,
    kUaParamAEnvLevelDcy2,
    kUaParamAEnvLevelRls1,
    kUaParamAEnvLevelRls2,
    kUaParamLfo1Rate,
    kUaParamLfo1Shape,
    kUaParamLfo1Delay,
    kUaParamLfo1Variation,
    kUaParamLfo1Sync,
    kUaParamLfo2Rate,
    kUaParamLfo2Shape,
    kUaParamLfo2Delay,
    kUaParamLfo2Variation,
    kUaParamLfo2Sync,
    kUaParamLag0,
    kUaParamLag1,
    kUaParamCord00Source,
    kUaParamCord00Dest,
    kUaParamCord00Amount,
    kUaParamCord01Source,
    kUaParamCord01Dest,
    kUaParamCord01Amount,
    kUaParamCord02Source,
    kUaParamCord02Dest,
    kUaParamCord02Amount,
    kUaParamCord03Source,
    kUaParamCord03Dest,
    kUaParamCord03Amount,
    kUaParamCord04Source,
    kUaParamCord04Dest,
    kUaParamCord04Amount,
    kUaParamCord05Source,
    kUaParamCord05Dest,
    kUaParamCord05Amount,
    kUaParamCord06Source,
    kUaParamCord06Dest,
    kUaParamCord06Amount,
    kUaParamCord07Source,
    kUaParamCord07Dest,
    kUaParamCord07Amount,
    kUaParamCord08Source,
    kUaParamCord08Dest,
    kUaParamCord08Amount,
    kUaParamCord09Source,
    kUaParamCord09Dest,
    kUaParamCord09Amount,
    kUaParamCord10Source,
    kUaParamCord10Dest,
    kUaParamCord10Amount,
    kUaParamCord11Source,
    kUaParamCord11Dest,
    kUaParamCord11Amount,
    kUaParamCord12Source,
    kUaParamCord12Dest,
    kUaParamCord12Amount,
    kUaParamCord13Source,
    kUaParamCord13Dest,
    kUaParamCord13Amount,
    kUaParamCord14Source,
    kUaParamCord14Dest,
    kUaParamCord14Amount,
    kUaParamCord15Source,
    kUaParamCord15Dest,
    kUaParamCord15Amount,
    kUaParamCord16Source,
    kUaParamCord16Dest,
    kUaParamCord16Amount,
    kUaParamCord17Source,
    kUaParamCord17Dest,
    kUaParamCord17Amount,
    kUaParamOldDialsSet,  // notes §20: hidden, unused: the modulation lists were shorter then
    kUaParamMasterTune,   // uaPlugin notes §27: GLOBAL, A4 in hertz
    kUaParamMorph1,       // notes §21: the morphing filters' own settings, in the bank's order
    kUaParamMorph2,
    kUaParamMorph3,
    kUaParamMorph4,
    kUaParamMorph5,
    kUaParamMorph6,
    kUaParamChorus,       // notes §22: the voice's
    kUaParamChorusWidth,
    kUaParamChorusDelay,
    kUaParamStartOffset,
    kUaParamGlide,
    kUaParamFxAType,      // notes §23: in the bank's order
    kUaParamFxADecay,
    kUaParamFxADamp,
    kUaParamFxBIntoA,
    kUaParamFxASend,
    kUaParamFxBType,
    kUaParamFxBFeedback,
    kUaParamFxBRate,
    kUaParamFxBDelay,
    kUaParamFxBSend,
    kUaParamModDialsSet,  // notes §18: hidden, 1 once a preset's values are on the modulation dials
    kUaParamCount
};

extern const tSynthLibParam gUaParams[kUaParamCount];
extern const tUaPage        gUaPages[];
#define UA_ENV_VIEW_SECONDS    (20.0)   // notes §18: the envelope drawings' time scale
double ua_env_view_seconds(uint32_t id, double normalized);  // notes §18: a rate dial's stage, drawn as about this long
extern const uint32_t       gUaPageCount;

// The text a host and the panel show for a parameter's value
void ua_param_text(uint32_t id, double normalized, char * out, size_t len);
// notes §21: the text of a dial whose unit another parameter decides; false for the rest
bool ua_param_text_with(uint32_t id, const double values[kUaParamCount], char * out, size_t len);
bool ua_section_shown(const tSynthLibSection * section, const double values[kUaParamCount]); // notes §21
double ua_volume_gain(double normalized);                                                    // notes §1: -96 to +10 dB
double ua_fine_semitones(double normalized);                                                 // notes §14: E-mu's 1/64 semitone steps
double ua_start_time(double normalized);                                                     // notes §5: seconds into the sample
double ua_stretch_multiple(double normalized);                                               // notes §6: x0.25 to x4
double ua_base_tempo(double normalized);                                                     // BPM
double ua_protect_time(double normalized);                                                   // seconds of the original; Start's law
double ua_end_fraction(double normalized);                                                   // notes §7: of the length as played, 0..1
double ua_delay_time(double normalized);
double ua_cut_hz(double normalized);                                                         // notes §11: 20 Hz to 20 kHz
double ua_hf_hz(double normalized);                                                          // 1 to 20 kHz
double ua_param_db(uint32_t id, double normalized);                                          // Gain, Output, Warmth                               // notes §8: seconds a note waits; Start's law
void ua_time_text(double seconds, char * out, size_t len);
bool ua_hold_is_infinite(double normalized);                                                 // the Hold dial's top position
bool ua_is_gate(const double values[kUaParamCount]);                                         // Mode is Gate: a note off releases
bool ua_param_active(uint32_t id, const double values[kUaParamCount]);                       // notes §4: false is drawn greyed
tSamplerEnvShape ua_env_shape(const double values[kUaParamCount]);                           // normalized values in

#endif // __UA_PARAMS_H__
