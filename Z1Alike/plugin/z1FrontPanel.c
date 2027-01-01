/*
 * Z1Alike - the instrument's front panel, as the PANEL tab.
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
// Notes: Docs/code-notes/z1FrontPanel.md - "// notes §k" refers there.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "z1FrontPanel.h"
#include "z1Draw.h"
#include "z1Params.h"
#include "z1Patch.h"

#define COUNT(a)    ((uint32_t)(sizeof(a) / sizeof((a)[0])))
#define NONE           SYNTHLIB_FRONT_NONE
#define OWN            SYNTHLIB_FRONT_OWN
#define TABS           (5)                    // parameters under the display at once, one for each of its knobs
#define MAX_ITEMS      (160)
#define ENTRY_LEN      (6)
#define LOWEST_KEY     (36)
#define WHITE_KEYS     (36)
#define ARP_PRESETS    (5)                    // and as many in each of the three user rows

#define SCALE          (0.37)                 // notes §1
#define PANEL_X        (0.0)
#define PANEL_Y        (78.0)
#define PANEL_LEFT     (285.0)

#define BODY           (0xB0B7C4)
#define BODY_EDGE      (0x8790A0)
#define EDITOR         (0xCDD2DA)
#define EDITOR_LOW     (0xC4CAD3)
#define NAVY           (0x152644)
#define SLATE_LOW      (0xBFC8D3)
#define KEYCAP         (0xC9CFDA)
#define SILVER         (0xA3ABB9)
#define WHITE          (0xD5DAE2)
#define INK            (0x1E2433)
#define PALE           (0xDDE6F0)
#define FAINT          (0x858D9B)
#define WHEEL          (0x9AA1B0)
#define PAD            (0x5C6F88)
#define RED            (0xFF3A30)

enum {                 // knobs
    kKnobFirstOwn = 0, // Filter EG: attack, decay, sustain, release
    kKnobCutoff1  = 4,
    kKnobReso1,
    kKnobEg1,
    kKnobCutoff2,
    kKnobReso2,
    kKnobEg2,
    kKnobAttack,
    kKnobDecay,
    kKnobSustain,
    kKnobRelease,
    kKnobSpeed,
    kKnobResolution,
    kKnobGate,
    kKnobVelocity,
    kKnobDisplay                              // and the four beside it
};

enum {
    kMovePitch,
    kMoveWheel,
    kMoveVolume,
    kMovePad
};

enum {                 // buttons
    kPressSection = 0, // OSC, MIX, FLT, AMP, EG, LFO, FX, CMN, ARPEGGIO, GLOBAL
    kPressProg    = 10,
    kPressCard,
    kPressBank,
    kPressCompare,
    kPressPageDown,
    kPressPageUp,
    kPressTabDown,
    kPressTabUp,
    kPressLess,
    kPressMore,
    kPressCursorDown,
    kPressCursorUp,
    kPressWrite,
    kPressUtility,
    kPressSign,
    kPressExit,
    kPressEnter,
    kPressFilterSelect,
    kPressMixer,                              // and the three beside it
    kPressPadHold = kPressMixer + 4,
    kPressPortamento,
    kPressSw1,
    kPressSw2,
    kPressArpOn,
    kPressArpKeyboard,
    kPressArpLatch,
    kPressArpSync,
    kPressOctaves,
    kPressArpRow,
    kPressArpPattern,                         // and the four beside it
    kPressDigit = kPressArpPattern + ARP_PRESETS,
    kLedOctave  = kPressDigit + 10,           // 4, 3, 2
    kLedUser    = kLedOctave + 3,
    kLedFilter  = kLedUser + 3,               // 1, 2, both
    kLedSpeed   = kLedFilter + 3
};

typedef struct {
    const char *               title;
    const tSynthLibFrontItem * item;
    uint32_t                   count;
    int                        slot;          // notes §3: the oscillator's or effect's own sections follow; 0 for none
} tMenuPage;

typedef struct {
    const tMenuPage * pages;
    uint32_t          count;
} tMenuSection;

/* *INDENT-OFF* */   // hand-aligned
#define GAP    {NONE, NULL, NULL}

// notes §3: the display's pages, five to a tab, a tab's title on its first
static const tSynthLibFrontItem kOscSetUp[] = {
    {kZ1ParamOsc1Type, "OSC1", "OSC Set Up: Oscillator Type"}, {kZ1ParamOsc2Type, "OSC2", NULL}, GAP, GAP, GAP,
    {kZ1PZCommonPitchModSource, "Source", "OSC Set Up: Common Pitch Mod."}, {kZ1PZCommonPitchModIntensity, "Int", NULL}, GAP, GAP, GAP,
    {kZ1PPortamentoSW, "Porta", "OSC Set Up: Portamento"}, {kZ1PPortamentoFingeredMode, "Mode", NULL}, {kZ1PPortamentoTime, "Time", NULL},
    {kZ1PZPortamentoTimeModSource, "Source", NULL}, {kZ1PZPortamentoTimeModIntensity, "Int", NULL},
    {kZ1PPitchBenderIntensityPlusX, "Int +X", "OSC Set Up: Pitch Bend"}, {kZ1PPitchBenderStepPlusX, "Step +X", NULL}, {kZ1PPitchBenderIntensityMinusX, "Int -X", NULL}, {kZ1PPitchBenderStepMinusX, "Step -X", NULL}, GAP,
};

#define OSC_PAGE(name, n) \
    {kZ1ParamOsc##n##Octave, "Octave", name ": Pitch"}, {kZ1ParamOsc##n##Semitone, "Semi", NULL}, {kZ1ParamOsc##n##Fine, "Fine", NULL}, {kZ1POSC##n##FrequencyOffset, "Offset", NULL}, GAP, \
    {kZ1POSC##n##PitchModSrource, "Source", name ": Pitch Mod.1"}, {kZ1POSC##n##PitchModIntensity, "Int", NULL}, {kZ1PZOSC##n##PitchMod1Controller, "Ctrl", NULL}, {kZ1PZOSC##n##PitchMod1ControllerIntensity, "Ctrl Int", NULL}, GAP, \
    {kZ1PZOSC##n##PitchMod2Source, "Source", name ": Pitch Mod.2"}, {kZ1PZOSC##n##PitchMod2Intensity, "Int", NULL}, GAP, GAP, GAP, \
    {kZ1POSC##n##PitchSlopeLowKey, "Low Key", name ": Pitch Slope"}, {kZ1POSC##n##PitchSlopeHighKey, "High Key", NULL}, {kZ1POSC##n##PitchSlopeLowerSlope, "Lower", NULL}, {kZ1POSC##n##PitchSlopeHigherSlope, "Higher", NULL}, GAP

static const tSynthLibFrontItem kOsc1[] = {OSC_PAGE("OSC1", 1)};
static const tSynthLibFrontItem kOsc2[] = {OSC_PAGE("OSC2", 2)};
static const tSynthLibFrontItem kSub[]  = {
    {kZ1PSubOSCWaveForm, "Wave", "Sub Oscillator: Wave Form"}, GAP, GAP, GAP, GAP,
    {kZ1PZSubOctave, "Octave", "Sub Oscillator: Pitch"}, {kZ1PZSubSemitone, "Semi", NULL}, {kZ1PZSubFineTune, "Fine", NULL}, {kZ1PZSubFrequencyOffset, "Offset", NULL}, GAP,
    {kZ1PZSubPitchMod1Source, "Source", "Sub Oscillator: Pitch Mod.1"}, {kZ1PZSubPitchMod1Intensity, "Int", NULL}, {kZ1PZSubPitchMod1Controller, "Ctrl", NULL}, {kZ1PZSubPitchMod1ControllerIntensity, "Ctrl Int", NULL}, GAP,
    {kZ1PZSubPitchMod2Source, "Source", "Sub Oscillator: Pitch Mod.2"}, {kZ1PZSubPitchMod2Intensity, "Int", NULL}, GAP, GAP, GAP,
    {kZ1PZSubCenterKey, "Center", "Sub Oscillator: Pitch Slope"}, {kZ1PZSubLowerSlope, "Lower", NULL}, {kZ1PZSubHigherSlope, "Higher", NULL}, GAP, GAP,
};
static const tSynthLibFrontItem kNoise[] = {
    {kZ1PZNoiseFilterType, "Type", "Noise Generator: Filter"}, {kZ1PZNoiseFilterInputTrim, "Trim", NULL}, {kZ1PNoiseLPFFrequency, "Cutoff", NULL}, {kZ1PNoiseLPFFrequencyKBDTRK, "Kbd Trk", NULL}, {kZ1PZNoiseFilterResonance, "Reso", NULL},
    {kZ1PZNoiseFilterCutoffMod1Source, "Source", "Noise Generator: Cutoff Mod.1/2"}, {kZ1PZNoiseFilterCutoffMod1Intensity, "Int", NULL}, GAP, {kZ1PZNoiseFilterCutoffMod2Source, "Source", NULL}, {kZ1PZNoiseFilterCutoffMod2Intensity, "Int", NULL},
};

static const tSynthLibFrontItem kMixLevel[] = {
    {kZ1ParamOsc1Mix, "OSC1", "Mix Level: Output 1"}, {kZ1POSC2MixerOutput1Level, "OSC2", NULL}, {kZ1PSubOSCMixerOutput1Level, "Sub", NULL}, {kZ1PNoiseMixerOutput1Level, "Noise", NULL}, {kZ1PFeedbackMixerOutput1Level, "Fback", NULL},
    {kZ1POSC1MixerOutput2Level, "OSC1", "Mix Level: Output 2"}, {kZ1POSC2MixerOutput2Level, "OSC2", NULL}, {kZ1PSubOSCMixerOutput2Level, "Sub", NULL}, {kZ1PNoiseMixerOutput2Level, "Noise", NULL}, {kZ1PFeedbackMixerOutput2Level, "Fback", NULL},
};
#define MIX_MOD(name, n) \
    {kZ1P##n##MixerOutput1LevelModSource, "Out1 Src", "Mix Mod.: " name}, {kZ1P##n##MixerOutput1LevelModIntensity, "Int", NULL}, GAP, {kZ1P##n##MixerOutput2LevelModSource, "Out2 Src", NULL}, {kZ1P##n##MixerOutput2LevelModIntensity, "Int", NULL}
static const tSynthLibFrontItem kMixMod[] = {MIX_MOD("OSC1", OSC1), MIX_MOD("OSC2", OSC2), MIX_MOD("Sub OSC", SubOSC), MIX_MOD("Noise", Noise), MIX_MOD("Feedback", Feedback)};

static const tSynthLibFrontItem kRouting[] = {{kZ1PFilterRouting, "Routing", "Filter Routing"}, {kZ1ParamFilterLink, "Link", NULL}, {kZ1ParamFilterTrim, "Trim 1", NULL}, {kZ1PFilter2InputTrim, "Trim 2", NULL}, GAP};
static const tSynthLibFrontItem kFilter1[] = {
    {kZ1ParamFilterType, "Type", "Filter 1: Filter"}, {kZ1ParamFilterTrim, "Trim", NULL}, {kZ1ParamCutoff, "Cutoff", NULL}, {kZ1ParamResonance, "Reso", NULL}, GAP,
    {kZ1PFilter1CutoffFrequencyModEG, "EG", "Filter 1: Cutoff Mod.EG"}, {kZ1PFilter1CutoffFrequencyModEGInt, "Int", NULL}, GAP, GAP, GAP,
    {kZ1PFilter1CutoffFrequencyModSource, "Source", "Filter 1: Cutoff Mod.1/2"}, {kZ1PFilter1CutoffFrequencyModIntensity, "Int", NULL}, GAP, {kZ1PZFilter1CutoffMod2Source, "Source", NULL}, {kZ1PZFilter1CutoffMod2Intensity, "Int", NULL},
    {kZ1PFilter1ResonanceModSource, "Source", "Filter 1: Resonance Mod."}, {kZ1PFilter1ResonanceModIntensity, "Int", NULL}, GAP, GAP, GAP,
    {kZ1PZFilter1BInputTrim, "Trim", "Filter 1: Filter B (2BPF)"}, {kZ1PZFilter1BCutoff, "Cutoff", NULL}, {kZ1PZFilter1BResonance, "Reso", NULL}, {kZ1PZFilter1BResonanceModIntensity, "Reso Int", NULL}, GAP,
    {kZ1PZFilter1BCutoffModEGIntensity, "EG Int", "Filter 1: Filter B Cutoff Mod."}, {kZ1PZFilter1BCutoffMod1Intensity, "Mod1 Int", NULL}, {kZ1PZFilter1BCutoffMod2Intensity, "Mod2 Int", NULL}, GAP, GAP,
};
static const tSynthLibFrontItem kKbd1[] = {
    {kZ1PFilter1CutoffFrequencyKBDTRKLowKey, "Low Key", "Filter 1 Fc Kbd: Cutoff Kbd Track"}, {kZ1PFilter1CutoffFrequencyKBDTRKHighKey, "High Key", NULL}, {kZ1PFilter1CutoffFrequencyKBDTRKLowerIntensity, "Lower", NULL}, {kZ1PFilter1CutoffFrequencyKBDTRKHigherIntensity, "Higher", NULL}, GAP,
    {kZ1PZFilter1BKBDTRKLowKey, "Low Key", "Filter 1 Fc Kbd: Filter B"}, {kZ1PZFilter1BKBDTRKHighKey, "High Key", NULL}, {kZ1PZFilter1BKBDTRKLowerIntensity, "Lower", NULL}, {kZ1PZFilter1BKBDTRKHigherIntensity, "Higher", NULL}, GAP,
};
static const tSynthLibFrontItem kFilter2[] = {
    {kZ1PFilter2FilterType, "Type", "Filter 2: Filter"}, {kZ1PFilter2InputTrim, "Trim", NULL}, {kZ1PFilter2CutoffFrequency, "Cutoff", NULL}, {kZ1PFilter2Resonance, "Reso", NULL}, GAP,
    {kZ1PFilter2CutoffFrequencyModEG, "EG", "Filter 2: Cutoff Mod.EG"}, {kZ1PFilter2CutoffFrequencyModEGInt, "Int", NULL}, GAP, GAP, GAP,
    {kZ1PFilter2CutoffFrequencyModSource, "Source", "Filter 2: Cutoff Mod.1/2"}, {kZ1PFilter2CutoffFrequencyModIntensity, "Int", NULL}, GAP, {kZ1PZFilter2CutoffMod2Source, "Source", NULL}, {kZ1PZFilter2CutoffMod2Intensity, "Int", NULL},
    {kZ1PFilter2ResonanceModSource, "Source", "Filter 2: Resonance Mod."}, {kZ1PFilter2ResonanceModIntensity, "Int", NULL}, GAP, GAP, GAP,
    {kZ1PZFilter2BInputTrim, "Trim", "Filter 2: Filter B (2BPF)"}, {kZ1PZFilter2BCutoff, "Cutoff", NULL}, {kZ1PZFilter2BResonance, "Reso", NULL}, {kZ1PZFilter2BResonanceModIntensity, "Reso Int", NULL}, GAP,
    {kZ1PZFilter2BCutoffModEGIntensity, "EG Int", "Filter 2: Filter B Cutoff Mod."}, {kZ1PZFilter2BCutoffMod1Intensity, "Mod1 Int", NULL}, {kZ1PZFilter2BCutoffMod2Intensity, "Mod2 Int", NULL}, GAP, GAP,
};
static const tSynthLibFrontItem kKbd2[] = {
    {kZ1PFilter2CutoffFrequencyKBDTRKLowKey, "Low Key", "Filter 2 Fc Kbd: Cutoff Kbd Track"}, {kZ1PFilter2CutoffFrequencyKBDTRKHighKey, "High Key", NULL}, {kZ1PFilter2CutoffFrequencyKBDTRKLowerIntensity, "Lower", NULL}, {kZ1PFilter2CutoffFrequencyKBDTRKHigherIntensity, "Higher", NULL}, GAP,
    {kZ1PZFilter2BKBDTRKLowKey, "Low Key", "Filter 2 Fc Kbd: Filter B"}, {kZ1PZFilter2BKBDTRKHighKey, "High Key", NULL}, {kZ1PZFilter2BKBDTRKLowerIntensity, "Lower", NULL}, {kZ1PZFilter2BKBDTRKHigherIntensity, "Higher", NULL}, GAP,
};

#define AMP_PAGE(n) \
    {kZ1PAmp##n##Amplitude, "Level", "Amplitude: Amp" #n}, {kZ1PAmp##n##AmplitudeModEG, "EG", NULL}, {kZ1PAmp##n##AmplitudeModEGIntensity, "EG Int", NULL}, {kZ1PAmp##n##AmplitudeModSource, "Source", NULL}, {kZ1PAmp##n##AmplitudeModIntensity, "Int", NULL}, \
    {kZ1PAmp##n##AmplitudeKBDTRKLowKey, "Low Key", "Amplitude: Amp" #n " Kbd Track"}, {kZ1PAmp##n##AmplitudeKBDTRKHighKey, "High Key", NULL}, {kZ1PAmp##n##AmplitudeKBDTRKLowerIntensity, "Lower", NULL}, {kZ1PAmp##n##AmplitudeKBDTRKHigherIntensity, "Higher", NULL}, GAP
static const tSynthLibFrontItem kAmplitude[] = {
    AMP_PAGE(1), AMP_PAGE(2),
    {kZ1ParamVolume, "Output", "Amplitude: Output"}, GAP, {kZ1POutputPanpot, "Panpot", NULL}, {kZ1POutputPanpotModSource, "Source", NULL}, {kZ1POutputPanpotModIntensity, "Int", NULL},
};

#define EG_MODS(name, n) \
    {kZ1PZ##n##LevelModSource, "Source", name ": EG Level Mod."}, {kZ1PZ##n##LevelModIntensity, "Int", NULL}, {kZ1P##n##VelocityControlLevel, "Velocity", NULL}, GAP, GAP, \
    {kZ1PZ##n##TimeModSource, "Source", name ": EG Time Mod."}, {kZ1PZ##n##TimeModIntensity, "Int", NULL}, GAP, GAP, GAP, \
    {kZ1PZ##n##NodeTimeModSource, "Source", name ": Node Time Mod."}, {kZ1PZ##n##AttackTimeModIntensity, "Attack", NULL}, {kZ1PZ##n##DecayTimeModIntensity, "Decay", NULL}, {kZ1PZ##n##SlopeTimeModIntensity, "Slope", NULL}, {kZ1PZ##n##ReleaseTimeModIntensity, "Release", NULL}
#define EG_PAGE(n) \
    GAP, {kZ1P##n##AttackTime, "Attack", #n ": Time"}, {kZ1P##n##DecayTime, "Decay", NULL}, {kZ1P##n##SlopeTime, "Slope", NULL}, {kZ1P##n##ReleaseTime, "Release", NULL}, \
    {kZ1P##n##StartLevel, "Start", #n ": Level"}, {kZ1P##n##AttackLevel, "Attack", NULL}, {kZ1P##n##BreakPoint, "Break", NULL}, {kZ1P##n##SustainLevel, "Sustain", NULL}, {kZ1P##n##ReleaseLevel, "Release", NULL}, \
    EG_MODS(#n, n)
static const tSynthLibFrontItem kAmpEg[] = {
    GAP, {kZ1ParamAmpAttack, "Attack", "Amp EG: Time"}, {kZ1ParamAmpDecay, "Decay", NULL}, {kZ1ParamAmpSlope, "Slope", NULL}, {kZ1ParamAmpRelease, "Release", NULL},
    {kZ1ParamAmpStart, "Start", "Amp EG: Level"}, {kZ1ParamAmpAttackLevel, "Attack", NULL}, {kZ1ParamAmpBreak, "Break", NULL}, {kZ1ParamAmpSustain, "Sustain", NULL}, GAP,
    EG_MODS("Amp EG", AmpEG)
};
static const tSynthLibFrontItem kEg1[] = {EG_PAGE(EG1)};
static const tSynthLibFrontItem kEg2[] = {EG_PAGE(EG2)};
static const tSynthLibFrontItem kEg3[] = {EG_PAGE(EG3)};
static const tSynthLibFrontItem kEg4[] = {EG_PAGE(EG4)};

#define LFO_PAGE(n) \
    {kZ1P##n##WaveForm, "Wave", #n ": Wave Form"}, {kZ1P##n##KeySyncSW, "Key Sync", NULL}, {kZ1P##n##Mode, "Mode", NULL}, GAP, GAP, \
    {kZ1P##n##Frequency, "Freq", #n ": Frequency, Mod.1"}, GAP, GAP, {kZ1P##n##FrequencyModSource, "Source", NULL}, {kZ1P##n##FrequencyModIntensity, "Int", NULL}, \
    GAP, GAP, GAP, {kZ1PZ##n##FrequencyMod2Source, "Source", #n ": Frequency Mod.2"}, {kZ1PZ##n##FrequencyMod2Intensity, "Int", NULL}, \
    {kZ1P##n##AmplitudeModSource, "Source", #n ": Amplitude"}, {kZ1P##n##AmplitudeModIntensity, "Int", NULL}, {kZ1P##n##Offset, "Offset", NULL}, {kZ1P##n##Delay, "Delay", NULL}, {kZ1P##n##FadeIn, "Fade In", NULL}, \
    {kZ1PZ##n##MIDISync, "Sync", #n ": MIDI Sync"}, {kZ1PZ##n##MIDISyncBase, "Base", NULL}, {kZ1PZ##n##MIDISyncTime, "Times", NULL}, GAP, GAP
static const tSynthLibFrontItem kLfo1[] = {LFO_PAGE(LFO1)};
static const tSynthLibFrontItem kLfo2[] = {LFO_PAGE(LFO2)};
static const tSynthLibFrontItem kLfo3[] = {LFO_PAGE(LFO3)};
static const tSynthLibFrontItem kLfo4[] = {LFO_PAGE(LFO4)};

static const tSynthLibFrontItem kFxSetUp[] = {
    {kZ1ParamFxSend, "Send", "Effect Set Up: Select"}, {kZ1ParamFx1Type, "Fx1", NULL}, {kZ1ParamFx2Type, "Fx2", NULL}, {kZ1ParamMasterFxType, "Mst.Fx", NULL}, GAP,
    {kZ1ParamFxSendModSource, "Source", "Effect Set Up: Send Mod."}, {kZ1ParamFxSendModIntensity, "Int", NULL}, GAP, GAP, GAP,
};
static const tSynthLibFrontItem kFx1[]    = {{kZ1ParamFx1Type, "Fx1", "Fx1: Select"}, GAP, GAP, GAP, GAP};
static const tSynthLibFrontItem kFx2[]    = {{kZ1ParamFx2Type, "Fx2", "Fx2: Select"}, GAP, GAP, GAP, GAP};
static const tSynthLibFrontItem kFxM[]    = {{kZ1ParamMasterFxType, "Mst.Fx", "Mst.Fx: Select"}, GAP, GAP, GAP, GAP};
static const tSynthLibFrontItem kFxEq[]   = {{kZ1PZEQHighFreq, "High Fc", "Mst.EQ"}, {kZ1PZEQHighGain, "High", NULL}, {kZ1PZEQLowFreq, "Low Fc", NULL}, {kZ1PZEQLowGain, "Low", NULL}, GAP};

static const tSynthLibFrontItem kVoice[]  = {
    {kZ1ParamPolyMode, "Assign", "CMN Voice: Voice Assign"}, {kZ1ParamEnvTrigger, "Trigger", NULL}, {kZ1PKeyPriority, "Priority", NULL}, {kZ1PHold, "Hold", NULL}, GAP,
    {kZ1ParamRetriggerController, "Ctrl", "CMN Voice: Retrigger"}, {kZ1ParamRetriggerThreshold, "Thresh", NULL}, GAP, GAP, GAP,
    {kZ1PZUnisonSwitch, "Unison", "CMN Voice: Unison"}, {kZ1PZUnisonType, "Type", NULL}, {kZ1PZUnisonMode, "Mode", NULL}, {kZ1PZUnisonDetune, "Detune", NULL}, GAP,
    {kZ1PScaleType, "Type", "CMN Voice: Scale"}, {kZ1PScaleKey, "Key", NULL}, {kZ1PRandomPitchIntensity, "Random", NULL}, GAP, GAP,
};
static const tSynthLibFrontItem kSwPedal[] = {
    {kZ1ParamSw1Function, "SW1", "CMN SW & Pedal: SW1, SW2"}, {kZ1ParamSw1Mode, "Mode", NULL}, GAP, {kZ1ParamSw2Function, "SW2", NULL}, {kZ1ParamSw2Mode, "Mode", NULL},
    {kZ1ParamFootSwFunction, "Foot SW", "CMN SW & Pedal: Foot"}, {kZ1ParamFootSwMode, "Mode", NULL}, GAP, {kZ1ParamPedalFunction, "Pedal", NULL}, GAP,
};
#define PE_KNOB(p, k) \
    {kZ1PPE##p##Knob##k##Parameter, "Param", "CMN PE Define: PE" #p " Knob " #k}, {kZ1PPE##p##Knob##k##LeftValue, "Left", NULL}, {kZ1PPE##p##Knob##k##RightValue, "Right", NULL}, {kZ1PPE##p##Knob##k##Curve, "Curve", NULL}, GAP
#define PE_KNOBS(p)    PE_KNOB(p, 1), PE_KNOB(p, 2), PE_KNOB(p, 3), PE_KNOB(p, 4), PE_KNOB(p, 5)
static const tSynthLibFrontItem kPeDefine[] = {PE_KNOBS(1), PE_KNOBS(2), PE_KNOBS(3), PE_KNOBS(4)};

static const tSynthLibFrontItem kArpSetUp[] = {
    {kZ1ParamArpPattern, "Pattern", "Arpeggio: Set Up"}, {kZ1ParamArpOctave, "Octave", NULL}, {kZ1ParamArpResolution, "Reso", NULL}, {kZ1ParamArpAuto, "Prog Arp", NULL}, {kZ1ParamArpTiming, "Timing", NULL},
};
static const tSynthLibFrontItem kArpPattern[] = {
    {kZ1ParamArpSort, "Sort", "Arpeggio: Pattern"}, {kZ1ParamArpLatch, "Latch", NULL}, {kZ1ParamArpKeySync, "Key Sync", NULL}, {kZ1ParamArpScanBottom, "Bottom", NULL}, {kZ1ParamArpScanTop, "Top", NULL},
    {kZ1ParamArpGate, "Gate", "Arpeggio: Gate, Velocity, Swing"}, GAP, {kZ1ParamArpVelocity, "Velocity", NULL}, GAP, {kZ1ParamArpSwing, "Swing", NULL},
    {kZ1ParamArpLength, "Length", "Arpeggio: User Pattern"}, GAP, {kZ1ParamArpType, "Type", NULL}, GAP, {kZ1ParamArpOctMotion, "Oct Move", NULL},
};
static const tSynthLibFrontItem kArpStep[] = {
    {kZ1ParamArpStep, "Step", "Arpeggio: Step Edit"}, {kZ1ParamArpStepPitch, "Pitch", NULL}, {kZ1ParamArpStepVelocity, "Velocity", NULL}, {kZ1ParamArpStepGate, "Gate", NULL}, {kZ1ParamArpStepFlam, "Flam", NULL},
    {kZ1ParamArpTone0 + 0, "Tone 0", "Arpeggio: Step Tones"}, {kZ1ParamArpTone0 + 1, "Tone 1", NULL}, {kZ1ParamArpTone0 + 2, "Tone 2", NULL}, {kZ1ParamArpTone0 + 3, "Tone 3", NULL}, {kZ1ParamArpTone0 + 4, "Tone 4", NULL},
    {kZ1ParamArpTone0 + 5, "Tone 5", "Arpeggio: Step Tones"}, {kZ1ParamArpTone0 + 6, "Tone 6", NULL}, {kZ1ParamArpTone0 + 7, "Tone 7", NULL}, {kZ1ParamArpTone0 + 8, "Tone 8", NULL}, {kZ1ParamArpTone0 + 9, "Tone 9", NULL},
};
static const tSynthLibFrontItem kTune[]  = {{kZ1ParamMasterTune, "Tune", "Global: Master Tune"}, {kZ1ParamEffectsBypass, "Effects", NULL}, GAP, GAP, GAP};
static const tSynthLibFrontItem kScale[] = {
    {kZ1ParamUserScale0 + 0, "C", "Global: User Octave Scale"}, {kZ1ParamUserScale0 + 1, "C#", NULL}, {kZ1ParamUserScale0 + 2, "D", NULL}, {kZ1ParamUserScale0 + 3, "D#", NULL}, {kZ1ParamUserScale0 + 4, "E", NULL},
    {kZ1ParamUserScale0 + 5, "F", "Global: User Octave Scale"}, {kZ1ParamUserScale0 + 6, "F#", NULL}, {kZ1ParamUserScale0 + 7, "G", NULL}, {kZ1ParamUserScale0 + 8, "G#", NULL}, {kZ1ParamUserScale0 + 9, "A", NULL},
    {kZ1ParamUserScale0 + 10, "A#", "Global: User Octave Scale"}, {kZ1ParamUserScale0 + 11, "B", NULL}, GAP, GAP, GAP,
};

#define PAGE(title, items, slot)    {title, items, COUNT(items), slot}
static const tMenuPage kOscPages[] = {PAGE("OSC Set Up", kOscSetUp, 0), PAGE("OSC1", kOsc1, 1), PAGE("OSC2", kOsc2, 2), PAGE("Sub Oscillator", kSub, 0), PAGE("Noise Generator", kNoise, 0)};
static const tMenuPage kMixPages[] = {PAGE("Mix Level", kMixLevel, 0), PAGE("Mix Mod.", kMixMod, 0)};
static const tMenuPage kFltPages[] = {PAGE("Filter Routing", kRouting, 0), PAGE("Filter 1", kFilter1, 0), PAGE("Filter 1 Fc Kbd", kKbd1, 0), PAGE("Filter 2", kFilter2, 0), PAGE("Filter 2 Fc Kbd", kKbd2, 0)};
static const tMenuPage kAmpPages[] = {PAGE("Amplitude", kAmplitude, 0), PAGE("Amp EG", kAmpEg, 0)};
static const tMenuPage kEgPages[]  = {PAGE("EG1", kEg1, 0), PAGE("EG2", kEg2, 0), PAGE("EG3", kEg3, 0), PAGE("EG4", kEg4, 0)};
static const tMenuPage kLfoPages[] = {PAGE("LFO1", kLfo1, 0), PAGE("LFO2", kLfo2, 0), PAGE("LFO3", kLfo3, 0), PAGE("LFO4", kLfo4, 0)};
static const tMenuPage kFxPages[]  = {PAGE("Effect Set Up", kFxSetUp, 0), PAGE("Fx1", kFx1, 3), PAGE("Fx2", kFx2, 4), PAGE("Mst.Fx", kFxM, 5), PAGE("Mst.EQ", kFxEq, 0)};
static const tMenuPage kCmnPages[] = {PAGE("CMN Voice", kVoice, 0), PAGE("CMN SW & Pedal", kSwPedal, 0), PAGE("CMN PE Define", kPeDefine, 0)};
static const tMenuPage kArpPages[] = {PAGE("Arpeggio", kArpSetUp, 0), PAGE("Pattern", kArpPattern, 0), PAGE("Step Edit", kArpStep, 0)};
static const tMenuPage kGlbPages[] = {PAGE("Global", kTune, 0), PAGE("User Scale", kScale, 0)};
static const tMenuSection kSections[] = {
    {kOscPages, COUNT(kOscPages)}, {kMixPages, COUNT(kMixPages)}, {kFltPages, COUNT(kFltPages)}, {kAmpPages, COUNT(kAmpPages)}, {kEgPages, COUNT(kEgPages)},
    {kLfoPages, COUNT(kLfoPages)}, {kFxPages, COUNT(kFxPages)},   {kCmnPages, COUNT(kCmnPages)}, {kArpPages, COUNT(kArpPages)}, {kGlbPages, COUNT(kGlbPages)},
};

// ---- What is on it - notes §1 ---------------------------------------------------------------------------------

#define PLATE(x, y, w, h, fill)           {eSynthLibFrontPlate, 0, x, y, w, h, NULL, NULL, 0, fill, eSynthLibFrontNothing, 0, 0}
#define ROUND(x, y, w, h, r, fill)        {eSynthLibFrontRound, 0, x, y, w, h, NULL, NULL, 0, fill, eSynthLibFrontNothing, 0, r}
#define LINE(x, y, x2, y2, ink)           {eSynthLibFrontLine, 0, x, y, x2, y2, NULL, NULL, ink, 0, eSynthLibFrontNothing, 0, 1}
#define FIT(x, y, w, h, text, ink)        {eSynthLibFrontText, 0, x, y, w, h, text, NULL, ink, 0, eSynthLibFrontNothing, 0, 0}
#define RIGHT(x, y, w, h, text, ink)      {eSynthLibFrontTextRight, 0, x, y, w, h, text, NULL, ink, 0, eSynthLibFrontNothing, 0, 0}
#define KNOB(x, y, text, id, cap, quiet)  {eSynthLibFrontKnob, id, x, y, 0, 0, NULL, NULL, INK, cap, eSynthLibFrontNothing, 0, quiet}, FIT(x, (y) + 25, 31, 4.2, text, INK)
#define KEYCAPS(x, y, text, ink, does, id, repeat) \
    FIT(x, (y) - 30, 20, 4.4, text, ink), {eSynthLibFrontButton, id, x, y, 0, 0, NULL, NULL, INK, KEYCAP, does, 0, repeat}
#define KEY(x, y, text, id)               KEYCAPS(x, y, text, INK, eSynthLibFrontProduct, id, 0)
#define KEY_STEPS(x, y, text, id)         KEYCAPS(x, y, text, INK, eSynthLibFrontProduct, id, SYNTHLIB_FRONT_REPEATS)
#define KEY_DEAD(x, y, text)              KEYCAPS(x, y, text, FAINT, eSynthLibFrontNothing, 0, 0)
#define LED(x, y, id)                     {eSynthLibFrontLed, id, x, y, 0, 0, NULL, NULL, 0, RED, eSynthLibFrontProduct, 0, 0}
#define KEY_LED(x, y, text, id)           KEY(x, y, text, id), LED(x, (y) - 5.5, id)
#define DARK_KEY(x, y, text, id)          FIT(x, (y) - 30, 21, 4.2, text, PALE), {eSynthLibFrontButton, id, x, y, 0, 0, NULL, NULL, PALE, KEYCAP, eSynthLibFrontProduct, 0, SYNTHLIB_FRONT_REPEATS}

static const tSynthLibFrontPart kParts[] = {
    PLATE(285, 65, 3680, 1131, BODY),
    LINE(285, 206, 3965, 206, INK), LINE(412, 65, 412, 670, INK), LINE(3835, 65, 3835, 670, INK), LINE(3765, 670, 3965, 670, BODY_EDGE),
    FIT(3700, 130, 130, 15, "Z1Alike", INK), FIT(3650, 226, 104, 5, "MULTI OSCILLATOR SYNTHESIZER", INK),

    // the slider, and the block of the left hand
    FIT(592, 298, 30, 4.8, "VOLUME", INK),
    ROUND(556, 319, 72, 240, 6, BODY_EDGE),
    {eSynthLibFrontWheel, kMoveVolume, 592, 439, 16, 84, NULL, NULL, INK, 0xDDE1E8, eSynthLibFrontNothing, 0, 3},
    LINE(285, 670, 954, 670, INK),
#define HAND_KEY(x, y, text, id) \
    RIGHT((x) - 38, (y) - 6, 46, 4.6, text, INK), {eSynthLibFrontButton, id, x, y, 0, 0, NULL, NULL, INK, KEYCAP, eSynthLibFrontProduct, 0, 0}, LED(x, (y) - 5.5, id)
    HAND_KEY(493, 738, "X-Y HOLD", kPressPadHold), HAND_KEY(499, 797, "PORTAMENTO", kPressPortamento), HAND_KEY(504, 854, "SW1", kPressSw1), HAND_KEY(513, 912, "SW2", kPressSw2),
    ROUND(596, 716, 298, 214, 14, 0xC3CAD6),
    {eSynthLibFrontPad, kMovePad, 609, 733, 267, 181, NULL, NULL, 0xF0F5FA, PAD, eSynthLibFrontNothing, 0, 0},
    ROUND(552, 985, 122, 132, 61, 0xD3D9E3), ROUND(755, 985, 122, 132, 61, 0xD3D9E3),
    {eSynthLibFrontWheel, kMovePitch, 613, 1051, 25, 58, NULL, NULL, INK, WHEEL, eSynthLibFrontNothing, 0, 1},
    {eSynthLibFrontWheel, kMoveWheel, 816, 1051, 25, 58, NULL, NULL, INK, WHEEL, eSynthLibFrontNothing, 0, 1},

    // the realtime editor
    PLATE(677, 308, 277, 82, EDITOR), PLATE(956, 308, 275, 82, EDITOR), PLATE(677, 392, 554, 84, EDITOR_LOW), PLATE(677, 478, 354, 92, EDITOR), PLATE(1033, 495, 272, 75, EDITOR),
    FIT(815, 312, 60, 4.6, "FILTER1", INK), FIT(1096, 312, 60, 4.6, "FILTER2", INK),
    KNOB(718, 352, "CUTOFF", kKnobCutoff1, SILVER, 0),   KNOB(807, 352, "RESONANCE", kKnobReso1, SILVER, 0), KNOB(892, 352, "EG INT", kKnobEg1, SILVER, 0),
    KNOB(1008, 352, "CUTOFF", kKnobCutoff2, SILVER, 0),  KNOB(1096, 352, "RESONANCE", kKnobReso2, SILVER, 0), KNOB(1181, 352, "EG INT", kKnobEg2, SILVER, 0),
    FIT(850, 395, 60, 4.6, "FILTER EG", INK),
    KNOB(718, 437, "ATTACK", 0, SILVER, 0),  KNOB(807, 437, "DECAY", 1, SILVER, 0), KNOB(892, 437, "SUSTAIN", 2, SILVER, 0), KNOB(977, 437, "RELEASE", 3, SILVER, 0),
    LED(1064, 410, kLedFilter), LED(1081, 410, kLedFilter + 1), LED(1098, 410, kLedFilter + 2),
    FIT(1064, 418, 6, 4, "1", INK), FIT(1081, 418, 6, 4, "2", INK), FIT(1108, 418, 12, 4, "1&2", INK),
    FIT(1088, 440, 50, 4.4, "FILTER SELECT", INK), {eSynthLibFrontButton, kPressFilterSelect, 1081, 467, 0, 0, NULL, NULL, INK, KEYCAP, eSynthLibFrontProduct, 0, 0},
    FIT(850, 482, 70, 4.6, "AMP ENVELOPE", INK),
    KNOB(718, 528, "ATTACK", kKnobAttack, SILVER, 0), KNOB(807, 528, "DECAY", kKnobDecay, SILVER, 0), KNOB(892, 528, "SUSTAIN", kKnobSustain, SILVER, 0), KNOB(977, 528, "RELEASE", kKnobRelease, SILVER, 0),
    FIT(1170, 500, 60, 4.6, "MIXER", INK),
#define MIXER_KEY(x, text, k) \
    {eSynthLibFrontButton, kPressMixer + (k), x, 533, 0, 0, NULL, NULL, INK, KEYCAP, eSynthLibFrontProduct, 0, 0}, LED(x, 527.5, kPressMixer + (k)), FIT(x, 552, 21, 4.2, text, INK)
    MIXER_KEY(1082, "OSC1", 0), MIXER_KEY(1141, "OSC2", 1), MIXER_KEY(1200, "SUB OSC", 2), MIXER_KEY(1258, "NOISE", 3),

    // the modes and the sections
    LINE(1321, 320, 1569, 320, INK), LINE(1569, 320, 1569, 438, INK), LINE(1569, 438, 1321, 438, INK), LINE(1321, 438, 1321, 320, INK),
    KEY_LED(1357, 360, "PROG", kPressProg), KEY_DEAD(1416, 360, "MULTI"), KEY(1475, 360, "INT/CARD", kPressCard), KEY(1534, 360, "BANK", kPressBank),
    KEY_LED(1357, 418, "ARPEGGIO", 8), KEY_DEAD(1416, 418, "MIDI"), KEY_LED(1475, 418, "GLOBAL", 9), KEY_LED(1534, 418, "COMPARE", kPressCompare),
    KEY_LED(1357, 476, "OSC", 0), KEY_LED(1416, 476, "MIX", 1), KEY_LED(1475, 476, "FLT", 2), KEY_LED(1534, 476, "AMP", 3),
    KEY_LED(1357, 534, "EG", 4), KEY_LED(1416, 534, "LFO", 5), KEY_LED(1475, 534, "FX", 6), KEY_LED(1534, 534, "CMN", 7),

    // the display
    PLATE(1654, 243, 968, 206, NAVY), PLATE(1654, 449, 968, 103, SLATE_LOW),
    FIT(1765, 266, 76, 4.6, "PAGE/USER GROUP", PALE), DARK_KEY(1736, 316, "<", kPressPageDown), DARK_KEY(1794, 316, ">", kPressPageUp),
    FIT(1765, 408, 76, 4.6, "JUMP   TAB", PALE), DARK_KEY(1736, 385, "<", kPressTabDown), DARK_KEY(1794, 385, ">", kPressTabUp),
    FIT(2515, 266, 76, 4.6, "VALUE/PROGRAM", PALE), DARK_KEY(2486, 316, "-", kPressLess), DARK_KEY(2544, 316, "+", kPressMore),
    FIT(2515, 408, 76, 4.6, "CURSOR", PALE), DARK_KEY(2486, 385, "<", kPressCursorDown), DARK_KEY(2544, 385, ">", kPressCursorUp),
    {eSynthLibFrontDisplay, 0, 1893, 262, 478, 168, NULL, NULL, 0, 0, eSynthLibFrontNothing, 0, 0},
    FIT(1970, 456, 20, 4.4, "1", INK), FIT(2054, 456, 20, 4.4, "2", INK), FIT(2140, 456, 20, 4.4, "3", INK), FIT(2225, 456, 20, 4.4, "4", INK), FIT(2310, 456, 20, 4.4, "5", INK),
    KNOB(1970, 504, "", kKnobDisplay, WHITE, 1), KNOB(2054, 504, "", kKnobDisplay + 1, WHITE, 1), KNOB(2140, 504, "", kKnobDisplay + 2, WHITE, 1),
    KNOB(2225, 504, "", kKnobDisplay + 3, WHITE, 1), KNOB(2310, 504, "", kKnobDisplay + 4, WHITE, 1),

    // the figures
    KEY(2743, 359, "7", kPressDigit + 7), KEY(2801, 359, "8", kPressDigit + 8), KEY(2859, 359, "9", kPressDigit + 9), KEY(2917, 359, "WRITE", kPressWrite),
    KEY(2743, 417, "4", kPressDigit + 4), KEY(2801, 417, "5", kPressDigit + 5), KEY(2859, 417, "6", kPressDigit + 6), KEY(2917, 417, "UTILITY", kPressUtility),
    KEY(2743, 475, "1", kPressDigit + 1), KEY(2801, 475, "2", kPressDigit + 2), KEY(2859, 475, "3", kPressDigit + 3), KEYCAPS(2917, 475, "UNDO", INK, eSynthLibFrontUndo, 0, 0),
    KEY(2743, 533, "-/10's", kPressSign), KEY(2801, 533, "0", kPressDigit), KEY(2859, 533, "EXIT/NO", kPressExit), KEY(2917, 533, "ENT/YES", kPressEnter),

    // the arpeggiator
    FIT(3064, 336, 30, 4.4, "SPEED", INK), LED(3064, 361, kLedSpeed), KNOB(3064, 420, "SLOW    FAST", kKnobSpeed, SILVER, 0),
    PLATE(3182, 299, 390, 15, 0xF2F4F7), FIT(3240, 299.5, 60, 4.8, "ARPEGGIATOR", INK),
    KEY_LED(3213, 359, "ON/OFF", kPressArpOn), KEY_DEAD(3270, 359, "INT/CARD"), KEY_LED(3327, 359, "KEYBD", kPressArpKeyboard),
    KEY_LED(3384, 359, "LATCH", kPressArpLatch), KEY_LED(3441, 359, "KEY SYNC", kPressArpSync), KEY(3498, 359, "OCTAVES", kPressOctaves),
    LED(3548, 341, kLedOctave), LED(3548, 358, kLedOctave + 1), LED(3548, 375, kLedOctave + 2),
    FIT(3568, 335, 10, 4, "4", INK), FIT(3568, 352, 10, 4, "3", INK), FIT(3568, 369, 10, 4, "2", INK),
    KEY(3213, 416, "PRESET", kPressArpRow), KEY_LED(3270, 416, "UP", kPressArpPattern), KEY_LED(3327, 416, "DOWN", kPressArpPattern + 1),
    KEY_LED(3384, 416, "ALT1", kPressArpPattern + 2), KEY_LED(3441, 416, "ALT2", kPressArpPattern + 3), KEY_LED(3498, 416, "RANDOM", kPressArpPattern + 4),
#define USER_ROW(y, u, k) \
    LED(3180, (y) + 6, kLedUser + (k)), FIT(3215, y, 19, 4, "USER" u, INK), FIT(3270, y, 19, 4, "U" u "-1", INK), FIT(3327, y, 19, 4, "U" u "-2", INK), FIT(3384, y, 19, 4, "U" u "-3", INK), \
    FIT(3441, y, 19, 4, "U" u "-4", INK), FIT(3498, y, 19, 4, "U" u "-5", INK), LINE(3188, (y) + 13.5, 3526, (y) + 13.5, BODY_EDGE)
    USER_ROW(437, "1", 0), USER_ROW(453, "2", 1), USER_ROW(469, "3", 2),
    KNOB(3224, 518, "RESOLUTION", kKnobResolution, SILVER, 0), KNOB(3310, 518, "GATE", kKnobGate, SILVER, 0), KNOB(3394, 518, "VELOCITY", kKnobVelocity, SILVER, 0),

    PLATE(954, 670, 2811, 480, 0x23242A),
    {eSynthLibFrontKeys, 0, 958, 683, 2796, 466, NULL, NULL, 0, 0, eSynthLibFrontNothing, LOWEST_KEY, WHITE_KEYS},
};
/* *INDENT-ON* */

static int                gSection = -1;       // the one the display is on; -1 for the program's name
static int                gPage;
static int                gModel;              // the page's own block's, as it was shown
static int                gFilters;            // Filter Select: 1, 2, both
static char               gEntry[ENTRY_LEN];   // figures typed so far
static tSynthLibFrontItem gItems[MAX_ITEMS];
static char               gTitles[MAX_ITEMS / TABS][48];

static double now_s(void) {
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + ((double)t.tv_nsec * 1e-9);
}

static int chosen(const double * values, uint32_t id) {
    return (int)lround(values[id] * gZ1Params[id].stepCount);
}

static bool on(const double * values, uint32_t id) {
    return values[id] >= 0.5;
}

static void flip(void * user, const double * values, uint32_t id) {
    synthlib_front_panel_set_step(user, id, on(values, id) ? 0 : 1);
}

// ---- The display's pages - notes §3 -------------------------------------------------------------------------

static const tMenuPage * page(void) {
    return (gSection >= 0) ? &kSections[gSection].pages[gPage] : NULL;
}

static uint32_t to_next_tab(uint32_t n) {
    while ((n % TABS) != 0) {
        gItems[n++] = (tSynthLibFrontItem){
            NONE, NULL, NULL
        };
    }
    return n;
}

// the sections of the oscillator or effect chosen, as the tabbed pages hold them
static uint32_t add_block(uint32_t n, const double * values, int slot) {
    const char * name = "";

    for (uint32_t i = 0; i < gZ1ModelSectionCount; i++) {
        const tZ1Section * s = gZ1ModelSections[i].section;

        if ((gZ1ModelSections[i].slot != slot) || ((int)gZ1ModelSections[i].model != (int)z1_slot_model(values, slot))) {
            continue;
        }

        if (s->title[0] != '\0') {   // one without a title carries on the last
            name = s->title;
            n    = to_next_tab(n);
        }

        for (uint32_t k = 0; (k < s->count) && (n < (MAX_ITEMS - TABS)); k++) {
            char * title = gTitles[n / TABS];

            if ((n % TABS) == 0) {
                snprintf(title, sizeof(gTitles[0]), "%s: %s", page()->title, name);
            }
            gItems[n] = (tSynthLibFrontItem){
                s->controls[k].paramId, s->controls[k].label, ((n % TABS) == 0) ? title : NULL
            };
            n++;
        }
    }

    return to_next_tab(n);
}

static void show(const double * values) {
    const tMenuPage * p = page();
    uint32_t          n;

    gEntry[0] = '\0';

    if (p == NULL) {
        synthlib_front_panel_close();
        return;
    }
    n         = p->count;
    memcpy(gItems, p->item, n * sizeof(gItems[0]));

    if (p->slot != 0) {
        gModel = (int)z1_slot_model(values, p->slot);
        n      = add_block(n, values, p->slot);
    }

    for (uint32_t k = 0; k < n; k += TABS) {   // a tab whose first place is empty has its title further on
        for (uint32_t i = k; (i < (k + TABS)) && (gItems[k].title == NULL); i++) {
            gItems[k].title = gItems[i].title;
        }
    }

    synthlib_front_panel_show(p->title, gItems, n);
}

static void open_section(const double * values, int section) {
    gPage    = (gSection == section) ? ((gPage + 1) % (int)kSections[section].count) : 0;
    gSection = section;
    show(values);
}

static void turn_page(const double * values, int way) {
    int last = (gSection >= 0) ? ((int)kSections[gSection].count - 1) : 0;
    int to   = gPage + way;

    if ((gSection >= 0) && (to >= 0) && (to <= last)) {
        gPage = to;
        show(values);
    }
}

static void leave(void) {
    gSection  = -1;
    gEntry[0] = '\0';
    synthlib_front_panel_close();
}

// ---- The knobs - notes §2 -----------------------------------------------------------------------------------

// the envelope of a filter's cutoff: attack, decay, sustain or release of the one it has chosen
static uint32_t filter_eg(const double * values, int filter, uint32_t place) {
#define EG_FOUR(n)    {kZ1P ## n ## AttackTime, kZ1P ## n ## DecayTime, kZ1P ## n ## SustainLevel, kZ1P ## n ## ReleaseTime}
    static const uint32_t kOf[5][4] = {
        EG_FOUR(EG1), EG_FOUR(EG2), EG_FOUR(EG3), EG_FOUR(EG4), {kZ1ParamAmpAttack, kZ1ParamAmpDecay, kZ1ParamAmpSustain, kZ1ParamAmpRelease}
    };
    static const uint32_t kPitch[4] = {kZ1PPitchEGAttackTime, kZ1PPitchEGDecayTime, NONE, kZ1PPitchEGReleaseTime};
    int                   eg        = chosen(values, (filter == 0) ? kZ1PFilter1CutoffFrequencyModEG : kZ1PFilter2CutoffFrequencyModEG);

    return (eg == 4) ? kPitch[place] : kOf[(eg > 4) ? 4 : eg][place];
}

static uint32_t knob(void * user, uint32_t id, const int32_t * group, const double * values) {
    static const uint32_t kOf[] = {
        [kKnobCutoff1] = kZ1ParamCutoff,             [kKnobReso1]      = kZ1ParamResonance,     [kKnobEg1] = kZ1PFilter1CutoffFrequencyModEGInt,
        [kKnobCutoff2] = kZ1PFilter2CutoffFrequency, [kKnobReso2]      = kZ1PFilter2Resonance,  [kKnobEg2] = kZ1PFilter2CutoffFrequencyModEGInt,
        [kKnobAttack]  = kZ1ParamAmpAttack,          [kKnobDecay]      = kZ1ParamAmpDecay,
        [kKnobSustain] = kZ1ParamAmpSustain,         [kKnobRelease]    = kZ1ParamAmpRelease,
        [kKnobSpeed]   = NONE,                       [kKnobResolution] = kZ1ParamArpResolution,
        [kKnobGate]    = kZ1ParamArpGateKnob,        [kKnobVelocity]   = kZ1ParamArpVelKnob,
    };

    (void)user;
    (void)group;

    if (id < kKnobCutoff1) {
        return ((gFilters < 2) && (filter_eg(values, gFilters, id) == NONE)) ? NONE : OWN;
    }

    if (id < kKnobDisplay) {
        return kOf[id];
    }
    return (gSection >= 0) ? synthlib_front_panel_shown(id - kKnobDisplay) : (uint32_t)(kZ1ParamKnob1 + (id - kKnobDisplay));
}

static void own(void * user, uint32_t id, const double * values, tSynthLibFrontOwn * out) {
    uint32_t param = filter_eg(values, (gFilters == 1) ? 1 : 0, id);

    (void)user;
    param      = (param == NONE) ? filter_eg(values, 1, id) : param;

    if (param == NONE) {
        return;
    }
    out->steps = (gZ1Params[param].stepCount > 0) ? gZ1Params[param].stepCount : 1;
    out->at    = values[param];
    out->reset = gZ1Params[param].defaultNormalized;
    snprintf(out->name, sizeof(out->name), "%s", gZ1Params[param].title);
    (void)synthlib_front_panel_text(param, out->text, sizeof(out->text));
}

static void turn(void * user, uint32_t id, double at) {
    const double * values = synthlib_panel_ui_values();
    uint32_t       of[2]  = {filter_eg(values, 0, id), filter_eg(values, 1, id)};

    for (int k = 0; k < 2; k++) {
        if ((of[k] != NONE) && ((gFilters == k) || (gFilters == 2)) && ((k == 0) || (gFilters == 1) || (of[1] != of[0]))) {
            synthlib_front_panel_edit(user, of[k], at);
        }
    }
}

// a dial that stays on the same program loads nothing
static void load_other(int number) {
    if (number != preset_panel_preset()) {
        preset_panel_load(number);
    }
}

// ---- The figures --------------------------------------------------------------------------------------------

static void enter(void * user) {
    uint32_t id = synthlib_front_panel_current();

    if (gEntry[0] == '\0') {
        if (gSection < 0) {
            preset_panel_load_browser();
        }
        return;
    }

    if ((gSection >= 0) && (id != NONE) && (gZ1Params[id].stepCount > 0)) {
        double low = gZ1Params[id].plainMin, high = gZ1Params[id].plainMax;

        synthlib_front_panel_edit(user, id, (high > low) ? fmin(1.0, fmax(0.0, (atof(gEntry) - low) / (high - low))) : 0.0);
    } else if (gSection < 0) {
        int bank = (preset_panel_preset() > 0) ? ((preset_panel_preset() - 1) / Z1_BANK_SIZE) : 0;

        if (atoi(gEntry) < Z1_BANK_SIZE) {
            load_other((bank * Z1_BANK_SIZE) + atoi(gEntry) + 1);
        }
    }
    gEntry[0] = '\0';
}

static void press_digit(void * user, char figure) {
    size_t n = strlen(gEntry);

    if ((figure == '-') && ((n > 0) || (gSection < 0))) {
        return;
    }

    if (n < (ENTRY_LEN - 1)) {
        gEntry[n]     = figure;
        gEntry[n + 1] = '\0';
    }

    if ((gSection < 0) && (n == 2)) {   // a program's three
        enter(user);
    }
}

// ---- The buttons --------------------------------------------------------------------------------------------

static void step_bank(int across) {
    int number = (preset_panel_preset() > 0) ? (preset_panel_preset() - 1) : 0;
    int bank   = (number / Z1_BANK_SIZE) ^ across;

    if (bank < preset_banks_banks(z1_presets())) {
        load_other((bank * Z1_BANK_SIZE) + (number % Z1_BANK_SIZE) + 1);
    }
}

static void step_value(void * user, int way) {
    if (gSection >= 0) {
        gEntry[0] = '\0';
        synthlib_front_panel_step(user, way);
    } else {
        preset_panel_step(way);
    }
}

static void press_pattern(void * user, const double * values, uint32_t place) {
    int row = chosen(values, kZ1ParamArpPattern) / ARP_PRESETS;

    synthlib_front_panel_set_step(user, kZ1ParamArpPattern, (row * ARP_PRESETS) + (int)place);
}

static uint32_t switched(uint32_t id) {
    static const uint32_t kOf[] = {
        [kPressMixer]   = kZ1PZMixerSwitchOSC1, [kPressMixer + 1]   = kZ1PZMixerSwitchOSC2, [kPressMixer + 2] = kZ1PZMixerSwitchSub, [kPressMixer + 3] = kZ1PZMixerSwitchNoise,
        [kPressPadHold] = kZ1ParamPadHold,      [kPressPortamento]  = kZ1PPortamentoSW,     [kPressSw1]       = kZ1ParamSw1,         [kPressSw2]       = kZ1ParamSw2,
        [kPressArpOn]   = kZ1ParamArpOn,        [kPressArpKeyboard] = kZ1ParamArpKeyboard,  [kPressArpLatch]  = kZ1ParamArpLatch,
        [kPressArpSync] = kZ1ParamArpKeySync,
    };

    return ((id >= kPressMixer) && (id <= kPressArpSync)) ? kOf[id] : NONE;
}

static void press(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)group;

    if (id < kPressProg) {
        open_section(values, (int)id);
        return;
    }

    if (switched(id) != NONE) {
        flip(user, values, switched(id));
        return;
    }

    if ((id >= kPressDigit) && (id < (kPressDigit + 10))) {
        press_digit(user, (char)('0' + (id - kPressDigit)));
        return;
    }

    if ((id >= kPressArpPattern) && (id < (kPressArpPattern + ARP_PRESETS))) {
        press_pattern(user, values, id - kPressArpPattern);
        return;
    }

    switch (id) {
        case kPressProg:
            leave();
            break;

        case kPressCard:
            step_bank(2);
            break;

        case kPressBank:
            step_bank(1);
            break;

        case kPressCompare:
            preset_panel_compare();
            break;

        case kPressPageDown:
            turn_page(values, -1);
            break;

        case kPressPageUp:
            turn_page(values, 1);
            break;

        case kPressTabDown:
            synthlib_front_panel_page(-1);
            break;

        case kPressTabUp:
            synthlib_front_panel_page(1);
            break;

        case kPressLess:
            step_value(user, -1);
            break;

        case kPressMore:
            step_value(user, 1);
            break;

        case kPressCursorDown:
        case kPressCursorUp:
            gEntry[0] = '\0';
            synthlib_front_panel_move((id == kPressCursorUp) ? 1 : -1);
            break;

        case kPressWrite:
            preset_panel_store_browser();
            break;

        case kPressUtility:
            preset_panel_init_sound();
            break;

        case kPressSign:
            press_digit(user, '-');
            break;

        case kPressExit:

            if (gEntry[0] != '\0') {
                gEntry[0] = '\0';
            } else {
                leave();
            }
            break;

        case kPressEnter:
            enter(user);
            break;

        case kPressFilterSelect:
            gFilters = (gFilters + 1) % 3;
            break;

        case kPressOctaves:
            synthlib_front_panel_set_step(user, kZ1ParamArpOctave, (chosen(values, kZ1ParamArpOctave) + 1) % 4);
            break;

        case kPressArpRow:
            synthlib_front_panel_set_step(user, kZ1ParamArpPattern, (chosen(values, kZ1ParamArpPattern) + ARP_PRESETS) % (4 * ARP_PRESETS));
            break;

        default:
            break;
    }
}

static bool lit(void * user, uint32_t id, const int32_t * group, const double * values) {
    int pattern = chosen(values, kZ1ParamArpPattern);

    (void)user;
    (void)group;

    if (id < kPressProg) {
        return gSection == (int)id;
    }

    if (id == kPressCompare) {
        return synthlib_panel_ui_comparing(user);
    }

    if (id == kPressProg) {
        if ((page() != NULL) && (page()->slot != 0) && ((int)z1_slot_model(values, page()->slot) != gModel)) {
            show(values);   // another sound, or the block itself changed, under an open page
        }
        return gSection < 0;
    }

    if (switched(id) != NONE) {
        return on(values, switched(id));
    }

    if ((id >= kPressArpPattern) && (id < (kPressArpPattern + ARP_PRESETS))) {
        return (pattern % ARP_PRESETS) == (int)(id - kPressArpPattern);
    }

    if ((id >= kLedOctave) && (id < kLedUser)) {
        return chosen(values, kZ1ParamArpOctave) == (3 - (int)(id - kLedOctave));
    }

    if ((id >= kLedUser) && (id < kLedFilter)) {
        return (pattern / ARP_PRESETS) == ((int)(id - kLedUser) + 1);
    }

    if ((id >= kLedFilter) && (id < kLedSpeed)) {
        return gFilters == (int)(id - kLedFilter);
    }

    if (id == kLedSpeed) {
        return fmod(now_s() * z1_draw_tempo() / 60.0, 1.0) < 0.3;
    }
    return false;
}

// ---- The display at rest, and what the hands move -----------------------------------------------------------

static void rest(void * user, char * upper, char * lower, size_t len) {
    char label[24] = "";

    (void)user;
    preset_panel_rest(label, len, lower, len);

    if ((gEntry[0] != '\0') && (label[0] != '\0')) {
        snprintf(label + 1, sizeof(label) - 1, "%s_", gEntry);
    }
    snprintf(upper, len, "PROG %s", label);
}

static const char * typing(void * user) {
    (void)user;
    return ((gSection >= 0) && (gEntry[0] != '\0')) ? gEntry : NULL;
}

static uint32_t moved_param(uint32_t id) {
    return (id == kMovePitch) ? kZ1ParamPitchBend : ((id == kMoveWheel) ? kZ1ParamModWheel : kZ1ParamMaster);
}

static void move(void * user, uint32_t id, double x, double y, tSynthLibFrontPhase phase) {
    if (id == kMovePad) {
        z1_draw_pad_move(user, x, y, phase == eSynthLibFrontUp);
        return;
    }
    synthlib_front_panel_edit(user, moved_param(id), ((id == kMovePitch) && (phase == eSynthLibFrontUp)) ? 0.5 : y);
}

static bool spot(void * user, uint32_t id, const double * values, double * x, double * y) {
    (void)user;

    if (id == kMovePad) {
        *x = values[kZ1ParamPadX];
        *y = values[kZ1ParamPadY];
    } else {
        *y = values[moved_param(id)];
    }
    return true;
}

static void key(void * user, int note, double velocity) {
    z1_draw_play_key(user, note, velocity);
}

// ---- Tooltips ------------------------------------------------------------------------------------------------
/* *INDENT-OFF* */
static const tSynthLibFrontTip kTips[] = {
    {eSynthLibFrontButton, kPressSection, kPressSection, "Oscillators\nOpens the oscillators on the display. Again: the next page."},
    {eSynthLibFrontButton, kPressSection + 1, kPressSection + 1, "Mixer\nOpens the mixer on the display."},
    {eSynthLibFrontButton, kPressSection + 2, kPressSection + 2, "Filters\nOpens the filters on the display."},
    {eSynthLibFrontButton, kPressSection + 3, kPressSection + 3, "Amplifiers\nOpens the amplifiers on the display."},
    {eSynthLibFrontButton, kPressSection + 4, kPressSection + 4, "Envelopes\nOpens the envelopes on the display."},
    {eSynthLibFrontButton, kPressSection + 5, kPressSection + 5, "LFOs\nOpens the LFOs on the display."},
    {eSynthLibFrontButton, kPressSection + 6, kPressSection + 6, "Effects\nOpens the effects on the display."},
    {eSynthLibFrontButton, kPressSection + 7, kPressSection + 7, "Common\nOpens the keys, scale and controllers on the display."},
    {eSynthLibFrontButton, kPressSection + 8, kPressSection + 8, "Arpeggio\nOpens the arpeggiator on the display."},
    {eSynthLibFrontButton, kPressSection + 9, kPressSection + 9, "Global\nOpens the settings of the whole plug-in on the display."},
    {eSynthLibFrontButton, kPressProg, kPressProg, "Program\nGoes back to the sound's name on the display, to choose sounds."},
    {eSynthLibFrontButton, kPressCard, kPressCard, "Int / Card\nChanges between the two pairs of sound banks."},
    {eSynthLibFrontButton, kPressBank, kPressBank, "Bank\nGoes to the next bank of sounds."},
    {eSynthLibFrontButton, kPressCompare, kPressCompare, "Compare\nGoes back to the sound as it was stored, and again to your changes, to hear the difference."},
    {eSynthLibFrontButton, kPressPageDown, kPressPageUp, "Page\nGoes to the page before or after this one on the display."},
    {eSynthLibFrontButton, kPressTabDown, kPressTabUp, "Jump\nGoes to the next group of settings on the display."},
    {eSynthLibFrontButton, kPressLess, kPressLess, "Value -\nLowers the setting marked on the display. With none open: the sound before this one."},
    {eSynthLibFrontButton, kPressMore, kPressMore, "Value +\nRaises the setting marked on the display. With none open: the sound after this one."},
    {eSynthLibFrontButton, kPressCursorDown, kPressCursorUp, "Cursor\nMoves to the setting before or after this one on the display."},
    {eSynthLibFrontButton, kPressWrite, kPressWrite, "Write\nKeeps the sound as it is now, in a place you choose."},
    {eSynthLibFrontButton, kPressUtility, kPressUtility, "Utility\nStarts again from a plain sound."},
    {eSynthLibFrontButton, kPressSign, kPressSign, "Minus\nMakes the number being typed a minus one."},
    {eSynthLibFrontButton, kPressExit, kPressExit, "Exit\nDrops the number typed, or goes back to the sound's name."},
    {eSynthLibFrontButton, kPressEnter, kPressEnter, "Enter\nTakes the number typed."},
    {eSynthLibFrontButton, kPressFilterSelect, kPressFilterSelect, "Filter Select\nSteps through which filter the four Filter EG knobs work on: 1, 2 or both."},
    {eSynthLibFrontButton, kPressMixer, kPressMixer, "Oscillator 1\nWhether oscillator 1 is heard. Its level stays as it is."},
    {eSynthLibFrontButton, kPressMixer + 1, kPressMixer + 1, "Oscillator 2\nWhether oscillator 2 is heard. Its level stays as it is."},
    {eSynthLibFrontButton, kPressMixer + 2, kPressMixer + 2, "Sub Oscillator\nWhether the sub oscillator is heard. Its level stays as it is."},
    {eSynthLibFrontButton, kPressMixer + 3, kPressMixer + 3, "Noise\nWhether the noise is heard. Its level stays as it is."},
    {eSynthLibFrontButton, kPressPadHold, kPressPadHold, "X-Y Hold\nKeeps the pad where you leave it. Off lets it spring back to the middle."},
    {eSynthLibFrontButton, kPressPortamento, kPressPortamento, "Portamento\nLets notes slide into one another."},
    {eSynthLibFrontButton, kPressSw1, kPressSw2, "Switch\nSwitches on what the sound has given it: a movement, an octave, an effect, one voice or unison."},
    {eSynthLibFrontButton, kPressArpOn, kPressArpOn, "Arpeggiator\nPlays the keys you hold one after another, in time with the host."},
    {eSynthLibFrontButton, kPressArpKeyboard, kPressArpKeyboard, "Keyboard\nLets the keys sound as well as the arpeggio."},
    {eSynthLibFrontButton, kPressArpLatch, kPressArpLatch, "Latch\nKeeps the run going after the keys are let go."},
    {eSynthLibFrontButton, kPressArpSync, kPressArpSync, "Key Sync\nStarts the pattern at once with the first key. Off waits for the next step of the host's beat."},
    {eSynthLibFrontButton, kPressOctaves, kPressOctaves, "Octaves\nSteps through how many octaves the run climbs, one to four. None lit is one."},
    {eSynthLibFrontButton, kPressArpRow, kPressArpRow, "Pattern Row\nSteps through the four rows of patterns: the plain ones, then three rows of your own."},
    {eSynthLibFrontButton, kPressArpPattern, kPressArpPattern + ARP_PRESETS - 1, "Pattern\nChooses this pattern in the row that is lit."},
    {eSynthLibFrontButton, kPressDigit, kPressDigit + 9, "Number\nTypes a sound number, or a value for the setting marked on the display."},
    {eSynthLibFrontKnob, kKnobSpeed, kKnobSpeed, "Speed\nShows the tempo, which is always the host's."},
    {eSynthLibFrontWheel, kMovePitch, kMovePitch, "Pitch Wheel\nBends the pitch, and springs back when let go."},
    {eSynthLibFrontWheel, kMoveWheel, kMoveWheel, "Mod Wheel\nWhat it does is up to the sound: often vibrato or a brighter filter."},
    {eSynthLibFrontWheel, kMoveVolume, kMoveVolume, "Volume\nThe loudness of the whole plug-in."},
    {eSynthLibFrontPad, kMovePad, kMovePad, "X-Y Pad\nLeft and right do one thing and up and down another, both up to the sound. It springs back unless Hold is on."},
};
/* *INDENT-ON* */

const tSynthLibFrontPanel gZ1FrontPanel = {
    .x              = PANEL_X,
    .y              = PANEL_Y,
    .originX        = PANEL_LEFT,
    .scaleX         = SCALE,
    .scaleY         = SCALE,
    .parts          = kParts,
    .count          = COUNT(kParts),
    .viewWidth      = Z1_CANVAS_W,
    .mapHeight      =                   56.0,
    .fillTop        =                   98.0,
    .fillBottom     =                  608.0,
    .knobSize       =                   16.6,
    .buttonW        =                   19.2,
    .buttonH        =                    8.8,
    .ledSize        =                    2.2,
    .textH          =                    4.4,
    .knobStyle      = eSynthLibFrontKnobsCap,
    .textMinH       =                    2.6,
    .knobColour     = SILVER,
    .buttonColour   = KEYCAP,
    .litColour      = RED,
    .dimInk         = FAINT,
    .shiftInk       = INK,
    .displayColour  =               0x2F8FE0,
    .displayInk     =               0x06142C,
    .displayValues  = TABS,
    .displayColumns = true,
    .displayPad     =                    4.0,
    .shiftGroup     =                     -1,
    .knob           = knob,
    .press          = press,
    .lit            = lit,
    .rest           = rest,
    .own            = own,
    .turn           = turn,
    .move           = move,
    .spot           = spot,
    .key            = key,
    .typing         = typing,
    .tips           = kTips,
    .tipCount       = COUNT(kTips),
};

#define WHOLE_X    (19.2)   // notes §4: the plate in the middle of the wider canvas
#define WHOLE_Y    (38.0)

const tSynthLibFrontPanel * z1_front_panel_whole(void) {
    static tSynthLibFrontPanel whole;

    if (whole.parts == NULL) {
        whole            = gZ1FrontPanel;
        whole.x          = WHOLE_X;
        whole.y          = WHOLE_Y;
        whole.viewWidth  = 0.0;
        whole.mapHeight  = 0.0;
        whole.fillTop    = 0.0;
        whole.fillBottom = 0.0;
    }
    return &whole;
}
