/*
 * ProphAlike - the instrument's front panel, as the PANEL tab.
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
// The instrument's own front panel, as the PANEL page.
// Notes: Docs/code-notes/prophFrontPanel.md - "// notes §k" refers there.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "prophFrontPanel.h"
#include "prophDraw.h"
#include "prophParams.h"
#include "prophPatch.h"

#define COUNT(a)    ((uint32_t)(sizeof(a) / sizeof((a)[0])))
#define NONE              SYNTHLIB_FRONT_NONE
#define OWN               SYNTHLIB_FRONT_OWN
#define FIELDS            (5)
#define BLOCKS            (5)
#define SECTIONS          (10)
#define ENTRY_LEN         (8)
#define PATTERNS          (10)
#define FIXED_PATTERNS    (5)      // UP, DOWN, ALT1, ALT2 and RANDOM have no steps of their own
#define PE_SETS           (4)
#define BANK              (64)
#define LOWEST_KEY        (48)
#define WHITE_KEYS        (22)
#define OCTAVES           (3)      // the OCTAVE keys' reach, either way
#define NOTICE_S          (2.0)
#define BLINK_HZ          (2.5)
#define SPEED_LOW         (40.0)   // the SPEED knob's scale, beats a minute
#define SPEED_HIGH        (240.0)

#define SCALE             (1.109)  // notes §1: millimetres to the canvas
#define PANEL_X           (8.5)
#define PANEL_Y           (346.8)
#define PANEL_LEFT        (-175.0)
#define BODY              (0x8B8D90)
#define BODY_DARK         (0x77797D)
#define BODY_LIGHT        (0xA3A6AA)
#define WELL              (0x5A5C60)
#define PLATE             (0x45474B)
#define SILVER            (0xB9BCC0)
#define INK               (0x17181A)
#define PALE              (0xE4E5E2)
#define FAINT             (0x55575B)
#define BLUE              (0x2B3F92)
#define RIBBON            (0x3F4650)

enum {
    kKnobPe     = 0,               // to 4: the five under the display
    kKnobVolume = FIELDS,
    kKnobSpeed
};
enum {
    kPressUpper = 0,               // A/OSC and on, ten
    kPressLower = SECTIONS,        // UP/0 and on, ten
    kPressWrite = kPressLower + PATTERNS,
    kPressMode,
    kPressCompare,
    kPressDigits,
    kPressPageLeft,
    kPressPageRight,
    kPressCursorLeft,
    kPressCursorRight,
    kPressDown,
    kPressUp,
    kPressEnter,
    kPressExit,
    kPressPattern,
    kPressArpOctave,
    kPressLatch,
    kPressHold,
    kPressOctaveDown,
    kPressOctaveUp,
    kLedPerformance,
    kLedEdit,
    kLedPatterns,
    kLedPrograms,
    kLedArpOctave,                 // and two more, for 4, 3 and 2
    kLedLatch = kLedArpOctave + 3, // both, key sync, latch
    kLedSpeed = kLedLatch + 3
};
enum {
    kMoveWheel1 = 0,
    kMoveWheel2,
    kMoveWheel3,
    kMoveRibbon
};
enum {                             // the bank keys, in performance mode
    kUpperA = 0,
    kUpperB,
    kUpperCard,
    kUpperIntPat,
    kUpperCardPat,
    kUpperPe,
    kUpperPeDefine = kUpperPe + PE_SETS
};
enum {
    kSectionOsc = 0,
    kSectionPe  = SECTIONS,        // the define modes, after the ten of Edit mode
    kSectionPattern
};

// notes §3: a page of the display is a title and up to five fields, the knobs' own order
typedef struct {
    const char *       title;
    tSynthLibFrontItem item[FIELDS];
} tFields;

// one of a menu page's choices: pages, and for an oscillator its model's after them
typedef struct {
    const char *    label;
    const tFields * pages;
    uint32_t        count;
} tBlock;

typedef enum {
    eEntryPage = 0,
    eEntryMenu,
    eEntryName                     // the sound's name, edited in place
} tEntryKind;

typedef struct {
    tEntryKind      kind;
    const char *    title;         // a menu's
    const tFields * page;
    tBlock          block[BLOCKS];
} tEntry;

typedef struct {
    const tEntry * entries;
    uint32_t       count;
} tSection;

/* *INDENT-OFF* */   // hand-aligned: a row is a page of the display
#define P(id)       kProphP ## id
#define LAST(id)    {id, NULL, NULL}
#define GAP         {NONE, NULL, NULL}

// notes §3
static const tFields kOscSetPage[]    = {{"OSC-cmn1[Oscillator Set]", {{P(OSCSet), "SET", NULL}, GAP, GAP, GAP, GAP}}};
static const tFields kPitchEgLevel[]  = {{"OSC-cmn2[PitchEG Level]", {{P(PitchEGStartLevel), "StaL", NULL}, {P(PitchEGAttackLevel), "AtkL", NULL}, {P(PitchEGBreakPoint), "BrkL", NULL}, GAP, {P(PitchEGReleaseLevel), "RlsL", NULL}}}};
static const tFields kPitchEgTime[]   = {{"OSC-cmn3[PitchEG Time]", {GAP, {P(PitchEGAttackTime), "AtkT", NULL}, {P(PitchEGDecayTime), "DcyT", NULL}, {P(PitchEGSlopeTime), "SlpT", NULL}, {P(PitchEGReleaseTime), "RlsT", NULL}}}};
static const tFields kPitchEgCtrl[]   = {{"OSC-cmn4[PitchEG Ctrl]", {{P(PitchEGKBDTRKLevel), "LKTr", NULL}, {P(PitchEGKBDTRKTime), "TKTr", NULL}, {P(PitchEGVelocityControlLevel), "LVel", NULL}, {P(PitchEGVelocityControlTime), "TVel", NULL}, GAP}}};
static const tFields kPitchBend[]     = {{"OSC-cmn5[Pitch Bend]", {{P(PitchBenderIntensityPlusX), "(+)", NULL}, {P(PitchBenderStepPlusX), "+Stp", NULL}, {P(PitchBenderIntensityMinusX), "(-)", NULL}, {P(PitchBenderStepMinusX), "-Stp", NULL}, {P(AfterTouchBending), "ATch", NULL}}}};
static const tFields kPortamento[]    = {{"OSC-cmn6[Portamento]", {{P(PortamentoFingeredMode), "", NULL}, {P(PortamentoTime), "Time", NULL}, {P(PortamentoTimeVelocityControl), "TVel", NULL}, GAP, GAP}}};

#define OSC_PITCH(n) \
    {"OSC" #n "-1[Basic Pitch]", {{kProphParamOsc ## n ## Octave, "Oct", NULL}, {kProphParamOsc ## n ## Semitone, "Semi", NULL}, {kProphParamOsc ## n ## Fine, "Fine", NULL}, {P(OSC ## n ## FrequencyOffset), "Ofst", NULL}, GAP}}, \
    {"OSC" #n "-2[Pitch Modulation]", {GAP, {P(OSC ## n ## PitchModSrource), "", NULL}, {P(OSC ## n ## PitchModIntensity), "Int", NULL}, GAP, GAP}}, \
    {"OSC" #n "-3[Pitch Slope]", {{P(OSC ## n ## PitchSlopeLowKey), "LK", NULL}, {P(OSC ## n ## PitchSlopeHighKey), "HK", NULL}, {P(OSC ## n ## PitchSlopeLowerSlope), "LI", NULL}, {P(OSC ## n ## PitchSlopeHigherSlope), "HI", NULL}, GAP}}, \
    {"OSC" #n "-4[Pitch Mod LFO]", {{P(OSC ## n ## PitchModLFO), "", NULL}, {P(OSC ## n ## PitchModLFOIntensity), "Int", NULL}, {P(OSC ## n ## PitchModLFOIntATControl), "ATch", NULL}, {P(OSC ## n ## PitchModLFOIntCCn1Control), "CC#1", NULL}, GAP}}
#define STD(n, wave, edge, level, ramp, form) \
    {"OSC" #n "-5[STD WaveLevel]", {{wave, "", NULL}, {edge, "Edge", NULL}, {level, "Lvl", NULL}, {ramp, "Ramp", NULL}, GAP}}, \
    {"OSC" #n "-6[STD Wave Form]", {{form, "Form", NULL}, {P(Osc ## n ## StdOSCWaveFormModLFO), "", NULL}, {P(Osc ## n ## StdOSCWaveFormModLFOIntensity), "Int", NULL}, {P(Osc ## n ## StdOSCWaveFormModSource), "", NULL}, {P(Osc ## n ## StdOSCWaveFormModIntensity), "Int", NULL}}}
#define COMB(n) \
    {"OSC" #n "-5[COMB Input]", {{P(Osc ## n ## CombFilterOSCNoiseLevel), "NoiseL", NULL}, {P(Osc ## n ## CombFilterOSCInputWaveForm), "Wave", NULL}, {P(Osc ## n ## CombFilterOSCInputWaveLevel), "Lvl", NULL}, {P(Osc ## n ## CombFilterOSCInputGain), "InGain", NULL}, GAP}}, \
    {"OSC" #n "-6[COMB Feedback]", {{P(Osc ## n ## CombFilterOSCCombFilterFeedback), "Fback", NULL}, {P(Osc ## n ## CombFilterOSCFeedbackModEG), "", NULL}, {P(Osc ## n ## CombFilterOSCFeedbackModEGIntensity), "Int", NULL}, {P(Osc ## n ## CombFilterOSCFeedbackModSource), "", NULL}, {P(Osc ## n ## CombFilterOSCFeedbackModIntensity), "Int", NULL}}}, \
    {"OSC" #n "-7[COMB Loop LPF Fc]", {{P(Osc ## n ## CombFilterOSCLoopLPFFrequency), "Fc", NULL}, GAP, GAP, GAP, GAP}}
#define VPM(n) \
    {"OSC" #n "-5[VPM Carrier Wave]", {{P(Osc ## n ## VPMOSCCarrierWave), "Wave", NULL}, GAP, GAP, GAP, GAP}}, \
    {"OSC" #n "-6[VPM Carrier]", {{P(Osc ## n ## VPMOSCCarrierLevel), "CLvl", NULL}, {P(Osc ## n ## VPMOSCCarrierLevelModEG), "", NULL}, {P(Osc ## n ## VPMOSCCarrierLevelModEGIntensity), "Int", NULL}, {P(Osc ## n ## VPMOSCCarrierLevelModSource), "", NULL}, {P(Osc ## n ## VPMOSCCarrierLevelModIntensity), "Int", NULL}}}, \
    {"OSC" #n "-7[VPM CariShape]", {{P(Osc ## n ## VPMOSCCarrierTableShape), "WShap", NULL}, {P(Osc ## n ## VPMOSCCarrierTableShapeModLFO), "", NULL}, {P(Osc ## n ## VPMOSCCarrierTableShapeModLFOIntensity), "Int", NULL}, {P(Osc ## n ## VPMOSCCarrierTableShapeModSource), "", NULL}, {P(Osc ## n ## VPMOSCCarrierTableShapeModIntensity), "Int", NULL}}}, \
    {"OSC" #n "-8[VPM Feedback Gain]", {{P(Osc ## n ## VPMOSCCarrierFeedbackGain), "Gain", NULL}, GAP, GAP, GAP, GAP}}, \
    {"OSC" #n "-9[VPM Modulator Pitch]", {{P(Osc ## n ## VPMOSCModulatorFrequencySemiTone), "Semi", NULL}, {P(Osc ## n ## VPMOSCModulatorFrequencyFineTune), "Fine", NULL}, {P(Osc ## n ## VPMOSCModulatorPitchKeyboardTrack), "KTr", NULL}, {P(Osc ## n ## VPMOSCModulatorPitchModSource), "", NULL}, {P(Osc ## n ## VPMOSCModulatorPitchModIntensity), "Int", NULL}}}, \
    {"OSC" #n "-10[VPM Modulator]", {{P(Osc ## n ## VPMOSCModulatorWave), "Wave", NULL}, {P(Osc ## n ## VPMOSCModulatorLevel), "Lvl", NULL}, GAP, GAP, GAP}}, \
    {"OSC" #n "-11[VPM Mod Level]", {{P(Osc ## n ## VPMOSCModulatorLevelModEG), "", NULL}, {P(Osc ## n ## VPMOSCModulatorLevelModEGInt), "Int", NULL}, {P(Osc ## n ## VPMOSCModulatorLevelModEGIntKTrk), "KTr", NULL}, {P(Osc ## n ## VPMOSCModulatorLevelModSource), "", NULL}, {P(Osc ## n ## VPMOSCModulatorLevelModIntensity), "Int", NULL}}}
#define WIND(name, Kind) \
    {"OSC1-5[" name " Type]", {{P(Osc1 ## Kind ## OSCInstrumentType), "", NULL}, {P(Osc1 ## Kind ## OSCSmoothBendingController), "Bnd", NULL}, {P(Osc1 ## Kind ## OSCSmoothBendingIntensity), "Int", NULL}, {P(Osc1 ## Kind ## OSCSmoothBendingDirection), "", NULL}, GAP}}, \
    {"OSC1-6[" name " PressureEG]", {{P(Osc1 ## Kind ## OSCPressureEG), "", NULL}, {P(Osc1 ## Kind ## OSCPressureEGIntensity), "Int", NULL}, {P(Osc1 ## Kind ## OSCPressureEGIntModSource), "", NULL}, {P(Osc1 ## Kind ## OSCPressureEGIntModIntensity), "Int", NULL}, {P(Osc1 ## Kind ## OSCNoiseLevel), "Noise", NULL}}}, \
    {"OSC1-7[" name " PressureMod]", {{P(Osc1 ## Kind ## OSCPressureLFO), "", NULL}, {P(Osc1 ## Kind ## OSCPressureLFOIntensity), "Int", NULL}, {P(Osc1 ## Kind ## OSCPressureModSource), "", NULL}, {P(Osc1 ## Kind ## OSCPressureModIntensity), "Int", NULL}, GAP}}
#define ONE_STD     STD(1, kProphParamStdWave, kProphParamStdEdge, kProphParamStdWaveLevel, kProphParamStdRampLevel, kProphParamStdWaveForm)
#define TWO_STD     STD(2, P(Osc2StdOSCWaveSelect), P(Osc2StdOSCWaveEdge), P(Osc2StdOSCWaveLevel), P(Osc2StdOSCRampWaveLevel), P(Osc2StdOSCWaveForm))

static const tFields kStd1[]   = {OSC_PITCH(1), ONE_STD};
static const tFields kStd2[]   = {OSC_PITCH(2), TWO_STD};
static const tFields kComb1[]  = {OSC_PITCH(1), COMB(1)};
static const tFields kComb2[]  = {OSC_PITCH(2), COMB(2)};
static const tFields kVpm1[]   = {OSC_PITCH(1), VPM(1)};
static const tFields kVpm2[]   = {OSC_PITCH(2), VPM(2)};
static const tFields kBrass[]  = {
    OSC_PITCH(1), WIND("Brass", Brass),
    {"OSC1-8[Brass Lip]", {{P(Osc1BrassOSCLipCharactor), "CHRC", NULL}, GAP, {P(Osc1BrassOSCLipCharactorModSource), "", NULL}, {P(Osc1BrassOSCLipCharactorModIntensity), "Int", NULL}, GAP}},
    {"OSC1-9[Brass Bell]", {GAP, {P(Osc1BrassOSCBellType), "Type", NULL}, {P(Osc1BrassOSCBellTone), "Tone", NULL}, {P(Osc1BrassOSCBellResonance), "Reso", NULL}, GAP}},
};
static const tFields kReed[]   = {
    OSC_PITCH(1), WIND("Reed", Reed),
    {"OSC1-8[Reed Reed Mod]", {GAP, {P(Osc1ReedOSCReedModSource), "", NULL}, {P(Osc1ReedOSCReedModIntensity), "Int", NULL}, GAP, GAP}},
};
static const tFields kPluck[]  = {
    OSC_PITCH(1),
    {"OSC1-5[Pluck Attack]", {{P(Osc1PluckOSCAttackLevel), "Lvl", NULL}, {P(Osc1PluckOSCAttackLevelVelocityControl), "LVel", NULL}, GAP, {P(Osc1PluckOSCAttackNoiseLevel), "NBal", NULL}, {P(Osc1PluckOSCAttackNoiseLevelVelControl), "NVel", NULL}}},
    {"OSC1-6[Pluck Noise Filter]", {{P(Osc1PluckOSCAttackNoiseFilterType), "", NULL}, {P(Osc1PluckOSCAttackNoiseFilterFc), "Fc", NULL}, {P(Osc1PluckOSCAttackNoiseFilterFcVelCtl), "Vel", NULL}, {P(Osc1PluckOSCAttackNoiseFilterResonance), "Reso", NULL}, GAP}},
    {"OSC1-7[Pluck AttackCurve]", {{P(Osc1PluckOSCAttackCurveUp), "Up", NULL}, {P(Osc1PluckOSCAttackCurveUpVelocityCtl), "UVel", NULL}, {P(Osc1PluckOSCAttackCurveDown), "Down", NULL}, {P(Osc1PluckOSCAttackCurveDownVelocityCtl), "DVel", NULL}, {P(Osc1PluckOSCAttackEdge), "Edge", NULL}}},
    {"OSC1-8[Pluck StringPosition]", {{P(Osc1PluckOSCStringPosition), "Posi", NULL}, {P(Osc1PluckOSCStringPositionVelocityCtl), "PVel", NULL}, {P(Osc1PluckOSCStringPositionModSource), "", NULL}, {P(Osc1PluckOSCStringPositionModIntensity), "Int", NULL}, GAP}},
    {"OSC1-9[Pluck String Loss]", {{P(Osc1PluckOSCStringLoss), "Loss", NULL}, {P(Osc1PluckOSCStringLossKeyboardTrack), "KTr", NULL}, {P(Osc1PluckOSCStringLossModSource), "", NULL}, {P(Osc1PluckOSCStringLossModIntensity), "Int", NULL}, GAP}},
    {"OSC1-10[Pluck Inharmonicity]", {{P(Osc1PluckOSCInharmonicityAmount), "Amount", NULL}, GAP, {P(Osc1PluckOSCInharmonicityKeyboardTrack), "KTr", NULL}, GAP, GAP}},
    {"OSC1-11[Pluck Decay&Release]", {{P(Osc1PluckOSCDecay), "Dcy", NULL}, {P(Osc1PluckOSCDecayKeyboardTrack), "DKTr", NULL}, GAP, {P(Osc1PluckOSCRelease), "Rls", NULL}, {P(Osc1PluckOSCReleaseKeyboardTrack), "RKTr", NULL}}},
};
static const tFields kMod2[]   = {
    OSC_PITCH(2),
    {"OSC2-5[MOD OSC Type]", {{P(Osc2ModOSCModulationType), "", NULL}, {P(Osc2ModOSCInputSelect), "Input", NULL}, {P(Osc2ModOSCRingCarrierSelect), "Ring", NULL}, {P(Osc2ModOSCCrossCarrierSelect), "Cross", NULL}, GAP}},
    {"OSC2-6[MOD Cross Mod]", {{P(Osc2ModOSCCrossModulationDepth), "Depth", NULL}, {P(Osc2ModOSCCrossModDepthModEG), "", NULL}, {P(Osc2ModOSCCrossModDepthModEGIntensity), "Int", NULL}, {P(Osc2ModOSCCrossModDepthModSource), "", NULL}, {P(Osc2ModOSCCrossModDepthModIntensity), "Int", NULL}}},
    {"OSC2-7[MOD Sync]", {{P(Osc2ModOSCSyncSlaveWaveSelect), "SlvWave", NULL}, {P(Osc2ModOSCSyncModulatorShape), "Edge", NULL}, GAP, GAP, GAP}},
};
static const tFields kSubOsc[] = {{"SUBOSC-1[Sub OSC]", {{P(SubOSCPitchSource), "", NULL}, {P(SubOSCRelativeSemiTone), "Semi", NULL}, {P(SubOSCRelativeFineTune), "Fine", NULL}, {P(SubOSCWaveForm), "Wave", NULL}, GAP}}};
static const tFields kNoise[]  = {{"NOISE-1[NoiseGenerator]", {{P(NoiseLPFFrequency), "Fc", NULL}, {P(NoiseLPFFrequencyKBDTRK), "KTr", NULL}, GAP, GAP, GAP}}};

#define SHAPE(n) \
    {"WS" #n "-1[Input Gain]", {{P(OSC ## n ## WaveShapeInputGain), "Gain", NULL}, GAP, {P(OSC ## n ## WaveShapeInputGainModSource), "", NULL}, {P(OSC ## n ## WaveShapeInputGainModIntensity), "Int", NULL}, GAP}}, \
    {"WS" #n "-2[Input Offset]", {{P(OSC ## n ## WaveShapeInputOffset), "Ofst", NULL}, GAP, GAP, GAP, GAP}}, \
    {"WS" #n "-3[Fback & XLoop]", {{P(OSC ## n ## WaveShapeFeedbackLevel), "Feedback", NULL}, GAP, {P(OSC ## n ## WaveShapeCrossLoopLevel), "CrossLoop", NULL}, GAP, GAP}}, \
    {"WS" #n "-4[Wave Shape]", {{P(OSC ## n ## WaveShapeTableSelect), "Tb", NULL}, {P(OSC ## n ## WaveShape), "Shp", NULL}, {P(OSC ## n ## WaveShapeModSource), "", NULL}, {P(OSC ## n ## WaveShapeModIntensity), "Int", NULL}, GAP}}, \
    {"WS" #n "-5[Output]", {{P(OSC ## n ## WaveShapeOutputGain), "OutputGain", NULL}, GAP, {P(OSC ## n ## WaveShapeThruGain), "ThruGain", NULL}, GAP, GAP}}
static const tFields kShape1[] = {SHAPE(1)};
static const tFields kShape2[] = {SHAPE(2)};

#define SEND(n, name, level, Id) \
    {"MIX-" #n "[" name "]", {{level, "Lvl", NULL}, GAP, {P(Id ## LevelModSource), "", NULL}, {P(Id ## LevelModIntensity), "Int", NULL}, GAP}}
static const tFields kMixer[]  = {
    SEND(1, "OSC1 > OUT1", kProphParamOsc1Mix, OSC1MixerOutput1),
    SEND(2, "OSC1 > OUT2", P(OSC1MixerOutput2Level), OSC1MixerOutput2),
    SEND(3, "OSC2 > OUT1", P(OSC2MixerOutput1Level), OSC2MixerOutput1),
    SEND(4, "OSC2 > OUT2", P(OSC2MixerOutput2Level), OSC2MixerOutput2),
    SEND(5, "SUBOSC > OUT1", P(SubOSCMixerOutput1Level), SubOSCMixerOutput1),
    SEND(6, "SUBOSC > OUT2", P(SubOSCMixerOutput2Level), SubOSCMixerOutput2),
    SEND(7, "NOISE > OUT1", P(NoiseMixerOutput1Level), NoiseMixerOutput1),
    SEND(8, "NOISE > OUT2", P(NoiseMixerOutput2Level), NoiseMixerOutput2),
    SEND(9, "Feedback > OUT1", P(FeedbackMixerOutput1Level), FeedbackMixerOutput1),
    SEND(10, "Feedback > OUT2", P(FeedbackMixerOutput2Level), FeedbackMixerOutput2),
};

#define FILTER(n, type, trim, cutoff, reso) \
    {"FL" #n "-1[Type & Input]", {{type, "Type", NULL}, GAP, {trim, "InputTrim", NULL}, GAP, GAP}}, \
    {"FL" #n "-2[Cutoff]", {{cutoff, "Fc", NULL}, GAP, {P(Filter ## n ## CutoffFrequencyModEG), "", NULL}, {P(Filter ## n ## CutoffFrequencyModEGInt), "Int", NULL}, GAP}}, \
    {"FL" #n "-3[Resonance]", {{reso, "Reso", NULL}, GAP, {P(Filter ## n ## ResonanceModSource), "", NULL}, {P(Filter ## n ## ResonanceModIntensity), "Int", NULL}, GAP}}, \
    {"FL" #n "-4[Fc Kbd Trk]", {{P(Filter ## n ## CutoffFrequencyKBDTRKLowKey), "LK", NULL}, {P(Filter ## n ## CutoffFrequencyKBDTRKHighKey), "HK", NULL}, {P(Filter ## n ## CutoffFrequencyKBDTRKLowerIntensity), "LInt", NULL}, {P(Filter ## n ## CutoffFrequencyKBDTRKHigherIntensity), "HInt", NULL}, GAP}}, \
    {"FL" #n "-5[Fc Modulation]", {{P(Filter ## n ## CutoffFrequencyModLFO), "", NULL}, {P(Filter ## n ## CutoffFrequencyModLFOInt), "Int", NULL}, GAP, {P(Filter ## n ## CutoffFrequencyModSource), "", NULL}, {P(Filter ## n ## CutoffFrequencyModIntensity), "Int", NULL}}}
static const tFields kRouting[] = {{"FLT-1[Filter Routing]", {{P(FilterRouting), "Route", NULL}, GAP, GAP, GAP, GAP}}};
static const tFields kFilter1[] = {FILTER(1, kProphParamFilterType, kProphParamFilterTrim, kProphParamCutoff, kProphParamResonance)};
static const tFields kFilter2[] = {FILTER(2, P(Filter2FilterType), P(Filter2InputTrim), P(Filter2CutoffFrequency), P(Filter2Resonance))};

#define AMP(n) \
    {"AMP" #n "-1[Amplitude]", {{P(Amp ## n ## Amplitude), "Amp", NULL}, {P(Amp ## n ## AmplitudeKBDTRKLowKey), "LK", NULL}, {P(Amp ## n ## AmplitudeKBDTRKHighKey), "HK", NULL}, {P(Amp ## n ## AmplitudeKBDTRKLowerIntensity), "LInt", NULL}, {P(Amp ## n ## AmplitudeKBDTRKHigherIntensity), "HInt", NULL}}}, \
    {"AMP" #n "-2[Amp Modulation]", {{P(Amp ## n ## AmplitudeModEG), "", NULL}, {P(Amp ## n ## AmplitudeModEGIntensity), "Int", NULL}, GAP, {P(Amp ## n ## AmplitudeModSource), "", NULL}, {P(Amp ## n ## AmplitudeModIntensity), "Int", NULL}}}
static const tFields kAmp1[]  = {AMP(1)};
static const tFields kAmp2[]  = {AMP(2)};
static const tFields kAmpEg[] = {
    {"AEG-1[Amp EG Level]", {{kProphParamAmpStart, "StaL", NULL}, {kProphParamAmpAttackLevel, "AtkL", NULL}, {kProphParamAmpBreak, "BrkL", NULL}, {kProphParamAmpSustain, "SusL", NULL}, GAP}},
    {"AEG-2[Amp EG Time]", {GAP, {kProphParamAmpAttack, "AtkT", NULL}, {kProphParamAmpDecay, "DcyT", NULL}, {kProphParamAmpSlope, "SlpT", NULL}, {kProphParamAmpRelease, "RlsT", NULL}}},
    {"AEG-3[Amp EG KbdTrk]", {GAP, {P(AmpEGKBDTRKAttackTime), "AtkT", NULL}, {P(AmpEGKBDTRKDecayTime), "DcyT", NULL}, {P(AmpEGKBDTRKSlopeTime), "SlpT", NULL}, {P(AmpEGKBDTRKReleaseTime), "RlsT", NULL}}},
    {"AEG-4[Amp EG Velocity]", {{P(AmpEGVelocityControlLevel), "Lvl", NULL}, {P(AmpEGVelocityControlAttackTime), "AtkT", NULL}, {P(AmpEGVelocityControlDecayTime), "DcyT", NULL}, {P(AmpEGVelocityControlSlopeTime), "SlpT", NULL}, {P(AmpEGVelocityControlReleaseTime), "RlsT", NULL}}},
};

static const tFields kDist[]   = {
    {"DIST-1[Distortion]", {{P(DistortionGain), "Gain", NULL}, {P(DistortionTone), "Tone", NULL}, {P(DistortionLevel), "Lvl", NULL}, GAP, GAP}},
    {"DIST-2[Fx Balance]", {{P(DistortionEffectBalance), "Bal", NULL}, GAP, {P(DistortionEffectBalanceModSource), "", NULL}, {P(DistortionEffectBalanceModIntensity), "Int", NULL}, GAP}},
};
static const tFields kWah[]    = {
    {"WAH-1[Level & Resonance]", {{P(WahLevel), "Lvl", NULL}, {P(WahResonance), "Reso", NULL}, GAP, GAP, GAP}},
    {"WAH-2[Sweep]", {{P(WahSweepSource), "", NULL}, {P(WahSweepDirection), "Dir", NULL}, {P(WahLowFrequency), "LFrq", NULL}, {P(WahHighFrequency), "HFrq", NULL}, GAP}},
    {"WAH-3[Fx Balance]", {{P(WahEffectBalance), "Bal", NULL}, GAP, {P(WahEffectBalanceModSource), "", NULL}, {P(WahEffectBalanceModIntensity), "Int", NULL}, GAP}},
};
static const tFields kSelect[] = {{"FX-2[Delay/Reverb]", {{P(DelayReverbSelect), "", NULL}, GAP, GAP, GAP, GAP}}};
static const tFields kDelay[]  = {
    {"DLY-1[Delay & Fback]", {{P(DelayTime), "Dly", NULL}, GAP, GAP, {P(DelayFeedback), "Fback", NULL}, {P(DelayHighDump), "HDmp", NULL}}},
    {"DLY-2[Fx Balance]", {{P(DelayEffectBalance), "Bal", NULL}, GAP, {P(DelayEffectBalanceModSource), "", NULL}, {P(DelayEffectBalanceModIntensity), "Int", NULL}, GAP}},
};
static const tFields kChorus[] = {
    {"CHFL-1[Delay & Fback]", {{P(ChorusFlangerDelayTime), "Dly", NULL}, GAP, GAP, {P(ChorusFlangerFeedback), "Feedback", NULL}, GAP}},
    {"CHFL-2[Modulation]", {{P(ChorusFlangerLFOSelect), "", NULL}, {P(ChorusFlangerDepth), "Depth", NULL}, {P(ChorusFlangerDepthModSource), "", NULL}, {P(ChorusFlangerDepthModIntensity), "Int", NULL}, GAP}},
    {"CHFL-3[Fx Balance]", {{P(ChorusFlangerEffectBalance), "Bal", NULL}, GAP, {P(ChorusFlangerEffectBalanceModSource), "", NULL}, {P(ChorusFlangerEffectBalanceModIntensity), "Int", NULL}, GAP}},
};
static const tFields kReverb[] = {
    {"REV-1[Reverb Time]", {{P(ReverbPreDelay), "Pre", NULL}, GAP, GAP, {P(ReverbTime), "RevTime", NULL}, {P(ReverbHighDump), "HDmp", NULL}}},
    {"REV-2[Fx Balance]", {{P(ReverbEffectBalance), "Bal", NULL}, GAP, {P(ReverbEffectBalanceModSource), "", NULL}, {P(ReverbEffectBalanceModIntensity), "Int", NULL}, GAP}},
};
static const tFields kPeq[]    = {
    {"PEQ-1[High EQ]", {{P(2BandPEQHighFreq), "Fc", NULL}, GAP, {P(2BandPEQHighQ), "Q", NULL}, {P(2BandPEQHighGain), "Gain", NULL}, GAP}},
    {"PEQ-2[Low EQ]", {{P(2BandPEQLowFreq), "Fc", NULL}, GAP, {P(2BandPEQLowQ), "Q", NULL}, {P(2BandPEQLowGain), "Gain", NULL}, GAP}},
};
static const tFields kPan[]    = {{"FX-4[Pan & OutputLevel]", {{P(OutputPanpot), "Pan", NULL}, {P(OutputPanpotModSource), "", NULL}, {P(OutputPanpotModIntensity), "Int", NULL}, GAP, {kProphParamVolume, "Level", NULL}}}};

#define EG(n) \
    {"EG" #n "-1[EG Level]", {{P(EG ## n ## StartLevel), "StaL", NULL}, {P(EG ## n ## AttackLevel), "AtkL", NULL}, {P(EG ## n ## BreakPoint), "BrkL", NULL}, {P(EG ## n ## SustainLevel), "SusL", NULL}, {P(EG ## n ## ReleaseLevel), "RlsL", NULL}}}, \
    {"EG" #n "-2[EG Time]", {GAP, {P(EG ## n ## AttackTime), "AtkT", NULL}, {P(EG ## n ## DecayTime), "DcyT", NULL}, {P(EG ## n ## SlopeTime), "SlpT", NULL}, {P(EG ## n ## ReleaseTime), "RlsT", NULL}}}, \
    {"EG" #n "-3[Time Kbd Trk]", {GAP, {P(EG ## n ## TimeKBDTRKAttackTime), "AtkT", NULL}, {P(EG ## n ## TimeKBDTRKDecayTime), "DcyT", NULL}, {P(EG ## n ## TimeKBDTRKSlopeTime), "SlpT", NULL}, {P(EG ## n ## TimeKBDTRKReleaseTime), "RlsT", NULL}}}, \
    {"EG" #n "-4[Velocity Control]", {{P(EG ## n ## VelocityControlLevel), "Lvl", NULL}, {P(EG ## n ## VelocityControlAttackTime), "AtkT", NULL}, {P(EG ## n ## VelocityControlDecayTime), "DcyT", NULL}, {P(EG ## n ## VelocityControlSlopeTime), "SlpT", NULL}, {P(EG ## n ## VelocityControlReleaseTime), "RlsT", NULL}}}
static const tFields kEg1[] = {EG(1)};
static const tFields kEg2[] = {EG(2)};
static const tFields kEg3[] = {EG(3)};
static const tFields kEg4[] = {EG(4)};

#define LFO(n) \
    {"LFO" #n "-1[Wave & Mode]", {{P(LFO ## n ## WaveForm), "", NULL}, GAP, {P(LFO ## n ## Mode), "Mode", NULL}, {P(LFO ## n ## KeySyncSW), "KeySync", NULL}, GAP}}, \
    {"LFO" #n "-2[Frequency]", {{P(LFO ## n ## Frequency), "", NULL}, GAP, {P(LFO ## n ## FrequencyKBDTRK), "KTr", NULL}, {P(LFO ## n ## FrequencyCCn1Control), "CC#1", NULL}, GAP}}, \
    {"LFO" #n "-3[Frequency Mod]", {{P(LFO ## n ## FrequencyModSource), "", NULL}, {P(LFO ## n ## FrequencyModIntensity), "Int", NULL}, GAP, GAP, GAP}}, \
    {"LFO" #n "-4[Amplitude]", {{P(LFO ## n ## AmplitudeModSource), "", NULL}, {P(LFO ## n ## AmplitudeModIntensity), "Int", NULL}, {P(LFO ## n ## Offset), "Ofst", NULL}, {P(LFO ## n ## Delay), "Dly", NULL}, {P(LFO ## n ## FadeIn), "FIn", NULL}}}
static const tFields kLfo1[] = {LFO(1)};
static const tFields kLfo2[] = {LFO(2)};
static const tFields kLfo3[] = {LFO(3)};
static const tFields kLfo4[] = {LFO(4)};

static const tFields kCategory[] = {{"CMN-2[Prog Category]", {{P(ProgramCategory), "", NULL}, GAP, {P(UserCategory), "User", NULL}, GAP, GAP}}};
static const tFields kVoice[]    = {{"CMN-3[Voice Control]", {{P(KeyPriority), "", NULL}, {P(Hold), "Hold", NULL}, {P(TriggerModeRetriggerVelocityControl), "", NULL}, {P(AboveBelow), "", NULL}, {P(ThresholdVelocity), "Thrsh", NULL}}}};
static const tFields kScale[]    = {{"CMN-4[Scale]", {{P(ScaleType), "", NULL}, GAP, {P(ScaleKey), "Key", NULL}, {P(RandomPitchIntensity), "RandPitch", NULL}, GAP}}};
static const tFields kWheel12[]  = {{"CMN-5[Wheel1/2 Assign]", {{P(Wheel1), "Whl1", NULL}, GAP, GAP, {P(Wheel2), "Whl2", NULL}, GAP}}};
static const tFields kWheel3[]   = {{"CMN-6[Wheel3 Assign]", {{P(Wheel3Plus), "+", NULL}, GAP, GAP, {P(Wheel3Minus), "-", NULL}, GAP}}};
static const tFields kRibbonAs[] = {{"CMN-7[RibbonAssign]", {{P(RibbonX), "X", NULL}, GAP, {P(RibbonXValiableCenterPoint), "XVC", NULL}, {P(RibbonZ), "Z", NULL}, GAP}}};
static const tFields kPedalAs[]  = {{"CMN-8[Pedal & SW Assign]", {{P(FootPedal), "Pdl", NULL}, GAP, GAP, {P(FootSW), "SW", NULL}, GAP}}};

static const tFields kTune[]     = {{"GLB-1[Tune]", {{kProphParamMasterTune, "", NULL}, GAP, GAP, GAP, GAP}}};
static const tFields kUserScale[] = {
    {"GLB-3[User Scale] 1/3", {{kProphParamUserScale0 + 0, "C", NULL}, {kProphParamUserScale0 + 1, "C#", NULL}, {kProphParamUserScale0 + 2, "D", NULL}, {kProphParamUserScale0 + 3, "D#", NULL}, {kProphParamUserScale0 + 4, "E", NULL}}},
    {"GLB-3[User Scale] 2/3", {{kProphParamUserScale0 + 5, "F", NULL}, {kProphParamUserScale0 + 6, "F#", NULL}, {kProphParamUserScale0 + 7, "G", NULL}, {kProphParamUserScale0 + 8, "G#", NULL}, {kProphParamUserScale0 + 9, "A", NULL}}},
    {"GLB-3[User Scale] 3/3", {{kProphParamUserScale0 + 10, "A#", NULL}, {kProphParamUserScale0 + 11, "B", NULL}, GAP, GAP, GAP}},
};
static const tFields kArpCtl[]   = {{"GLB-6[Arpeggio Controller]", {{kProphParamArpVelCtrl, "Vel", NULL}, GAP, {kProphParamArpGateCtrl, "Gate", NULL}, GAP, GAP}}};
static const tFields kMidi[]     = {{"GLB-8[MIDI]", {{kProphParamHwDevice, "G.Ch", NULL}, {kProphParamHwLink, "Link", NULL}, {kProphParamReceiveCc, "CC In", NULL}, GAP, GAP}}};

#define PAGE(p)             {eEntryPage, NULL, &(p)[0], {{NULL, NULL, 0}}}
#define BLOCK(name, p)      {name, p, COUNT(p)}
#define MENU(name, ...)     {eEntryMenu, name, NULL, {__VA_ARGS__}}
static const tEntry kOsc[]     = {
    PAGE(kOscSetPage), PAGE(kPitchEgLevel), PAGE(kPitchEgTime), PAGE(kPitchEgCtrl), PAGE(kPitchBend), PAGE(kPortamento),
    MENU("OSC-cmn7[OSC Menu] (Turn & Press ENTER)", BLOCK("OSC1", kStd1), BLOCK("OSC2", kStd2), BLOCK("SUBOSC", kSubOsc), BLOCK("NOISE", kNoise)),   // notes §3: 1 and 2 by the Set
};
static const tEntry kShape[]   = {MENU("WS-1[WaveShape Menu](Turn & Press ENTER)", BLOCK("WS1", kShape1), BLOCK("WS2", kShape2))};
static const tEntry kMix[]     = {
    PAGE(&kMixer[0]), PAGE(&kMixer[1]), PAGE(&kMixer[2]), PAGE(&kMixer[3]), PAGE(&kMixer[4]), PAGE(&kMixer[5]), PAGE(&kMixer[6]), PAGE(&kMixer[7]), PAGE(&kMixer[8]), PAGE(&kMixer[9]),
};
static const tEntry kFilter[]  = {MENU("FLT-1[Filter Menu]  (Turn & Press ENTER)", BLOCK("Route", kRouting), BLOCK("FILTR1", kFilter1), BLOCK("FILTR2", kFilter2))};
static const tEntry kAmp[]     = {MENU("AMP-1[Amp Menu]     (Turn & Press ENTER)", BLOCK("AMP1", kAmp1), BLOCK("AMP2", kAmp2), BLOCK("AMPEG", kAmpEg))};
static const tEntry kEffect[]  = {
    MENU("FX-1[Distortion&Wah](Turn & PressENTER)", BLOCK("DIST", kDist), BLOCK("WAH", kWah)),
    MENU("FX-2[Delay/Reverb] (Turn & PressENTER)", BLOCK("SELECT", kSelect), BLOCK("DELAY", kDelay), BLOCK("CH/FL", kChorus), BLOCK("REVERB", kReverb)),
    MENU("FX-3[DualPeakingEQ](Turn & PressENTER)", BLOCK("PEQ", kPeq)),
    PAGE(kPan),
};
static const tEntry kEg[]      = {MENU("EG-1[EG Menu]       (Turn & Press ENTER)", BLOCK("EG1", kEg1), BLOCK("EG2", kEg2), BLOCK("EG3", kEg3), BLOCK("EG4", kEg4))};
static const tEntry kLfo[]     = {MENU("LFO-1[LFO Menu]     (Turn & Press ENTER)", BLOCK("LFO1", kLfo1), BLOCK("LFO2", kLfo2), BLOCK("LFO3", kLfo3), BLOCK("LFO4", kLfo4))};
static const tEntry kCommon[]  = {
    {eEntryName, "CMN-1[Program Name]        (Press ENTER)", NULL, {{NULL, NULL, 0}}},
    PAGE(kCategory), PAGE(kVoice), PAGE(kScale), PAGE(kWheel12), PAGE(kWheel3), PAGE(kRibbonAs), PAGE(kPedalAs),
};
static const tEntry kGlobal[]  = {PAGE(kTune), PAGE(&kUserScale[0]), PAGE(&kUserScale[1]), PAGE(&kUserScale[2]), PAGE(kArpCtl), PAGE(kMidi)};

static const tSection kSections[SECTIONS] = {
    {kOsc, COUNT(kOsc)},       {kShape, COUNT(kShape)}, {kMix, COUNT(kMix)}, {kFilter, COUNT(kFilter)}, {kAmp, COUNT(kAmp)},
    {kEffect, COUNT(kEffect)}, {kEg, COUNT(kEg)},       {kLfo, COUNT(kLfo)}, {kCommon, COUNT(kCommon)}, {kGlobal, COUNT(kGlobal)},
};

// the define modes' pages, their titles made as they are shown
static const tFields kPatternPages[] = {
    {"Arpeggio Param", {{kProphParamArpResolution, "StB", NULL}, {kProphParamArpSort, "Sort", NULL}, {kProphParamArpScanBottom, "Bt", NULL}, {kProphParamArpScanTop, "Tp", NULL}, GAP}},
    {"Velocity Param", {{kProphParamArpVelocity, "Vel", NULL}, GAP, {kProphParamArpVelInt, "Int", NULL}, GAP, GAP}},
    {"Gate Param", {{kProphParamArpGate, "Gt", NULL}, GAP, {kProphParamArpGateInt, "Int", NULL}, GAP, GAP}},
    {"User Pat Param", {{kProphParamArpType, "Type", NULL}, GAP, {kProphParamArpOctMotion, "OctAlt", NULL}, GAP, GAP}},
    {"Step Param", {{kProphParamArpStep, "St#", NULL}, {kProphParamArpStepTone, "Tone", NULL}, {kProphParamArpStepVelocity, "Vel", NULL}, {kProphParamArpStepGate, "Gt", NULL}, {kProphParamArpStepOffset, "Ofst", NULL}}},
};
#define FIXED_PAGES    (3)
static const char *const kPatternNames[PATTERNS] = {"UP", "DOWN", "ALT1", "ALT2", "RAND", "PAT1", "PAT2", "PAT3", "PAT4", "PAT5"};

#define FILL(x, y, w, h, colour)     {eSynthLibFrontPlate, 0, x, y, w, h, NULL, NULL, 0, colour, eSynthLibFrontNothing, 0, 0}
#define RULE(x1, y1, x2, y2, ink)    {eSynthLibFrontLine, 0, x1, y1, x2, y2, NULL, NULL, ink, 0, eSynthLibFrontNothing, 0, 0}
#define FIT(x, y, w, h, label, ink)  {eSynthLibFrontText, 0, x, y, w, h, label, NULL, ink, 0, eSynthLibFrontNothing, 0, 0}
#define LEFT(x, y, h, label, ink)    {eSynthLibFrontTextLeft, 0, x, y, 0, h, label, NULL, ink, 0, eSynthLibFrontNothing, 0, 0}
#define PUSH(id, x, y, b)            {eSynthLibFrontButton, id, x, y, 0, 0, NULL, NULL, INK, 0, eSynthLibFrontProduct, 0, b}
#define FLIP(x, y, param)            {eSynthLibFrontButton, 0, x, y, 0, 0, NULL, NULL, INK, 0, eSynthLibFrontToggle, param, 0}
#define LED(id, x, y)                {eSynthLibFrontLed, id, x, y, 0, 0, NULL, NULL, 0, 0, eSynthLibFrontProduct, 0, 0}
#define KNOB(id, x, y, quiet)        {eSynthLibFrontKnob, id, x, y, 0, 0, NULL, NULL, PALE, 0, eSynthLibFrontNothing, 0, quiet}
#define WHEEL(id, x, y, w, h, b)     {eSynthLibFrontWheel, id, x, y, w, h, NULL, NULL, 0, SILVER, eSynthLibFrontNothing, 0, b}
// the right hand rows
#define COL(n)      (347.2 + (19.13 * (n)))
#define ROW_1       (-76.6)
#define ROW_2       (-55.0)
#define KEYW        (20.0)
#define UPPER(n, perform, edit) \
    PUSH(kPressUpper + (n), COL((n) + 2), ROW_1, 0), \
    FIT(COL((n) + 2), -94.4, KEYW, 4.2, perform, INK), FIT(COL((n) + 2), -89.2, KEYW, 4.2, edit, INK)
#define LOWER(n, pattern, digit) \
    PUSH(kPressLower + (n), COL((n) + 2), ROW_2, 0), \
    FIT(COL((n) + 2), -47.4, KEYW, 4.2, pattern, INK), FIT(COL((n) + 2), -42.2, KEYW, 4.2, digit, INK)

// notes §1: x and y in millimetres, from the keyboard's top left corner
static const tSynthLibFrontPart kParts[] = {
    FILL(-175, -152, 760, 317, BODY),
    FILL(-175, -152, 760, 4, BODY_LIGHT),       FILL(-175, 158, 760, 7, BODY_DARK),
    FILL(-11, -21, 540, 20, BODY_LIGHT),        FILL(-11, -1, 540, 156, WELL),

    // the left block
    KNOB(kKnobVolume, -149, -65, 0),            FIT(-149, -47, 26, 4.6, "VOLUME", INK),
    LEFT(-161, -51.5, 4.0, "0", INK),           LEFT(-140, -51.5, 4.0, "10", INK),
    FILL(-132, -108.5, 29, 6.5, BLUE),          FIT(-117.5, -107.6, 30, 4.4, "ARPEGGIATOR", PALE),
    FIT(-124.2, -96, 20, 4.0, "ARPEGGIO\nON/OFF", BLUE),
    FIT(-104.8, -96, 20, 4.0, "PATTERN\nDEFINE", BLUE),
    FIT(-88, -107, 20, 4.0, "OCTAVE", BLUE),    FIT(-60, -107, 32, 4.0, "LATCH/KEY SYNC", BLUE),
    LED(kLedArpOctave + 0, -94, -98.6),         LEFT(-89.5, -100.8, 4.0, "4", INK),
    LED(kLedArpOctave + 1, -94, -92.3),         LEFT(-89.5, -94.5, 4.0, "3", INK),
    LED(kLedArpOctave + 2, -94, -86.0),         LEFT(-89.5, -88.2, 4.0, "2", INK),
    LED(kLedLatch + 0, -74.7, -98.6),           LEFT(-70.5, -100.8, 4.0, "BOTH", INK),
    LED(kLedLatch + 1, -74.7, -92.3),           LEFT(-70.5, -94.5, 4.0, "KEY SYNC", INK),
    LED(kLedLatch + 2, -74.7, -86.0),           LEFT(-70.5, -88.2, 4.0, "LATCH", INK),
    FLIP(-124.2, -75.5, kProphParamArpOn),      PUSH(kPressPattern, -104.8, -75.5, 0),
    PUSH(kPressArpOctave, -85.5, -75.5, 0),     PUSH(kPressLatch, -66.2, -75.5, 0),
    KNOB(kKnobSpeed, -41.5, -65, 0),
    FIT(-41.5, -94, 20, 4.4, "SPEED", BLUE),    LED(kLedSpeed, -41.5, -85.0),
    LEFT(-55, -50, 4.0, "SLOW", BLUE),          LEFT(-37, -50, 4.0, "FAST", BLUE),
    PUSH(kPressHold, -124.2, -53.5, 0),         FIT(-124.2, -45.4, 20, 4.2, "WHEEL 3\nHOLD", INK),
    FLIP(-104.8, -53.5, P(PortamentoSW)),       FIT(-104.8, -45.4, 21, 4.2, "PORTAMENTO", INK),
    PUSH(kPressOctaveDown, -85.5, -53.5, 0),    FIT(-85.5, -45.4, 20, 4.2, "DOWN", INK),
    PUSH(kPressOctaveUp, -66.2, -53.5, 0),      FIT(-66.2, -45.4, 20, 4.2, "UP", INK),
    FIT(-75.8, -40.4, 40, 4.2, "OCTAVE", INK),

    // the wheels and the ribbon on the third
    FILL(-158, -16, 132, 68, WELL),
    WHEEL(kMoveWheel3, -92, 18, 138, 60, 1),
    {eSynthLibFrontPad, kMoveRibbon, -136, 5, 88, 26, NULL, NULL, PALE, RIBBON, eSynthLibFrontNothing, 0, 0},
    FIT(-125, 56, 44, 4.2, "WHEEL 3 / RIBBON", INK),
    FILL(-121, 62, 27, 68, WELL),               FILL(-59, 62, 27, 68, WELL),
    WHEEL(kMoveWheel1, -107.7, 96, 25, 62, 0),  WHEEL(kMoveWheel2, -45.7, 96, 25, 62, 0),
    FIT(-107.7, 134, 26, 4.2, "WHEEL 1", INK),  FIT(-45.7, 134, 26, 4.2, "WHEEL 2", INK),

    // the display, its keys and its knobs
    FILL(7, -146, 320, 78, PLATE),              FILL(7, -68, 320, 36, BODY_LIGHT),
    FILL(63.6, -131, 192.7, 53, SILVER),        FILL(67, -128, 186, 47, BODY_LIGHT),
    {eSynthLibFrontDisplay, 0, 76.8, -116.5, 166, 24, NULL, NULL, 0, 0, eSynthLibFrontNothing, 0, 0},
    FIT(36.6, -133, 30, 4.4, "PAGE", PALE),     PUSH(kPressPageLeft, 26.6, -118, SYNTHLIB_FRONT_REPEATS),       PUSH(kPressPageRight, 46.6, -118, SYNTHLIB_FRONT_REPEATS),
    FIT(36.6, -108.4, 30, 4.4, "<  CURSOR  >", PALE), PUSH(kPressCursorLeft, 26.6, -94, 0), PUSH(kPressCursorRight, 46.6, -94, 0),
    FIT(282.6, -133, 40, 4.4, "-  VALUE  +", PALE), PUSH(kPressDown, 272.6, -118, SYNTHLIB_FRONT_REPEATS),      PUSH(kPressUp, 292.6, -118, SYNTHLIB_FRONT_REPEATS),
    FIT(272.6, -108.4, 19, 4.4, "ENTER", PALE), FIT(292.6, -108.4, 19, 4.4, "EXIT", PALE),
    PUSH(kPressEnter, 272.6, -94, 0),           PUSH(kPressExit, 292.6, -94, 0),
    FIT(93.7, -74.5, 10, 4.2, "1", PALE),       FIT(125, -74.5, 10, 4.2, "2", PALE),       FIT(156.4, -74.5, 10, 4.2, "3", PALE),
    FIT(187.8, -74.5, 10, 4.2, "4", PALE),      FIT(219.2, -74.5, 10, 4.2, "5", PALE),
    KNOB(kKnobPe + 0, 93.7, -49.5, 1),          KNOB(kKnobPe + 1, 125, -49.5, 1),           KNOB(kKnobPe + 2, 156.4, -49.5, 1),
    KNOB(kKnobPe + 3, 187.8, -49.5, 1),         KNOB(kKnobPe + 4, 219.2, -49.5, 1),

    // the two rows
    FIT(520, -118, 90, 10, "ProphAlike", INK),
    PUSH(kPressWrite, COL(0), ROW_1, 0),        FIT(COL(0), -89.2, KEYW, 4.2, "WRITE", INK),
    {eSynthLibFrontButton, kPressCompare, COL(0), ROW_2, 0, KEYW, "COMPARE", NULL, INK, 0, eSynthLibFrontProduct, 0, 0},
    LED(kLedPerformance, COL(1) - 4, -92.5),    LED(kLedEdit, COL(1) - 4, -87.0),
    LEFT(COL(1), -94.4, 4.0, ">", INK),         LEFT(COL(1), -89.2, 4.0, ">", INK),
    PUSH(kPressMode, COL(1), ROW_1, 0),         PUSH(kPressDigits, COL(1), ROW_2, 0),
    LED(kLedPatterns, COL(1) - 4, -45.2),       LED(kLedPrograms, COL(1) - 4, -40.0),
    LEFT(COL(1), -47.4, 4.0, ">", INK),         LEFT(COL(1), -42.2, 4.0, ">", INK),
    RULE(COL(1) + 6, -89.9, COL(11) + 9, -89.9, INK), RULE(COL(1) + 6, -42.7, COL(11) + 9, -42.7, INK),
    UPPER(0, "A", "OSC"),       UPPER(1, "B", "W.SHAPE"),   UPPER(2, "CARD", "MIXER"),
    UPPER(3, "INT PAT", "FILTER"), UPPER(4, "CARD PAT", "AMP"), UPPER(5, "PE1", "EFFECT"),
    UPPER(6, "PE2", "EG"),      UPPER(7, "PE3", "LFO"),     UPPER(8, "PE4", "COMMON"),  UPPER(9, "PE DEFINE", "GLOBAL"),
    LOWER(0, "UP", "0"),        LOWER(1, "DOWN", "1"),      LOWER(2, "ALT 1", "2"),     LOWER(3, "ALT 2", "3"),
    LOWER(4, "RANDOM", "4"),    LOWER(5, "PAT1", "5"),      LOWER(6, "PAT2", "6"),      LOWER(7, "PAT3", "7"),
    LOWER(8, "PAT4", "8"),      LOWER(9, "PAT5", "9"),

    {eSynthLibFrontKeys, 0, 0, 0, 517, 152, NULL, NULL, 0, 0, eSynthLibFrontNothing, LOWEST_KEY, WHITE_KEYS},
};
/* *INDENT-ON* */

// ---- What the display is on - notes §2 -----------------------------------------------------------------------

static bool     gEditMode;                  // the PERFORMANCE/EDIT select key
static bool     gPatternKeys;               // and the PATTERN/PROGRAM one
static int      gSection = -1;              // open, -1 for the performance display
static uint32_t gEntryAt;                   // its page
static int      gBlock   = -1;              // gone into one of a menu page's
static uint32_t gBlockPage;
static int      gChoice;                    // the menu page's
static uint32_t gDefinePage;                // the define modes'
static char     gTarget[48];                // what the PE page up moves, by name
static bool     gHold;                      // WHEEL 3 HOLD
static int      gOctave;
static char     gEntry[ENTRY_LEN];          // digits typed so far
static char     gNotice[64];
static double   gNoticeAt;
static double   gRibbonX, gRibbonZ;          // as they were before a touch

static double now_s(void) {
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return fmod((double)t.tv_sec, 1.0e6) + ((double)t.tv_nsec * 1e-9);
}

static bool blink(void) {
    double at = now_s() * BLINK_HZ;

    return (at - floor(at)) < 0.5;
}

static void notice(const char * text) {
    snprintf(gNotice, sizeof(gNotice), "%s", text);
    gNoticeAt = now_s();
}

static int chosen(const double * values, uint32_t id) {
    return (int)lround(values[id] * gProphParams[id].stepCount);
}

static const tEntry * entry(void) {
    return ((gSection >= 0) && (gSection < SECTIONS)) ? &kSections[gSection].entries[gEntryAt] : NULL;
}

// a menu page's choice; an oscillator's by the model its Set puts there
static tBlock block(const double * values, int k) {
    static const struct {
        int    model;
        tBlock slot[2];
    }              kModels[] = {
        {kProphModelStd,   {BLOCK("STD1",  kStd1),  BLOCK("STD2", kStd2)}}, {kProphModelComb, {BLOCK("COMB1", kComb1), BLOCK("COMB2", kComb2)}},
        {kProphModelVpm,   {BLOCK("VPM1",  kVpm1),  BLOCK("VPM2", kVpm2)}}, {kProphModelMod,  {{NULL,         NULL,               0}, BLOCK("MOD2", kMod2)}},
        {kProphModelBrass, {BLOCK("Brass", kBrass), {NULL,        NULL, 0}}}, {kProphModelReed, {BLOCK("Reed", kReed),  {NULL,         NULL, 0}}},
        {kProphModelPluck, {BLOCK("Pluck", kPluck), {NULL,        NULL, 0}}},
    };
    const tEntry * e         = entry();

    if ((e == NULL) || (e->kind != eEntryMenu) || (k < 0) || (k >= BLOCKS)) {
        return (tBlock){
            NULL, NULL, 0
        };
    }

    if ((gSection == kSectionOsc) && (k < 2)) {
        int model = (int)proph_osc_set_model(chosen(values, kProphPOSCSet), k + 1);

        for (uint32_t m = 0; m < COUNT(kModels); m++) {
            if (kModels[m].model == model) {
                return kModels[m].slot[k];
            }
        }

        return (tBlock){
            NULL, NULL, 0
        };
    }
    return e->block[k];
}

static int choices(const double * values) {
    int last = 0;

    for (int k = 0; k < BLOCKS; k++) {
        last = (block(values, k).label != NULL) ? k : last;
    }

    return last + 1;
}

static bool on_menu(void) {
    const tEntry * e = entry();

    return (e != NULL) && (e->kind == eEntryMenu) && (gBlock < 0);
}

static void choose(const double * values, int to) {
    int way  = (to >= gChoice) ? 1 : -1;
    int last = choices(values) - 1;

    to = (to < 0) ? 0 : ((to > last) ? last : to);

    while ((to > 0) && (to < last) && (block(values, to).label == NULL)) {
        to += way;
    }

    if (block(values, to).label != NULL) {
        gChoice = to;
    }
}

static void name_target(const double * values) {
    int id = (gSection == kSectionPe) ? proph_patch_knob_target(values, kProphPPE1Knob1Parameter + (gDefinePage * 4)) : -1;

    snprintf(gTarget, sizeof(gTarget), "%s", (id >= 0) ? gProphParams[id].title : "OFF");
}

static uint32_t define_pages(const double * values) {
    if (gSection == kSectionPe) {
        return PE_SETS * FIELDS;
    }
    return (chosen(values, kProphParamArpPattern) < FIXED_PATTERNS) ? FIXED_PAGES : COUNT(kPatternPages);
}

// puts the page the display is on up, or closes it for the performance display and the menu pages
static void show(const double * values) {
    static char     title[64];
    const tFields * page = NULL;

    gEntry[0] = '\0';

    if (gSection == kSectionPe) {   // notes §3: a page a knob
        uint32_t           set = gDefinePage / FIELDS, knob = gDefinePage % FIELDS;
        uint32_t           id       = kProphPPE1Knob1Parameter + (gDefinePage * 4);
        tSynthLibFrontItem fields[] = {{id, gTarget, NULL}, {NONE, NULL, NULL}, {id + 1, "L", NULL}, {id + 2, "R", NULL}, {id + 3, "", NULL}};

        snprintf(title, sizeof(title), "PED-%u[PE%u Definition] #%u", (unsigned)(set + 1), (unsigned)(set + 1), (unsigned)(knob + 1));
        synthlib_front_panel_show(title, fields, FIELDS);
        return;
    }

    if (gSection == kSectionPattern) {
        const char * name = kPatternNames[chosen(values, kProphParamArpPattern)];

        gDefinePage = (gDefinePage < define_pages(values)) ? gDefinePage : (define_pages(values) - 1);
        page        = &kPatternPages[gDefinePage];
        snprintf(title, sizeof(title), "%s-%u[%s]", name, (unsigned)(gDefinePage + 1), page->title);
        synthlib_front_panel_show(title, page->item, FIELDS);
        return;
    }

    if ((entry() != NULL) && (gBlock >= 0)) {
        tBlock b = block(values, gBlock);

        page = (b.count > 0) ? &b.pages[gBlockPage % b.count] : NULL;
    } else if (entry() != NULL) {
        page = entry()->page;
    }

    if (page != NULL) {
        synthlib_front_panel_show(page->title, page->item, FIELDS);
    } else {
        synthlib_front_panel_close();
    }
}

static void leave(const double * values) {
    gSection  = -1;
    gBlock    = -1;
    gEditMode = false;
    show(values);
}

static void open_section(const double * values, int section) {
    gSection    = section;
    gEntryAt    = 0;
    gBlock      = -1;
    gBlockPage  = 0;
    gChoice     = 0;
    gDefinePage = 0;
    gEditMode   = section < SECTIONS;
    choose(values, 0);
    show(values);
}

// the OSC Set or the pattern may have changed under the page that is up
static void follow(const double * values) {
    static int set = -1, pattern = -1;
    int        s = chosen(values, kProphPOSCSet), p = chosen(values, kProphParamArpPattern);

    if (((s != set) && (gSection == kSectionOsc) && (gBlock >= 0)) || ((p != pattern) && (gSection == kSectionPattern))) {
        gBlockPage = 0;
        show(values);
    }
    set     = s;
    pattern = p;
}

// ---- Knobs, wheels and keys - notes §4 -----------------------------------------------------------------------

static uint32_t knob(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)user;
    (void)group;

    if (id == kKnobPe) {   // the first drawn: kept up with once a frame
        name_target(values);
    }

    if (id == kKnobVolume) {
        return kProphParamMaster;
    }

    if ((id == kKnobSpeed) || on_menu()) {
        return OWN;
    }

    if ((gSection < 0)) {
        return kProphPPENob1Value + id;
    }
    return synthlib_front_panel_shown(id);
}

static void own(void * user, uint32_t id, const double * values, tSynthLibFrontOwn * out) {
    (void)user;

    if (id == kKnobSpeed) {   // the arpeggiator runs at the host's tempo: it shows it
        double tempo = proph_draw_tempo();

        out->at    = fmin(1.0, fmax(0.0, (tempo - SPEED_LOW) / (SPEED_HIGH - SPEED_LOW)));
        out->reset = out->at;
        out->steps = 1000;
        snprintf(out->name, sizeof(out->name), "Arpeggio Speed %.1f", tempo);
        snprintf(out->text, sizeof(out->text), "Follows the host's tempo");
        return;
    }
    int count = choices(values);

    out->steps = (count > 1) ? (count - 1) : 1;
    out->at    = (double)gChoice / out->steps;
    snprintf(out->name, sizeof(out->name), "Menu");
}

static void turn(void * user, uint32_t id, double at) {
    const double * values = synthlib_panel_ui_values();

    (void)user;

    if (id != kKnobSpeed) {
        choose(values, (int)lround(at * (choices(values) - 1)));
    }
}

static void wheel3(void * user, double at) {
    double up = fmax(0.0, (at - 0.5) * 2.0), down = fmax(0.0, (0.5 - at) * 2.0);

    synthlib_front_panel_edit(user, kProphParamWheel3Up, up);
    synthlib_front_panel_edit(user, kProphParamWheel3Down, down);
}

static void move(void * user, uint32_t id, double x, double y, tSynthLibFrontPhase phase) {
    const double * values = synthlib_panel_ui_values();
    bool           up     = phase == eSynthLibFrontUp;

    switch (id) {
        case kMoveWheel1: synthlib_front_panel_edit(user, kProphParamPitchBend, up ? 0.5 : y);
            break;

        case kMoveWheel2: synthlib_front_panel_edit(user, kProphParamModWheel, y);
            break;

        case kMoveWheel3: wheel3(user, (up && !gHold) ? 0.5 : y);
            break;

        case kMoveRibbon:

            if (phase == eSynthLibFrontDown) {
                gRibbonX = values[kProphParamRibbonX];
                gRibbonZ = values[kProphParamRibbonZ];
            }
            synthlib_front_panel_edit(user, kProphParamRibbonX, up ? gRibbonX : x);
            synthlib_front_panel_edit(user, kProphParamRibbonZ, up ? gRibbonZ : y);
            break;

        default:
            break;
    }
}

static bool spot(void * user, uint32_t id, const double * values, double * x, double * y) {
    (void)user;

    switch (id) {
        case kMoveWheel1: *y = values[kProphParamPitchBend];
            return true;

        case kMoveWheel2: *y = values[kProphParamModWheel];
            return true;

        case kMoveWheel3: *y = 0.5 + ((values[kProphParamWheel3Up] - values[kProphParamWheel3Down]) / 2.0);
            return true;

        default: *x          = values[kProphParamRibbonX];
            *y               = values[kProphParamRibbonZ];
            return (*x > 0.0) || (*y > 0.0);
    }
}

static void key(void * user, int note, double velocity) {
    proph_draw_play_key(user, note + (gOctave * 12), velocity);
}

// ---- The keys round the display - notes §2 -------------------------------------------------------------------

static void go_page(const double * values, int way) {
    if (gSection >= SECTIONS) {
        uint32_t pages = define_pages(values);

        gDefinePage = (gDefinePage + pages + (uint32_t)way) % pages;
        show(values);
    } else if ((gSection >= 0) && (gBlock >= 0)) {
        uint32_t pages = block(values, gBlock).count;

        if (pages > 0) {
            gBlockPage = (gBlockPage + pages + (uint32_t)way) % pages;
        }
        show(values);
    } else if (gSection >= 0) {
        uint32_t pages = kSections[gSection].count;

        gEntryAt = (gEntryAt + pages + (uint32_t)way) % pages;
        gChoice  = 0;
        choose(values, 0);
        show(values);
    } else {
        proph_draw_step_category(way);
    }
}

// digits typed on a page, for the field the cursor is on; on the performance display they are a program's number
static void enter_digits(void * user) {
    uint32_t id = synthlib_front_panel_current();

    if ((id != NONE) && (gProphParams[id].stepCount > 0)) {
        double low = gProphParams[id].plainMin, high = gProphParams[id].plainMax;
        double at = (high > low) ? ((atof(gEntry) - low) / (high - low)) : 0.0;

        synthlib_front_panel_edit(user, id, fmin(1.0, fmax(0.0, at)));
    }
    gEntry[0] = '\0';
}

static void press_enter(void * user, const double * values) {
    if (gEntry[0] != '\0') {
        enter_digits(user);
    } else if (gSection < 0) {
        preset_panel_load_browser();
    } else if (on_menu()) {
        gBlock     = gChoice;
        gBlockPage = 0;
        show(values);
    } else if ((entry() != NULL) && (entry()->kind == eEntryName)) {
        preset_panel_rename();
    }
}

static void press_exit(const double * values) {
    if (gEntry[0] != '\0') {
        gEntry[0] = '\0';
    } else if (gBlock >= 0) {
        gBlock = -1;
        show(values);
    } else {
        leave(values);
    }
}

static void press_digit(int digit) {
    size_t n = strlen(gEntry);

    if (gSection >= 0) {
        if (!on_menu() && (n < (ENTRY_LEN - 1))) {
            gEntry[n]     = (char)('0' + digit);
            gEntry[n + 1] = '\0';
        }
        return;
    }
    gEntry[n]     = (char)('0' + digit);
    gEntry[n + 1] = '\0';

    if (n == 1) {   // a program's two figures
        int number = atoi(gEntry);

        gEntry[0] = '\0';

        if (number < BANK) {
            int bank = (preset_panel_preset() > 0) ? ((preset_panel_preset() - 1) / BANK) : 0;

            preset_panel_load((bank * BANK) + number + 1);
        } else {
            notice("*PROGRAM NUMBER ERROR           <00 - 63>");
        }
    }
}

static void press_bank(int key) {
    int now  = preset_panel_preset() - 1;
    int at   = (now >= 0) ? (now % BANK) : 0;
    int bank = key;

    if (key == kUpperCard) {   // notes §2: the banks added, one after another
        int banks = preset_banks_count(proph_presets()) / BANK;

        if (banks <= kUpperCard) {
            notice("*PROGRAM READ ERROR <No bank added>");
            return;
        }
        bank = ((now / BANK) >= kUpperCard) ? ((now / BANK) + 1) : kUpperCard;
        bank = (bank < banks) ? bank : kUpperCard;
    }
    preset_panel_load((bank * BANK) + at + 1);
}

static void press_upper(void * user, int key, const double * values) {
    if (gEditMode) {
        if (gSection == key) {   // once more: back to its menu, and out
            press_exit(values);
            gEditMode = true;
        } else {
            open_section(values, key);
        }
        return;
    }

    if (key <= kUpperCard) {
        press_bank(key);
    } else if ((key >= kUpperPe) && (key < kUpperPeDefine)) {
        uint32_t id = kProphPPE1SW + (uint32_t)(key - kUpperPe);

        synthlib_front_panel_edit(user, id, (values[id] >= 0.5) ? 0.0 : 1.0);
    } else if (key == kUpperPeDefine) {
        if (gSection == kSectionPe) {
            leave(values);
        } else {
            open_section(values, kSectionPe);
        }
    } else if (key == kUpperCardPat) {
        notice("*PATTERN READ ERROR <Please insert CARD>");
    }
}

static void press(void * user, uint32_t id, const int32_t * group, const double * values) {
    int way = 0;

    (void)group;
    follow(values);

    if (id < kPressLower) {
        press_upper(user, (int)id, values);
        return;
    }

    if (id < kPressWrite) {
        if (gPatternKeys && (gSection < 0)) {
            synthlib_front_panel_edit(user, kProphParamArpPattern, (id - kPressLower) / (double)(PATTERNS - 1));
        } else {
            press_digit((int)(id - kPressLower));
        }
        return;
    }

    switch (id) {
        case kPressWrite: preset_panel_store_browser();
            break;

        case kPressCompare: preset_panel_compare();
            break;

        case kPressMode:

            if (gSection >= 0) {
                leave(values);
            } else {
                gEditMode = !gEditMode;
            }
            break;

        case kPressDigits: gPatternKeys                    = !gPatternKeys;
            gEntry[0]                                      = '\0';
            break;

        case kPressPageLeft: case kPressPageRight: go_page(values, (id == kPressPageRight) ? 1 : -1);
            break;

        case kPressCursorLeft: case kPressCursorRight: way = (id == kPressCursorRight) ? 1 : -1;

            if (on_menu()) {
                choose(values, gChoice + way);
            } else if (gSection >= 0) {
                synthlib_front_panel_move(way);
            }
            break;

        case kPressDown: case kPressUp: way                = (id == kPressUp) ? 1 : -1;

            if (on_menu()) {
                choose(values, gChoice + way);
            } else if (gSection >= 0) {
                synthlib_front_panel_step(user, way);
            } else {
                preset_panel_step(way);
            }
            break;

        case kPressEnter: press_enter(user, values);
            break;

        case kPressExit: press_exit(values);
            break;

        case kPressPattern:

            if (gSection == kSectionPattern) {
                leave(values);
            } else {
                open_section(values, kSectionPattern);
            }
            break;

        case kPressArpOctave: synthlib_front_panel_edit(user, kProphParamArpOctave, ((chosen(values, kProphParamArpOctave) + 1) % 4) / 3.0);
            break;

        case kPressLatch: way                           = (values[kProphParamArpLatch] >= 0.5) + (2 * (values[kProphParamArpKeySync] >= 0.5)); // off, latch, key sync, both
            way                                         = (way + 1) % 4;
            synthlib_front_panel_edit(user, kProphParamArpLatch, way & 1);
            synthlib_front_panel_edit(user, kProphParamArpKeySync, way >> 1);
            break;

        case kPressHold: gHold                          = !gHold;

            if (!gHold) {
                wheel3(user, 0.5);
            }
            break;

        case kPressOctaveDown: case kPressOctaveUp: way = gOctave + ((id == kPressOctaveUp) ? 1 : -1);
            gOctave                                     = (way > OCTAVES) ? OCTAVES : ((way < -OCTAVES) ? -OCTAVES : way);
            break;

        default:
            break;
    }
}

static bool lit(void * user, uint32_t id, const int32_t * group, const double * values) {
    int  bank = (preset_panel_preset() > 0) ? ((preset_panel_preset() - 1) / BANK) : -1;
    bool latch = values[kProphParamArpLatch] >= 0.5, sync = values[kProphParamArpKeySync] >= 0.5;

    (void)user;
    (void)group;

    if (id < kPressLower) {
        int k = (int)id;

        if (gEditMode) {
            return gSection == k;
        }

        if ((k >= kUpperPe) && (k < kUpperPeDefine)) {
            return values[kProphPPE1SW + (uint32_t)(k - kUpperPe)] >= 0.5;
        }
        return (k == kUpperIntPat) || ((k == kUpperCard) ? (bank >= k) : (bank == k)) || ((k == kUpperPeDefine) && (gSection == kSectionPe));
    }

    if (id < kPressWrite) {
        return gPatternKeys && (gSection < 0) && (chosen(values, kProphParamArpPattern) == (int)(id - kPressLower));
    }

    switch (id) {
        case kPressEnter: return (gEntry[0] != '\0') && blink();

        case kPressPattern: return gSection == kSectionPattern;

        case kPressHold: return gHold;

        case kPressCompare: return synthlib_panel_ui_comparing(user);

        case kPressOctaveDown: return gOctave < 0;

        case kPressOctaveUp: return gOctave > 0;

        case kLedPerformance: return !gEditMode;

        case kLedEdit: return gEditMode && blink();

        case kLedPatterns: return gPatternKeys && (gSection < 0) && blink();

        case kLedPrograms: return !gPatternKeys && (gSection < 0);

        case kLedLatch: return latch && sync;

        case kLedLatch + 1: return sync && !latch;

        case kLedLatch + 2: return latch && !sync;

        case kLedSpeed: return (values[kProphParamArpOn] >= 0.5) && (fmod(now_s() * proph_draw_tempo() / 60.0, 1.0) < 0.5);

        default: break;
    }

    if ((id >= kLedArpOctave) && (id < (kLedArpOctave + 3))) {
        return chosen(values, kProphParamArpOctave) == (3 - (int)(id - kLedArpOctave));
    }
    return false;
}

// ---- The display with no page of fields up - notes §2 --------------------------------------------------------

static void rest(void * user, char * upper, char * lower, size_t len) {
    const double * values = synthlib_panel_ui_values();
    size_t         n      = 0;

    follow(values);
    (void)user;

    if (on_menu()) {
        snprintf(upper, len, "%s", entry()->title);

        for (int k = 0; (k < BLOCKS) && (n < len); k++) {
            const char * label = block(values, k).label;

            if (label != NULL) {
                n += (size_t)snprintf(lower + n, len - n, (k == gChoice) ? ">[%s]<  " : "  %s    ", label);
            }
        }

        return;
    }

    if ((entry() != NULL) && (entry()->kind == eEntryName)) {
        snprintf(upper, len, "%s", entry()->title);
        preset_panel_rest(NULL, 0, lower, len);
        return;
    }

    if ((gNotice[0] != '\0') && ((now_s() - gNoticeAt) < NOTICE_S)) {
        snprintf(upper, len, "%s", gNotice);
        return;
    }
    char label[16], name[32], category[24] = "";

    preset_panel_rest(label, len, name, sizeof(name));
    (void)synthlib_front_panel_text(kProphPProgramCategory, category, sizeof(category));

    if (gEntry[0] != '\0') {
        snprintf(label, sizeof(label), "%.1s%s_", label, gEntry);
    }
    snprintf(upper, len, "%s:%s  [%s]  PAT:%s", label, name, category, kPatternNames[chosen(values, kProphParamArpPattern)]);
}

// a performance knob: what it moves first, and how it stands
static bool bar(void * user, uint32_t place, const double * values, char * label, size_t len, double * at) {
    tProphKnobEdit edits[PROPH_KNOB_PAGES];

    (void)user;

    if (gSection >= 0) {
        return false;
    }
    *at = values[kProphPPENob1Value + place];

    if (proph_patch_knob(values, (int)place, edits) > 0) {
        snprintf(label, len, "%s", gProphParams[edits[0].paramId].shortTitle);
    }
    return true;
}

static const char * typing(void * user) {
    (void)user;
    return ((gSection >= 0) && (gEntry[0] != '\0')) ? gEntry : NULL;
}

// ---- Tooltips ------------------------------------------------------------------------------------------------
/* *INDENT-OFF* */
static const tSynthLibFrontTip kTips[] = {
    {eSynthLibFrontButton, kPressUpper, kPressUpper, "A / Oscillators\nGoes to the first bank of sounds. In edit mode: opens the oscillators on the display."},
    {eSynthLibFrontButton, kPressUpper + 1, kPressUpper + 1, "B / Wave Shape\nGoes to the second bank of sounds. In edit mode: opens the wave shapers on the display."},
    {eSynthLibFrontButton, kPressUpper + 2, kPressUpper + 2, "Card / Mixer\nGoes through the banks you have added. In edit mode: opens the mixer on the display."},
    {eSynthLibFrontButton, kPressUpper + 3, kPressUpper + 3, "Int Pat / Filter\nThe arpeggiator always uses the patterns inside. In edit mode: opens the filters on the display."},
    {eSynthLibFrontButton, kPressUpper + 4, kPressUpper + 4, "Card Pat / Amp\nThere is no card here. In edit mode: opens the amplifiers on the display."},
    {eSynthLibFrontButton, kPressUpper + 5, kPressUpper + 5, "PE1 / Effect\nTurns the first set of knob assignments on or off. In edit mode: opens the effects on the display."},
    {eSynthLibFrontButton, kPressUpper + 6, kPressUpper + 6, "PE2 / Envelopes\nTurns the second set of knob assignments on or off. In edit mode: opens the envelopes on the display."},
    {eSynthLibFrontButton, kPressUpper + 7, kPressUpper + 7, "PE3 / LFO\nTurns the third set of knob assignments on or off. In edit mode: opens the LFOs on the display."},
    {eSynthLibFrontButton, kPressUpper + 8, kPressUpper + 8, "PE4 / Common\nTurns the fourth set of knob assignments on or off. In edit mode: opens the keys, scale and controllers on the display."},
    {eSynthLibFrontButton, kPressUpper + 9, kPressUpper + 9, "PE Define / Global\nOpens what the five knobs turn on the display. In edit mode: opens the settings of the whole plug-in."},
    {eSynthLibFrontButton, kPressLower, kPressLower + PATTERNS - 1, "Pattern / Number\nChooses an arpeggio pattern, or types a sound number or a value, as the lights at the left of the row show."},
    {eSynthLibFrontButton, kPressWrite, kPressWrite, "Write\nKeeps the sound as it is now, in a place you choose."},
    {eSynthLibFrontButton, kPressMode, kPressMode, "Performance / Edit\nChanges what the upper row of buttons does: play with the sound, or open its settings on the display."},
    {eSynthLibFrontButton, kPressCompare, kPressCompare, "Compare\nGoes back to the sound as it was stored, and again to your changes, to hear the difference."},
    {eSynthLibFrontButton, kPressDigits, kPressDigits, "Pattern / Number\nChanges what the lower row of buttons does: choose an arpeggio pattern, or type numbers."},
    {eSynthLibFrontButton, kPressPageLeft, kPressPageRight, "Page\nGoes to the page before or after this one on the display."},
    {eSynthLibFrontButton, kPressCursorLeft, kPressCursorRight, "Cursor\nMoves to the setting before or after this one on the display."},
    {eSynthLibFrontButton, kPressDown, kPressDown, "Value -\nLowers the setting marked on the display. With none open: the sound before this one."},
    {eSynthLibFrontButton, kPressUp, kPressUp, "Value +\nRaises the setting marked on the display. With none open: the sound after this one."},
    {eSynthLibFrontButton, kPressEnter, kPressEnter, "Enter\nTakes the number typed, or opens what the display shows. With nothing open: the list of sounds."},
    {eSynthLibFrontButton, kPressExit, kPressExit, "Exit\nDrops the number typed, or goes back a step on the display."},
    {eSynthLibFrontButton, kPressPattern, kPressPattern, "Pattern Define\nOpens the steps of the arpeggio pattern on the display."},
    {eSynthLibFrontButton, kPressArpOctave, kPressArpOctave, "Arpeggio Octave\nSteps through how many octaves the run climbs, one to four. None lit is one."},
    {eSynthLibFrontButton, kPressLatch, kPressLatch, "Latch / Key Sync\nSteps through keeping the run going after the keys are let go, starting it with the first key, both, or neither."},
    {eSynthLibFrontButton, kPressHold, kPressHold, "Wheel 3 Hold\nKeeps wheel 3 where you leave it. Off lets it spring back to the middle."},
    {eSynthLibFrontButton, kPressOctaveDown, kPressOctaveDown, "Octave Down\nMoves the keyboard below down an octave."},
    {eSynthLibFrontButton, kPressOctaveUp, kPressOctaveUp, "Octave Up\nMoves the keyboard below up an octave."},
    {eSynthLibFrontKnob, kKnobSpeed, kKnobSpeed, "Speed\nShows the tempo, which is always the host's."},
    {eSynthLibFrontWheel, kMoveWheel1, kMoveWheel1, "Wheel 1\nBends the pitch, and springs back when let go."},
    {eSynthLibFrontWheel, kMoveWheel2, kMoveWheel2, "Wheel 2\nThe mod wheel. What it does is up to the sound: often vibrato or a brighter filter."},
    {eSynthLibFrontWheel, kMoveWheel3, kMoveWheel3, "Wheel 3\nPushed up and pulled down it does two things, both up to the sound. It springs back unless Hold is on."},
    {eSynthLibFrontPad, kMoveRibbon, kMoveRibbon, "Ribbon\nTouch it to play the sound: left and right do one thing, and up and down another, both up to the sound."},
};
/* *INDENT-ON* */

const tSynthLibFrontPanel gProphFrontPanel = {
    .x               = PANEL_X,
    .y               = PANEL_Y,
    .originX         = PANEL_LEFT,
    .scaleX          = SCALE,
    .scaleY          = SCALE,
    .parts           = kParts,
    .count           = COUNT(kParts),
    .fillTop         =                   103.0,
    .fillBottom      =                   604.0,
    .knobSize        =                    24.0,
    .buttonW         =                    13.6,
    .buttonH         =                    13.6,
    .ledSize         =                     4.0,
    .textH           =                     4.2,
    .roundButtons    = true,
    .knobStyle       = eSynthLibFrontKnobsDome,
    .placeH          =                     3.9,
    .textMinH        =                     2.6,
    .knobColour      = SILVER,
    .buttonColour    =                0x303236,
    .litColour       =                0xFF3B30,
    .dimInk          = FAINT,
    .shiftInk        = PALE,
    .displayColour   =                0x7FCB3E,
    .displayInk      =                0x13260B,
    .displayValues   = FIELDS,
    .displayColumns  = true,
    .displayTwoLines = true,
    .displayPad      =                     3.0,
    .shiftGroup      =                      -1,
    .knob            = knob,
    .press           = press,
    .lit             = lit,
    .rest            = rest,
    .own             = own,
    .turn            = turn,
    .move            = move,
    .spot            = spot,
    .key             = key,
    .bar             = bar,
    .typing          = typing,
    .tips            = kTips,
    .tipCount        = COUNT(kTips),
};
