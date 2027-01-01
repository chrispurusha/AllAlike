/*
 * TempestAlike - the plug-in: parameters, notes, presets.
 *
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/tpSynth.md - "// notes §k" refers there.

#include <dirent.h>
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "midiFileWrite.h"
#include "prefs.h"
#include "synthlibHeadroom.h"
#include "synthlibPanelUi.h"
#include "tpEditor.h"
#include "synthlibKeyRing.h"
#include "tpSynth.h"

#define COUNT(a)    ((uint32_t)(sizeof(a) / sizeof((a)[0])))
#define MAX_NOTES    (256)
#define PRODUCT      "TempestAlike"

const char *const        tpOffOn[2]                       = {
    "Off", "On"
};
const char *const        tpShapeNames[104]                = {
    "Off",       "Saw",       "Triangle",  "Saw-Tri",   "Pulse 0%",  "Pulse 1%",  "Pulse 2%",  "Pulse 3%",  "Pulse 4%",  "Pulse 5%",  "Pulse 6%",  "Pulse 7%", "Pulse 8%",
    "Pulse 9%",  "Pulse 10%", "Pulse 11%", "Pulse 12%", "Pulse 13%", "Pulse 14%", "Pulse 15%", "Pulse 16%", "Pulse 17%", "Pulse 18%", "Pulse 19%",
    "Pulse 20%", "Pulse 21%", "Pulse 22%", "Pulse 23%", "Pulse 24%", "Pulse 25%", "Pulse 26%", "Pulse 27%", "Pulse 28%", "Pulse 29%", "Pulse 30%",
    "Pulse 31%", "Pulse 32%", "Pulse 33%", "Pulse 34%", "Pulse 35%", "Pulse 36%", "Pulse 37%", "Pulse 38%", "Pulse 39%", "Pulse 40%", "Pulse 41%",
    "Pulse 42%", "Pulse 43%", "Pulse 44%", "Pulse 45%", "Pulse 46%", "Pulse 47%", "Pulse 48%", "Pulse 49%", "Pulse 50%", "Pulse 51%", "Pulse 52%",
    "Pulse 53%", "Pulse 54%", "Pulse 55%", "Pulse 56%", "Pulse 57%", "Pulse 58%", "Pulse 59%", "Pulse 60%", "Pulse 61%", "Pulse 62%", "Pulse 63%",
    "Pulse 64%", "Pulse 65%", "Pulse 66%", "Pulse 67%", "Pulse 68%", "Pulse 69%", "Pulse 70%", "Pulse 71%", "Pulse 72%", "Pulse 73%", "Pulse 74%",
    "Pulse 75%", "Pulse 76%", "Pulse 77%", "Pulse 78%", "Pulse 79%", "Pulse 80%", "Pulse 81%", "Pulse 82%", "Pulse 83%", "Pulse 84%", "Pulse 85%",
    "Pulse 86%", "Pulse 87%", "Pulse 88%", "Pulse 89%", "Pulse 90%", "Pulse 91%", "Pulse 92%", "Pulse 93%", "Pulse 94%", "Pulse 95%", "Pulse 96%",
    "Pulse 97%", "Pulse 98%", "Pulse 99%"
};
const char *const        tpLfoNames[5]                    = {
    "Triangle", "Rev Saw", "Saw", "Square", "Random"
};
const char *const        tpRestartNames[4]                = {
    "Off", "Note", "Beat", "Play"
};
const char *const        tpSourceNames[23]                = {
    "Off",          "Pitch Env",    "Filter Env",   "Amp Env",        "Aux 1 Env",      "Aux 2 Env",    "LFO 1",        "LFO 2",      "Velocity",  "Note Number", "Noise", "Random",
    "Pad Pressure", "Slider Pos 1", "Slider Pos 2", "Slider Press 1", "Slider Press 2", "Foot Pedal 1", "Foot Pedal 2", "Pitch Bend", "Mod Wheel",
    "Breath",       "Expression"
};
const char *const        tpDestinationNames[58]           = {
    "Off",               "Osc 1 Freq",         "Osc 2 Freq",       "Osc 3 Freq",        "Osc 4 Freq",        "Osc All Freq",      "Osc 1/2 Mix",      "Osc 3 Level",      "Osc 4 Level", "Osc 1 PW",
    "Osc 2 PW",          "Osc 1/2 PW",         "Sub Osc",          "Feedback",          "Lowpass",           "Resonance",         "Filter FM",        "Highpass",         "VCA Level",   "Pan",     "LFO 1 Freq","LFO 2 Freq",
    "LFO All Freq",      "LFO 1 Amount",       "LFO 2 Amount",     "LFO All Amount",    "Pitch Env Amount",  "Filter Env Amount", "Amp Env Amount",   "Aux 1 Env Amount",
    "Aux 2 Env Amount",  "All Env Amount",     "Pitch Env Attack", "Filter Env Attack", "Amp Env Attack",    "Aux 1 Env Attack",  "Aux 2 Env Attack",
    "All Env Attack",    "Pitch Env Decay",    "Filter Env Decay", "Amp Env Decay",     "Aux 1 Env Decay",   "Aux 2 Env Decay",   "All Env Decay",
    "Pitch Env Release", "Filter Env Release", "Amp Env Release",  "Aux 1 Env Release", "Aux 2 Env Release", "All Env Release",   "Mod 1 Amount",
    "Mod 2 Amount",      "Mod 3 Amount",       "Mod 4 Amount",     "Mod 5 Amount",      "Mod 6 Amount",      "Mod 7 Amount",      "Mod 8 Amount"
};
const char *const        tpAssignNames[2]                 = {
    "Retrigger", "Legato"
};
const char *const        tpGlideNames[4]                  = {
    "Fixed Rate", "Rate, Legato", "Fixed Time", "Time, Legato"
};
const char *const        tpModeNames[2]                   = {
    "AD", "ADSR"
};
const char *const        tpPoleNames[2]                   = {
    "2 Pole", "4 Pole"
};
const char *const        tpPolarityNames[2]               = {"Normal", "Inverted"};
const char *const        tpOversampleNames[4]             = {
    "Off", "2x", "4x", "8x"
};
const char *const        tpOutputNames[2]                 = {"Main", "Voice"};
const char *const        tpDelayNames[12]                 = {
    "1/4 D", "1/4", "1/4 T", "1/8 D", "1/8", "1/8 T", "1/16 D", "1/16", "1/16 T", "1/32 D", "1/32", "1/32 T"
};
const char *const        tpQuantizeNames[8]               = {
    "1/4", "1/8", "1/8 T", "1/16", "1/16 T", "1/32", "1/32 T", "Off"
};
const char *const        tpBeatNames[TSQ_BEATS]           = {
    "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"
};
const char *const        tpSliderNames[TP_SLIDER_SOURCES] = {
    "1 Pos +/-", "1 Pos +", "1 Press", "2 Pos +/-", "2 Pos +", "2 Press", "3 Pos +/-", "3 Pos +", "3 Press", "4 Pos +/-", "4 Pos +", "4 Press",
    "Pedal 1",   "Pedal 2", "Bend",    "Mod Wheel"
};
const char *const        tpCurveNames[TP_CURVES + 1]      = {"As Played", "Curve 1", "Curve 2", "Curve 3", "Curve 4"};
const char *const        tpMuteNames[2]                   = {"Beat+Keys", "Beat Only"};
const char *const        tpBeatToNames[eTpWides + 2]      = {
    "Off", "All Osc Freq", "Feedback", "LP Freq", "Resonance", "Audio Mod", "HP Freq", "All Attack", "All Decay", "Beat Roll"
};
const char *const        tpBeatAtNames[eTsqAts]           = {"End", "Bar", "1/2", "1/4", "1/8", "1/16"};
const char *const        tpListNames[TSQ_LISTS + 1]       = {"Off", "1", "2", "3", "4"};
const char *const        tpCountNames[eTsqCounts]         = {"Off", "On", "Record"};
static const char *const kDivisions[16]                   = {
    "32/4", "16/4", "8/4", "6/4", "4/4", "3/4", "1/2", "1/4 D", "1/4", "1/4 T", "1/8", "1/8 T", "1/16", "1/16 T", "1/32", "1/64"
};

/* *INDENT-OFF* */   // hand-aligned: a row is a parameter
#define DIAL(id, title, brief, top, at)   {id, title, brief, eSynthLibUnitGeneric, 0.0, top, (at) / (double)(top), top, SYNTHLIB_MIDI_NONE, 0}
#define LIST(id, title, brief, top, at)   {id, title, brief, eSynthLibUnitIndexed, 0.0, top, (at) / (double)(top), top, SYNTHLIB_MIDI_NONE, SYNTHLIB_PARAM_LIST}

static const tSynthLibParam gParams[kParamCount] = {   // notes §1
    DIAL(eTpFreq1,            "Osc 1 Freq",          "O1 Freq",  120, 36),
    DIAL(eTpFine1,            "Osc 1 Fine",          "O1 Fine",  100, 50),
    LIST(eTpShape1,           "Osc 1 Shape",         "O1 Shp",   103, 1),
    DIAL(eTpGlide1,           "Osc 1 Glide",         "O1 Gli",   127, 0),
    LIST(eTpKey1,             "Osc 1 Key Follow",    "O1 Key",   1, 1),
    LIST(eTpReset1,           "Osc 1 Wave Reset",    "O1 Rst",   1, 0),
    DIAL(eTpFreq2,            "Osc 2 Freq",          "O2 Freq",  120, 36),
    DIAL(eTpFine2,            "Osc 2 Fine",          "O2 Fine",  100, 50),
    LIST(eTpShape2,           "Osc 2 Shape",         "O2 Shp",   103, 1),
    DIAL(eTpGlide2,           "Osc 2 Glide",         "O2 Gli",   127, 0),
    LIST(eTpKey2,             "Osc 2 Key Follow",    "O2 Key",   1, 1),
    LIST(eTpReset2,           "Osc 2 Wave Reset",    "O2 Rst",   1, 0),
    DIAL(eTpFreq3,            "Osc 3 Freq",          "O3 Freq",  88, 64),
    DIAL(eTpFine3,            "Osc 3 Fine",          "O3 Fine",  100, 50),
    LIST(kSample3,            "Osc 3 Sample",        "O3 Smp",   464, 0),
    {kVoices, "Voices", "Voices", eSynthLibUnitIndexed, 1.0, TP_VOICES_MAX, 5.0 / (TP_VOICES_MAX - 1), TP_VOICES_MAX - 1, SYNTHLIB_MIDI_NONE, 0},
    DIAL(eTpGlide3,           "Osc 3 Glide",         "O3 Gli",   127, 0),
    LIST(eTpKey3,             "Osc 3 Key Follow",    "O3 Key",   1, 1),
    DIAL(eTpFreq4,            "Osc 4 Freq",          "O4 Freq",  88, 64),
    DIAL(eTpFine4,            "Osc 4 Fine",          "O4 Fine",  100, 50),
    LIST(kSample4,            "Osc 4 Sample",        "O4 Smp",   464, 0),
    {kTune, "Master Tune", "Tune", eSynthLibUnitGeneric, -100.0, 100.0, 0.5, 200, SYNTHLIB_MIDI_NONE, 0},
    DIAL(eTpGlide4,           "Osc 4 Glide",         "O4 Gli",   127, 0),
    LIST(eTpKey4,             "Osc 4 Key Follow",    "O4 Key",   1, 1),
    LIST(eTpSync,             "Osc Sync",            "Sync",     1, 0),
    LIST(eTpGlideMode,        "Glide Mode",          "GMode",    3, 0),
    DIAL(eTpSlop,             "Osc Slop",            "Slop",     5, 1),
    DIAL(eTpBendRange,        "Bend Range",          "Range",    12, 2),
    DIAL(eTpMix,              "Osc Mix",             "Mix",      127, 64),
    DIAL(eTpSub,              "Sub Osc",             "Sub",      127, 0),
    DIAL(eTpLevel3,           "Osc 3 Level",         "O3 Lvl",   127, 0),
    DIAL(eTpLevel4,           "Osc 4 Level",         "O4 Lvl",   127, 0),
    DIAL(eTpPrePost,          "Samples Post Filter", "Post",     127, 0),
    DIAL(eTpFeedback,         "Feedback",            "Fdbk",     127, 0),
    DIAL(eTpCutoff,           "Lowpass Freq",        "LP Freq",  164, 164),
    DIAL(eTpResonance,        "Resonance",           "Res",      127, 0),
    DIAL(eTpKeyCutoff,        "Lowpass Key",         "LP Key",   127, 0),
    DIAL(eTpFilterAmount,     "Filter Env Amount",   "F Amt",    254, 127),
    DIAL(eTpFilterVelocity,   "Filter Env Velocity", "F Vel",    127, 0),
    DIAL(eTpAudioMod,         "Audio Mod",           "AMod",     127, 0),
    LIST(eTpFourPole,         "Lowpass Poles",       "Poles",    1, 1),
    DIAL(eTpHighpass,         "Highpass Freq",       "HP Freq",  127, 0),
    DIAL(eTpKeyHighpass,      "Highpass Key",        "HP Key",   127, 0),
    DIAL(eTpVcaLevel,         "VCA Level",           "VCA Lvl",  127, 0),
    DIAL(eTpAmpAmount,        "Amp Env Amount",      "A Amt",    127, 127),
    DIAL(eTpAmpVelocity,      "Amp Env Velocity",    "A Vel",    127, 0),
    DIAL(eTpVolume,           "Volume",              "Volume",   127, 100),
    LIST(eTpLfo1,             "LFO 1 Rate",          "L1 Rate",  178, 80),
    LIST(eTpLfo1 + 1,         "LFO 1 Shape",         "L1 Shp",   4, 0),
    DIAL(eTpLfo1 + 2,         "LFO 1 Amount",        "L1 Amt",   127, 0),
    LIST(eTpLfo1 + 3,         "LFO 1 Dest",          "L1 Dst",   57, 0),
    {eTpLfo1 + 4, "LFO 1 Sync", "L1 Syn", eSynthLibUnitIndexed, 0.0, 1.0, 0.0, 1, SYNTHLIB_MIDI_NONE, SYNTHLIB_PARAM_LIST | SYNTHLIB_PARAM_HIDDEN},   // notes §1
    LIST(eTpLfo2,             "LFO 2 Rate",          "L2 Rate",  178, 80),
    LIST(eTpLfo2 + 1,         "LFO 2 Shape",         "L2 Shp",   4, 0),
    DIAL(eTpLfo2 + 2,         "LFO 2 Amount",        "L2 Amt",   127, 0),
    LIST(eTpLfo2 + 3,         "LFO 2 Dest",          "L2 Dst",   57, 0),
    {eTpLfo2 + 4, "LFO 2 Sync", "L2 Syn", eSynthLibUnitIndexed, 0.0, 1.0, 0.0, 1, SYNTHLIB_MIDI_NONE, SYNTHLIB_PARAM_LIST | SYNTHLIB_PARAM_HIDDEN},   // notes §1
    LIST(eTpEnvMode,          "Envelope Mode",       "EnvMode",  1, 1),
    LIST(eTpPitchDest,        "Pitch Env Dest",      "P Dest",   57, 5),
    DIAL(eTpPitchDest + 1,    "Pitch Env Amount",    "P Amt",    254, 127),
    DIAL(eTpPitchDest + 2,    "Pitch Env Velocity",  "P Vel",    127, 0),
    DIAL(eTpPitchEnv,         "Pitch Env Delay",     "P Dly",    127, 0),
    DIAL(eTpPitchEnv + 1,     "Pitch Env Attack",    "P Atk",    127, 0),
    DIAL(eTpPitchEnv + 2,     "Pitch Env Decay",     "P Dec",    127, 60),
    DIAL(eTpPitchEnv + 3,     "Pitch Env Sustain",   "P Sus",    127, 0),
    DIAL(eTpPitchEnv + 4,     "Pitch Env Release",   "P Rel",    123, 30),
    DIAL(eTpFilterEnv,        "Filter Env Delay",    "F Dly",    127, 0),
    DIAL(eTpFilterEnv + 1,    "Filter Env Attack",   "F Atk",    127, 0),
    DIAL(eTpFilterEnv + 2,    "Filter Env Decay",    "F Dec",    127, 60),
    DIAL(eTpFilterEnv + 3,    "Filter Env Sustain",  "F Sus",    127, 127),
    DIAL(eTpFilterEnv + 4,    "Filter Env Release",  "F Rel",    123, 30),
    DIAL(eTpAmpEnv,           "Amp Env Delay",       "A Dly",    127, 0),
    DIAL(eTpAmpEnv + 1,       "Amp Env Attack",      "A Atk",    127, 0),
    DIAL(eTpAmpEnv + 2,       "Amp Env Decay",       "A Dec",    127, 60),
    DIAL(eTpAmpEnv + 3,       "Amp Env Sustain",     "A Sus",    127, 127),
    DIAL(eTpAmpEnv + 4,       "Amp Env Release",     "A Rel",    123, 30),
    LIST(eTpAux1Dest,         "Aux 1 Env Dest",      "X1 Dest",  57, 0),
    DIAL(eTpAux1Dest + 1,     "Aux 1 Env Amount",    "X1 Amt",   254, 127),
    DIAL(eTpAux1Dest + 2,     "Aux 1 Env Velocity",  "X1 Vel",   127, 0),
    DIAL(eTpAux1Env,          "Aux 1 Env Delay",     "X1 Dly",   127, 0),
    DIAL(eTpAux1Env + 1,      "Aux 1 Env Attack",    "X1 Atk",   127, 0),
    DIAL(eTpAux1Env + 2,      "Aux 1 Env Decay",     "X1 Dec",   127, 60),
    DIAL(eTpAux1Env + 3,      "Aux 1 Env Sustain",   "X1 Sus",   127, 0),
    DIAL(eTpAux1Env + 4,      "Aux 1 Env Release",   "X1 Rel",   123, 30),
    LIST(eTpAux2Dest,         "Aux 2 Env Dest",      "X2 Dest",  57, 0),
    DIAL(eTpAux2Dest + 1,     "Aux 2 Env Amount",    "X2 Amt",   254, 127),
    DIAL(eTpAux2Dest + 2,     "Aux 2 Env Velocity",  "X2 Vel",   127, 0),
    DIAL(eTpAux2Env,          "Aux 2 Env Delay",     "X2 Dly",   127, 0),
    DIAL(eTpAux2Env + 1,      "Aux 2 Env Attack",    "X2 Atk",   127, 0),
    DIAL(eTpAux2Env + 2,      "Aux 2 Env Decay",     "X2 Dec",   127, 60),
    DIAL(eTpAux2Env + 3,      "Aux 2 Env Sustain",   "X2 Sus",   127, 0),
    DIAL(eTpAux2Env + 4,      "Aux 2 Env Release",   "X2 Rel",   123, 30),
    LIST(eTpSlots + 0,        "Mod 1 Source",        "M1 Src",   22, 0),
    DIAL(eTpSlots + 1,        "Mod 1 Amount",        "M1 Amt",   254, 127),
    LIST(eTpSlots + 2,        "Mod 1 Dest",          "M1 Dst",   57, 0),
    LIST(eTpSlots + 3,        "Mod 2 Source",        "M2 Src",   22, 0),
    DIAL(eTpSlots + 4,        "Mod 2 Amount",        "M2 Amt",   254, 127),
    LIST(eTpSlots + 5,        "Mod 2 Dest",          "M2 Dst",   57, 0),
    LIST(eTpSlots + 6,        "Mod 3 Source",        "M3 Src",   22, 0),
    DIAL(eTpSlots + 7,        "Mod 3 Amount",        "M3 Amt",   254, 127),
    LIST(eTpSlots + 8,        "Mod 3 Dest",          "M3 Dst",   57, 0),
    LIST(eTpSlots + 9,        "Mod 4 Source",        "M4 Src",   22, 0),
    DIAL(eTpSlots + 10,       "Mod 4 Amount",        "M4 Amt",   254, 127),
    LIST(eTpSlots + 11,       "Mod 4 Dest",          "M4 Dst",   57, 0),
    LIST(eTpSlots + 12,       "Mod 5 Source",        "M5 Src",   22, 0),
    DIAL(eTpSlots + 13,       "Mod 5 Amount",        "M5 Amt",   254, 127),
    LIST(eTpSlots + 14,       "Mod 5 Dest",          "M5 Dst",   57, 0),
    LIST(eTpSlots + 15,       "Mod 6 Source",        "M6 Src",   22, 0),
    DIAL(eTpSlots + 16,       "Mod 6 Amount",        "M6 Amt",   254, 127),
    LIST(eTpSlots + 17,       "Mod 6 Dest",          "M6 Dst",   57, 0),
    LIST(eTpSlots + 18,       "Mod 7 Source",        "M7 Src",   22, 0),
    DIAL(eTpSlots + 19,       "Mod 7 Amount",        "M7 Amt",   254, 127),
    LIST(eTpSlots + 20,       "Mod 7 Dest",          "M7 Dst",   57, 0),
    LIST(eTpSlots + 21,       "Mod 8 Source",        "M8 Src",   22, 0),
    DIAL(eTpSlots + 22,       "Mod 8 Amount",        "M8 Amt",   254, 127),
    LIST(eTpSlots + 23,       "Mod 8 Dest",          "M8 Dst",   57, 0),
    DIAL(eTpPeaks + 0,        "Pitch Env Peak",      "P Peak",   127, 0),
    DIAL(eTpPeaks + 1,        "Filter Env Peak",     "F Peak",   127, 0),
    DIAL(eTpPeaks + 2,        "Amp Env Peak",        "A Peak",   127, 0),
    DIAL(eTpPeaks + 3,        "Aux 1 Env Peak",      "X1 Peak",  127, 0),
    DIAL(eTpPeaks + 4,        "Aux 2 Env Peak",      "X2 Peak",  127, 0),
    LIST(eTpReverse3,         "Osc 3 Reverse",       "O3 Rev",   1, 0),
    LIST(eTpReverse4,         "Osc 4 Reverse",       "O4 Rev",   1, 0),
    LIST(eTpKeyAssign,        "Key Assign",          "Assign",   1, 0),
    LIST(eTpRestart1,         "LFO 1 Restart",       "L1 Rst",   3, 1),
    LIST(eTpRestart2,         "LFO 2 Restart",       "L2 Rst",   3, 1),
    {kModWheel, "Mod Wheel", "Mod", eSynthLibUnitGeneric, 0.0, 127.0, 0.0, 127, SYNTHLIB_MIDI_MOD_WHEEL, SYNTHLIB_PARAM_PICKUP},
    {kPitchBend, "Pitch Bend", "Bend", eSynthLibUnitGeneric, 0.0, 1.0, 8192.0 / 16383.0, 16383, SYNTHLIB_MIDI_PITCH_BEND, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE},
    {kPressure, "Pad Pressure", "Press", eSynthLibUnitGeneric, 0.0, 127.0, 0.0, 127, SYNTHLIB_MIDI_AFTERTOUCH, SYNTHLIB_PARAM_NO_SAVE},
    {kBreath, "Breath", "Breath", eSynthLibUnitGeneric, 0.0, 127.0, 0.0, 127, SYNTHLIB_MIDI_BREATH, SYNTHLIB_PARAM_NO_SAVE},
    {kExpression, "Expression", "Expr", eSynthLibUnitGeneric, 0.0, 127.0, 0.0, 127, SYNTHLIB_MIDI_EXPRESSION, SYNTHLIB_PARAM_NO_SAVE},
    {kSlider1, "Slider 1 Position", "Sl 1", eSynthLibUnitGeneric, 0.0, 127.0, 0.0, 127, SYNTHLIB_MIDI_NONE, 0},
    {kSlider2, "Slider 2 Position", "Sl 2", eSynthLibUnitGeneric, 0.0, 127.0, 0.0, 127, SYNTHLIB_MIDI_NONE, 0},
    {kPress1, "Slider 1 Press", "Sl 1 P", eSynthLibUnitGeneric, 0.0, 127.0, 0.0, 127, SYNTHLIB_MIDI_NONE, 0},
    {kPress2, "Slider 2 Press", "Sl 2 P", eSynthLibUnitGeneric, 0.0, 127.0, 0.0, 127, SYNTHLIB_MIDI_NONE, 0},
    {kPedal1, "Foot Pedal 1", "Pedal 1", eSynthLibUnitGeneric, 0.0, 127.0, 0.0, 127, SYNTHLIB_MIDI_FOOT, SYNTHLIB_PARAM_NO_SAVE},
    {kPedal2, "Foot Pedal 2", "Pedal 2", eSynthLibUnitGeneric, 0.0, 127.0, 0.0, 127, SYNTHLIB_MIDI_NONE, 0},
    {kSustain, "Sustain", "Sustain", eSynthLibUnitGeneric, 0.0, 127.0, 0.0, 127, SYNTHLIB_MIDI_SUSTAIN, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE},
    LIST(kOversample,         "Oversample",          "Over",     3, 2),
    LIST(kHeadroom, "Headroom", "Head", 7, SYNTHLIB_HEADROOM_DEFAULT),
    {kProgram, "Program", "Program", eSynthLibUnitGeneric, 0.0, 127.0, 0.0, 127, SYNTHLIB_MIDI_NONE, SYNTHLIB_PARAM_PROGRAM | SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE},
    LIST(kAntiAlias,          "Anti-alias",          "AntiAl",   1, 1),
    LIST(kPolarity,           "Polarity",            "Pol",      1, 0),
    DIAL(kPan,                "Pan",                 "Pan",      127, 64),
    LIST(kDelayOn,            "Delay",               "Delay",    1, 0),
    DIAL(kDelaySend,          "Delay Send",          "D Send",   127, 90),
    LIST(kDelayTime,          "Delay Time",          "D Time",   11, 4),
    DIAL(kDelayRepeats,       "Delay Repeats",       "D Rpts",   126, 70),
    DIAL(kDistort,            "Distort",             "Distort",  255, 0),
    DIAL(kCompress,           "Compress",            "Comp",     255, 0),
    LIST(kOutput,             "Output",              "Output",   1, 1),
    LIST(kReverse,            "Reverse",             "Reverse",  1, 0),
    LIST(kFx1To,              "FX 1 Dest",           "FX1 Dst",  57, 0),
    DIAL(kFx1Amount,          "FX 1 Amount",         "FX1 Amt",  254, 127),
    LIST(kFx2To,              "FX 2 Dest",           "FX2 Dst",  57, 0),
    DIAL(kFx2Amount,          "FX 2 Amount",         "FX2 Amt",  254, 127),
    LIST(kFx3To,              "FX 3 Dest",           "FX3 Dst",  57, 0),
    DIAL(kFx3Amount,          "FX 3 Amount",         "FX3 Amt",  254, 127),
    LIST(kFx4To,              "FX 4 Dest",           "FX4 Dst",  57, 0),
    DIAL(kFx4Amount,          "FX 4 Amount",         "FX4 Amt",  254, 127),
    LIST(kSeqSync,            "Beat Follows Host",   "B Sync",   1, 1),
    LIST(kBeat,               "Beat",                "Beat",     15, 0),
    LIST(kQuantize,           "Quantize",            "Quant",    7, 3),
    DIAL(kSwing,              "Swing",               "Swing",    12, 0),
    LIST(kRoll,               "Roll",                "Roll",     1, 0),
    DIAL(kWidePitch, "Beat Osc Pitch", "B Pitch", TP_WIDE_TOP, TP_WIDE_REST),
    DIAL(kWideFeedback, "Beat Feedback", "B Fdbk", TP_WIDE_TOP, TP_WIDE_REST),
    DIAL(kWideCutoff, "Beat Lowpass Freq", "B LP", TP_WIDE_TOP, TP_WIDE_REST),
    DIAL(kWideResonance, "Beat Resonance", "B Res", TP_WIDE_TOP, TP_WIDE_REST),
    DIAL(kWideAudioMod, "Beat Audio Mod", "B AMod", TP_WIDE_TOP, TP_WIDE_REST),
    DIAL(kWideHighpass, "Beat Highpass Freq", "B HP", TP_WIDE_TOP, TP_WIDE_REST),
    DIAL(kWideAttack, "Beat Env Attack", "B Atk", TP_WIDE_TOP, TP_WIDE_REST),
    DIAL(kWideDecay, "Beat Env Decay", "B Dec", TP_WIDE_TOP, TP_WIDE_REST),
    LIST(kFx1From, "FX 1 Source", "FX1 Src", TP_SLIDER_SOURCES - 1, 1),
    LIST(kFx2From, "FX 2 Source", "FX2 Src", TP_SLIDER_SOURCES - 1, 4),
    LIST(kFx3From, "FX 3 Source", "FX3 Src", TP_SLIDER_SOURCES - 1, 2),
    LIST(kFx4From, "FX 4 Source", "FX4 Src", TP_SLIDER_SOURCES - 1, 5),
    LIST(kBeatFx1From, "Beat FX 1 Source", "BF1 Src", TP_SLIDER_SOURCES - 1, 1),
    LIST(kBeatFx1To, "Beat FX 1 Dest", "BF1 Dst", eTpWides + 1, 0),
    DIAL(kBeatFx1Amount, "Beat FX 1 Amount", "BF1 Amt", 254, 127),
    LIST(kBeatFx2From, "Beat FX 2 Source", "BF2 Src", TP_SLIDER_SOURCES - 1, 4),
    LIST(kBeatFx2To, "Beat FX 2 Dest", "BF2 Dst", eTpWides + 1, 0),
    DIAL(kBeatFx2Amount, "Beat FX 2 Amount", "BF2 Amt", 254, 127),
    LIST(kBeatFx3From, "Beat FX 3 Source", "BF3 Src", TP_SLIDER_SOURCES - 1, 2),
    LIST(kBeatFx3To, "Beat FX 3 Dest", "BF3 Dst", eTpWides + 1, 0),
    DIAL(kBeatFx3Amount, "Beat FX 3 Amount", "BF3 Amt", 254, 127),
    LIST(kBeatFx4From, "Beat FX 4 Source", "BF4 Src", TP_SLIDER_SOURCES - 1, 5),
    LIST(kBeatFx4To, "Beat FX 4 Dest", "BF4 Dst", eTpWides + 1, 0),
    DIAL(kBeatFx4Amount, "Beat FX 4 Amount", "BF4 Amt", 254, 127),
    LIST(kPlayback, "Sliders Play Back", "SlPlay", 1, 0),
    LIST(kLatch1, "Slider 1 Latch", "Latch 1", 1, 0),
    LIST(kLatch2, "Slider 2 Latch", "Latch 2", 1, 0),
    LIST(kBeatRoll, "Beat Roll", "B Roll", 1, 0),
    LIST(kBeatRollSize, "Beat Roll Size", "BR Size", eTsq32T, eTsq8),
    LIST(kBeatAt, "Beat Change At", "Change", eTsqAts - 1, eTsqAtBar),
    LIST(kPlayList, "Play List", "List", TSQ_LISTS, 0),
    LIST(kMuteBeat, "Mute Beat", "Mute", 1, 0),
    LIST(kClick, "Click", "Click", 1, 0),
    DIAL(kClickLevel, "Click Level", "Clk Lvl", 127, 120),
    LIST(kCountIn, "Count In", "Count", eTsqCounts - 1, 0),
    DIAL(kChokeNote, "Choke Note", "Choke", 128, 0),
    DIAL(kCompAttack, "Comp Env Attack", "C Atk", 127, 0),
    DIAL(kCompHold, "Comp Env Peak Hold", "C Hold", 127, 0),
    DIAL(kCompDecay, "Comp Env Decay", "C Dec", 127, 40),
    DIAL(kCompAmount, "Comp Env Amount", "C Amt", 254, 127),
    DIAL(kSlider3, "Slider 3 Position", "Sl 3", 127, 0),
    DIAL(kPress3, "Slider 3 Press", "Sl 3 P", 127, 0),
    DIAL(kSlider4, "Slider 4 Position", "Sl 4", 127, 0),
    DIAL(kPress4, "Slider 4 Press", "Sl 4 P", 127, 0),
    LIST(kVelCurve, "Velocity Curve", "V Curve", TP_CURVES, 0),
    LIST(kFixedLevel, "Fixed Level", "Fixed", 1, 0),
    {kFixedVelocity, "Fixed Velocity", "Fix Vel", eSynthLibUnitGeneric, 1.0, 127.0, 1.0, 126, SYNTHLIB_MIDI_NONE, 0},
    {kSolo, "Solo", "Solo", eSynthLibUnitGeneric, 0.0, 1.0, 0.0, 1, SYNTHLIB_MIDI_NONE, SYNTHLIB_PARAM_LIST | SYNTHLIB_PARAM_NO_SAVE},
    LIST(kMuteWhat, "Mute What", "Mutes", 1, 0),
};
/* *INDENT-ON* */

typedef struct {
    uint32_t offset;
    uint8_t  note, velocity;
} tNote;

typedef struct {
    _Atomic double   values[kParamCount];
    int              sent[kParamCount];    // what the voices were last told
    _Atomic double   asked;                // the host's rate, taken up as a block begins: notes §8
    _Atomic bool     quiet;
    _Atomic double   shownTempo;
    _Atomic bool     solo, silenced;       // notes §9
    bool             fxRoll;               // a slider holds the beat's roll
    struct {
        double level, fall, phase, step;
    }                click;
    _Atomic int      recall;               // a program change's slot, 1-based
    _Atomic int      slot, list;           // the preset loaded last
    tTpVoices        voices;
    tTpSeq           seq;
    tTsqBlock        block;
    tNote            notes[MAX_NOTES];     // this block's
    int              noteCount;
    _Atomic unsigned struck[128];          // for the panel's pads
    _Atomic int      struckAt;             // the last one's velocity
    tSynthLibKeyRing panelKeys;            // the front panel's pads
    double           rate, tempo;
    int              oversample;           // as chosen; the voices run at what the rate allows
    bool             playing;
    double           beat;                 // where the last block ended, in quarters
    tSlLevels        levels;
} tTp;

static int step_of(const tTp * t, uint32_t id) {
    return (int)lround(atomic_load(&t->values[id]) * gParams[id].stepCount);
}

int tp_step(uint32_t id, const double * values) {
    return (int)lround(values[id] * gParams[id].stepCount);
}

// ---- Solo and how hard a key is struck - notes §9 ----------------------------------------------------------------

static _Atomic int       gSolos;           // instances soloed, in this process

static void note_solo(tTp * t, bool on) {
    if (atomic_exchange(&t->solo, on) != on) {
        atomic_fetch_add(&gSolos, on ? 1 : -1);
    }
}

bool tp_silenced(void * inst) {
    return atomic_load(&((tTp *)inst)->silenced);
}

double tp_tempo(void * inst) {
    return atomic_load(&((tTp *)inst)->shownTempo);
}

static const struct {
    double top, power, bend;   // the full blow, of 127; how slowly it starts; under 1 it is raised in the middle
}                        kCurve[TP_CURVES] = {{1.0, 2.0, 0.85}, {0.9, 1.7, 0.95}, {0.9, 2.0, 0.25}, {0.85, 2.2, 0.1}};

int tp_curved(int curve, int velocity) {
    int    v = (velocity < 1) ? 1 : ((velocity > 127) ? 127 : velocity);

    if (curve <= 0) {
        return v;
    }
    double x = pow(fmin(1.0, v / (127.0 * kCurve[curve - 1].top)), kCurve[curve - 1].power);   // notes §9
    int    y = (int)lround(127.0 * x / (x + (kCurve[curve - 1].bend * (1.0 - x))));

    return (y < 1) ? 1 : y;
}

static int struck(const tTp * t, int velocity) {
    return (step_of(t, kFixedLevel) > 0) ? step_of(t, kFixedVelocity) + 1 : tp_curved(step_of(t, kVelCurve), velocity);
}

// ---- Presets - notes §2 ----------------------------------------------------------------------------------------

static const tSlpFactory gFactory[]        = {
    {"Round Kick",  "Osc 1 Freq @ 24\nOsc 1 Key Follow @ 0\nOsc 1 Shape @ 2\nOsc 1 Wave Reset @ 1\nOsc Mix @ 0\nEnvelope Mode @ 0\nPitch Env Dest @ 1\nPitch Env Amount @ 200\nPitch Env Decay @ 34\nLowpass Freq @ 96\nFilter Env Amount @ 170\nFilter Env Decay @ 30\nAmp Env Decay @ 66\nAmp Env Peak @ 20\nVolume @ 120\nAmp Env Velocity @ 40\nAmp Env Amount @ 100\n"                                                                                                               },
    {"Noise Snare", "Osc 1 Key Follow @ 0\nOsc 2 Key Follow @ 0\nEnvelope Mode @ 0\nOsc 1 Freq @ 54\nOsc 2 Freq @ 100\nOsc 1 Shape @ 2\nOsc 1 Wave Reset @ 1\nOsc 2 Shape @ 54\nPitch Env Dest @ 1\nPitch Env Amount @ 160\nPitch Env Decay @ 24\nMod 1 Source @ 10\nMod 1 Amount @ 254\nMod 1 Dest @ 2\nMod 2 Source @ 10\nMod 2 Amount @ 254\nMod 2 Dest @ 2\nLowpass Freq @ 130\nFilter Env Amount @ 160\nFilter Env Decay @ 44\nHighpass Freq @ 8\nAmp Env Decay @ 58\nVolume @ 110\n"},
    {"Metal Hat",   "Osc 1 Key Follow @ 0\nOsc 2 Key Follow @ 0\nEnvelope Mode @ 0\nOsc 1 Freq @ 112\nOsc 2 Freq @ 117\nOsc 1 Shape @ 54\nOsc 2 Shape @ 54\nMod 1 Source @ 10\nMod 1 Amount @ 254\nMod 1 Dest @ 5\nMod 2 Source @ 10\nMod 2 Amount @ 254\nMod 2 Dest @ 5\nLowpass Freq @ 164\nHighpass Freq @ 90\nAmp Env Decay @ 40\nVolume @ 127\n"                                                                                                                                     },
    {"Two Saws",    "Osc 2 Shape @ 1\nOsc 2 Fine @ 58\nOsc 1 Fine @ 42\nLowpass Freq @ 92\nResonance @ 30\nLowpass Key @ 32\nFilter Env Amount @ 180\nFilter Env Decay @ 70\nFilter Env Sustain @ 50\nFilter Env Release @ 50\nAmp Env Release @ 50\nVolume @ 90\n"                                                                                                                                                                                                                       },
    {"Sync Bass",   "Osc Sync @ 1\nOsc 1 Freq @ 24\nOsc 2 Freq @ 12\nOsc 2 Shape @ 1\nOsc Mix @ 20\nPitch Env Dest @ 1\nPitch Env Amount @ 190\nPitch Env Decay @ 62\nLowpass Freq @ 84\nResonance @ 40\nFilter Env Amount @ 180\nFilter Env Decay @ 56\nFilter Env Sustain @ 20\nSub Osc @ 70\nAmp Env Release @ 30\nVolume @ 100\n"                                                                                                                                                     },
    {"Slow Pulse",  "Osc 1 Shape @ 44\nOsc 2 Shape @ 64\nOsc 2 Fine @ 56\nLFO 1 Rate @ 40\nLFO 1 Amount @ 50\nLFO 1 Dest @ 9\nLFO 2 Rate @ 34\nLFO 2 Amount @ 44\nLFO 2 Dest @ 10\nLowpass Freq @ 98\nFilter Env Attack @ 70\nFilter Env Amount @ 160\nAmp Env Attack @ 66\nAmp Env Release @ 80\nFilter Env Release @ 80\nVolume @ 90\n"                                                                                                                                                 },
    {"Overdriven",  "Osc 1 Freq @ 24\nOsc 2 Freq @ 24\nOsc 2 Shape @ 54\nOsc 2 Fine @ 55\nFeedback @ 60\nAudio Mod @ 40\nLowpass Freq @ 88\nResonance @ 50\nFilter Env Amount @ 170\nFilter Env Decay @ 60\nFilter Env Sustain @ 40\nVolume @ 90\n"                                                                                                                                                                                                                                       },
    {"Init",        ""                                                                                                                                                                                                                                                                                                                                                                                                                                                                    },
};

static uint32_t          gIds[TP_VALUES - 2];
static tSynthLibParam    gOpening[kParamCount];   // the table a host sees: the first sound's values as the defaults
static tSlpDesc          gLists[TP_BANKS];
static char              gFile[TP_BANKS][64], gBank[TP_BANKS][48];
static int               gBanks            = 1;

const tSynthLibParam * tp_params(void) {
    return gParams;
}

static int shown(int list) {   // the banks first, our own sounds after them
    return (list + 1) % gBanks;
}

const tSlpDesc * tp_presets(int list) {
    return ((list >= 0) && (list < gBanks)) ? &gLists[shown(list)] : NULL;
}

const char * tp_bank_name(int list) {
    return ((list >= 0) && (list < gBanks)) ? gBank[shown(list)] : "";
}

int tp_preset_slot(void * inst, const tSlpDesc * list) {
    tTp * t = (tTp *)inst;

    return (list == &gLists[atomic_load(&t->list)]) ? atomic_load(&t->slot) : 0;
}

void tp_set_preset_slot(void * inst, const tSlpDesc * list, int slot) {
    atomic_store(&((tTp *)inst)->list, (int)(list - gLists));
    atomic_store(&((tTp *)inst)->slot, slot);
}

void tp_play_key(void * inst, int note, double velocity) {
    synthlib_key_ring_put(&((tTp *)inst)->panelKeys, note, velocity);
}

unsigned tp_struck(void * inst, int note, int * velocity) {
    tTp * t = (tTp *)inst;

    if (velocity != NULL) {
        *velocity = atomic_load(&t->struckAt);
    }
    return atomic_load(&t->struck[note]);
}

tSlLevels * tp_levels(void * inst) {
    return &((tTp *)inst)->levels;
}

tTpSeq * tp_seq(void * inst) {
    return &((tTp *)inst)->seq;
}

static int by_name(const void * a, const void * b) {
    return strcmp((const char *)a, (const char *)b);
}

static void find_banks(void) {   // "Banks/01 Kicks.txt", in their names' order
    char  path[1024];

    tps_data_folder("Banks", path, sizeof(path));
    DIR * d = opendir(path);

    for (struct dirent * e; (d != NULL) && (gBanks < TP_BANKS) && ((e = readdir(d)) != NULL);) {
        size_t n = strlen(e->d_name);

        if ((n > 4) && (n < 48) && (strcmp(e->d_name + n - 4, ".txt") == 0) && (e->d_name[0] != '.')) {
            snprintf(gFile[gBanks++], sizeof(gFile[0]), "Banks/%s", e->d_name);
        }
    }

    if (d != NULL) {
        closedir(d);
    }
    qsort(gFile[1], (size_t)(gBanks - 1), sizeof(gFile[0]), by_name);
}

// ---- What a value reads as - notes §1 --------------------------------------------------------------------------

static void seconds_text(double s, char * out, size_t len) {
    if (s < 0.0) {
        snprintf(out, len, "Never");
    } else if (s < 0.01) {
        snprintf(out, len, "%.1f ms", s * 1e3);
    } else if (s < 1.0) {
        snprintf(out, len, "%.0f ms", s * 1e3);
    } else {
        snprintf(out, len, "%.2f s", s);
    }
}

static void hertz_text(double hz, char * out, size_t len) {
    if (hz >= 1000.0) {
        snprintf(out, len, "%.2f kHz", hz * 1e-3);
    } else {
        snprintf(out, len, (hz < 10.0) ? "%.2f Hz" : "%.0f Hz", hz);
    }
}

static const char * name_of(uint32_t id, int v) {
    if ((id >= eTpSlots) && (id < eTpPeaks)) {
        int part = (int)(id - eTpSlots) % 3;

        return (part == 0) ? tpSourceNames[v] : (part == 2) ? tpDestinationNames[v] : NULL;
    }

    switch (id) {
        case eTpShape1:
        case eTpShape2:    return tpShapeNames[v];

        case eTpLfo1 + 1:
        case eTpLfo2 + 1:  return tpLfoNames[v];

        case eTpLfo1 + 3:
        case eTpLfo2 + 3:
        case eTpPitchDest:
        case eTpAux1Dest:
        case eTpAux2Dest:  return tpDestinationNames[v];

        case eTpRestart1:
        case eTpRestart2:  return tpRestartNames[v];

        case eTpKeyAssign: return tpAssignNames[v];

        case eTpGlideMode: return tpGlideNames[v];

        case eTpEnvMode:   return tpModeNames[v];

        case eTpFourPole:  return tpPoleNames[v];

        case kOversample:  return tpOversampleNames[v];

        case kPolarity:    return tpPolarityNames[v];

        case kOutput:      return tpOutputNames[v];

        case kDelayTime:   return tpDelayNames[v];

        case kQuantize:    return tpQuantizeNames[v];

        case kBeat:        return tpBeatNames[v];

        case kFx1From:
        case kFx2From:
        case kFx3From:
        case kFx4From:
        case kBeatFx1From:
        case kBeatFx2From:
        case kBeatFx3From:
        case kBeatFx4From: return tpSliderNames[v];

        case kBeatFx1To:
        case kBeatFx2To:
        case kBeatFx3To:
        case kBeatFx4To:   return tpBeatToNames[v];

        case kBeatRollSize: return tpQuantizeNames[v];

        case kBeatAt:      return tpBeatAtNames[v];

        case kPlayList:    return tpListNames[v];

        case kCountIn:     return tpCountNames[v];

        case kVelCurve:    return tpCurveNames[v];

        case kMuteWhat:    return tpMuteNames[v];

        case kFx1To:
        case kFx2To:
        case kFx3To:
        case kFx4To:       return tpDestinationNames[v];

        case eTpLfo1:
        case eTpLfo2:      return (v >= 163) ? kDivisions[v - 163] : NULL;

        default:           return (gParams[id].stepCount == 1) ? tpOffOn[v] : NULL;
    }
}

static bool envelope_text(uint32_t id, int v, char * out, size_t len) {
    static const uint32_t kFirst[TP_ENVELOPES] = {eTpPitchEnv, eTpFilterEnv, eTpAmpEnv, eTpAux1Env, eTpAux2Env};

    if ((id >= eTpPeaks) && (id < eTpPeaks + TP_ENVELOPES)) {
        seconds_text(tpc_peak_seconds(v), out, len);
        return true;
    }

    for (int i = 0; i < TP_ENVELOPES; i++) {
        switch ((int)id - (int)kFirst[i]) {
            case 0:  seconds_text(tpc_delay_seconds(v), out, len);
                return true;

            case 1:  seconds_text((v == 0) ? 0.0 : tpc_attack_seconds(v), out, len);
                return true;

            case 2:  seconds_text(tpc_decay_seconds(v), out, len);
                return true;

            case 4:  seconds_text(tpc_release_seconds(v), out, len);
                return true;

            default: break;
        }
    }

    return false;
}

bool tp_value_text(uint32_t id, const double * values, char * out, size_t len) {
    static const char *const kNotes[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

    if (id >= kParamCount) {
        return false;
    }
    int                      v          = tp_step(id, values);
    const char *             name       = name_of(id, v);

    if (name != NULL) {
        snprintf(out, len, "%s", name);
        return true;
    }

    if (envelope_text(id, v, out, len)) {
        return true;
    }

    if (id == kWidePitch) {
        snprintf(out, len, (v == TP_WIDE_REST) ? "0 st" : "%+d st", v - TP_WIDE_REST);
        return true;
    }

    if (id == kChokeNote) {   // as the host writes it, 60 is C3
        snprintf(out, len, (v == 0) ? "Off" : "%s%d", kNotes[(v + 11) % 12], ((v - 1) / 12) - 2);
        return true;
    }

    if ((id == kCompAttack) || (id == kCompHold) || (id == kCompDecay)) {
        seconds_text((id == kCompHold) ? tpc_peak_seconds(v) : (id == kCompDecay) ? tpc_decay_seconds(v) : (v == 0) ? 0.0 : tpc_attack_seconds(v), out, len);
        return true;
    }

    if (gParams[id].stepCount == 254) {   // an amount either way
        snprintf(out, len, (v == 127) ? "0%%" : "%+.0f%%", (v - 127) / 1.27);
        return true;
    }

    switch (id) {
        case eTpFreq1:
        case eTpFreq2:       snprintf(out, len, "%s%d", kNotes[v % 12], v / 12);
            break;

        case eTpFreq3:
        case eTpFreq4:       snprintf(out, len, (v == 64) ? "%d st" : "%+d st", v - 64);
            break;

        case eTpFine1:
        case eTpFine2:
        case eTpFine3:
        case eTpFine4:       snprintf(out, len, (v == 50) ? "%d cents" : "%+d cents", v - 50);
            break;

        case kSample3:
        case kSample4:       tps_name(v, out, len);
            break;

        case kTune:          snprintf(out, len, (v == 100) ? "%d cents" : "%+d cents", v - 100);
            break;

        case eTpMix:         snprintf(out, len, "%.0f/%.0f", 100.0 - (v / 1.27), v / 1.27);
            break;

        case eTpCutoff:      hertz_text(exp2(tpc_cutoff_octaves(v)), out, len);
            break;

        case eTpHighpass:    hertz_text(tpc_highpass_hz(v), out, len);
            break;

        case eTpKeyCutoff:
        case eTpKeyHighpass: snprintf(out, len, "%.0f%%", v / 0.64);   // 64: a semitone a key
            break;

        case eTpLfo1:
        case eTpLfo2:        hertz_text(tpc_lfo_hz(v, 120.0), out, len);
            break;

        case eTpBendRange:   snprintf(out, len, "%d st", v);
            break;

        case eTpSlop:        snprintf(out, len, "%d", v);
            break;

        case kVoices:        snprintf(out, len, (v == 0) ? "Mono" : "%d", v + 1);
            break;

        case kHeadroom:      snprintf(out, len, "%d dB", -synthlib_headroom_db(v));
            break;

        case kFixedVelocity:
        case kProgram:       snprintf(out, len, "%d", v + 1);
            break;

        case kPan:           snprintf(out, len, (v == 64) ? "Centre" : (v < 64) ? "L %d" : "R %d", (v < 64) ? 64 - v : v - 64);
            break;

        case kSwing:         snprintf(out, len, "%.1f%%", 50.0 + (v * 25.0 / 12.0));
            break;

        case kPitchBend:     snprintf(out, len, "%+.0f%%", (200.0 * v / 16383.0) - 100.0);
            break;

        default:             snprintf(out, len, "%.0f%%", 100.0 * v / gParams[id].stepCount);
            break;
    }
    return true;
}

static bool param_text(const tSynthLibPluginDesc * desc, void * inst, uint32_t id, double n, char * out, size_t len) {
    double values[kParamCount];

    (void)desc;

    for (uint32_t i = 0; i < kParamCount; i++) {
        values[i] = (inst != NULL) ? atomic_load(&((tTp *)inst)->values[i]) : gParams[i].defaultNormalized;
    }

    if (id < kParamCount) {
        values[id] = n;
    }
    return tp_value_text(id, values, out, len);
}

// ---- The instance ----------------------------------------------------------------------------------------------

static int fitting(int oversample, double rate) {   // notes §3: no more than 384 kHz inside
    int factor = 1 << oversample;

    while ((factor > 1) && (rate * factor > 400e3)) {
        factor /= 2;
    }
    return factor;
}

static void tell_groups(tTp * t, uint32_t id) {   // those that go in together
    static const uint8_t kEcho[12] = {144, 96, 64, 72, 48, 32, 36, 24, 16, 18, 12, 8};

    if ((id >= kDelayOn) && (id <= kDelayRepeats)) {
        tpvs_set_delay(&t->voices, &(tTpDelay){
            step_of(t, kDelayOn) > 0, step_of(t, kDelaySend), step_of(t, kDelayRepeats), kEcho[step_of(t, kDelayTime)]
        });
    } else if ((id == kDistort) || (id == kCompress)) {
        tpvs_set_bus(&t->voices, step_of(t, kDistort), step_of(t, kCompress));
    } else if ((id >= kCompAttack) && (id <= kCompAmount)) {
        tpvs_set_bus_envelope(&t->voices, step_of(t, kCompAttack), step_of(t, kCompHold), step_of(t, kCompDecay), step_of(t, kCompAmount) - 127);
    } else if ((id >= kFx1To) && (id <= kFx4Amount)) {
        int      i  = (int)(id - kFx1To) / 2;
        uint32_t to = kFx1To + (2 * (uint32_t)i);

        tpvs_set_fx(&t->voices, i, step_of(t, to), step_of(t, to + 1));
    }
}

static void tell_host(tTp * t, uint32_t id, int v) {
    static const uint8_t kPlayed[][2] = {
        {kModWheel, eTpWheel }, {kPressure, eTpPressure}, {kBreath, eTpBreath}, {kExpression, eTpExpression}, {kSlider1, eTpSlider1}, {kSlider2, eTpSlider2},
        {kPress1,   eTpPress1}, {kPress2,   eTpPress2  }, {kPedal1, eTpPedal1}, {kPedal2,     eTpPedal2    }
    };

    if ((id == kSample3) || (id == kSample4)) {
        tpvs_set_sample(&t->voices, (id == kSample4) ? 1 : 0, v);
    } else if (id == kVoices) {
        tpvs_set_limit(&t->voices, v + 1);
    } else if (id == kAntiAlias) {
        tpvs_set_clean(&t->voices, v > 0);
    } else if (id == kTune) {
        tpvs_set_tune(&t->voices, v - 100.0);
    } else if (id < TP_VALUES) {
        tpvs_set(&t->voices, (int)id, v);
    } else if (id == kPan) {
        tpvs_set_pan(&t->voices, v);
    } else if (id == kOutput) {
        tpvs_set_main(&t->voices, v == 0);
    } else if (((id >= kDelayOn) && (id <= kFx4Amount)) || ((id >= kCompAttack) && (id <= kCompAmount))) {
        tell_groups(t, id);
    } else if (id == kPitchBend) {
        tpvs_play(&t->voices, eTpBend, v - 8192);
    } else if (id == kSustain) {
        tpvs_pedal(&t->voices, v >= 64);
    } else {
        for (uint32_t i = 0; i < COUNT(kPlayed); i++) {
            if (kPlayed[i][0] == id) {
                tpvs_play(&t->voices, kPlayed[i][1], v);
            }
        }
    }
}

static int slider(const tTp * t, uint32_t from) {   // notes §7: -128..127, 0 as it rests
    static const uint32_t kSource[TP_SLIDER_SOURCES] = {
        kSlider1, kSlider1, kPress1, kSlider2, kSlider2, kPress2, kSlider3, kSlider3, kPress3, kSlider4, kSlider4, kPress4, kPedal1, kPedal2, kPitchBend, kModWheel
    };
    int                   choice = step_of(t, from), v = step_of(t, kSource[choice]);

    if (kSource[choice] == kPitchBend) {
        return (v - 8192) / 64;
    }
    return ((v > 0) && (choice < 12) && (choice % 3 == 0)) ? (2 * v) - 128 : v;
}

static void find_wide(tTp * t, tTpWide * w) {
    static const uint32_t kEnvelope[TP_ENVELOPES] = {eTpPitchEnv, eTpFilterEnv, eTpAmpEnv, eTpAux1Env, eTpAux2Env};

    t->fxRoll = false;

    for (uint32_t i = 0; i < eTpWides; i++) {
        w->at[i] = step_of(t, kWidePitch + i);
    }

    for (uint32_t i = kBeatFx1From; i <= kBeatFx4From; i += 3) {
        int to = step_of(t, i + 1);

        if (to > eTpWides) {
            t->fxRoll = t->fxRoll || (slider(t, i) != 0);
        } else if (to > 0) {
            w->at[to - 1] = tpw_moved(w->at[to - 1], slider(t, i), step_of(t, i + 2));
        }
    }

    for (int i = 0; i < TP_ENVELOPES; i++) {
        w->attack[i] = step_of(t, kEnvelope[i] + 1);
        w->decay[i]  = step_of(t, kEnvelope[i] + 2);
    }
}

static void take_values(tTp * t, bool all) {
    tTpWide wide;

    find_wide(t, &wide);

    for (uint32_t i = 0; i < kParamCount; i++) {
        int v = tpw_value(&wide, i, step_of(t, i));

        if (all || (v != t->sent[i])) {
            t->sent[i] = v;
            tell_host(t, i, v);
        }
    }
}

static void begin(tTp * t) {
    t->oversample = step_of(t, kOversample);
    tpvs_init(&t->voices, t->rate, fitting(t->oversample, t->rate));
    tpvs_set_tempo(&t->voices, t->tempo);
    take_values(t, true);
    sllv_init(&t->levels, t->rate);
}

static void * create(const tSynthLibPluginDesc * desc) {
    tTp * t = calloc(1, sizeof(tTp));

    if (t == NULL) {
        return NULL;
    }

    for (uint32_t i = 0; i < kParamCount; i++) {
        atomic_store(&t->values[i], desc->params[i].defaultNormalized);
    }

    tsq_init(&t->seq);
    t->rate  = 48000.0;
    t->tempo = 120.0;
    atomic_store(&t->asked, t->rate);
    atomic_store(&t->shownTempo, t->tempo);

    if (getenv("TEMPESTALIKE_SAMPLES") == NULL) {   // not in the tests
        tps_set_other(prefs_get_string_from("TempestAlike", "samples", ""));
    }
    tps_open();
    begin(t);

    for (int i = 0; i < gBanks; i++) {
        slp_join(&gLists[i]);
    }

    atomic_store(&t->slot, 1);
    return t;
}

static void destroy(void * inst) {
    note_solo((tTp *)inst, false);

    for (int i = 0; i < gBanks; i++) {
        slp_leave(&gLists[i]);
    }

    tsq_free(&((tTp *)inst)->seq);
    free(inst);
}

static void set_sample_rate(void * inst, double sampleRate) {
    atomic_store(&((tTp *)inst)->asked, sampleRate);
    synthlib_plugin_latency_changed(inst);
}

static uint32_t latency(void * inst) {   // of what has been asked for, whether or not a block has taken it up
    tTp * t = (tTp *)inst;

    return (uint32_t)tpvs_latency(fitting(step_of(t, kOversample), atomic_load(&t->asked)));
}

static void reset(void * inst) {
    atomic_store(&((tTp *)inst)->quiet, true);
}

static void take_asked(tTp * t) {   // notes §8
    if (atomic_load(&t->asked) != t->rate) {
        t->rate = atomic_load(&t->asked);
        tsq_quiet(&t->seq);
        begin(t);
    } else if (step_of(t, kOversample) != t->oversample) {
        t->oversample = step_of(t, kOversample);
        tpvs_set_rate(&t->voices, t->rate, fitting(t->oversample, t->rate));
        synthlib_plugin_latency_changed(t);
    }

    if (atomic_exchange(&t->quiet, false)) {
        tsq_quiet(&t->seq);
        tpvs_all_off(&t->voices);
    }
}

static void add_note(tTp * t, uint8_t note, int velocity, uint32_t offset) {
    if (t->noteCount < MAX_NOTES) {
        t->notes[t->noteCount++] = (tNote){
            offset, note, (uint8_t)velocity
        };
    }
    sllv_note(&t->levels, note, velocity > 0);
}

static void note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    (void)channel;
    add_note((tTp *)inst, note & 127, struck((tTp *)inst, (int)lroundf(velocity * 127.0f)), sampleOffset);
}

static void note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t sampleOffset) {
    (void)channel;
    (void)velocity;
    add_note((tTp *)inst, note & 127, 0, sampleOffset);
}

static void take_panel_keys(tTp * t) {
    uint8_t note;
    float   velocity;

    while (synthlib_key_ring_take(&t->panelKeys, &note, &velocity)) {
        add_note(t, note, (int)lroundf(velocity * 127.0f), 0);
    }
}

static void set_param(void * inst, uint32_t id, double normalized) {
    tTp * t = (tTp *)inst;

    if (id >= kParamCount) {
        return;
    }

    if ((id == kProgram) && (normalized != atomic_load(&t->values[kProgram]))) {   // a change, not a re-send
        atomic_store(&t->recall, (int)lround(normalized * 127.0) + 1);
    }
    atomic_store(&t->values[id], normalized);

    if (id == kSolo) {   // at once: this one may not be playing
        note_solo(t, normalized >= 0.5);
    }
}

static double get_param(void * inst, uint32_t id) {
    return (id < kParamCount) ? atomic_load(&((tTp *)inst)->values[id]) : 0.0;
}

static void recall(tTp * t) {   // notes §2: from the bank in use
    double now[kParamCount];
    int    slot = atomic_load(&t->recall);

    if (slot <= 0) {
        return;
    }

    for (int i = 0; i < kParamCount; i++) {
        now[i] = atomic_load(&t->values[i]);
    }

    if (slp_recall(&gLists[atomic_load(&t->list)], slot - 1, t, set_param, now)) {
        atomic_compare_exchange_strong(&t->recall, &(int){slot}, 0);   // another may have come meanwhile
        atomic_store(&t->slot, slot);
    }
}

static void follow(tTp * t, const tSynthLibTransport * transport, uint32_t frames) {   // notes §4
    if (transport == NULL) {
        return;
    }

    if (transport->tempoValid && (transport->tempo > 1.0) && (transport->tempo != t->tempo)) {
        t->tempo = transport->tempo;   // the last one stays
        tpvs_set_tempo(&t->voices, t->tempo);
        atomic_store(&t->shownTempo, t->tempo);
    }

    if (transport->playing && !t->playing) {
        tpvs_restart_lfos(&t->voices, 3);
        tpvs_restart_lfos(&t->voices, 2);
    } else if (transport->playing && transport->musicTimeValid && (floor(transport->projectTimeMusic + 1e-6) != floor(t->beat + 1e-6))) {
        tpvs_restart_lfos(&t->voices, 2);
    }
    t->playing = transport->playing;

    if (transport->musicTimeValid) {
        t->beat = transport->projectTimeMusic;
    }
    (void)frames;
}

static void find_silenced(tTp * t) {
    bool solo = step_of(t, kSolo) > 0;

    note_solo(t, solo);
    atomic_store(&t->silenced, (step_of(t, kMuteBeat) > 0) || (!solo && (atomic_load(&gSolos) > 0)));
}

static void run_beat(tTp * t, const tSynthLibTransport * transport, uint32_t frames) {   // the block's notes: the beat's and the keys'
    bool     known = (transport != NULL) && transport->musicTimeValid;
    bool     loops = known && transport->cycleActive && transport->cycleValid;
    tTpTouch touch = {{0}, false};

    find_silenced(t);
    bool     silenced = atomic_load(&t->silenced), deaf = silenced && (step_of(t, kMuteWhat) == 0);

    t->block = (tTsqBlock){
        .tempo    = t->tempo, .rate = t->rate, .hostPlays = (transport != NULL) && transport->playing, .hostKnows = known, .at = known ? transport->projectTimeMusic : 0.0,
        .loopFrom = loops ? transport->cycleStartMusic : 0.0, .loopTo = loops ? transport->cycleEndMusic : 0.0,
        .sync     = step_of(t, kSeqSync) > 0, .beat = step_of(t, kBeat), .quantize = step_of(t, kQuantize), .swing = step_of(t, kSwing), .roll = (step_of(t, kRoll) > 0) && !deaf,
        .pressure = step_of(t, kPressure), .beatAt = step_of(t, kBeatAt), .beatRoll = (step_of(t, kBeatRoll) > 0) || t->fxRoll, .beatRollSize = step_of(t, kBeatRollSize),
        .list     = step_of(t, kPlayList) - 1, .mute = silenced, .playback = step_of(t, kPlayback) > 0, .click = step_of(t, kClick) > 0,
        .countIn  = step_of(t, kCountIn)
    };

    for (int i = 0; i < TP_FX; i++) {
        touch.fx[i] = (int8_t)(slider(t, kFx1From + (uint32_t)i) / 2);
    }

    tsq_block(&t->seq, &t->block, &touch, (int)frames);

    for (int i = 0; i < t->noteCount; i++) {
        int at = (int)((t->notes[i].offset < frames) ? t->notes[i].offset : frames - 1);

        if (t->notes[i].note != step_of(t, kChokeNote) - 1) {
            if (deaf && (t->notes[i].velocity > 0)) {
                continue;
            }
            tsq_key(&t->seq, &t->block, at, t->notes[i].note, t->notes[i].velocity, &touch);
        } else if (t->notes[i].velocity > 0) {
            tsq_choke(&t->seq, at);
        }
    }

    t->noteCount = 0;
    tsq_end(&t->seq, (int)frames);
}

static void begin_click(tTp * t, int kind) {
    t->click.level = 0.5 * step_of(t, kClickLevel) / 127.0;
    t->click.fall  = exp(-1.0 / (0.008 * t->rate));
    t->click.phase = 0.0;
    t->click.step  = 2.0 * M_PI * ((kind == 2) ? 2000.0 : 1200.0) / t->rate;
}

static void add_click(tTp * t, float * left, float * right, uint32_t frames) {
    for (uint32_t i = 0; (i < frames) && (t->click.level > 1e-5); i++) {
        float x = (float)(t->click.level * sin(t->click.phase));

        left[i]        += x;
        right[i]       += x;
        t->click.phase += t->click.step;
        t->click.level *= t->click.fall;
    }
}

static void process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut, uint32_t frames, const tSynthLibTransport * transport) {
    tTp *    t    = (tTp *)inst;
    uint32_t done = 0;

    (void)in;
    (void)numIn;

    if (numOut < 2) {
        return;
    }
    take_asked(t);
    follow(t, transport, frames);
    recall(t);

    take_values(t, false);
    take_panel_keys(t);

    if (frames == 0) {
        return;
    }
    run_beat(t, transport, frames);
    bool     back = step_of(t, kReverse) > 0;
    float    gain = synthlib_headroom_gain(step_of(t, kHeadroom));

    if (step_of(t, kPolarity) == 0) {   // notes §5: the voice is the instrument's way up, which is upside down
        gain = -gain;
    }

    for (int i = 0; i <= t->seq.count; i++) {
        uint32_t to = (i < t->seq.count) ? (uint32_t)t->seq.event[i].offset : frames;

        if (to > done) {
            tpvs_render(&t->voices, out[0] + done, out[1] + done, (int)(to - done));

            for (uint32_t k = done; k < to; k++) {
                out[0][k] *= gain;
                out[1][k] *= gain;
            }

            add_click(t, out[0] + done, out[1] + done, to - done);
            done = to;
        }

        if (i < t->seq.count) {
            tTsqEvent * e = &t->seq.event[i];

            e->touch.reverse = e->touch.reverse != back;

            if (e->click > 0) {
                begin_click(t, e->click);
            } else if (e->choke) {
                tpvs_all_off(&t->voices);
            } else if (e->velocity > 0) {
                tpvs_on(&t->voices, e->note, e->velocity, &e->touch);
                atomic_store(&t->struckAt, e->velocity);
                atomic_fetch_add(&t->struck[e->note & 127], 1);
            } else {
                tpvs_off(&t->voices, e->note);
            }
        }
    }

    sllv_write(&t->levels, out[0], out[1], frames);
}

#define STATE_MAGIC    "TPA1"   // the preset shown, by its bank's name, then the beats; the wrapper saves the parameters

static size_t get_state(void * inst, void * out, size_t len) {
    tTp * t    = (tTp *)inst;
    char  text[96];
    int   n    = snprintf(text, sizeof(text), "%s %d %s\n", STATE_MAGIC, atomic_load(&t->slot), gBank[atomic_load(&t->list)]);
    bool  fits = (out != NULL) && (len >= (size_t)n);

    if (fits) {
        memcpy(out, text, (size_t)n);
    }
    return (size_t)n + tsq_save(&t->seq, fits ? (char *)out + n : NULL, fits ? len - (size_t)n : 0);
}

static void load_beats(tTp * t, const char * data, size_t len) {
    char * all  = malloc(len + 1);
    char * from = NULL;

    if (all != NULL) {
        memcpy(all, data, len);
        all[len] = 0;
        from     = strchr(all, '\n');
    }
    tsq_load(&t->seq, (from != NULL) ? from + 1 : NULL);
    free(all);
}

bool tp_write_clip(void * inst, const char * path, const char * name) {
    tTp *       t    = (tTp *)inst;
    int         swing = step_of(t, kSwing), n = 0;
    tMfwEvent * e    = calloc(2 * TSQ_ALL, sizeof(*e));
    tTsqBeat *  b    = tsq_lock(&t->seq, step_of(t, kBeat));
    int         end  = (tsq_length_cells(b) * MFW_PPQ) / 12;

    for (int c = 0; (e != NULL) && (c < tsq_length_cells(b)); c++) {
        const tTsqHit * h = &b->hit[c];
        int             at = tsq_tick(h, c, swing), note = 60 + h->tune;

        if (h->velocity > 0) {
            at     = (at < 0) ? 0 : at;
            e[n++] = (tMfwEvent){
                (uint32_t)at, 0x90, (uint8_t)note, h->velocity
            };
            e[n++] = (tMfwEvent){
                (uint32_t)fmin(end, at + (h->length * MFW_PPQ / 24)), 0x80, (uint8_t)note, 0
            };
        }
    }

    tsq_unlock(&t->seq, false);
    bool        good = (e != NULL) && (n > 0) && mfw_write(path, e, (size_t)n, atomic_load(&t->shownTempo), (uint32_t)end, name);

    free(e);
    return good;
}

static void set_state(void * inst, const void * data, size_t len) {   // a saved state may be anything
    char  text[96] = {0};
    int   slot, at = 0;
    tTp * t        = (tTp *)inst;

    memcpy(text, data, (len < sizeof(text)) ? len : sizeof(text) - 1);
    text[strcspn(text, "\n")] = 0;
    load_beats(t, data, len);
    atomic_store(&t->slot, 0);
    atomic_store(&t->list, 0);

    if ((sscanf(text, STATE_MAGIC " %d %n", &slot, &at) == 1) && (at > 0) && (slot >= 0) && (slot <= SLP_SLOTS)) {
        for (int i = 0; i < gBanks; i++) {
            if (strcmp(gBank[i], text + at) == 0) {
                atomic_store(&t->list, i);
                atomic_store(&t->slot, slot);
            }
        }
    }
}

__attribute__((constructor)) static void list_ids(void) {
    uint32_t n = 0;

    for (uint32_t i = 0; i < TP_VALUES; i++) {
        if ((i != kVoices) && (i != kTune)) {   // the instance's, not a sound's
            gIds[n++] = i;
        }
    }

    find_banks();

    for (int i = 0; i < gBanks; i++) {
        gLists[i] = (tSlpDesc){
            .product = PRODUCT, .file = (i == 0) ? "Sounds.txt" : gFile[i], .noun = "Sound", .params = gParams, .paramCount = kParamCount, .ids = gIds, .idCount = n,
            .factory = (i == 0) ? gFactory : NULL, .factoryCount = (i == 0) ? COUNT(gFactory) : 0
        };

        if (i == 0) {
            snprintf(gBank[0], sizeof(gBank[0]), "Sounds");
        } else {
            snprintf(gBank[i], sizeof(gBank[i]), "%.*s", (int)strlen(gFile[i]) - 10, gFile[i] + 6);
        }
    }

    memcpy(gOpening, gParams, sizeof(gOpening));
    slp_opening(&gLists[0], gOpening, NULL);
}

static const uint8_t             gProcessorUid[16]  = {0xDA, 0xDF, 0x24, 0xB7, 0x4D, 0x2B, 0x40, 0xC4, 0xAF, 0x6F, 0xFB, 0x35, 0x05, 0xE8, 0xE1, 0x67};
static const uint8_t             gControllerUid[16] = {0x76, 0x3A, 0x78, 0x61, 0x17, 0x73, 0x46, 0x9A, 0x9B, 0xFA, 0xF8, 0xE7, 0x5A, 0xC0, 0xE3, 0x11};
static const tSynthLibBus        gOutputs[1]        = {{"Out", 2, false, true}};

static const tSynthLibPluginDesc gDescriptor        = {
    .name               = PRODUCT,
    .vendor             = "Chris Purusha",
    .url                = "",
    .email              = "",
    .version            = TPA_VERSION_STRING,
    .isInstrument       = true,
    .wantsBypass        = true,
    .wantsMidiIn        = true,
    .wantsTransport     = true,     // the LFOs' clocked rates and restarts
    .vst3SubCategory    = "Instrument|Synth",
    .outputs            = gOutputs,
    .numOutputs         =                                  1,
    .vst3ProcessorUid   = gProcessorUid,
    .vst3ControllerUid  = gControllerUid,
    .auType             = 'aumu',
    .auSubType          = 'TpAl',
    .auManufacturer     = 'CPur',
    .auVersion          = TPA_AU_VERSION,
    .auBundleId         = "com.chrispurusha.tempestalike.au",
    .params             = gOpening,
    .numParams          = kParamCount,
    .editorDefaultWidth = TP_CANVAS_W,
    .editorMinWidth     = TP_CANVAS_W * 0.6,
    .editorMaxWidth     = TP_CANVAS_W * 1.6,
    .editorAspect       = TP_CANVAS_W / TP_CANVAS_H,
    .cb                 = {
        .create         = create,
        .destroy        = destroy,
        .setSampleRate  = set_sample_rate,
        .latencySamples = latency,
        .reset          = reset,
        .process        = process,
        .noteOn         = note_on,
        .noteOff        = note_off,
        .setParam       = set_param,
        .getParam       = get_param,
        .paramText      = param_text,
        .getState       = get_state,
        .setState       = set_state,
        .createView     = tp_editor_create_view,
    }
};

static const tSynthLibPluginSet  gSet = {
    .variants = &gDescriptor,
    .count    = 1
};

static const tSynthLibPluginSet * plugin_variants(void) {
    return &gSet;
}

SYNTHLIB_PLUGIN_REGISTER(plugin_variants, "tempestalike")
