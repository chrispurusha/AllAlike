/*
 * TiAlike - the instrument's front panel, as the PANEL tab: SynthLib's synthlibFrontPanel, placed and wired.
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
// The PANEL page: the instrument's own front panel, working the plug-in's parameters.
// Notes: Docs/code-notes/tiFrontPanel.md - "// notes §k" refers there.
#include <math.h>
#include <stdio.h>

#include "tiFrontPanel.h"
#include "tiDraw.h"
#include "tiParams.h"

#define COUNT(a)    ((uint32_t)(sizeof(a) / sizeof((a)[0])))
#define NONE           SYNTHLIB_FRONT_NONE
#define BODY           (0x31373E)
#define CHEEK          (0x5E1216)
#define PLATE          (0x0C0D10)
#define STRIP          (0x232A33)
#define WHITE          (0xEDF1F5)
#define BLUE           (0x7FB4E6)
#define BUTTON_W       (22.0)
#define SMALL          (6.0)
#define LED_ROW        (9.5)     // between the LEDs of a list
#define WAVE_SHAPES    (4)       // the LFO shapes with an LED of their own; the rest share WAVE
#define PULSE_FROM     (0.5)     // notes §2: Shape's middle, where Wave Select / PW becomes the pulse width
#define OCTAVE         (12)
#define TRANSPOSE_0    (64)

enum {
    kGroupOsc = 0,
    kGroupFilter,
    kGroupLfo,
    kGroupLfo1Dest,
    kGroupLfo2Dest,
    kGroupSlot,
    kGroupFxUpper,
    kGroupFxLower,
    kGroupShift
};
enum {
    kDelay = 0,
    kReverb,
    kLowEq,
    kMidEq,
    kHighEq
};
enum {
    kDistortion = 0,
    kCharacter,
    kChorus,
    kPhaser,
    kOthers
};

enum {
    kKnobMaster = 0,
    kKnobRate,
    kKnobShape,
    kKnobWave,
    kKnobSemi,
    kKnobDetune,
    kKnobFm,
    kKnobOscBalance,
    kKnobSub,
    kKnobOscVolume,
    kKnobNoise,
    kKnobCutoff,
    kKnobReso,
    kKnobEnvAmount,
    kKnobBalance,
    kKnobCutoff2,
    kKnobFilterAttack,
    kKnobFilterDecay,
    kKnobFilterSustain,
    kKnobFilterRelease,
    kKnobAmpAttack,
    kKnobAmpDecay,
    kKnobAmpSustain,
    kKnobAmpRelease,
    kKnobSend,
    kKnobTime,
    kKnobFeedback,
    kKnobType,
    kKnobIntensity
};

enum {
    kPressArp = 0,
    kPressSlot,
    kPressDestUp,
    kPressDestDown,
    kPressLfoEnv,
    kPressLfoShape,
    kPressLfo1,
    kPressLfo2,
    kPressLfo3,
    kPressOsc3,
    kPressMono,
    kPressFilter1,
    kPressFilter2,
    kPressFxUpper,
    kPressFxLower,
    kPressTransposeDown,
    kPressTransposeUp,
    kPressStore,
    kPressSearch,
    kPressSingle,
    kPressLeft,
    kPressRight,
    kPressLess,
    kPressMore,
    kLitWave,
    kLitAf,
    kLitShape,                                    // + the shape
    kLitTranspose = kLitShape + WAVE_SHAPES       // + octaves up from -2
};

enum {
    kMenuArp = 0,
    kMenuFilter,
    kMenuEdit,
    kMenuConfig,
    kMenuOsc1,
    kMenuOsc2,
    kMenuOsc3,
    kMenuLfo1,
    kMenuLfo2,
    kMenuLfo3,
    kMenuSlot1,
    kMenuSlot2,
    kMenuSlot3,
    kMenuSlot4,
    kMenuSlot5,
    kMenuSlot6,
    kMenuDelay,
    kMenuReverb,
    kMenuLowEq,
    kMenuMidEq,
    kMenuHighEq,
    kMenuDistortion,
    kMenuCharacter,
    kMenuChorus,
    kMenuPhaser,
    kMenuOthers
};

/* *INDENT-OFF* */   // hand-aligned: a row is a line of the panel, or a page of a menu
// notes §4
static const tSynthLibFrontItem kArpItems[] = {
    {kTiParamB15ArpMode, "Mode", NULL}, {kTiParamB2ArpPattern, "Pattern", NULL}, {kTiParamB3ArpOctaves, "Octaves", NULL},
    {kTiParamB17ArpClock, "Resolution", NULL}, {kTiParamB5ArpNoteLength, "Note Length", NULL}, {kTiParamB6ArpSwing, "Swing", NULL},
    {kTiParamB4ArpHold, "Hold", NULL},
};

static const tSynthLibFrontItem kFilterItems[] = {
    {kTiParamRouting, "Routing", NULL}, {kTiParamFilterLink, "Cutoff Link", NULL}, {kTiParamBalance, "Balance", NULL},
    {kTiParamB33FilterKeytrackBase, "Key Base", "KEYBOARD"}, {kTiParamKey1, "Key Follow 1", NULL}, {kTiParamKey2, "Key Follow 2", NULL},
    {kTiParamEnvAmount1, "Env Amount 1", "ENVELOPE"}, {kTiParamEnvAmount2, "Env Amount 2", NULL}, {NONE, NULL, NULL},
    {kTiParamB30Filter1EnvPolarity, "Polarity 1", "ENVELOPE"}, {kTiParamB31Filter2EnvPolarity, "Polarity 2", NULL}, {NONE, NULL, NULL},
    {kTiParamSaturation, "Type", "SATURATION"},
};

static const tSynthLibFrontItem kEditItems[] = {
    {kTiParamB16ClockTempo, "Tempo", NULL}, {kTiParamVolume, "Patch Volume", NULL}, {kTiParamPan, "Panorama", NULL},
    {kTiParamKeyMode, "Key Mode", NULL}, {kTiParamPortamento, "Portamento", NULL}, {kTiParamTranspose, "Transpose", NULL},
    {kTiParamB26BenderRangeUp, "Bend Up", NULL}, {kTiParamB27BenderRangeDown, "Bend Down", NULL}, {kTiParamB25ControlSmoothMode, "Smooth Mode", NULL},
    {kTiParamUnisonVoices, "Voices", "UNISON"}, {kTiParamUnisonDetune, "Detune", NULL}, {kTiParamUnisonSpread, "Pan Spread", NULL},
    {kTiParamUnisonPhase, "LFO Phase", "UNISON"}, {NONE, NULL, NULL}, {NONE, NULL, NULL},
    {kTiParamPunch, "Intensity", "PUNCH"}, {NONE, NULL, NULL}, {NONE, NULL, NULL},
    {kTiParamB47Osc1ShapeVelocity, "Osc 1 Shape", "VELOCITY"}, {kTiParamB48Osc2ShapeVelocity, "Osc 2 Shape", NULL}, {kTiParamB49PulsewidthVelocity, "Pulse Width", NULL},
    {kTiParamB50FmAmountVelocity, "FM Amount", "VELOCITY"}, {kTiParamB54Flt1EnvamtVelocity, "Filter 1 Env", NULL}, {kTiParamB55Flt2EnvamtVelocity, "Filter 2 Env", NULL},
    {kTiParamB56Resonance1Velocity, "Resonance 1", "VELOCITY"}, {kTiParamB57Resonance2Velocity, "Resonance 2", NULL}, {kTiParamB60AmpVelocity, "Volume", NULL},
    {kTiParamB61PanoramaVelocity, "Panorama", "VELOCITY"}, {NONE, NULL, NULL}, {NONE, NULL, NULL},
    {kTiParamEnv3Attack, "Attack", "ENVELOPE 3"}, {kTiParamEnv3Decay, "Decay", NULL}, {kTiParamEnv3Sustain, "Sustain", NULL},
    {kTiParamEnv3SustainTime, "Slope", "ENVELOPE 3"}, {kTiParamEnv3Release, "Release", NULL}, {NONE, NULL, NULL},
    {kTiParamEnv4Attack, "Attack", "ENVELOPE 4"}, {kTiParamEnv4Decay, "Decay", NULL}, {kTiParamEnv4Sustain, "Sustain", NULL},
    {kTiParamEnv4SustainTime, "Slope", "ENVELOPE 4"}, {kTiParamEnv4Release, "Release", NULL},
};

static const tSynthLibFrontItem kConfigItems[] = {
    {kTiParamMasterTune, "Master Tune", NULL}, {kTiParamVoiceLimit, "Voices", NULL}, {kTiParamSameNote, "Same Note", NULL},
    {kTiParamAntiAlias, "Anti-alias", NULL}, {kTiParamArithmetic, "Maths", NULL}, {kTiParamHeadroom, "Headroom", NULL},
    {kTiParamPressureMode, "Pressure", NULL}, {kTiParamAftertouch, "Aftertouch", NULL}, {kTiParamOscReset, "Osc Reset", NULL},
    {kTiParamTails, "Tails", NULL}, {kTiParamDelayOn, "All Delays", NULL}, {kTiParamReverbOn, "All Reverbs", NULL},
    {kTiParamHwLink, "Link", "HARDWARE"}, {kTiParamReceiveCc, "CC In", NULL},
};

static const tSynthLibFrontItem kOsc1Items[] = {
    {kTiParamOsc1Model, "Mode", NULL}, {kTiParamOscShape, "Shape", NULL}, {kTiParamOsc1Wave, "Wave Select", NULL},
    {kTiParamPulseWidth, "Pulse Width", NULL}, {kTiParamOsc1Semi, "Semitone", NULL}, {kTiParamA21Osc1Keyfollow, "Key Follow", NULL},
    {kTiParamC42Osc1WavetableFormantshift, "F-Shift", NULL}, {kTiParamC43Osc1WavetableInternalDetune, "Local Detune", NULL}, {kTiParamC44Osc1WavetableInterpolation, "Interpolation", NULL},
    {kTiParamC37Osc1WavetableSync, "Sync", NULL}, {NONE, NULL, NULL}, {NONE, NULL, NULL},
    {kTiParamB35OscInitPhase, "Phase Init", "COMMON"}, {kTiParamOscVolume, "Osc Volume", NULL}, {kTiParamOscBalance, "Balance", NULL},
    {kTiParamSub, "Volume", "SUB OSC"}, {kTiParamSubShape, "Shape", NULL}, {NONE, NULL, NULL},
    {kTiParamNoise, "Volume", "NOISE"}, {kTiParamNoiseColor, "Color", NULL}, {NONE, NULL, NULL},
    {kTiParamRing, "Volume", "RING MOD"}, {NONE, NULL, NULL}, {NONE, NULL, NULL},
    {kTiParamSaturation, "Type", "SATURATION"},
};

static const tSynthLibFrontItem kOsc2Items[] = {
    {kTiParamOsc2Model, "Mode", NULL}, {kTiParamOsc2Shape, "Shape", NULL}, {kTiParamOsc2Wave, "Wave Select", NULL},
    {kTiParamOsc2Width, "Pulse Width", NULL}, {kTiParamOsc2Semi, "Semitone", NULL}, {kTiParamOsc2Detune, "Detune", NULL},
    {kTiParamA31Osc2Keyfollow, "Key Follow", NULL}, {kTiParamSync, "Sync", NULL}, {NONE, NULL, NULL},
    {kTiParamB34OscFmMode, "FM Mode", NULL}, {kTiParamFm, "FM Amount", NULL}, {NONE, NULL, NULL},
    {kTiParamA29Osc2FiltEnvAmt, "FiltEnv>Pitch", NULL}, {kTiParamA30FmFiltEnvAmt, "FiltEnv>FM", NULL}, {NONE, NULL, NULL},
    {kTiParamC62Osc2WavetableFormantshift, "F-Shift", NULL}, {kTiParamC63Osc2WavetableInternalDetune, "Local Detune", NULL}, {kTiParamC64Osc2WavetableInterpolation, "Interpolation", NULL},
    {kTiParamC57Osc2WavetableSync, "Sync", NULL}, {NONE, NULL, NULL}, {NONE, NULL, NULL},
    {kTiParamB35OscInitPhase, "Phase Init", "COMMON"}, {kTiParamOscVolume, "Osc Volume", NULL}, {kTiParamOscBalance, "Balance", NULL},
    {kTiParamSub, "Volume", "SUB OSC"}, {kTiParamSubShape, "Shape", NULL}, {NONE, NULL, NULL},
    {kTiParamNoise, "Volume", "NOISE"}, {kTiParamNoiseColor, "Color", NULL}, {NONE, NULL, NULL},
    {kTiParamRing, "Volume", "RING MOD"}, {NONE, NULL, NULL}, {NONE, NULL, NULL},
    {kTiParamSaturation, "Type", "SATURATION"},
};

static const tSynthLibFrontItem kOsc3Items[] = {
    {kTiParamOsc3Mode, "Mode/Wave", NULL}, {kTiParamOsc3Volume, "Volume", NULL}, {NONE, NULL, NULL},
    {kTiParamOsc3Semi, "Semitone", NULL}, {kTiParamOsc3Detune, "Detune", NULL}, {NONE, NULL, NULL},
    {kTiParamB35OscInitPhase, "Phase Init", "COMMON"}, {kTiParamOscVolume, "Osc Volume", NULL}, {kTiParamOscBalance, "Balance", NULL},
    {kTiParamSub, "Volume", "SUB OSC"}, {kTiParamSubShape, "Shape", NULL}, {NONE, NULL, NULL},
    {kTiParamNoise, "Volume", "NOISE"}, {kTiParamNoiseColor, "Color", NULL}, {NONE, NULL, NULL},
    {kTiParamRing, "Volume", "RING MOD"}, {NONE, NULL, NULL}, {NONE, NULL, NULL},
    {kTiParamSaturation, "Type", "SATURATION"},
};

static const tSynthLibFrontItem kLfo1Items[] = {
    {kTiParamLfo1Rate, "Rate", NULL}, {kTiParamB18Lfo1Clock, "Clock", NULL}, {kTiParamLfo1Shape, "Shape", NULL},
    {kTiParamA71Lfo1Symmetry, "Contour", NULL}, {kTiParamA70Lfo1Mode, "Mode", NULL}, {kTiParamA69Lfo1EnvMode, "Env Mode", NULL},
    {kTiParamA73Lfo1Keytrigger, "Trig Phase", NULL}, {kTiParamA72Lfo1Keyfollow, "Key Follow", NULL}, {NONE, NULL, NULL},
    {kTiParamLfo1Pitch, "Osc 1", "LFO 1 AMOUNT"}, {kTiParamA75Osc2Lfo1Amount, "Osc 2", NULL}, {kTiParamA76PwLfo1Amount, "Pulse Width", NULL},
    {kTiParamA77ResoLfo1Amount, "Resonance", "LFO 1 AMOUNT"}, {kTiParamA78FiltgainLfo1Amount, "Filter Gain", NULL}, {NONE, NULL, NULL},
    {kTiParamB79Lfo1AssignDest, "Destination", "LFO 1 ASSIGN"}, {kTiParamB80Lfo1AssignAmount, "Amount", NULL},
};

static const tSynthLibFrontItem kLfo2Items[] = {
    {kTiParamLfo2Rate, "Rate", NULL}, {kTiParamB19Lfo2Clock, "Clock", NULL}, {kTiParamLfo2Shape, "Shape", NULL},
    {kTiParamA83Lfo2Symmetry, "Contour", NULL}, {kTiParamA82Lfo2Mode, "Mode", NULL}, {kTiParamA81Lfo2EnvMode, "Env Mode", NULL},
    {kTiParamA85Lfo2Keytrigger, "Trig Phase", NULL}, {kTiParamA84Lfo2Keyfollow, "Key Follow", NULL}, {NONE, NULL, NULL},
    {kTiParamLfo2Cutoff, "Cutoff 1", "LFO 2 AMOUNT"}, {kTiParamA89Cutoff2Lfo2Amount, "Cutoff 2", NULL}, {kTiParamA86ShapeLfo2Amount, "Shape", NULL},
    {kTiParamA87FmLfo2Amount, "FM Amount", "LFO 2 AMOUNT"}, {kTiParamA90PanLfo2Amount, "Panorama", NULL}, {NONE, NULL, NULL},
    {kTiParamB81Lfo2AssignDest, "Destination", "LFO 2 ASSIGN"}, {kTiParamB82Lfo2AssignAmount, "Amount", NULL},
};

static const tSynthLibFrontItem kLfo3Items[] = {
    {kTiParamLfo3Rate, "Rate", NULL}, {kTiParamB21Lfo3Clock, "Clock", NULL}, {kTiParamLfo3Shape, "Shape", NULL},
    {kTiParamB9Lfo3Mode, "Mode", NULL}, {kTiParamB10Lfo3Keyfollow, "Key Follow", NULL}, {kTiParamLfo3Fade, "Fade In", NULL},
    {kTiParamB11Lfo3Destination, "Destination", "LFO 3 ASSIGN"}, {kTiParamLfo3Amount, "Amount", NULL},
};

static const tSynthLibFrontItem kSlot1Items[] = {
    {kTiParamMod1Source, "Source", NULL}, {kTiParamMod1Dest, "Destination", NULL}, {kTiParamMod1Amount, "Amount", NULL},
    {NONE, NULL, NULL}, {kTiParamC90Assign1Destination2, "Destination 2", NULL}, {kTiParamC91Assign1Amount2, "Amount 2", NULL},
    {NONE, NULL, NULL}, {kTiParamC92Assign1Destination3, "Destination 3", NULL}, {kTiParamC93Assign1Amount3, "Amount 3", NULL},
};

static const tSynthLibFrontItem kSlot2Items[] = {
    {kTiParamMod2Source, "Source", NULL}, {kTiParamMod2Dest, "Destination", NULL}, {kTiParamMod2Amount, "Amount", NULL},
    {NONE, NULL, NULL}, {kTiParamB70Assign2Destination2, "Destination 2", NULL}, {kTiParamB71Assign2Amount2, "Amount 2", NULL},
    {NONE, NULL, NULL}, {kTiParamC94Assign2Destination3, "Destination 3", NULL}, {kTiParamC95Assign2Amount3, "Amount 3", NULL},
};

static const tSynthLibFrontItem kSlot3Items[] = {
    {kTiParamMod3Source, "Source", NULL}, {kTiParamMod3Dest, "Destination", NULL}, {kTiParamMod3Amount, "Amount", NULL},
    {NONE, NULL, NULL}, {kTiParamB75Assign3Destination2, "Destination 2", NULL}, {kTiParamB76Assign3Amount2, "Amount 2", NULL},
    {NONE, NULL, NULL}, {kTiParamB77Assign3Destination3, "Destination 3", NULL}, {kTiParamB78Assign3Amount3, "Amount 3", NULL},
};

static const tSynthLibFrontItem kSlot4Items[] = {
    {kTiParamMod4Source, "Source", NULL}, {kTiParamMod4Dest, "Destination", NULL}, {kTiParamMod4Amount, "Amount", NULL},
    {NONE, NULL, NULL}, {kTiParamC96Assign4Destination2, "Destination 2", NULL}, {kTiParamC97Assign4Amount2, "Amount 2", NULL},
    {NONE, NULL, NULL}, {kTiParamC98Assign4Destination3, "Destination 3", NULL}, {kTiParamC99Assign4Amount3, "Amount 3", NULL},
};

static const tSynthLibFrontItem kSlot5Items[] = {
    {kTiParamMod5Source, "Source", NULL}, {kTiParamMod5Dest, "Destination", NULL}, {kTiParamMod5Amount, "Amount", NULL},
    {NONE, NULL, NULL}, {kTiParamC100Assign5Destination2, "Destination 2", NULL}, {kTiParamC101Assign5Amount2, "Amount 2", NULL},
    {NONE, NULL, NULL}, {kTiParamC102Assign5Destination3, "Destination 3", NULL}, {kTiParamC103Assign5Amount3, "Amount 3", NULL},
};

static const tSynthLibFrontItem kSlot6Items[] = {
    {kTiParamMod6Source, "Source", NULL}, {kTiParamMod6Dest, "Destination", NULL}, {kTiParamMod6Amount, "Amount", NULL},
    {NONE, NULL, NULL}, {kTiParamC104Assign6Destination2, "Destination 2", NULL}, {kTiParamC105Assign6Amount2, "Amount 2", NULL},
    {NONE, NULL, NULL}, {kTiParamC106Assign6Destination3, "Destination 3", NULL}, {kTiParamC107Assign6Amount3, "Amount 3", NULL},
};

static const tSynthLibFrontItem kDelayItems[] = {
    {kTiParamA112DelayMode, "Mode", NULL}, {kTiParamC10DelayType, "Type", NULL}, {kTiParamA113DelaySend, "Send", NULL},
    {kTiParamA114DelayTapeDelayTime, "Time", NULL}, {kTiParamB20DelayClock, "Clock", NULL}, {kTiParamA115DelayFeedback, "Feedback", NULL},
    {kTiParamA119DelayColor, "Color", NULL}, {NONE, NULL, NULL}, {NONE, NULL, NULL},
    {kTiParamA116DlyRateRevDecay, "Rate", "DELAY MODULATION"}, {kTiParamA117DlyDepth, "Depth", NULL}, {kTiParamA118DelayLfoShape, "Shape", NULL},
    {kTiParamC12DelayTapeDelayRatio, "Ratio", "TAPE DELAY"}, {kTiParamC13DelayTapeDelayLeftClock, "Clock Left", NULL}, {kTiParamC14DelayTapeDelayRightClock, "Clock Right", NULL},
    {kTiParamC17DelayTapeDelayBandwidth, "Bandwidth", "TAPE DELAY"},
};

static const tSynthLibFrontItem kReverbItems[] = {
    {kTiParamC1ReverbMode, "Mode", NULL}, {kTiParamC3ReverbType, "Type", NULL}, {kTiParamC2ReverbSend, "Send", NULL},
    {kTiParamC4ReverbTime, "Time", NULL}, {kTiParamC5ReverbDamping, "Damping", NULL}, {kTiParamC6ReverbColor, "Color", NULL},
    {kTiParamC7ReverbPredelay, "Predelay", NULL}, {kTiParamC8ReverbClock, "Clock", NULL}, {kTiParamC9ReverbFeedback, "Feedback", NULL},
};

static const tSynthLibFrontItem kLowEqItems[] = {
    {kTiParamB45LoweqFrequency, "Frequency", NULL}, {kTiParamB95LoweqGain, "Gain", NULL},
};

static const tSynthLibFrontItem kMidEqItems[] = {
    {kTiParamB93MideqFrequency, "Frequency", NULL}, {kTiParamB92MideqGain, "Gain", NULL}, {kTiParamB94MideqQFactor, "Q-Factor", NULL},
};

static const tSynthLibFrontItem kHighEqItems[] = {
    {kTiParamB46HigheqFrequency, "Frequency", NULL}, {kTiParamB96HigheqGain, "Gain", NULL},
};

static const tSynthLibFrontItem kDistortionItems[] = {
    {kTiParamB100DistortionCurve, "Type", NULL}, {kTiParamB101DistortionIntensity, "Intensity", NULL}, {kTiParamC72PatchDistortionMix, "Mix", NULL},
    {kTiParamC70PatchDistortionTrebleBooster, "Treble", NULL}, {kTiParamC71PatchDistortionHighCut, "High Cut", NULL}, {kTiParamC73PatchDistortionQuality, "Quality", NULL},
    {kTiParamC74PatchDistortionTone127, "Tone", NULL},
};

static const tSynthLibFrontItem kCharacterItems[] = {
    {kTiParamC26CharacterType, "Type", NULL}, {kTiParamB97BassIntensity, "Intensity", NULL}, {kTiParamB98BassTune, "Tune", NULL},
};

static const tSynthLibFrontItem kChorusItems[] = {
    {kTiParamA103ChorusType, "Type", NULL}, {kTiParamA105ChorusMix, "Mix", NULL}, {kTiParamA104ChorusMix2, "Mix 2", NULL},
    {kTiParamA106ChorusRate, "Rate", NULL}, {kTiParamA108ChorusAmount, "Depth", NULL}, {kTiParamA107ChorusDistance, "Distance", NULL},
    {kTiParamA109ChorusFeedback, "Feedback", NULL}, {kTiParamA110ChorusLfoShape, "LFO Shape", NULL}, {kTiParamA111ChorusXOver, "X Over", NULL},
};

static const tSynthLibFrontItem kPhaserItems[] = {
    {kTiParamB84PhaserMode, "Stages", NULL}, {kTiParamB85PhaserMix, "Mix", NULL}, {kTiParamB86PhaserRate, "Rate", NULL},
    {kTiParamB87PhaserDepth, "Depth", NULL}, {kTiParamB88PhaserFrequency, "Frequency", NULL}, {kTiParamB89PhaserFeedback, "Feedback", NULL},
    {kTiParamB90PhaserSpread, "Spread", NULL},
};

static const tSynthLibFrontItem kOthersItems[] = {
    {kTiParamC19FilterBankType, "Type", NULL}, {kTiParamC20FilterBankMix, "Mix", NULL}, {kTiParamC21FilterBankCombFrequency, "Frequency", NULL},
    {kTiParamC25FilterBankResonance, "Resonance", NULL}, {kTiParamC22FilterBankStereoPhase, "Stereo Phase", NULL}, {NONE, NULL, NULL},
    {kTiParamC23FilterBankFilterType, "Shape L", NULL}, {kTiParamC24FilterBankShapeR, "Shape R", NULL}, {NONE, NULL, NULL},
    {kTiParamInputMode, "Mode", "INPUTS"}, {kTiParamInputSelect, "Select", NULL}, {kTiParamInputFollower, "Follower", NULL},
    {kTiParamAtomizer, NULL, "ATOMIZER"}, {NONE, NULL, NULL}, {NONE, NULL, NULL},
    {kTiParamVocoderMode, "Mode", "VOCODER"},
};

static const tSynthLibFrontMenu kMenus[] = {
    [kMenuArp]        = {"ARPEGGIATOR", kArpItems, COUNT(kArpItems), 0, 0},
    [kMenuFilter]     = {"FILTERS", kFilterItems, COUNT(kFilterItems), 0, 0},
    [kMenuEdit]       = {"COMMON", kEditItems, COUNT(kEditItems), 0, 0},
    [kMenuConfig]     = {"CONFIG", kConfigItems, COUNT(kConfigItems), 0, 0},
    [kMenuOsc1]       = {"OSCILLATOR 1", kOsc1Items, COUNT(kOsc1Items), 3, kGroupOsc},
    [kMenuOsc2]       = {"OSCILLATOR 2", kOsc2Items, COUNT(kOsc2Items), 0, 0},
    [kMenuOsc3]       = {"OSCILLATOR 3", kOsc3Items, COUNT(kOsc3Items), 0, 0},
    [kMenuLfo1]       = {"LFO 1", kLfo1Items, COUNT(kLfo1Items), 3, kGroupLfo},
    [kMenuLfo2]       = {"LFO 2", kLfo2Items, COUNT(kLfo2Items), 0, 0},
    [kMenuLfo3]       = {"LFO 3", kLfo3Items, COUNT(kLfo3Items), 0, 0},
    [kMenuSlot1]      = {"MATRIX SLOT 1", kSlot1Items, COUNT(kSlot1Items), 6, kGroupSlot},
    [kMenuSlot2]      = {"MATRIX SLOT 2", kSlot2Items, COUNT(kSlot2Items), 0, 0},
    [kMenuSlot3]      = {"MATRIX SLOT 3", kSlot3Items, COUNT(kSlot3Items), 0, 0},
    [kMenuSlot4]      = {"MATRIX SLOT 4", kSlot4Items, COUNT(kSlot4Items), 0, 0},
    [kMenuSlot5]      = {"MATRIX SLOT 5", kSlot5Items, COUNT(kSlot5Items), 0, 0},
    [kMenuSlot6]      = {"MATRIX SLOT 6", kSlot6Items, COUNT(kSlot6Items), 0, 0},
    [kMenuDelay]      = {"DELAY", kDelayItems, COUNT(kDelayItems), 5, kGroupFxUpper},
    [kMenuReverb]     = {"REVERB", kReverbItems, COUNT(kReverbItems), 0, 0},
    [kMenuLowEq]      = {"LOW EQ", kLowEqItems, COUNT(kLowEqItems), 0, 0},
    [kMenuMidEq]      = {"MID EQ", kMidEqItems, COUNT(kMidEqItems), 0, 0},
    [kMenuHighEq]     = {"HIGH EQ", kHighEqItems, COUNT(kHighEqItems), 0, 0},
    [kMenuDistortion] = {"DISTORTION", kDistortionItems, COUNT(kDistortionItems), 5, kGroupFxLower},
    [kMenuCharacter]  = {"CHARACTER", kCharacterItems, COUNT(kCharacterItems), 0, 0},
    [kMenuChorus]     = {"CHORUS", kChorusItems, COUNT(kChorusItems), 0, 0},
    [kMenuPhaser]     = {"PHASER", kPhaserItems, COUNT(kPhaserItems), 0, 0},
    [kMenuOthers]     = {"FILTER BANK", kOthersItems, COUNT(kOthersItems), 0, 0},
};

#define K(id, x, y, label, second)         {eSynthLibFrontKnob, id, x, y, 0, 48.0, label, second, WHITE, 0, eSynthLibFrontNothing, 0, 0}
#define VALUE(place, x, y, label)          {eSynthLibFrontEncoder, 0, x, y, 0, 0, label, NULL, WHITE, 0, eSynthLibFrontNothing, place, 0}
#define B(x, y, label, second, does, a, b) {eSynthLibFrontButton, 0, x, y, 0, 23.0, label, second, WHITE, 0, does, a, b}
#define P(id, x, y, label, second)         {eSynthLibFrontButton, id, x, y, 0, 23.0, label, second, WHITE, 0, eSynthLibFrontProduct, 0, 0}
#define PW(id, x, y, w, label, second)     {eSynthLibFrontButton, id, x, y, 0, w, label, second, WHITE, 0, eSynthLibFrontProduct, 0, 0}   // a legend as wide as w
#define OFF(x, y, label)                   B(x, y, label, NULL, eSynthLibFrontNothing, 0, 0)
#define LED(x, y, does, a, b)              {eSynthLibFrontLed, 0, x, y, 0, 0, NULL, NULL, 0, 0, does, a, b}
#define PLED(id, x, y)                     {eSynthLibFrontLed, id, x, y, 0, 0, NULL, NULL, 0, 0, eSynthLibFrontProduct, 0, 0}
#define FILL(x, y, w, h, colour)           {eSynthLibFrontPlate, 0, x, y, w, h, NULL, NULL, 0, colour, eSynthLibFrontNothing, 0, 0}
#define HEAD(x, y, label)                  {eSynthLibFrontTextLeft, 0, x, y, 0, 7.0, label, NULL, BLUE, 0, eSynthLibFrontNothing, 0, 0}
#define PAIR(x, y, label)                  {eSynthLibFrontText, 0, x, y, 60.0, SMALL, label, NULL, WHITE, 0, eSynthLibFrontNothing, 0, 0}
#define NAME(x, y, label)                  {eSynthLibFrontTextLeft, 0, x, (y) - (SMALL / 2.0), 0, SMALL, label, NULL, WHITE, 0, eSynthLibFrontNothing, 0, 0}
#define PICKED(x, y, label, group, value)  LED(x, y, eSynthLibFrontSelect, group, value), NAME((x) + 5.0, y, label)
#define ROW(y, k)                          ((y) + ((k) * LED_ROW))

// notes §1
static const tSynthLibFrontPart kParts[] = {
    FILL(-10, 0, 806, 404, CHEEK),
    FILL(0, 0, 786, 404, BODY),
    FILL(4, 112, 76, 74, PLATE),
    FILL(83, 14, 63, 172, PLATE),
    FILL(149, 14, 166, 172, PLATE),
    FILL(318, 14, 198, 172, PLATE),
    FILL(519, 14, 53, 386, PLATE),
    FILL(575, 14, 207, 172, PLATE),
    FILL(4, 204, 224, 100, PLATE), FILL(4, 290, 162, 110, PLATE),
    FILL(575, 204, 207, 92, PLATE),
    FILL(575, 310, 207, 90, PLATE),
    HEAD(6, 102, "ARP"), HEAD(85, 4, "MATRIX"), HEAD(151, 4, "MODULATORS"), HEAD(320, 4, "OSCILLATORS"), HEAD(521, 4, "MIXER"), HEAD(577, 4, "FILTERS"),
    HEAD(6, 194, "EFFECTS"), HEAD(577, 194, "FILTER ENVELOPE"), HEAD(577, 300, "AMPLIFIER ENVELOPE"),

    {eSynthLibFrontKnob, kKnobMaster, 38, 44, 0, 62.0, "MASTER VOLUME", NULL, WHITE, 0, eSynthLibFrontNothing, 0, 0},

    // arpeggiator
    B(30, 146, "EDIT", NULL, eSynthLibFrontMenu, kMenuArp, 0),      LED(30, 129, eSynthLibFrontMenu, kMenuArp, 0),
    PW(kPressArp, 54, 146, 27.0, "ARP ON", "HOLD"),                        PLED(kPressArp, 54, 129),

    // matrix
    P(kPressDestUp, 102, 46, NULL, NULL),
    P(kPressDestDown, 126, 46, NULL, NULL),
    PAIR(114, 56.5, "+ DESTINATION -"),
    PW(kPressSlot, 99, 146, 27.0, "SELECT", NULL),
    PICKED(117, ROW(102, 0), "SLOT 1", kGroupSlot, 0), PICKED(117, ROW(102, 1), "SLOT 2", kGroupSlot, 1), PICKED(117, ROW(102, 2), "SLOT 3", kGroupSlot, 2),
    PICKED(117, ROW(102, 3), "SLOT 4", kGroupSlot, 3), PICKED(117, ROW(102, 4), "SLOT 5", kGroupSlot, 4), PICKED(117, ROW(102, 5), "SLOT 6", kGroupSlot, 5),

    // modulators
    B(165, 46, "EDIT", NULL, eSynthLibFrontMenu, kMenuLfo1, 0),                        LED(165, 29, eSynthLibFrontMenu, kMenuLfo1, 0),
    PW(kPressLfoEnv, 189, 46, 26.0, "ENV MODE", NULL),                     PLED(kPressLfoEnv, 189, 29),
    P(kPressLfoShape, 222, 46, "SHAPE", NULL),
    PLED(kLitShape + 0, 239, ROW(27, 0)), NAME(244, ROW(27, 0), "SINE"),
    PLED(kLitShape + 1, 239, ROW(27, 1)), NAME(244, ROW(27, 1), "TRI"),
    PLED(kLitShape + 2, 239, ROW(27, 2)), NAME(244, ROW(27, 2), "SAW"),
    PLED(kLitShape + 3, 239, ROW(27, 3)), NAME(244, ROW(27, 3), "SQR"),
    PLED(kLitWave, 239, ROW(27, 4)),      NAME(244, ROW(27, 4), "WAVE"),
    K(kKnobRate, 288, 44, "RATE", "LFO CONTOUR"),
    PW(kPressLfo1, 165, 146, 27.0, "SELECT", NULL),
    PW(kPressLfo2, 226, 146, 27.0, "SELECT", NULL),
    PW(kPressLfo3, 294, 146, 27.0, "SELECT", NULL),
    PICKED(155, 129, "LFO 1", kGroupLfo, 0), PICKED(216, 129, "LFO 2", kGroupLfo, 1), PICKED(284, 129, "LFO 3", kGroupLfo, 2),
    PICKED(181, ROW(102, 0), "OSC 1", kGroupLfo1Dest, 0),    PICKED(181, ROW(102, 1), "OSC 2/3", kGroupLfo1Dest, 1),
    PICKED(181, ROW(102, 2), "PW", kGroupLfo1Dest, 2),       PICKED(181, ROW(102, 3), "RESO", kGroupLfo1Dest, 3),
    PICKED(181, ROW(102, 4), "FILT GN", kGroupLfo1Dest, 4),  PICKED(181, ROW(102, 5), "ASSIGN", kGroupLfo1Dest, 5),
    PICKED(242, ROW(102, 0), "CUTOFF 1", kGroupLfo2Dest, 0), PICKED(242, ROW(102, 1), "CUTOFF 2", kGroupLfo2Dest, 1),
    PICKED(242, ROW(102, 2), "SHAPE", kGroupLfo2Dest, 2),    PICKED(242, ROW(102, 3), "FM AMT", kGroupLfo2Dest, 3),
    PICKED(242, ROW(102, 4), "PAN", kGroupLfo2Dest, 4),      PICKED(242, ROW(102, 5), "ASSIGN", kGroupLfo2Dest, 5),

    // oscillators
    K(kKnobShape, 344, 44, "SHAPE", NULL),
    K(kKnobWave, 392, 44, "WAVE SEL/PW", NULL),
    K(kKnobSemi, 440, 44, "SEMITONE", "PORTAMENTO"),
    K(kKnobDetune, 489, 44, "DETUNE 2/3", "UNI DETUNE"),
    FILL(322, 100, 124, 13, STRIP),
    PICKED(330, 106.5, "OSC 1", kGroupOsc, 0), PICKED(372, 106.5, "OSC 2", kGroupOsc, 1), PICKED(414, 106.5, "OSC 3", kGroupOsc, 2),
    B(335, 146, "SELECT", NULL, eSynthLibFrontNext, kGroupOsc, 3),
    B(359, 146, "EDIT", NULL, eSynthLibFrontMenu, kMenuOsc1, 0),                       LED(359, 129, eSynthLibFrontMenu, kMenuOsc1, 0),
    PW(kPressOsc3, 383, 146, 26.0, "OSC3 ON", NULL),                       PLED(kPressOsc3, 383, 129),
    P(kPressMono, 424, 146, "MONO", NULL),                          PLED(kPressMono, 424, 129),
    B(448, 146, "SYNC", NULL, eSynthLibFrontToggle, kTiParamSync, 0), LED(448, 129, eSynthLibFrontToggle, kTiParamSync, 0),
    K(kKnobFm, 489, 132, "FM AMOUNT", "FM MODE"),

    // mixer
    K(kKnobOscBalance, 545.5, 44, "OSC BALANCE", "PANORAMA"),
    K(kKnobSub, 545.5, 138, "SUB OSC VOL", "OSC3 VOLUME"),
    K(kKnobOscVolume, 545.5, 238, "OSC VOLUME", "SATURATION"),
    K(kKnobNoise, 545.5, 338, "NOISE VOL", "RING MOD"),

    // filters
    K(kKnobCutoff, 603, 44, "CUTOFF", NULL),
    K(kKnobReso, 654, 44, "RESONANCE", "RESONANCE 2"),
    K(kKnobEnvAmount, 705, 44, "ENV AMOUNT", "KEYFOLLOW"),
    K(kKnobBalance, 756, 44, "FILTER BAL", NULL),
    K(kKnobCutoff2, 603, 132, "CUTOFF 2", NULL),
    B(641, 146, "EDIT", NULL, eSynthLibFrontMenu, kMenuFilter, 0),  LED(641, 129, eSynthLibFrontMenu, kMenuFilter, 0),
    P(kPressFilter1, 665, 146, "FILT 1", NULL),
    PLED(kLitAf, 682, ROW(107, 0)), NAME(687, ROW(107, 0), "AF"),
    LED(682, ROW(107, 1), eSynthLibFrontSet, kTiParamFilterMode, 0), NAME(687, ROW(107, 1), "LP"), LED(702, ROW(107, 1), eSynthLibFrontSet, kTiParamFilter2Mode, 0),
    LED(682, ROW(107, 2), eSynthLibFrontSet, kTiParamFilterMode, 1), NAME(687, ROW(107, 2), "HP"), LED(702, ROW(107, 2), eSynthLibFrontSet, kTiParamFilter2Mode, 1),
    LED(682, ROW(107, 3), eSynthLibFrontSet, kTiParamFilterMode, 2), NAME(687, ROW(107, 3), "BP"), LED(702, ROW(107, 3), eSynthLibFrontSet, kTiParamFilter2Mode, 2),
    LED(682, ROW(107, 4), eSynthLibFrontSet, kTiParamFilterMode, 3), NAME(687, ROW(107, 4), "BS"), LED(702, ROW(107, 4), eSynthLibFrontSet, kTiParamFilter2Mode, 3),
    P(kPressFilter2, 719, 146, "FILT 2", NULL),
    FILL(728, 100, 52, 13, STRIP),
    PICKED(733, 106.5, "F 1", kGroupFilter, 0), PICKED(758, 106.5, "F 2", kGroupFilter, 1),
    B(745, 146, "SEL 1", NULL, eSynthLibFrontSelect, kGroupFilter, 0),
    B(769, 146, "SEL 2", NULL, eSynthLibFrontSelect, kGroupFilter, 1),

    // envelopes
    K(kKnobFilterAttack, 603, 230, "ATTACK", NULL),           K(kKnobFilterDecay, 654, 230, "DECAY", NULL),
    K(kKnobFilterSustain, 705, 230, "SUSTAIN", "SLOPE"),      K(kKnobFilterRelease, 756, 230, "RELEASE", NULL),
    K(kKnobAmpAttack, 603, 336, "ATTACK", "PATCH VOLUME"),    K(kKnobAmpDecay, 654, 336, "DECAY", NULL),
    K(kKnobAmpSustain, 705, 336, "SUSTAIN", "SLOPE"),         K(kKnobAmpRelease, 756, 336, "RELEASE", NULL),

    // effects
    FILL(8, 208, 216, 13, STRIP),
    PICKED(15, 214.5, "DELAY", kGroupFxUpper, kDelay),        PICKED(56, 214.5, "REVERB", kGroupFxUpper, kReverb),
    PICKED(100, 214.5, "LOW EQ", kGroupFxUpper, kLowEq),      PICKED(142, 214.5, "MID EQ", kGroupFxUpper, kMidEq),
    PICKED(183, 214.5, "HIGH EQ", kGroupFxUpper, kHighEq),
    PW(kPressFxUpper, 22, 252, 27.0, "SELECT", NULL),
    B(46, 252, "EDIT", NULL, eSynthLibFrontMenu, kMenuDelay, 0),              LED(46, 235, eSynthLibFrontMenu, kMenuDelay, 0),
    K(kKnobSend, 92, 246, "SEND\nEQ GAIN", NULL),             K(kKnobTime, 143, 246, "TIME/COLOR\nEQ FREQ", NULL),
    K(kKnobFeedback, 196, 246, "FDBK/DAMP\nEQ Q-FACTOR", NULL),
    FILL(8, 300, 154, 24, STRIP),
    PICKED(15, 306, "DISTORTION", kGroupFxLower, kDistortion), PICKED(66, 306, "CHARACTER", kGroupFxLower, kCharacter),
    PICKED(118, 306, "CHORUS", kGroupFxLower, kChorus),       PICKED(66, 318, "PHASER", kGroupFxLower, kPhaser),
    PICKED(118, 318, "OTHERS", kGroupFxLower, kOthers),
    PW(kPressFxLower, 22, 360, 27.0, "SELECT", NULL),
    B(46, 360, "EDIT", NULL, eSynthLibFrontMenu, kMenuDistortion, 0),              LED(46, 343, eSynthLibFrontMenu, kMenuDistortion, 0),
    K(kKnobType, 92, 352, "TYPE/MIX", NULL),                  K(kKnobIntensity, 140, 352, "INTENSITY", NULL),
    P(kPressTransposeDown, 186, 360, NULL, NULL),       P(kPressTransposeUp, 210, 360, NULL, NULL),
    PAIR(198, 370.5, "- TRANSPOSE +"),
    PLED(kLitTranspose + 0, 178, 343), PLED(kLitTranspose + 1, 188, 343), PLED(kLitTranspose + 2, 198, 343), PLED(kLitTranspose + 3, 208, 343),
    PLED(kLitTranspose + 4, 218, 343),

    // the display and what surrounds it
    B(245, 212, "EXIT", NULL, eSynthLibFrontExit, 0, 0),      OFF(269, 212, "TAP"),
    B(245, 262, "EDIT", NULL, eSynthLibFrontMenu, kMenuEdit, 0), LED(245, 245, eSynthLibFrontMenu, kMenuEdit, 0),
    B(269, 262, "CONFIG", NULL, eSynthLibFrontMenu, kMenuConfig, 0), LED(269, 245, eSynthLibFrontMenu, kMenuConfig, 0),
    P(kPressStore, 245, 312, "STORE", NULL),                  B(269, 312, "UNDO", "REDO", eSynthLibFrontUndo, 0, 0),
    B(245, 360, "SHIFT", NULL, eSynthLibFrontNext, kGroupShift, 2), LED(245, 343, eSynthLibFrontSelect, kGroupShift, 1),
    PW(kPressSearch, 269, 360, 24.0, "SEARCH", NULL),
    FILL(288, 204, 172, 108, 0x2B3C8C),
    {eSynthLibFrontText, 0, 374, 209, 0, 9.0, "TiAlike", NULL, WHITE, 0, eSynthLibFrontNothing, 0, 0},
    {eSynthLibFrontDisplay, 0, 296, 224, 156, 74, NULL, NULL, 0, 0, eSynthLibFrontNothing, 0, 0},
    VALUE(0, 318, 348, "VALUE 1"), VALUE(1, 374, 348, "VALUE 2"), VALUE(2, 430, 348, "VALUE 3"),
    OFF(479, 212, "< PART"),                                  OFF(503, 212, "PART >"),
    OFF(479, 262, "MULTI"),                                   P(kPressSingle, 503, 262, "SINGLE", NULL), PLED(kPressSingle, 503, 245),
    P(kPressLeft, 479, 312, NULL, NULL),         P(kPressRight, 503, 312, NULL, NULL),
    PAIR(491, 322.5, "< PARAMETERS >\nBANK"),
    P(kPressLess, 479, 360, NULL, NULL),         P(kPressMore, 503, 360, NULL, NULL),
    PAIR(491, 370.5, "- VALUE +\nPROGRAM"),
};
/* *INDENT-ON* */

// ---- What the chosen oscillator, filter, LFO and effect make of a control - notes §2 --------------------------

static const uint32_t kLfo1Amounts[] = {
    kTiParamLfo1Pitch,             kTiParamA75Osc2Lfo1Amount, kTiParamA76PwLfo1Amount, kTiParamA77ResoLfo1Amount,
    kTiParamA78FiltgainLfo1Amount, kTiParamB80Lfo1AssignAmount
};
static const uint32_t kLfo2Amounts[] = {
    kTiParamLfo2Cutoff,       kTiParamA89Cutoff2Lfo2Amount, kTiParamA86ShapeLfo2Amount, kTiParamA87FmLfo2Amount,
    kTiParamA90PanLfo2Amount, kTiParamB82Lfo2AssignAmount
};
static const uint32_t kUpper[][3]    = {
    {kTiParamA113DelaySend, kTiParamA114DelayTapeDelayTime, kTiParamA115DelayFeedback},
    {kTiParamC2ReverbSend,  kTiParamC4ReverbTime,           kTiParamC5ReverbDamping  },
    {kTiParamB95LoweqGain,  kTiParamB45LoweqFrequency,      NONE                     },
    {kTiParamB92MideqGain,  kTiParamB93MideqFrequency,      kTiParamB94MideqQFactor  },
    {kTiParamB96HigheqGain, kTiParamB46HigheqFrequency,     NONE                     },
};
static const uint32_t kLower[][2]    = {
    {kTiParamB100DistortionCurve, kTiParamB101DistortionIntensity},
    {kTiParamC26CharacterType,    kTiParamB97BassIntensity       },
    {kTiParamA105ChorusMix,       kTiParamA108ChorusAmount       },
    {kTiParamB85PhaserMix,        kTiParamB87PhaserDepth         },
    {kTiParamC19FilterBankType,   kTiParamC20FilterBankMix       },
};
static const uint32_t kLfoShape[]    = {kTiParamLfo1Shape, kTiParamLfo2Shape, kTiParamLfo3Shape};
static const uint32_t kLfoEnvMode[]  = {kTiParamA69Lfo1EnvMode, kTiParamA81Lfo2EnvMode, NONE};

static uint32_t either(bool second, uint32_t a, uint32_t b) {
    return second ? b : a;
}

static uint32_t knob(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)user;
    bool     shift = group[kGroupShift] != 0;
    bool     filt2 = group[kGroupFilter] == 1;
    uint32_t osc   = (uint32_t)group[kGroupOsc];
    uint32_t lfo   = (uint32_t)group[kGroupLfo];

    switch (id) {
        case kKnobMaster:        return kTiParamMaster;

        case kKnobRate:
        {
            const uint32_t rate[]    = {kTiParamLfo1Rate, kTiParamLfo2Rate, kTiParamLfo3Rate};
            const uint32_t contour[] = {kTiParamA71Lfo1Symmetry, kTiParamA83Lfo2Symmetry, NONE};

            return shift ? contour[lfo] : rate[lfo];
        }
        case kKnobShape:
        {
            const uint32_t shape[] = {kTiParamOscShape, kTiParamOsc2Shape, kTiParamOsc3Mode};

            return shape[osc];
        }
        case kKnobWave:

            if (osc == 2) {
                return NONE;
            }
            return (osc == 0) ? either(values[kTiParamOscShape] >= PULSE_FROM, kTiParamOsc1Wave, kTiParamPulseWidth)
                              : either(values[kTiParamOsc2Shape] >= PULSE_FROM, kTiParamOsc2Wave, kTiParamOsc2Width);

        case kKnobSemi:
        {
            const uint32_t semi[] = {kTiParamOsc1Semi, kTiParamOsc2Semi, kTiParamOsc3Semi};

            return shift ? kTiParamPortamento : semi[osc];
        }
        case kKnobDetune:        return shift ? kTiParamUnisonDetune : either(osc == 2, kTiParamOsc2Detune, kTiParamOsc3Detune);

        case kKnobFm:            return either(shift, kTiParamFm, kTiParamB34OscFmMode);

        case kKnobOscBalance:    return either(shift, kTiParamOscBalance, kTiParamPan);

        case kKnobSub:           return either(shift, kTiParamSub, kTiParamOsc3Volume);

        case kKnobOscVolume:     return either(shift, kTiParamOscVolume, kTiParamSaturation);

        case kKnobNoise:         return either(shift, kTiParamNoise, kTiParamRing);

        case kKnobCutoff:        return kTiParamCutoff;

        case kKnobReso:          return either(shift || filt2, kTiParamResonance, kTiParamResonance2);

        case kKnobEnvAmount:     return shift ? either(filt2, kTiParamKey1, kTiParamKey2) : either(filt2, kTiParamEnvAmount1, kTiParamEnvAmount2);

        case kKnobBalance:       return kTiParamBalance;

        case kKnobCutoff2:       return kTiParamCutoff2;

        case kKnobFilterAttack:  return kTiParamFilterAttack;

        case kKnobFilterDecay:   return kTiParamFilterDecay;

        case kKnobFilterSustain: return either(shift, kTiParamFilterSustain, kTiParamFilterSustainTime);

        case kKnobFilterRelease: return kTiParamFilterRelease;

        case kKnobAmpAttack:     return either(shift, kTiParamAmpAttack, kTiParamVolume);

        case kKnobAmpDecay:      return kTiParamAmpDecay;

        case kKnobAmpSustain:    return either(shift, kTiParamAmpSustain, kTiParamAmpSustainTime);

        case kKnobAmpRelease:    return kTiParamAmpRelease;

        case kKnobSend:
        case kKnobTime:
        case kKnobFeedback:      return kUpper[group[kGroupFxUpper]][id - kKnobSend];

        case kKnobType:
        case kKnobIntensity:     return kLower[group[kGroupFxLower]][id - kKnobType];

        default:                 return NONE;
    }
}

static int32_t step(const double * values, uint32_t id) {
    return (int32_t)lround(values[id] * gTiParams[id].stepCount);
}

// notes §3: the first press takes the LFO, the next ones go round what it moves
static void press_lfo(const int32_t * group, int32_t lfo) {
    static const char *const kTitle[] = {"LFO 1 AMOUNT", "LFO 2 AMOUNT"};
    uint32_t                 dests    = (lfo == 0) ? kGroupLfo1Dest : kGroupLfo2Dest;
    int32_t                  dest     = group[dests];

    if (lfo == 2) {
        const tSynthLibFrontItem third[] = {{kTiParamB11Lfo3Destination, "Destination", NULL}, {kTiParamLfo3Amount, "Amount", NULL}, {kTiParamLfo3Fade, "Fade In", NULL}};

        synthlib_front_panel_select(kGroupLfo, lfo);
        synthlib_front_panel_show("LFO 3 AMOUNT", third, COUNT(third));
        return;
    }

    if (group[kGroupLfo] == lfo) {
        dest = (dest + 1) % (int32_t)COUNT(kLfo1Amounts);
        synthlib_front_panel_select(dests, dest);
    }
    synthlib_front_panel_select(kGroupLfo, lfo);

    const tSynthLibFrontItem shown[]  = {
        {(lfo == 0) ? kLfo1Amounts[dest] : kLfo2Amounts[dest], NULL, NULL}, {(lfo == 0) ? kTiParamB79Lfo1AssignDest : kTiParamB81Lfo2AssignDest, "Destination", NULL},
    };

    synthlib_front_panel_show(kTitle[lfo], shown, (dest == ((int32_t)COUNT(kLfo1Amounts) - 1)) ? 2 : 1);
}

static void press(void * user, uint32_t id, const int32_t * group, const double * values) {
    int32_t  lfo     = group[kGroupLfo];
    bool     menu    = synthlib_front_panel_menu_open();
    uint32_t current = synthlib_front_panel_current();

    switch (id) {
        case kPressArp:

            if (group[kGroupShift] != 0) {
                synthlib_front_panel_set_step(user, kTiParamB4ArpHold, (step(values, kTiParamB4ArpHold) > 0) ? 0 : 1);
            } else {
                synthlib_front_panel_set_step(user, kTiParamB15ArpMode, (step(values, kTiParamB15ArpMode) > 0) ? 0 : 1);
            }
            break;

        case kPressSlot:
            synthlib_front_panel_select(kGroupSlot, synthlib_front_panel_menu_is(kMenuSlot1) ? ((group[kGroupSlot] + 1) % 6) : group[kGroupSlot]);
            synthlib_front_panel_open_menu(kMenuSlot1);
            break;

        case kPressDestUp:
        case kPressDestDown:

            if (!synthlib_front_panel_menu_is(kMenuSlot1)) {
                synthlib_front_panel_open_menu(kMenuSlot1);
            } else {
                synthlib_front_panel_page((id == kPressDestUp) ? 1 : -1);
            }
            break;


        case kPressLfoEnv:

            if (kLfoEnvMode[lfo] != NONE) {
                synthlib_front_panel_set_step(user, kLfoEnvMode[lfo], (step(values, kLfoEnvMode[lfo]) > 0) ? 0 : 1);
            }
            break;

        case kPressLfoShape:    synthlib_front_panel_set_step(user, kLfoShape[lfo], (step(values, kLfoShape[lfo]) >= WAVE_SHAPES) ? 0 : (step(values, kLfoShape[lfo]) + 1));
            break;
        case kPressLfo1:
        case kPressLfo2:
        case kPressLfo3:        press_lfo(group, (int32_t)(id - kPressLfo1));
            break;
        case kPressOsc3:        synthlib_front_panel_set_step(user, kTiParamOsc3Mode, (step(values, kTiParamOsc3Mode) > 0) ? 0 : 1);
            break;
        case kPressMono:        synthlib_front_panel_set_step(user, kTiParamKeyMode, (step(values, kTiParamKeyMode) > 0) ? 0 : 1);
            break;
        case kPressFilter1:     synthlib_front_panel_set_step(user, kTiParamFilterMode, (step(values, kTiParamFilterMode) + 1) % (gTiParams[kTiParamFilterMode].stepCount + 1));
            break;
        case kPressFilter2:     synthlib_front_panel_set_step(user, kTiParamFilter2Mode, (step(values, kTiParamFilter2Mode) + 1) % (gTiParams[kTiParamFilter2Mode].stepCount + 1));
            break;
        case kPressFxUpper:     synthlib_front_panel_select(kGroupFxUpper, (group[kGroupFxUpper] + 1) % (int32_t)COUNT(kUpper));
            break;
        case kPressFxLower:     synthlib_front_panel_select(kGroupFxLower, (group[kGroupFxLower] + 1) % (int32_t)COUNT(kLower));
            break;

        case kPressTransposeDown:
        case kPressTransposeUp:
        {
            int32_t to = step(values, kTiParamTranspose) + ((id == kPressTransposeUp) ? OCTAVE : -OCTAVE);

            if ((to >= (TRANSPOSE_0 - (2 * OCTAVE))) && (to <= (TRANSPOSE_0 + (2 * OCTAVE)))) {
                synthlib_front_panel_set_step(user, kTiParamTranspose, to);
            }
            break;
        }
        case kPressStore:       preset_panel_store_browser();
            break;
        case kPressSearch:      preset_panel_load_browser();
            break;

        case kPressLeft:   // notes §3: the display's pages while something is open, else the banks
        case kPressRight:

            if (menu) {
                synthlib_front_panel_page((id == kPressRight) ? 1 : -1);
            } else {
                preset_panel_step_bank((id == kPressRight) ? 1 : -1);
            }
            break;

        case kPressLess:
        case kPressMore:

            if (!menu) {
                preset_panel_step((id == kPressMore) ? 1 : -1);
            } else if (current != NONE) {
                synthlib_front_panel_set_step(user, current, step(values, current) + ((id == kPressMore) ? 1 : -1));
            }
            break;

        case kPressSingle:   synthlib_front_panel_close();   // back to the sound's name
            break;
        default:                break;
    }
}

static bool lit(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)user;
    int32_t lfo   = group[kGroupLfo];
    int32_t shape = step(values, kLfoShape[lfo]);

    if ((id >= kLitTranspose) && (id < (kLitTranspose + 5))) {
        return (step(values, kTiParamTranspose) - TRANSPOSE_0) == (((int32_t)(id - kLitTranspose) - 2) * OCTAVE);
    }

    if ((id >= kLitShape) && (id < (kLitShape + WAVE_SHAPES))) {
        return shape == (int32_t)(id - kLitShape);
    }

    switch (id) {
        case kPressArp:         return (group[kGroupShift] != 0) ? (step(values, kTiParamB4ArpHold) > 0) : (step(values, kTiParamB15ArpMode) > 0);

        case kPressLfoEnv:      return (kLfoEnvMode[lfo] != NONE) && (step(values, kLfoEnvMode[lfo]) > 0);

        case kPressOsc3:        return step(values, kTiParamOsc3Mode) > 0;

        case kPressMono:        return step(values, kTiParamKeyMode) > 0;

        case kPressSingle:      return true;

        case kLitWave:          return shape >= WAVE_SHAPES;

        case kLitAf:            return step(values, kTiParamFilterMode) >= 4;

        default:                return false;
    }
}

// ---- Tooltips -----------------------------------------------------------------------------------------------
// The buttons whose legend is missing, or shared by several; tiHelp.h names the rest

/* *INDENT-OFF* */
static const tSynthLibFrontTip kTips[] = {
    {eSynthLibFrontButton, kPressSlot, kPressSlot, "Matrix Select\nOpens a modulation slot on the display: what moves, what is moved and how far. Again goes to the next slot."},
    {eSynthLibFrontButton, kPressDestUp, kPressDestUp, "Destination +\nGoes to the slot's next destination."},
    {eSynthLibFrontButton, kPressDestDown, kPressDestDown, "Destination -\nGoes back to the slot's previous destination."},
    {eSynthLibFrontButton, kPressLfo1, kPressLfo1, "LFO 1 Select\nGives the LFO knobs to LFO 1. Again steps through the amounts it has for each setting it moves."},
    {eSynthLibFrontButton, kPressLfo2, kPressLfo2, "LFO 2 Select\nGives the LFO knobs to LFO 2. Again steps through the amounts it has for each setting it moves."},
    {eSynthLibFrontButton, kPressLfo3, kPressLfo3, "LFO 3 Select\nGives the LFO knobs to LFO 3 and shows what it moves and how far."},
    {eSynthLibFrontButton, kPressFxUpper, kPressFxUpper, "Effect Select\nGives the knobs beside it to the next of delay, reverb and the three EQ bands."},
    {eSynthLibFrontButton, kPressFxLower, kPressFxLower, "Effect Select\nGives the knobs beside it to the next of distortion, character, chorus, phaser and the others."},
    {eSynthLibFrontButton, kPressTransposeDown, kPressTransposeDown, "Transpose -\nMoves the sound an octave down, two at most."},
    {eSynthLibFrontButton, kPressTransposeUp, kPressTransposeUp, "Transpose +\nMoves the sound an octave up, two at most."},
    {eSynthLibFrontButton, kPressLeft, kPressLeft, "Parameters / Bank <\nGoes back a page of the settings on the display, or a bank when none are shown."},
    {eSynthLibFrontButton, kPressRight, kPressRight, "Parameters / Bank >\nGoes on a page of the settings on the display, or a bank when none are shown."},
    {eSynthLibFrontButton, kPressLess, kPressLess, "Value / Program -\nTurns the setting on the display down a step, or goes back a sound when none is shown."},
    {eSynthLibFrontButton, kPressMore, kPressMore, "Value / Program +\nTurns the setting on the display up a step, or goes on a sound when none is shown."},
};
/* *INDENT-ON* */

const tSynthLibFrontPanel gTiFrontPanel = {
    .x             =        17.0, .y            =         141.0, .originX       =      0.0, .scaleX         =        0.987, .scaleY   =    0.788,
    .parts         = kParts,      .count        = COUNT(kParts), .menus         = kMenus,
    .knobSize      =        24.0, .buttonW      = BUTTON_W,      .buttonH       =     12.0, .ledSize        =          3.6, .textH    =      6.0,
    .fillTop       =        98.0, .fillBottom   =         503.0,
    .roundButtons  = false,
    .knobColour    =    0x525A66, .buttonColour =      0x59646F, .litColour     = 0xFF3526, .dimInk         =     0x767E88, .shiftInk = 0xFF5A4E,
    .displayColour =    0xB4C95A, .displayInk   =      0x10180A, .displayValues =        3, .displayColumns = true,
    .shiftGroup    = kGroupShift,
    .knob          = knob,        .press        = press,         .lit           = lit,      .rest           = ti_draw_rest,
    .tips          = kTips,       .tipCount     = COUNT(kTips),
};
