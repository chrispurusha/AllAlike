/*
 * Sn2Alike - the instrument's front panel, as the PANEL tab: SynthLib's synthlibFrontPanel, placed and wired.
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
// Notes: Docs/code-notes/sn2FrontPanel.md - "// notes §k" refers there.
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "sn2FrontPanel.h"
#include "sn2Draw.h"
#include "sn2Params.h"

#define COUNT(a)    ((uint32_t)(sizeof(a) / sizeof((a)[0])))
#define NONE       SYNTHLIB_FRONT_NONE
#define BODY       (0x4C6186)
#define PLATE      (0x3F4E74)
#define WHITE      (0xF4F6FA)
#define PINK       (0xF05A9C)
#define ORANGE     (0xF59A28)
#define BLUE       (0x35BDF5)
#define SKY        (0x7CCBF2)
#define GREEN      (0x63CC90)
#define ROSE       (0xF792B4)
#define BLACK      (0x000000)
#define PITCH_W    (23.0)                   // a button's legend, to the next button's

// what the lit buttons have chosen - notes §2
enum {
    kGroupOsc = 0,
    kGroupDest,
    kGroupSource,
    kGroupFilterSource,
    kGroupLfo,
    kGroupEnv
};
enum {
    kOscNoise = 5,
    kOscs     = 6,
    kSources  = 5
};
enum {
    kDestMix = 0,
    kDestPitch,
    kDestWidth,
    kDestSync,
    kDestHardness,
    kDests
};

enum {
    kKnobSemi = 0,
    kKnobFine,
    kKnobLevel,
    kKnobMod,
    kKnobFilterMod,
    kKnobResMod,
    kKnobLfoSpeed,
    kKnobLfoDelay,
    kKnobAttack,
    kKnobDecay,
    kKnobSustain,
    kKnobRelease,
    kKnobEnvDelay,
    kKnobVelocity,
    kKnobTrack,
    kKnobLevelProg,
    kKnobMaster,
    kKnobArpSpeed,
    kKnobArpGate,
    kKnobGlide,
    kKnobCutoff,
    kKnobReso,
    kKnobDrive,
    kKnobQ,
    kKnobDelay,
    kKnobDist,
    kKnobReverb,
    kKnobPan,
    kKnobChorus,
    kKnobNone
};

enum {
    kPressFind = 0,
    kPressWrite,
    kPressProgram,
    kPressBankUp,
    kPressBankDown,
    kPressProgUp,
    kPressProgDown,
    kPressSquare,
    kPressSaw,
    kPressSpecial,
    kPressFilterSpecial,
    kPressLfoSquare,
    kPressLfoSaw,
    kPressLfoTri,
    kPressLfoHold,
    kPressMulti,
    kPressOverload,
    kPressUnison
};

enum {
    kMenuGlobal = 0,
    kMenuArp,
    kMenuOsc1,
    kMenuOsc2,
    kMenuOsc3,
    kMenuVoice,
    kMenuFilter,
    kMenuLfo1,
    kMenuLfo2,
    kMenuEnv,
    kMenuDelay,
    kMenuDist,
    kMenuReverb,
    kMenuPan,
    kMenuChorus,
    kMenuEq,
    kMenuUnison,
    kMenuMidi,
    kMenuPolyphony
};

/* *INDENT-OFF* */   // hand-aligned: a row is a line of the panel, or a page of a menu
// notes §4
static const tSynthLibFrontItem kGlobalItems[] = {
    {kSn2ParamMasterTune, "Master tune", NULL}, {kSn2ParamHeadroom, "Headroom", NULL},
    {kSn2ParamVoiceLimit, "Voices", NULL}, {kSn2ParamSameNote, "Same note", NULL},
#ifdef SN2_TWIN   // sn2Plugin notes §20a
    {kSn2ParamAntiAlias, "Anti-alias", NULL}, {kSn2ParamArithmetic, "Maths", NULL},
    {kSn2ParamOscReset, "Osc reset", NULL}, {kSn2ParamTails, "Tails", NULL},
    {kSn2ParamHwLink, "Link", NULL}, {kSn2ParamHwChannel, "Channel", NULL},
    {kSn2ParamReceiveCc, "CC in", NULL},
#else
    {kSn2ParamAntiAlias, "Anti-alias", NULL}, {kSn2ParamOscReset, "Osc reset", NULL},
    {kSn2ParamTails, "Tails", NULL}, {kSn2ParamReceiveCc, "CC in", NULL},
    {kSn2ParamHwLink, "Link", NULL}, {kSn2ParamHwChannel, "Channel", NULL},
#endif
};

static const tSynthLibFrontItem kArpItems[] = {
    {kSn2ParamArpBank, "Pattern bank", NULL}, {kSn2ParamArpPattern, "Pattern no.", NULL},
    {kSn2ParamArpLatchType, "Latch type", NULL}, {kSn2ParamArpQuantise, "Quantise", NULL},
    {kSn2ParamArpVelocity, "Velocity", NULL}, {kSn2ParamArpOctaves, "Octave range", NULL},
    {kSn2ParamArpFill, "Fill in", NULL}, {kSn2ParamArpSync, "Sync", NULL},
    {kSn2ParamArpTranspose, "Real time trans", NULL}, {NONE, NULL, NULL},
    {kSn2ParamArpConstant, "Constant pitch", NULL},
};

static const tSynthLibFrontItem kOsc1Items[] = {
    {kSn2ParamOsc1Lfo1Wheel, "MWheel LFO1 amt", NULL}, {kSn2ParamOsc1Lfo1Pressure, "ATouch LFO1 amt", NULL},
    {kSn2ParamOsc1SyncFormant, "Formant width", NULL}, {kSn2ParamOsc1SyncSkew, "Sync skew", NULL},
    {kSn2ParamOsc1KeySync, "Sync key follow", NULL}, {kSn2ParamOsc1BendRange, "Pitch bend range", NULL},
    {kSn2ParamOsc1Track, "Pitch key follow", NULL},
};

static const tSynthLibFrontItem kOsc2Items[] = {
    {kSn2ParamOsc2Lfo1Wheel, "MWheel LFO1 amt", NULL}, {kSn2ParamOsc2Lfo1Pressure, "ATouch LFO1 amt", NULL},
    {kSn2ParamOsc2SyncFormant, "Formant width", NULL}, {kSn2ParamOsc2SyncSkew, "Sync skew", NULL},
    {kSn2ParamOsc2KeySync, "Sync key follow", NULL}, {kSn2ParamOsc2BendRange, "Pitch bend range", NULL},
    {kSn2ParamOsc2Track, "Pitch key follow", NULL},
};

static const tSynthLibFrontItem kOsc3Items[] = {
    {kSn2ParamOsc3Lfo1Wheel, "MWheel LFO1 amt", NULL}, {kSn2ParamOsc3Lfo1Pressure, "ATouch LFO1 amt", NULL},
    {kSn2ParamOsc3SyncFormant, "Formant width", NULL}, {kSn2ParamOsc3SyncSkew, "Sync skew", NULL},
    {kSn2ParamOsc3KeySync, "Sync key follow", NULL}, {kSn2ParamOsc3BendRange, "Pitch bend range", NULL},
    {kSn2ParamOsc3Track, "Pitch key follow", NULL},
};

static const tSynthLibFrontItem kVoiceItems[] = {
    {kSn2ParamGlideStyle, "Porta type", NULL}, {kSn2ParamGlideCurve, "Porta mode", NULL},
    {kSn2ParamPolyMode, "Poly mode", NULL}, {kSn2ParamOscTrigger, "Osc mode", NULL},
    {kSn2ParamGlideType, "Glide type", NULL}, {NONE, NULL, NULL},
    {kSn2ParamUnison, "Unison mode", NULL}, {kSn2ParamUnisonDetune, "Unison detune", NULL},
    {kSn2ParamOscStartPhase, "Osc start phase", NULL}, {kSn2ParamSameVoice, "Same voice", NULL},
};

static const tSynthLibFrontItem kFilterItems[] = {
    {kSn2ParamFilterTrack, "Filter tracking", NULL}, {NONE, NULL, NULL},
    {kSn2ParamLfo2CutoffWheel, "Fq MWh LFO2 amt", NULL}, {kSn2ParamLfo2ResWheel, "Res MWh LFO2 amt", NULL},
    {kSn2ParamLfo2CutoffPressure, "Fq AT LFO2 amt", NULL}, {kSn2ParamLfo2ResPressure, "Res AT LFO2 amt", NULL},
    {kSn2ParamPressureCutoff, "Fq AT amt", NULL}, {kSn2ParamPressureResonance, "Res AT amt", NULL},
    {kSn2ParamOscsBypass, "Oscs filt bypass", NULL}, {NONE, NULL, NULL},
    {kSn2ParamFilterWidth, "Filter width", NULL},
};

static const tSynthLibFrontItem kLfo1Items[] = {
    {kSn2ParamLfo1Offset, "Offset amount", NULL}, {NONE, NULL, NULL},
    {kSn2ParamLfo1Soften, "LFO slew amount", NULL}, {kSn2ParamLfo1SpeedEnv3, "Env 3 speed mod", NULL},
    {kSn2ParamLfo1SpeedWheel, "MWheel speed mod", NULL}, {kSn2ParamLfo1SpeedPressure, "ATouch speed mod", NULL},
    {kSn2ParamLfo1Sync, "Sync", NULL}, {kSn2ParamLfo1Trigger, "Triggering", NULL},
    {kSn2ParamLfo1Fade, "Delay fade", NULL}, {kSn2ParamLfo1DelayTrigger, "Delay trigger", NULL},
    {kSn2ParamLfo1Range, "Range", NULL},
};

static const tSynthLibFrontItem kLfo2Items[] = {
    {kSn2ParamLfo2Offset, "Offset amount", NULL}, {NONE, NULL, NULL},
    {kSn2ParamLfo2Soften, "LFO slew amount", NULL}, {kSn2ParamLfo2SpeedEnv3, "Env 3 speed mod", NULL},
    {kSn2ParamLfo2SpeedWheel, "MWheel speed mod", NULL}, {kSn2ParamLfo2SpeedPressure, "ATouch speed mod", NULL},
    {kSn2ParamLfo2Sync, "Sync", NULL}, {kSn2ParamLfo2Trigger, "Triggering", NULL},
    {kSn2ParamLfo2Fade, "Delay fade", NULL}, {kSn2ParamLfo2DelayTrigger, "Delay trigger", NULL},
    {kSn2ParamLfo2Range, "Range", NULL},
};

static const tSynthLibFrontItem kEnvItems[] = {
    {kSn2ParamAmpWheel, "Env 1 MWheel", NULL}, {kSn2ParamAmpPressure, "Env 1 ATouch", NULL},
    {kSn2ParamAmpRepeats, "Env 1 A-D repeat", NULL}, {kSn2ParamOneShot, "Env 1 one shot", NULL},
    {kSn2ParamAmpSustainRate, "Env 1 sust rate", NULL}, {kSn2ParamAmpSustainTime, "Env 1 sust time", NULL},
    {kSn2ParamEnv2Repeats, "Env 2 A-D repeat", NULL}, {NONE, NULL, NULL},
    {kSn2ParamEnv2SustainRate, "Env 2 sust rate", NULL}, {kSn2ParamEnv2SustainTime, "Env 2 sust time", NULL},
    {kSn2ParamEnv3Repeats, "Env 3 A-D repeat", NULL}, {NONE, NULL, NULL},
    {kSn2ParamEnv3SustainRate, "Env 3 sust rate", NULL}, {kSn2ParamEnv3SustainTime, "Env 3 sust time", NULL},
};

static const tSynthLibFrontItem kDelayItems[] = {
    {kSn2ParamDelayTime, "Delay time", NULL}, {kSn2ParamDelayFeedback, "Feedback", NULL},
    {kSn2ParamDelayWidth, "Stereo width", NULL}, {kSn2ParamDelayRatio, "Delay ratio", NULL},
    {kSn2ParamDelaySync, "Sync", NULL}, {kSn2ParamDelayDamp, "Delay HF damp", NULL},
    {kSn2ParamDelayWheel, "Delay wheel", NULL},
};

static const tSynthLibFrontItem kDistItems[] = {
    {kSn2ParamDistOutput, "Output level", NULL}, {kSn2ParamDistComp, "Gain compensate", NULL},
    {kSn2ParamDistWheel, "Distortion wheel", NULL},
};

static const tSynthLibFrontItem kReverbItems[] = {
    {kSn2ParamReverbType, "Type", NULL}, {kSn2ParamReverbEarly, "Early ref level", NULL},
    {kSn2ParamReverbDecay, "Reverb decay", NULL}, {kSn2ParamReverbDamp, "Reverb HF damp", NULL},
    {kSn2ParamReverbWheel, "Reverb wheel", NULL},
};

static const tSynthLibFrontItem kPanItems[] = {
    {kSn2ParamPanType, "Pan type", NULL}, {kSn2ParamPanSpeed, "Pan speed", NULL},
    {kSn2ParamPanDepth, "Pan depth", NULL}, {kSn2ParamEffectsDry, "Dry level", NULL},
    {kSn2ParamPanSync, "Sync", NULL}, {kSn2ParamPanEffects, "Effects", NULL},
    {kSn2ParamPan, "Pan position", NULL},
};

static const tSynthLibFrontItem kChorusItems[] = {
    {kSn2ParamChorusType, "Type", NULL}, {kSn2ParamChorusSpeed, "Speed 1", NULL},
    {kSn2ParamChorusDepth, "Mod depth", NULL}, {kSn2ParamChorusFeedback, "Feedback", NULL},
    {kSn2ParamChorusDelay, "Delay", NULL}, {kSn2ParamChorusWave, "LFO wave", NULL},
    {kSn2ParamChorusSpeed2, "Speed 2", NULL}, {kSn2ParamChorusInertia, "Inertia", NULL},
    {kSn2ParamChorusWidth, "Stereo width", NULL}, {kSn2ParamChorusSync, "Sync", NULL},
    {kSn2ParamChorusWheelMode, "Wheel mode", NULL}, {kSn2ParamChorusWheel, "Wheel level", NULL},
};

static const tSynthLibFrontItem kEqItems[] = {
    {kSn2ParamEqTreble, "EQ treble", NULL}, {kSn2ParamEqBass, "EQ bass", NULL},
    {kSn2ParamCombFrequency, "Comb frequency", NULL}, {kSn2ParamCombBoost, "Comb boost", NULL},
    {kSn2ParamCombSpeed, "Comb speed", NULL}, {kSn2ParamCombDepth, "Comb depth", NULL},
    {kSn2ParamCombSpread, "Comb spread", NULL}, {NONE, NULL, NULL},
    {kSn2ParamCombFrequencyWheel, "Comb freq wheel", NULL}, {kSn2ParamCombBoostWheel, "Comb boost wheel", NULL},
    {kSn2ParamEffectsOrder, "Fx config", NULL}, {kSn2ParamEffectsMorph, "Config morph", NULL},
    {kSn2ParamEffectsBypass, "Effects", NULL},
};

static const tSynthLibFrontItem kUnisonItems[] = {
    {kSn2ParamUnison, "Unison mode", NULL}, {kSn2ParamUnisonDetune, "Unison detune", NULL},
};

static const tSynthLibFrontItem kMidiItems[] = {
    {kSn2ParamHwLink, "Link", NULL}, {kSn2ParamHwChannel, "MIDI channel", NULL},
    {kSn2ParamReceiveCc, "CC in", NULL},
};

static const tSynthLibFrontItem kPolyphonyItems[] = {
    {kSn2ParamPolyMode, "Program mode", NULL}, {kSn2ParamVoiceLimit, "Voices", NULL},
    {kSn2ParamSameNote, "Same note", NULL}, {kSn2ParamConstantGate, "Constant gate", NULL},
};

static const tSynthLibFrontMenu kMenus[] = {
    [kMenuGlobal]    = {"GLOBAL", kGlobalItems, COUNT(kGlobalItems), 0, 0},
    [kMenuArp]       = {"ARPEGGIATOR", kArpItems, COUNT(kArpItems), 0, 0},
    [kMenuOsc1]      = {"OSCILLATOR 1", kOsc1Items, COUNT(kOsc1Items), 3, kGroupOsc},
    [kMenuOsc2]      = {"OSCILLATOR 2", kOsc2Items, COUNT(kOsc2Items), 0, 0},
    [kMenuOsc3]      = {"OSCILLATOR 3", kOsc3Items, COUNT(kOsc3Items), 0, 0},
    [kMenuVoice]     = {"VOICE CONTROL", kVoiceItems, COUNT(kVoiceItems), 0, 0},
    [kMenuFilter]    = {"FILTER", kFilterItems, COUNT(kFilterItems), 0, 0},
    [kMenuLfo1]      = {"LFO 1", kLfo1Items, COUNT(kLfo1Items), 2, kGroupLfo},
    [kMenuLfo2]      = {"LFO 2", kLfo2Items, COUNT(kLfo2Items), 0, 0},
    [kMenuEnv]       = {"ENVELOPES", kEnvItems, COUNT(kEnvItems), 0, 0},
    [kMenuDelay]     = {"DELAY", kDelayItems, COUNT(kDelayItems), 0, 0},
    [kMenuDist]      = {"DISTORTION", kDistItems, COUNT(kDistItems), 0, 0},
    [kMenuReverb]    = {"REVERB", kReverbItems, COUNT(kReverbItems), 0, 0},
    [kMenuPan]       = {"PAN / TREM", kPanItems, COUNT(kPanItems), 0, 0},
    [kMenuChorus]    = {"CHORUS", kChorusItems, COUNT(kChorusItems), 0, 0},
    [kMenuEq]        = {"EQ / COMB", kEqItems, COUNT(kEqItems), 0, 0},
    [kMenuUnison]    = {"UNISON", kUnisonItems, COUNT(kUnisonItems), 0, 0},
    [kMenuMidi]      = {"MIDI", kMidiItems, COUNT(kMidiItems), 0, 0},
    [kMenuPolyphony] = {"POLYPHONY", kPolyphonyItems, COUNT(kPolyphonyItems), 0, 0},
};

#define K(id, x, y, label, ink)                    {eSynthLibFrontKnob, id, x, y, 0, 0, label, NULL, ink, 0, eSynthLibFrontNothing, 0, 0}
#define DATA(place, x, y, label)                   {eSynthLibFrontEncoder, 0, x, y, 0, 0, label, NULL, WHITE, 0, eSynthLibFrontNothing, place, 0}
#define B(x, y, label, does, a, b)                 {eSynthLibFrontButton, 0, x, y, 0, PITCH_W, label, NULL, WHITE, 0, does, a, b}
#define P(id, x, y, label)                         {eSynthLibFrontButton, id, x, y, 0, PITCH_W, label, NULL, WHITE, 0, eSynthLibFrontProduct, 0, 0}
#define OFF(x, y, label)                           B(x, y, label, eSynthLibFrontNothing, 0, 0)
#define MENU(x, y, menu)                           B(x, y, "menu", eSynthLibFrontMenu, menu, 0)
#define PICK(x, y, label, group, value)            B(x, y, label, eSynthLibFrontSelect, group, value)
#define FILL(x, y, w, h, colour)                   {eSynthLibFrontPlate, 0, x, y, w, h, NULL, NULL, 0, colour, eSynthLibFrontNothing, 0, 0}
#define RULE(x1, y1, x2, y2)                       {eSynthLibFrontLine, 0, x1, y1, x2, y2, NULL, NULL, BLACK, 0, eSynthLibFrontNothing, 0, 2}
#define HEAD(x, y, label, ink)                     {eSynthLibFrontTextLeft, 0, x, y, 0, 6.5, label, NULL, ink, 0, eSynthLibFrontNothing, 0, 0}
#define SUB(x, y, label, ink)                      {eSynthLibFrontTextLeft, 0, x, y, 0, 5.5, label, NULL, ink, 0, eSynthLibFrontNothing, 0, 0}

// notes §1: x and y in one unit measured across the instrument, the same both ways
static const tSynthLibFrontPart kParts[] = {
    FILL(175, 0, 3075, 945, BODY),
    FILL(470, 20, 180, 112, PLATE),
    FILL(470, 480, 538, 186, PLATE),
    FILL(470, 676, 318, 252, PLATE),
    FILL(796, 676, 212, 252, PLATE),
    FILL(1018, 404, 322, 524, PLATE),
    FILL(1718, 404, 230, 524, PLATE),
    FILL(2074, 622, 86, 306, PLATE),
    FILL(2882, 172, 100, 180, PLATE),
    FILL(2778, 404, 230, 168, PLATE),   FILL(3018, 404, 218, 168, PLATE),
    FILL(2778, 580, 230, 166, PLATE),   FILL(3018, 580, 218, 166, PLATE),
    FILL(2778, 754, 230, 174, PLATE),   FILL(3018, 754, 218, 174, PLATE),
    RULE(451, 6, 451, 938),             RULE(451, 140, 1042, 140),     RULE(1042, 6, 1042, 358),   RULE(1202, 6, 1202, 358),
    RULE(451, 358, 3250, 358),          RULE(1354, 358, 1354, 938),    RULE(1964, 358, 1964, 938), RULE(1964, 576, 2762, 576),
    RULE(2454, 6, 2454, 358),           RULE(2762, 358, 2762, 938),    RULE(175, 590, 451, 590),

    // the left column
    {eSynthLibFrontText, 0, 313, 34, 0, 10.0, "Sn2Alike", NULL, WHITE, 0, eSynthLibFrontNothing, 0, 0},
    K(kKnobMaster, 313, 280, "master volume", WHITE),
    SUB(195, 612, "inputs", BLUE),
    OFF(313, 700, "menu"),

    // modes
    OFF(510, 62, "perf"),
    P(kPressProgram, 602, 62, "prog"),
    P(kPressFind, 694, 62, "find"),
    B(786, 62, "global", eSynthLibFrontMenu, kMenuGlobal, 0),
    B(878, 62, "undo", eSynthLibFrontUndo, 0, 0),
    P(kPressWrite, 970, 62, "write"),

    HEAD(474, 150, "Arpeggiator", PINK),
    MENU(510, 212, kMenuArp),
    B(602, 212, "on/off", eSynthLibFrontToggle, kSn2ParamArpOn, 0),
    B(694, 212, "latch", eSynthLibFrontToggle, kSn2ParamArpLatch, 0),
    B(602, 294, "mute", eSynthLibFrontToggle, kSn2ParamArpMute, 0),
    B(694, 294, "key sync", eSynthLibFrontToggle, kSn2ParamArpKeysync, 0),
    K(kKnobArpSpeed, 800, 250, "speed", PINK),
    K(kKnobArpGate, 956, 250, "gate time", PINK),

    HEAD(1052, 36, "Vocoder", PINK),
    OFF(1122, 112, "menu"),
    K(kKnobNone, 1122, 250, "balance", PINK),

    // the display
    B(1280, 130, "page -", eSynthLibFrontPage, 0, -1),
    B(1280, 240, "page +", eSynthLibFrontPage, 0, 1),
    {eSynthLibFrontText, 0, 1700, 36, 0, 6.5, "p o l y p h o n i c   s y n t h e s i s e r", NULL, WHITE, 0, eSynthLibFrontNothing, 0, 0},
    {eSynthLibFrontDisplay, 0, 1376, 96, 676, 222, NULL, NULL, 0, 0, eSynthLibFrontNothing, 0, 0},
    DATA(0, 2222, 96, NULL),
    DATA(1, 2222, 252, "data"),
    P(kPressBankUp, 2350, 66, "bank +"),
    P(kPressBankDown, 2350, 140, "bank -"),
    P(kPressProgUp, 2350, 214, "prog +"),
    P(kPressProgDown, 2350, 288, "prog -"),

    HEAD(2476, 36, "Part Edit", SKY),
    OFF(2515, 108, "1"),        OFF(2607, 108, "2"),        OFF(2699, 108, "3"),        OFF(2791, 108, "4"),
    OFF(2883, 108, "5"),        OFF(2975, 108, "6"),        OFF(3067, 108, "7"),        OFF(3159, 108, "8"),
    OFF(2515, 212, "tune"),     OFF(2607, 212, "velocity"), OFF(2699, 212, "output"),   OFF(2791, 212, "pedal"),
    B(2515, 294, "midi", eSynthLibFrontMenu, kMenuMidi, 0),
    B(2607, 294, "polyphony", eSynthLibFrontMenu, kMenuPolyphony, 0),
    OFF(2699, 294, "range"),    OFF(2791, 294, "special"),
    OFF(2932, 212, "solo"),     OFF(2932, 294, "mute"),
    K(kKnobNone, 3100, 250, "part level", SKY),

    // oscillators
    HEAD(474, 370, "Oscillators", ORANGE),
    MENU(510, 426, kMenuOsc1),
    OFF(602, 426, "solo"),      OFF(694, 426, "copy"),
    P(kPressUnison, 878, 426, "unison"),
    PICK(510, 520, "osc 1", kGroupOsc, 0),
    PICK(602, 520, "osc 2", kGroupOsc, 1),
    PICK(694, 520, "osc 3", kGroupOsc, 2),
    PICK(786, 520, "1*3", kGroupOsc, 3),
    PICK(878, 520, "2*3", kGroupOsc, 4),
    PICK(970, 520, "noise", kGroupOsc, 5),
    P(kPressSquare, 510, 608, "square"),
    P(kPressSaw, 602, 608, "saw"),
    P(kPressSpecial, 694, 608, "special"),
    B(786, 608, "fm", eSynthLibFrontToggle, kSn2ParamFm13, 0),
    B(878, 608, "fm", eSynthLibFrontToggle, kSn2ParamFm23, 0),
    B(970, 608, "fm", eSynthLibFrontToggle, kSn2ParamFmNoise, 0),
    SUB(482, 682, "tune", ORANGE),
    K(kKnobSemi, 548, 826, "semi", ORANGE),
    K(kKnobFine, 710, 826, "cents", ORANGE),
    SUB(806, 682, "voice control", ORANGE),
    MENU(836, 754, kMenuVoice),
    K(kKnobGlide, 932, 826, "portamento", ORANGE),

    {eSynthLibFrontText, 0, 1179, 412, 0, 5.5, "modulation", NULL, ORANGE, 0, eSynthLibFrontNothing, 0, 0},
    {eSynthLibFrontText, 0, 1074, 448, 0, 5.0, "to", NULL, ORANGE, 0, eSynthLibFrontNothing, 0, 0},
    {eSynthLibFrontText, 0, 1290, 448, 0, 5.0, "from", NULL, ORANGE, 0, eSynthLibFrontNothing, 0, 0},
    PICK(1074, 516, "mix", kGroupDest, kDestMix),
    PICK(1074, 602, "pitch", kGroupDest, kDestPitch),
    PICK(1074, 690, "width", kGroupDest, kDestWidth),
    PICK(1074, 778, "sync", kGroupDest, kDestSync),
    PICK(1074, 866, "hardness", kGroupDest, kDestHardness),
    K(kKnobLevel, 1182, 612, "level", ORANGE),
    K(kKnobMod, 1182, 806, "mod", ORANGE),
    PICK(1290, 516, "lfo 1", kGroupSource, 0),
    PICK(1290, 602, "lfo 2", kGroupSource, 1),
    PICK(1290, 690, "env 2", kGroupSource, 2),
    PICK(1290, 778, "env 3", kGroupSource, 3),
    PICK(1290, 866, "wheel", kGroupSource, 4),

    // filter
    HEAD(1376, 370, "Filter", BLUE),
    MENU(1403, 426, kMenuFilter),
    B(1495, 426, "12dB", eSynthLibFrontSet, kSn2ParamFilterSlope, 0),
    B(1587, 426, "18dB", eSynthLibFrontSet, kSn2ParamFilterSlope, 1),
    B(1679, 426, "24dB", eSynthLibFrontSet, kSn2ParamFilterSlope, 2),
    P(kPressFilterSpecial, 1403, 520, "special"),
    B(1495, 520, "low", eSynthLibFrontSet, kSn2ParamFilterType, 0),
    B(1587, 520, "band", eSynthLibFrontSet, kSn2ParamFilterType, 1),
    B(1679, 520, "high", eSynthLibFrontSet, kSn2ParamFilterType, 2),
    K(kKnobCutoff, 1456, 654, "frequency", BLUE),
    K(kKnobReso, 1630, 654, "resonance", BLUE),
    K(kKnobDrive, 1456, 826, "overdrive", BLUE),
    K(kKnobQ, 1630, 826, "Q norm", BLUE),
    SUB(1732, 414, "modulation", BLUE),
    K(kKnobFilterMod, 1802, 612, "freq", BLUE),
    K(kKnobResMod, 1802, 806, "reso", BLUE),
    PICK(1910, 516, "lfo 1", kGroupFilterSource, 0),
    PICK(1910, 602, "lfo 2", kGroupFilterSource, 1),
    PICK(1910, 690, "env 2", kGroupFilterSource, 2),
    PICK(1910, 778, "env 3", kGroupFilterSource, 3),
    PICK(1910, 866, "wheel", kGroupFilterSource, 4),

    // LFOs
    HEAD(1988, 370, "LFOs", GREEN),
    MENU(2022, 430, kMenuLfo1),
    PICK(2206, 430, "lfo 1", kGroupLfo, 0),
    PICK(2298, 430, "lfo 2", kGroupLfo, 1),
    P(kPressLfoSquare, 2114, 514, "square"),
    P(kPressLfoSaw, 2206, 514, "saw"),
    P(kPressLfoTri, 2298, 514, "tri"),
    P(kPressLfoHold, 2390, 514, "s/h"),
    K(kKnobLfoSpeed, 2528, 466, "speed", GREEN),
    K(kKnobLfoDelay, 2680, 466, "delay", GREEN),

    // envelopes
    HEAD(1988, 588, "Envelopes", GREEN),
    MENU(2020, 660, kMenuEnv),
    P(kPressMulti, 2020, 756, "multi"),
    P(kPressOverload, 2020, 852, "overload"),
    PICK(2116, 660, "env 1", kGroupEnv, 0),
    PICK(2116, 756, "env 2", kGroupEnv, 1),
    PICK(2116, 852, "env 3", kGroupEnv, 2),
    K(kKnobAttack, 2224, 672, "attack", GREEN),
    K(kKnobDecay, 2376, 672, "decay", GREEN),
    K(kKnobSustain, 2528, 672, "sustain", GREEN),
    K(kKnobRelease, 2680, 672, "release", GREEN),
    K(kKnobEnvDelay, 2224, 834, "delay", GREEN),
    K(kKnobVelocity, 2376, 834, "velocity", GREEN),
    K(kKnobTrack, 2528, 834, "track", GREEN),
    K(kKnobLevelProg, 2680, 834, "prog level", GREEN),

    // effects
    HEAD(2784, 370, "Effects", ROSE),
    SUB(2788, 410, "delay", ROSE),              MENU(2826, 506, kMenuDelay),      K(kKnobDelay, 2936, 488, NULL, ROSE),
    SUB(3028, 410, "distortion", ROSE),         MENU(3058, 506, kMenuDist),       K(kKnobDist, 3168, 494, NULL, ROSE),
    SUB(2788, 586, "reverb", ROSE),             MENU(2826, 682, kMenuReverb),     K(kKnobReverb, 2936, 664, NULL, ROSE),
    SUB(3028, 586, "pan/trem", ROSE),           MENU(3058, 682, kMenuPan),        K(kKnobPan, 3168, 664, NULL, ROSE),
    SUB(2788, 760, "chorus\nflanger\nphaser", ROSE), MENU(2826, 862, kMenuChorus), K(kKnobChorus, 2936, 842, NULL, ROSE),
    SUB(3028, 760, "EQ\ncomb filter", ROSE),    MENU(3058, 862, kMenuEq),
};
/* *INDENT-ON* */

// ---- What the chosen oscillator, envelope and LFO make of a control - notes §2 --------------------------------

static const uint32_t kSemi[kOscs]                    = {kSn2ParamOsc1Semitone, kSn2ParamOsc2Semitone, kSn2ParamOsc3Semitone, NONE, NONE, NONE};
static const uint32_t kFine[kOscs]                    = {kSn2ParamOsc1Fine, kSn2ParamOsc2Fine, kSn2ParamOsc3Fine, NONE, NONE, NONE};
static const uint32_t kShape[kOscs]                   = {kSn2ParamOscShape, kSn2ParamOsc2Shape, kSn2ParamOsc3Shape, NONE, NONE, NONE};

static const uint32_t kLevel[kDests][kOscs]           = {
    {kSn2ParamOscLevel,   kSn2ParamOsc2Level,  kSn2ParamOsc3Level,  kSn2ParamRing13, kSn2ParamRing23, kSn2ParamNoiseLevel },
    {NONE,                NONE,                NONE,                NONE,            NONE,            NONE                },
    {kSn2ParamPulseWidth, kSn2ParamOsc2Width,  kSn2ParamOsc3Width,  NONE,            NONE,            NONE                },
    {kSn2ParamOscSync,    kSn2ParamOsc2Sync,   kSn2ParamOsc3Sync,   NONE,            NONE,            NONE                },
    {kSn2ParamOscSoften,  kSn2ParamOsc2Soften, kSn2ParamOsc3Soften, NONE,            NONE,            kSn2ParamNoiseSoften},
};

#define NO_SOURCES    {NONE, NONE, NONE, NONE, NONE}
#define MIX_BY(o)      {kSn2Param ## o ## Lfo1Level, kSn2Param ## o ## Lfo2Level, kSn2Param ## o ## Env2Level, kSn2Param ## o ## Env3Level, kSn2Param ## o ## WheelLevel}
#define PITCH_BY(n)    {kSn2ParamOsc ## n ## Lfo1Pitch, kSn2ParamOsc ## n ## Lfo2Pitch, kSn2ParamOsc ## n ## PitchEnv2, kSn2ParamOsc ## n ## PitchEnv3, kSn2ParamOsc ## n ## WheelPitch}
#define WIDTH_BY(n)    {kSn2ParamOsc ## n ## Lfo1Width, kSn2ParamOsc ## n ## Lfo2Width, kSn2ParamOsc ## n ## WidthEnv2, kSn2ParamOsc ## n ## WidthEnv3, kSn2ParamOsc ## n ## WidthWheel}
#define SYNC_BY(n)     {kSn2ParamOsc ## n ## SyncLfo1, kSn2ParamOsc ## n ## SyncLfo2, kSn2ParamOsc ## n ## SyncEnv2, kSn2ParamOsc ## n ## SyncEnv3, kSn2ParamOsc ## n ## SyncWheel}
#define HARD_BY(n)     {kSn2ParamOsc ## n ## HardLfo1, kSn2ParamOsc ## n ## HardLfo2, kSn2ParamOsc ## n ## SoftenEnv2, kSn2ParamOsc ## n ## HardEnv3, kSn2ParamOsc ## n ## HardWheel}

static const uint32_t kDepth[kDests][kOscs][kSources] = {
    {MIX_BY(Osc1), MIX_BY(Osc2), MIX_BY(Osc3), MIX_BY(Ring13), MIX_BY(Ring23), MIX_BY(Noise)},
    {PITCH_BY(1),  PITCH_BY(2),  PITCH_BY(3),  NO_SOURCES,     NO_SOURCES,     NO_SOURCES   },
    {WIDTH_BY(1),  WIDTH_BY(2),  WIDTH_BY(3),  NO_SOURCES,     NO_SOURCES,     NO_SOURCES   },
    {SYNC_BY(1),   SYNC_BY(2),   SYNC_BY(3),   NO_SOURCES,     NO_SOURCES,     NO_SOURCES   },
    {
        HARD_BY(1), HARD_BY(2), HARD_BY(3), NO_SOURCES, NO_SOURCES,
        {
            kSn2ParamNoiseHardLfo1, kSn2ParamNoiseHardLfo2, kSn2ParamNoiseHardEnv2, kSn2ParamNoiseHardEnv3, kSn2ParamNoiseHardWheel
        }
    },
};

static const uint32_t kCutoffBy[kSources]             = {kSn2ParamLfo1Cutoff, kSn2ParamLfo2Cutoff, kSn2ParamEnv2Cutoff, kSn2ParamEnv3Cutoff, kSn2ParamWheelCutoff};
static const uint32_t kResBy[kSources]                = {kSn2ParamResLfo1, kSn2ParamResLfo2, kSn2ParamResEnv2, kSn2ParamResEnv3, kSn2ParamWheelResonance};

// attack, decay, sustain, release, delay, velocity, track
static const uint32_t kEnvs[3][7]                     = {
    {kSn2ParamAmpAttack,  kSn2ParamAmpDecay,  kSn2ParamAmpSustain,  kSn2ParamAmpRelease,  NONE,               kSn2ParamAmpVelocity,  kSn2ParamAmpKeyTime },
    {kSn2ParamEnv2Attack, kSn2ParamEnv2Decay, kSn2ParamEnv2Sustain, kSn2ParamEnv2Release, kSn2ParamEnv2Delay, kSn2ParamEnv2Velocity, kSn2ParamEnv2KeyTime},
    {kSn2ParamEnv3Attack, kSn2ParamEnv3Decay, kSn2ParamEnv3Sustain, kSn2ParamEnv3Release, kSn2ParamEnv3Delay, kSn2ParamEnv3Velocity, kSn2ParamEnv3KeyTime},
};

static uint32_t knob(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)user;
    (void)values;
    int32_t osc = group[kGroupOsc];
    int32_t lfo = group[kGroupLfo];

    switch (id) {
        case kKnobSemi:      return kSemi[osc];

        case kKnobFine:      return kFine[osc];

        case kKnobLevel:     return kLevel[group[kGroupDest]][osc];

        case kKnobMod:       return kDepth[group[kGroupDest]][osc][group[kGroupSource]];

        case kKnobFilterMod: return kCutoffBy[group[kGroupFilterSource]];

        case kKnobResMod:    return kResBy[group[kGroupFilterSource]];

        case kKnobLfoSpeed:  return (lfo == 0) ? kSn2ParamLfo1Speed : kSn2ParamLfo2Speed;

        case kKnobLfoDelay:  return (lfo == 0) ? kSn2ParamLfo1Delay : kSn2ParamLfo2Delay;

        case kKnobAttack:
        case kKnobDecay:
        case kKnobSustain:
        case kKnobRelease:
        case kKnobEnvDelay:
        case kKnobVelocity:
        case kKnobTrack:     return kEnvs[group[kGroupEnv]][id - kKnobAttack];

        case kKnobLevelProg: return kSn2ParamVolume;

        case kKnobMaster:    return kSn2ParamMaster;

        case kKnobArpSpeed:  return kSn2ParamArpSync;

        case kKnobArpGate:   return kSn2ParamArpGate;

        case kKnobGlide:     return kSn2ParamGlideTime;

        case kKnobCutoff:    return kSn2ParamCutoff;

        case kKnobReso:      return kSn2ParamResonance;

        case kKnobDrive:     return kSn2ParamFilterDrive;

        case kKnobQ:         return kSn2ParamFilterQ;

        case kKnobDelay:     return kSn2ParamDelaySend;

        case kKnobDist:      return kSn2ParamDistLevel;

        case kKnobReverb:    return kSn2ParamReverbSend;

        case kKnobPan:       return kSn2ParamPanDepth;

        case kKnobChorus:    return kSn2ParamChorusSend;

        default:             return NONE;
    }
}

static int32_t step(const double * values, uint32_t id) {
    return (int32_t)lround(values[id] * gSn2Params[id].stepCount);
}

// Envs Trig counts the envelopes that do not retrigger: 1 for ENV 3, 2 for ENV 2, 4 for ENV 1
static int32_t multi_bit(const int32_t * group) {
    return 4 >> group[kGroupEnv];
}

static void press(void * user, uint32_t id, const int32_t * group, const double * values) {
    uint32_t shape = kShape[group[kGroupOsc]];
    uint32_t lfo   = (group[kGroupLfo] == 0) ? kSn2ParamLfo1Shape : kSn2ParamLfo2Shape;

    switch (id) {
        case kPressFind:     preset_panel_load_browser();
            break;
        case kPressWrite:    preset_panel_store_browser();
            break;
        case kPressBankUp:   preset_panel_step_bank(1);
            break;
        case kPressBankDown: preset_panel_step_bank(-1);
            break;
        case kPressProgUp:   preset_panel_step(1);
            break;
        case kPressProgDown: preset_panel_step(-1);
            break;

        case kPressSquare:
        case kPressSaw:

            if (shape != NONE) {
                synthlib_front_panel_set_step(user, shape, (id == kPressSaw) ? 0 : 1);
            }
            break;

        case kPressSpecial:   // notes §3: goes round the rest of the list

            if (shape != NONE) {
                synthlib_front_panel_set_step(user, shape, ((step(values, shape) >= 2) && (step(values, shape) < gSn2Params[shape].stepCount)) ? (step(values, shape) + 1) : 2);
                synthlib_front_panel_show("OSC SPECIAL", &(tSynthLibFrontItem){shape, NULL, NULL}, 1);
            }
            break;

        case kPressFilterSpecial:
        {
            const tSynthLibFrontItem shown[] = {{kSn2ParamFilterType, "Filter type", NULL}, {kSn2ParamFilterWidth, "Filter width", NULL}};
            int32_t                  now     = step(values, kSn2ParamFilterType);

            synthlib_front_panel_set_step(user, kSn2ParamFilterType, ((now >= 3) && (now < gSn2Params[kSn2ParamFilterType].stepCount)) ? (now + 1) : 3);
            synthlib_front_panel_show("FILTER SPECIAL", shown, 2);
            break;
        }
        case kPressLfoSquare:
        case kPressLfoSaw:
        case kPressLfoTri:
        case kPressLfoHold:  synthlib_front_panel_set_step(user, lfo, (int32_t)(id - kPressLfoSquare));
            break;
        case kPressMulti:    synthlib_front_panel_set_step(user, kSn2ParamEnvTrigger, step(values, kSn2ParamEnvTrigger) ^ multi_bit(group));
            break;
        case kPressOverload: synthlib_front_panel_open_menu(kMenuGlobal);
            break;
        case kPressProgram:  synthlib_front_panel_close();   // back to the program's name
            break;
        case kPressUnison:   synthlib_front_panel_open_menu(kMenuUnison);
            break;
        default:             break;
    }
}

static bool lit(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)user;
    uint32_t shape = kShape[group[kGroupOsc]];
    uint32_t lfo   = (group[kGroupLfo] == 0) ? kSn2ParamLfo1Shape : kSn2ParamLfo2Shape;

    switch (id) {
        case kPressProgram:       return true;

        case kPressSquare:        return (shape != NONE) && (step(values, shape) == 1);

        case kPressSaw:           return (shape != NONE) && (step(values, shape) == 0);

        case kPressSpecial:       return (shape != NONE) && (step(values, shape) >= 2);

        case kPressFilterSpecial: return step(values, kSn2ParamFilterType) >= 3;

        case kPressLfoSquare:
        case kPressLfoSaw:
        case kPressLfoTri:
        case kPressLfoHold:       return step(values, lfo) == (int32_t)(id - kPressLfoSquare);

        case kPressMulti:         return (step(values, kSn2ParamEnvTrigger) & multi_bit(group)) == 0;

        case kPressOverload:      return sn2_draw_clip();

        case kPressUnison:        return step(values, kSn2ParamUnison) > 0;

        default:                  return false;
    }
}

const tSynthLibFrontPanel gSn2FrontPanel = {
    .x             =     13.0, .y            =         211.0, .originX       =    175.0, .scaleX         =        0.2452, .scaleY = 0.2452,
    .parts         = kParts,   .count        = COUNT(kParts), .menus         = kMenus,
    .knobSize      =     18.0, .buttonW      =           8.0, .buttonH       =      8.0, .ledSize        =           3.0, .textH  =    5.0,
    .fillTop       =    101.0, .fillBottom   =         552.0, .buttonLegendW =     21.5,
    .roundButtons  = true,
    .knobColour    = 0x6A6E76, .buttonColour =      0x3A3C42, .litColour     = 0xE8104C, .dimInk         =      0x8698B8,
    .displayColour = 0x0E9BE0, .displayInk   =      0xFFFFFF, .displayValues =        2, .displayColumns = false,
    .shiftGroup    =       -1,
    .knob          = knob,     .press        = press,         .lit           = lit,      .rest           = sn2_draw_rest,
};
