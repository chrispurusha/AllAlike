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

#include <limits.h>
#include <math.h>
#include <stdio.h>

#include "sn2Params.h"
#include "synthlibCcIn.h"
#include "synthlibDefs.h"
#include "sn2Voices.h"

#ifndef ALIKE_HEADROOM_DEFAULT     // the MPC build: 0 dB (AllAlike do-mpc)
#define ALIKE_HEADROOM_DEFAULT    (2.0 / 7.0)
#endif

#ifndef ALIKE_ANTIALIAS_DEFAULT   // the MPC build: Off (AllAlike tools/do-mpc)
#define ALIKE_ANTIALIAS_DEFAULT    (1.0)
#endif

#define LIST                       SYNTHLIB_PARAM_LIST

// notes §1: the panel's 0..127 is each dial's plain range, as on the instrument
const tSynthLibParam     gSn2Params[kSn2ParamCount] = {
    {kSn2ParamVoiceLimit,       "Voices",                  "Voices",   eSynthLibUnitGeneric,   1.0, SN2_MAX_VOICES, 15.0 / (SN2_MAX_VOICES - 1), SN2_MAX_VOICES - 1, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamVolume,           "Prog Level",              "Level",    eSynthLibUnitGeneric,   0.0,          127.0,               100.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOscShape,         "Osc Shape",               "Shape",    eSynthLibUnitIndexed,   0.0,            2.0,                         0.0,                  2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamPulseWidth,       "Osc Pulse Width",         "PW",       eSynthLibUnitGeneric,   0.0,          127.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamCutoff,           "Cutoff",                  "Cutoff",   eSynthLibUnitGeneric,   0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamResonance,        "Resonance",               "Reso",     eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamFilterType,       "Filter Type",             "Type",     eSynthLibUnitIndexed,   0.0,           11.0,                         0.0,                 11, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamFilterSlope,      "Filter Slope",            "Slope",    eSynthLibUnitIndexed,   0.0,            2.0,                         0.0,                  2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamAmpAttack,        "Amp Attack",              "Attack",   eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamAmpDecay,         "Amp Decay",               "Decay",    eSynthLibUnitGeneric,   0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamAmpSustain,       "Amp Sustain",             "Sustain",  eSynthLibUnitGeneric,   0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamAmpSustainTime,   "Amp Sustain Time",        "Time",     eSynthLibUnitGeneric,   0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamAmpRelease,       "Amp Release",             "Release",  eSynthLibUnitGeneric,   0.0,          127.0,                 4.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamProgram,          "Program",                 "Program",  eSynthLibUnitGeneric,   0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_PROGRAM | SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE},
    {kSn2ParamBank,             "Bank Select",             "Bank",     eSynthLibUnitGeneric,   0.0,          127.0,                    0.000000,                127,                       32, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kSn2ParamOscSoften,        "Osc Soften",              "Soften",   eSynthLibUnitGeneric,   0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOscSync,          "Osc 1 Sync",              "Sync",     eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOscLevel,         "Osc Level",               "Level",    eSynthLibUnitGeneric,   0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2Shape,        "Osc 2 Shape",             "Shape",    eSynthLibUnitIndexed,   0.0,            2.0,                         0.0,                  2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamOsc2Width,        "Osc 2 Pulse Width",       "PW",       eSynthLibUnitGeneric,   0.0,          127.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2Soften,       "Osc 2 Soften",            "Soften",   eSynthLibUnitGeneric,   0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2Sync,         "Osc 2 Sync",              "Sync",     eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2Level,        "Osc 2 Level",             "Level",    eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3Shape,        "Osc 3 Shape",             "Shape",    eSynthLibUnitIndexed,   0.0,            2.0,                         0.0,                  2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamOsc3Width,        "Osc 3 Pulse Width",       "PW",       eSynthLibUnitGeneric,   0.0,          127.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3Soften,       "Osc 3 Soften",            "Soften",   eSynthLibUnitGeneric,   0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3Sync,         "Osc 3 Sync",              "Sync",     eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3Level,        "Osc 3 Level",             "Level",    eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1Octave,       "Osc 1 Octave",            "Octave",   eSynthLibUnitGeneric,  -2.0,            2.0,                         0.5,                  4, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1Semitone,     "Osc 1 Semitone",          "Semi",     eSynthLibUnitGeneric, -12.0,           12.0,                         0.5,                 24, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1Fine,         "Osc 1 Fine Tune",         "Fine",     eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2Octave,       "Osc 2 Octave",            "Octave",   eSynthLibUnitGeneric,  -2.0,            2.0,                         0.5,                  4, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2Semitone,     "Osc 2 Semitone",          "Semi",     eSynthLibUnitGeneric, -12.0,           12.0,                         0.5,                 24, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2Fine,         "Osc 2 Fine Tune",         "Fine",     eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3Octave,       "Osc 3 Octave",            "Octave",   eSynthLibUnitGeneric,  -2.0,            2.0,                         0.5,                  4, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3Semitone,     "Osc 3 Semitone",          "Semi",     eSynthLibUnitGeneric, -12.0,           12.0,                         0.5,                 24, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3Fine,         "Osc 3 Fine Tune",         "Fine",     eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamFilterTrack,      "Filter Tracking",         "Track",    eSynthLibUnitGeneric,   0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamFilterDrive,      "Filter Overdrive",        "Drive",    eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamAmpVelocity,      "Amp Velocity",            "Velocity", eSynthLibUnitGeneric,   0.0,          127.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv2Attack,       "Env 2 Attack",            "Attack",   eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv2Decay,        "Env 2 Decay",             "Decay",    eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv2Sustain,      "Env 2 Sustain",           "Sustain",  eSynthLibUnitGeneric,   0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv2Release,      "Env 2 Release",           "Release",  eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv2Velocity,     "Env 2 Velocity",          "Vel",      eSynthLibUnitGeneric,   0.0,          127.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv2Cutoff,       "Env 2 to Cutoff",         "Cutoff",   eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv3Attack,       "Env 3 Attack",            "Attack",   eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv3Decay,        "Env 3 Decay",             "Decay",    eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv3Sustain,      "Env 3 Sustain",           "Sustain",  eSynthLibUnitGeneric,   0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv3Release,      "Env 3 Release",           "Release",  eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv3Velocity,     "Env 3 Velocity",          "Vel",      eSynthLibUnitGeneric,   0.0,          127.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv3Cutoff,       "Env 3 to Cutoff",         "Cutoff",   eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamNoiseLevel,       "Noise Level",             "Noise",    eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamNoiseSoften,      "Noise Soften",            "Soften",   eSynthLibUnitGeneric,   0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamRing13,           "Ring 1x3",                "1x3",      eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamRing23,           "Ring 2x3",                "2x3",      eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamFilterQ,          "Filter Q Normalise",      "Q Norm",   eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEffectsDry,       "Effects Dry",             "Dry",      eSynthLibUnitGeneric,   0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamChorusSend,       "Chorus Send",             "Send",     eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamChorusSpeed,      "Chorus Speed",            "Speed",    eSynthLibUnitGeneric,   0.0,          127.0,                27.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamChorusDepth,      "Chorus Depth",            "Depth",    eSynthLibUnitGeneric,   0.0,          127.0,                33.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamChorusFeedback,   "Chorus Feedback",         "Fback",    eSynthLibUnitGeneric,   0.0,          127.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamChorusType,       "Chorus Type",             "Type",     eSynthLibUnitIndexed,   0.0,            2.0,                         0.5,                  2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamDelayOn,          "Global Delay",            "Delay",    eSynthLibUnitIndexed,   0.0,            1.0,                         1.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamReverbOn,         "Global Reverb",           "Reverb",   eSynthLibUnitIndexed,   0.0,            1.0,                         1.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamDelaySend,        "Delay Send",              "Send",     eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamDelayTime,        "Delay Time",              "Time",     eSynthLibUnitGeneric,   0.0,          127.0,                75.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamDelayFeedback,    "Delay Feedback",          "Fback",    eSynthLibUnitGeneric,   0.0,          127.0,                50.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamDelayDamp,        "Delay HF Damp",           "Damp",     eSynthLibUnitGeneric,   0.0,          127.0,                20.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamDelayWidth,       "Delay Width",             "Width",    eSynthLibUnitGeneric,   0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamDelayRatio,       "Delay Ratio",             "Ratio",    eSynthLibUnitIndexed,   0.0,           12.0,                         0.0,                 12, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamDelaySync,        "Delay Sync",              "Sync",     eSynthLibUnitIndexed,   0.0,           34.0,                         0.0,                 34, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamGlideTime,        "Glide Time",              "Time",     eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamGlideStyle,       "Glide Style",             "Style",    eSynthLibUnitIndexed,   0.0,            1.0,                         0.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamGlideCurve,       "Glide Curve",             "Curve",    eSynthLibUnitIndexed,   0.0,            1.0,                         1.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamGlideType,        "Glide Type",              "Type",     eSynthLibUnitIndexed,   0.0,            9.0,                   1.0 / 9.0,                  9, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamReverbSend,       "Reverb Send",             "Send",     eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamReverbDecay,      "Reverb Decay",            "Decay",    eSynthLibUnitGeneric,   0.0,          127.0,                80.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamReverbDamp,       "Reverb HF Damp",          "Damp",     eSynthLibUnitGeneric,   0.0,          127.0,                18.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamReverbType,       "Reverb Type",             "Type",     eSynthLibUnitIndexed,   0.0,           15.0,                  9.0 / 15.0,                 15, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamEffectsOrder,     "Effects Order",           "Order",    eSynthLibUnitIndexed,   0.0,           18.0,                         0.0,                 18, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamOscTrigger,       "Osc Trigger",             "Trigger",  eSynthLibUnitIndexed,   0.0,            1.0,                         0.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamDistLevel,        "Distortion Level",        "Level",    eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamDistComp,         "Distortion Compensation", "Comp",     eSynthLibUnitGeneric,   0.0,          127.0,               112.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamDistOutput,       "Distortion Output",       "Output",   eSynthLibUnitGeneric,   0.0,          127.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEqBass,           "EQ Bass",                 "Bass",     eSynthLibUnitGeneric,   0.0,          127.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEqTreble,         "EQ Treble",               "Treble",   eSynthLibUnitGeneric,   0.0,          127.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamPitchBend,        "Pitch Bend",              "Bend",     eSynthLibUnitGeneric,   0.0,            1.0,                         0.5,                  0, SYNTHLIB_MIDI_PITCH_BEND, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kSn2ParamModWheel,         "Mod Wheel",               "Wheel",    eSynthLibUnitGeneric,   0.0,            1.0,                         0.0,                  0, SYNTHLIB_MIDI_MOD_WHEEL,  SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_PICKUP                          },
    {kSn2ParamOsc1BendRange,    "Osc 1 Bend Range",        "Bend",     eSynthLibUnitGeneric, -12.0,           12.0,                 14.0 / 24.0,                 24, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2BendRange,    "Osc 2 Bend Range",        "Bend",     eSynthLibUnitGeneric, -12.0,           12.0,                 14.0 / 24.0,                 24, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3BendRange,    "Osc 3 Bend Range",        "Bend",     eSynthLibUnitGeneric, -12.0,           12.0,                 14.0 / 24.0,                 24, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1WheelPitch,   "Osc 1 Wheel Pitch",       "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2WheelPitch,   "Osc 2 Wheel Pitch",       "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3WheelPitch,   "Osc 3 Wheel Pitch",       "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1WheelLevel,   "Osc 1 Wheel Level",       "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2WheelLevel,   "Osc 2 Wheel Level",       "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3WheelLevel,   "Osc 3 Wheel Level",       "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamWheelCutoff,      "Wheel Cutoff",            "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamWheelResonance,   "Wheel Resonance",         "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamPolyMode,         "Poly Mode",               "Mode",     eSynthLibUnitIndexed,   0.0,            1.0,                         0.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamEnvTrigger,       "Env Trigger",             "Trigger",  eSynthLibUnitIndexed,   0.0,            1.0,                         0.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamMaster,           "Master Volume",           "Master",   eSynthLibUnitGeneric,   0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEffectsBypass,    "Effects Bypass",          "Effects",  eSynthLibUnitIndexed,   0.0,            1.0,                         0.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamSustainPedal,     "Sustain Pedal",           "Pedal",    eSynthLibUnitGeneric,   0.0,            1.0,                         0.0,                  0, SYNTHLIB_MIDI_SUSTAIN,    SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kSn2ParamLfo1Shape,        "LFO 1 Shape",             "Shape",    eSynthLibUnitIndexed,   0.0,            3.0,                   2.0 / 3.0,                  3, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamLfo1Speed,        "LFO 1 Speed",             "Speed",    eSynthLibUnitGeneric,   0.0,          127.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamLfo1Range,        "LFO 1 Range",             "Range",    eSynthLibUnitIndexed,   0.0,            2.0,                         0.0,                  2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamLfo1Delay,        "LFO 1 Delay",             "Delay",    eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamLfo1Offset,       "LFO 1 Offset",            "Offset",   eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamLfo1Trigger,      "LFO 1 Trigger",           "Trigger",  eSynthLibUnitIndexed,   0.0,            1.0,                         1.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamLfo1Cutoff,       "LFO 1 to Cutoff",         "Cutoff",   eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1Lfo1Pitch,    "Osc 1 LFO 1 Pitch",       "Pitch",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1Lfo1Width,    "Osc 1 LFO 1 Width",       "Width",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2Lfo1Pitch,    "Osc 2 LFO 1 Pitch",       "Pitch",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2Lfo1Width,    "Osc 2 LFO 1 Width",       "Width",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3Lfo1Pitch,    "Osc 3 LFO 1 Pitch",       "Pitch",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3Lfo1Width,    "Osc 3 LFO 1 Width",       "Width",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamLfo2Shape,        "LFO 2 Shape",             "Shape",    eSynthLibUnitIndexed,   0.0,            3.0,                   2.0 / 3.0,                  3, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamLfo2Speed,        "LFO 2 Speed",             "Speed",    eSynthLibUnitGeneric,   0.0,          127.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamLfo2Range,        "LFO 2 Range",             "Range",    eSynthLibUnitIndexed,   0.0,            2.0,                         0.0,                  2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamLfo2Delay,        "LFO 2 Delay",             "Delay",    eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamLfo2Offset,       "LFO 2 Offset",            "Offset",   eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamLfo2Trigger,      "LFO 2 Trigger",           "Trigger",  eSynthLibUnitIndexed,   0.0,            1.0,                         1.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamLfo2Cutoff,       "LFO 2 to Cutoff",         "Cutoff",   eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1Lfo2Pitch,    "Osc 1 LFO 2 Pitch",       "Pitch",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1Lfo2Width,    "Osc 1 LFO 2 Width",       "Width",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2Lfo2Pitch,    "Osc 2 LFO 2 Pitch",       "Pitch",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2Lfo2Width,    "Osc 2 LFO 2 Width",       "Width",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3Lfo2Pitch,    "Osc 3 LFO 2 Pitch",       "Pitch",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3Lfo2Width,    "Osc 3 LFO 2 Width",       "Width",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamLfo1Fade,         "LFO 1 Fade",              "Fade",     eSynthLibUnitIndexed,   0.0,            1.0,                         0.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamLfo2Fade,         "LFO 2 Fade",              "Fade",     eSynthLibUnitIndexed,   0.0,            1.0,                         0.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamHwLink,           "Link Hardware",           "Link",     eSynthLibUnitIndexed,   0.0,            1.0,                         0.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamHwChannel,        "Hardware MIDI Channel",   "Channel",  eSynthLibUnitGeneric,   1.0,           16.0,                  6.0 / 15.0,                 15, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamHwDevice,         "Hardware Device ID",      "Device",   eSynthLibUnitGeneric,   0.0,          127.0,                 6.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN                                                  },                       // unused since 11-22 (hardware notes §4); keeps the later ids
    {kSn2ParamPan,              "Pan",                     "Pan",      eSynthLibUnitGeneric,   0.0,          127.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamPanSpeed,         "Pan Speed",               "Speed",    eSynthLibUnitGeneric,   0.0,          127.0,                34.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamPanDepth,         "Pan Depth",               "Depth",    eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamPanEffects,       "Pan Effects",             "Effects",  eSynthLibUnitIndexed,   0.0,            1.0,                         1.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamAntiAlias,        "Anti-alias",              "AA",       eSynthLibUnitIndexed,   0.0,            1.0, ALIKE_ANTIALIAS_DEFAULT,                      1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamSameNote,         "Same Note",               "Same",     eSynthLibUnitIndexed,   0.0,            1.0,                         1.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamFm13,             "FM 1x3",                  "FM 1x3",   eSynthLibUnitIndexed,   0.0,            1.0,                         0.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamFm23,             "FM 2x3",                  "FM 2x3",   eSynthLibUnitIndexed,   0.0,            1.0,                         0.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamFmNoise,          "FM Noise",                "FM Noise", eSynthLibUnitIndexed,   0.0,            1.0,                         0.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamAmpSustainRate,   "Amp Sustain Rate",        "Rate",     eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv2SustainTime,  "Env 2 Sustain Time",      "Time",     eSynthLibUnitGeneric,   0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv2SustainRate,  "Env 2 Sustain Rate",      "Rate",     eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv3SustainTime,  "Env 3 Sustain Time",      "Time",     eSynthLibUnitGeneric,   0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv3SustainRate,  "Env 3 Sustain Rate",      "Rate",     eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOneShot,          "One Shot",                "One Shot", eSynthLibUnitIndexed,   0.0,            1.0,                         0.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamOscsBypass,       "Filter Oscs Bypass",      "Bypass",   eSynthLibUnitIndexed,   0.0,            1.0,                         0.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamRing13WheelLevel, "1x3 Wheel Level",         "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamRing23WheelLevel, "2x3 Wheel Level",         "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamNoiseWheelLevel,  "Noise Wheel Level",       "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1Env2Level,    "Osc 1 Env 2 Level",       "Env 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2Env2Level,    "Osc 2 Env 2 Level",       "Env 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3Env2Level,    "Osc 3 Env 2 Level",       "Env 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamRing13Env2Level,  "1x3 Env 2 Level",         "Env 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamRing23Env2Level,  "2x3 Env 2 Level",         "Env 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamNoiseEnv2Level,   "Noise Env 2 Level",       "Env 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1Env3Level,    "Osc 1 Env 3 Level",       "Env 3",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2Env3Level,    "Osc 2 Env 3 Level",       "Env 3",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3Env3Level,    "Osc 3 Env 3 Level",       "Env 3",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamRing13Env3Level,  "1x3 Env 3 Level",         "Env 3",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamRing23Env3Level,  "2x3 Env 3 Level",         "Env 3",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamNoiseEnv3Level,   "Noise Env 3 Level",       "Env 3",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1Lfo1Level,    "Osc 1 LFO 1 Level",       "LFO 1",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2Lfo1Level,    "Osc 2 LFO 1 Level",       "LFO 1",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3Lfo1Level,    "Osc 3 LFO 1 Level",       "LFO 1",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamRing13Lfo1Level,  "1x3 LFO 1 Level",         "LFO 1",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamRing23Lfo1Level,  "2x3 LFO 1 Level",         "LFO 1",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamNoiseLfo1Level,   "Noise LFO 1 Level",       "LFO 1",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1Lfo2Level,    "Osc 1 LFO 2 Level",       "LFO 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2Lfo2Level,    "Osc 2 LFO 2 Level",       "LFO 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3Lfo2Level,    "Osc 3 LFO 2 Level",       "LFO 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamRing13Lfo2Level,  "1x3 LFO 2 Level",         "LFO 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamRing23Lfo2Level,  "2x3 LFO 2 Level",         "LFO 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamNoiseLfo2Level,   "Noise LFO 2 Level",       "LFO 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamArithmetic,       "Arithmetic",              "Maths",    eSynthLibUnitIndexed,   0.0,            1.0,                         0.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamFilterWidth,      "Special Filter Width",    "Width",    eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1SyncEnv2,     "Osc 1 Env 2 Sync",        "Env 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2SyncEnv2,     "Osc 2 Env 2 Sync",        "Env 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3SyncEnv2,     "Osc 3 Env 2 Sync",        "Env 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1SyncLfo1,     "Osc 1 LFO 1 Sync",        "LFO 1",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2SyncLfo1,     "Osc 2 LFO 1 Sync",        "LFO 1",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3SyncLfo1,     "Osc 3 LFO 1 Sync",        "LFO 1",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1SyncLfo2,     "Osc 1 LFO 2 Sync",        "LFO 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2SyncLfo2,     "Osc 2 LFO 2 Sync",        "LFO 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3SyncLfo2,     "Osc 3 LFO 2 Sync",        "LFO 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1PitchEnv2,    "Osc 1 Env 2 Pitch",       "Env 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2PitchEnv2,    "Osc 2 Env 2 Pitch",       "Env 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3PitchEnv2,    "Osc 3 Env 2 Pitch",       "Env 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1PitchEnv3,    "Osc 1 Env 3 Pitch",       "Env 3",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2PitchEnv3,    "Osc 2 Env 3 Pitch",       "Env 3",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3PitchEnv3,    "Osc 3 Env 3 Pitch",       "Env 3",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1SyncSkew,     "Osc 1 Sync Skew",         "Skew",     eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2SyncSkew,     "Osc 2 Sync Skew",         "Skew",     eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3SyncSkew,     "Osc 3 Sync Skew",         "Skew",     eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1SyncFormant,  "Osc 1 Formant Width",     "Formant",  eSynthLibUnitGeneric,   0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2SyncFormant,  "Osc 2 Formant Width",     "Formant",  eSynthLibUnitGeneric,   0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3SyncFormant,  "Osc 3 Formant Width",     "Formant",  eSynthLibUnitGeneric,   0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1SyncEnv3,     "Osc 1 Env 3 Sync",        "Env 3",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2SyncEnv3,     "Osc 2 Env 3 Sync",        "Env 3",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3SyncEnv3,     "Osc 3 Env 3 Sync",        "Env 3",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1SyncWheel,    "Osc 1 Wheel Sync",        "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2SyncWheel,    "Osc 2 Wheel Sync",        "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3SyncWheel,    "Osc 3 Wheel Sync",        "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1SoftenEnv2,   "Osc 1 Env 2 Soften",      "Env 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1HardEnv3,     "Osc 1 Env 3 Soften",      "Env 3",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1HardLfo1,     "Osc 1 LFO 1 Soften",      "LFO 1",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1HardLfo2,     "Osc 1 LFO 2 Soften",      "LFO 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1HardWheel,    "Osc 1 Wheel Soften",      "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2SoftenEnv2,   "Osc 2 Env 2 Soften",      "Env 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2HardEnv3,     "Osc 2 Env 3 Soften",      "Env 3",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2HardLfo1,     "Osc 2 LFO 1 Soften",      "LFO 1",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2HardLfo2,     "Osc 2 LFO 2 Soften",      "LFO 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2HardWheel,    "Osc 2 Wheel Soften",      "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3SoftenEnv2,   "Osc 3 Env 2 Soften",      "Env 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3HardEnv3,     "Osc 3 Env 3 Soften",      "Env 3",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3HardLfo1,     "Osc 3 LFO 1 Soften",      "LFO 1",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3HardLfo2,     "Osc 3 LFO 2 Soften",      "LFO 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3HardWheel,    "Osc 3 Wheel Soften",      "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamResEnv2,          "Env 2 Resonance",         "Env 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamResEnv3,          "Env 3 Resonance",         "Env 3",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamResLfo1,          "LFO 1 Resonance",         "LFO 1",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamResLfo2,          "LFO 2 Resonance",         "LFO 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv2Delay,        "Env 2 Delay",             "Delay",    eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv3Delay,        "Env 3 Delay",             "Delay",    eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamLfo1Sync,         "LFO 1 Sync",              "Sync",     eSynthLibUnitGeneric,   0.0,           34.0,                         0.0,                 34, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamLfo2Sync,         "LFO 2 Sync",              "Sync",     eSynthLibUnitGeneric,   0.0,           34.0,                         0.0,                 34, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1WidthWheel,   "Osc 1 Wheel Width",       "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1WidthEnv2,    "Osc 1 Env 2 Width",       "Env 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1WidthEnv3,    "Osc 1 Env 3 Width",       "Env 3",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2WidthWheel,   "Osc 2 Wheel Width",       "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2WidthEnv2,    "Osc 2 Env 2 Width",       "Env 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2WidthEnv3,    "Osc 2 Env 3 Width",       "Env 3",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3WidthWheel,   "Osc 3 Wheel Width",       "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3WidthEnv2,    "Osc 3 Env 2 Width",       "Env 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3WidthEnv3,    "Osc 3 Env 3 Width",       "Env 3",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamAmpKeyTime,       "Amp Env Key Times",       "Key",      eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv2KeyTime,      "Env 2 Key Times",         "Key",      eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv3KeyTime,      "Env 3 Key Times",         "Key",      eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamAmpRepeats,       "Amp Env Repeats",         "Repeat",   eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv2Repeats,      "Env 2 Repeats",           "Repeat",   eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamEnv3Repeats,      "Env 3 Repeats",           "Repeat",   eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamLfo1Soften,       "LFO 1 Soften",            "Soften",   eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamLfo2Soften,       "LFO 2 Soften",            "Soften",   eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc1KeySync,      "Osc 1 Key Sync",          "KeySync",  eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc2KeySync,      "Osc 2 Key Sync",          "KeySync",  eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamOsc3KeySync,      "Osc 3 Key Sync",          "KeySync",  eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamUnison,           "Unison",                  "Unison",   eSynthLibUnitIndexed,   0.0,            7.0,                         0.0,                  7, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamUnisonDetune,     "Unison Detune",           "Detune",   eSynthLibUnitGeneric,   0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamNoiseHardEnv2,    "Noise Env 2 Soften",      "Env 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamNoiseHardEnv3,    "Noise Env 3 Soften",      "Env 3",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamNoiseHardLfo1,    "Noise LFO 1 Soften",      "LFO 1",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamNoiseHardLfo2,    "Noise LFO 2 Soften",      "LFO 2",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamNoiseHardWheel,   "Noise Wheel Soften",      "Wheel",    eSynthLibUnitGeneric, -64.0,           63.0,                64.0 / 127.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamHeadroom,         "Headroom",                "Head",     eSynthLibUnitIndexed,   0.0,            7.0, ALIKE_HEADROOM_DEFAULT,                       7, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamTails,            "Tails",                   "Tails",    eSynthLibUnitIndexed,   0.0,            1.0,                         1.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamArpOn,            "Arp On",                  "Arp",      eSynthLibUnitIndexed,   0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamArpBank,          "Arp Pattern Bank",        "Bank",     eSynthLibUnitIndexed,   0.0,            2.0,                    0.000000,                  2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamArpPattern,       "Arp Pattern",             "Pattern",  eSynthLibUnitGeneric,   0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kSn2ParamArpSync,          "Arp Sync",                "Sync",     eSynthLibUnitIndexed,   0.0,           34.0,                    0.117647,                 34, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamArpGate,          "Arp Gate",                "Gate",     eSynthLibUnitIndexed,   0.0,            3.0,                    0.666667,                  3, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamArpOctaves,       "Arp Octaves",             "Octaves",  eSynthLibUnitIndexed,   0.0,            3.0,                    0.000000,                  3, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamArpFill,          "Arp Fill In",             "Fill In",  eSynthLibUnitIndexed,   0.0,            5.0,                    1.000000,                  5, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamArpVelocity,      "Arp Velocity",            "Velocity", eSynthLibUnitIndexed,   0.0,            3.0,                    1.000000,                  3, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamArpKeysync,       "Arp Keysync",             "Keysync",  eSynthLibUnitIndexed,   0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamArpQuantise,      "Arp Quantise",            "Quantise", eSynthLibUnitIndexed,   0.0,            4.0,                    1.000000,                  4, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamArpLatch,         "Arp Latch",               "Latch",    eSynthLibUnitIndexed,   0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamArpLatchType,     "Arp Latch Type",          "Type",     eSynthLibUnitIndexed,   0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kSn2ParamReceiveCc, "Receive CCs", "CC In", eSynthLibUnitIndexed, 0.0, 1.0, 0.0, 1, SYNTHLIB_MIDI_NONE, SYNTHLIB_PARAM_LIST},
    SYNTHLIB_CC_IN_ROWS(kSn2ParamCcIn),   // SynthLib synthlibCcIn notes §1
};

#define COUNT(table)    (sizeof(table) / sizeof((table)[0]))   // ../Docs/panel-layout.md: never a count by hand

static const char *const kShapes[]          = {"SAW", "SQUARE", "DOUBLE"};
static const char *const kFilters[]         = {"LPF", "BPF", "HPF", "Res LPF", "Res BPF", "Res HPF", "Notch", "LPF+LPF", "BPF+BPF", "HPF+HPF", "LPF+BPF", "BPF+HPF"};
static const char *const kSlopes[]          = {"12", "18", "24"};

static const tSn2Control kOsc1[]            = {
    {kSn2ParamOscShape,     "Shape",  eSynthLibControlChoice,   2,   0.0, 1.0, NULL, kShapes, {0, 0, 0}},
    {kSn2ParamOsc1Octave,   "Octave", eSynthLibControlDial,     4,  -2.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kSn2ParamOsc1Semitone, "Semi",   eSynthLibControlDial,    24, -12.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kSn2ParamOsc1Fine,     "Fine",   eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kSn2ParamPulseWidth,   "Width",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kSn2ParamOscSoften,    "Soften", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kSn2ParamOscLevel,     "Level",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,    {0, 0, 0}},
};
static const tSn2Control kOsc2[]            = {
    {kSn2ParamOsc2Shape,    "Shape",  eSynthLibControlChoice,   2,   0.0, 1.0, NULL, kShapes, {0, 0, 0}},
    {kSn2ParamOsc2Octave,   "Octave", eSynthLibControlDial,     4,  -2.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kSn2ParamOsc2Semitone, "Semi",   eSynthLibControlDial,    24, -12.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kSn2ParamOsc2Fine,     "Fine",   eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kSn2ParamOsc2Width,    "Width",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kSn2ParamOsc2Soften,   "Soften", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kSn2ParamOsc2Level,    "Level",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,    {0, 0, 0}},
};
static const char *const kFmOnOff[]         = {"OFF", "ON"};
static const tSn2Control kOsc3[]            = {
    {kSn2ParamOsc3Shape,    "Shape",  eSynthLibControlChoice,   2,   0.0, 1.0, NULL, kShapes,  {0, 0, 0}},
    {kSn2ParamOsc3Octave,   "Octave", eSynthLibControlDial,     4,  -2.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kSn2ParamOsc3Semitone, "Semi",   eSynthLibControlDial,    24, -12.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kSn2ParamOsc3Fine,     "Fine",   eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kSn2ParamOsc3Width,    "Width",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kSn2ParamOsc3Soften,   "Soften", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kSn2ParamOsc3Level,    "Level",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kSn2ParamFm13,         "FM 1x3", eSynthLibControlChoice,   1,   0.0, 1.0, NULL, kFmOnOff, {0, 0, 0}},   // sn2Voices notes §18: Osc 3 is what they modulate
    {kSn2ParamFm23,         "FM 2x3", eSynthLibControlChoice,   1,   0.0, 1.0, NULL, kFmOnOff, {0, 0, 0}},
    {kSn2ParamFmNoise,      "FM Nse", eSynthLibControlChoice,   1,   0.0, 1.0, NULL, kFmOnOff, {0, 0, 0}},
};
static const tSn2Control kFilter[]          = {
    {kSn2ParamCutoff,      "Cutoff",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kSn2ParamResonance,   "Reso",    eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kSn2ParamFilterType,  "Type",    eSynthLibControlChoice,  11, 0.0, 1.0, NULL, kFilters, {0, 0, 0}},
    {kSn2ParamFilterSlope, "Slope",   eSynthLibControlChoice,   2, 0.0, 1.0, NULL, kSlopes,  {0, 0, 0}},
    {kSn2ParamFilterTrack, "Track",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kSn2ParamFilterDrive, "Drive",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kSn2ParamFilterQ,     "Q Norm",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kSn2ParamFilterWidth, "Width",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kSn2ParamOscsBypass,  "Osc Byp", eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kFmOnOff, {0, 0, 0}},
};
static const tSn2Control kAmpEnv[]          = {
    {kSn2ParamAmpAttack,      "Attack",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kSn2ParamAmpDecay,       "Decay",   eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kSn2ParamAmpSustain,     "Sustain", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kSn2ParamAmpSustainTime, "Time",    eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kSn2ParamAmpSustainRate, "Rate",    eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kSn2ParamAmpRelease,     "Release", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kSn2ParamAmpVelocity,    "Vel",     eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kSn2ParamOneShot,        "1 Shot",  eSynthLibControlChoice,   1,   0.0, 1.0, NULL, kFmOnOff, {0, 0, 0}},
};
static const tSn2Control kAmp[]             = {
    {kSn2ParamVolume, "Prog Level", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamMaster, "Master",     eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const char *const kPolyModes[]       = {"Poly", "Mono"};
static const char *const kEnvTriggers[]     = {"Retrigger", "Legato"};
static const char *const kAntiAlias[]       = {"OFF", "ON"};
static const char *const kArithmetic[]      = {"FLOAT", "FIXED"};
static const char *const kHeadroom[]        = {"0 DB", "-3 DB", "-6 DB", "-9 DB", "-12 DB", "-18 DB", "-24 DB", "-30 DB"};   // SynthLib synthlibHeadroom.h notes §1
static const char *const kSameNote[]        = {"STACK", "PIANO"};
static const tSn2Control kVoices[]          = {
    {kSn2ParamVoiceLimit, "Voices",     eSynthLibControlDial,   SN2_MAX_VOICES - 1, 1.0, 1.0, NULL, NULL,        {0, 0, 0}},    // ../Docs/panel-layout.md
    {kSn2ParamSameNote,   "Same Note",  eSynthLibControlChoice,                  1, 0.0, 1.0, NULL, kSameNote,   {0, 0, 0}},
    {kSn2ParamAntiAlias,  "Anti-alias", eSynthLibControlChoice,                  1, 0.0, 1.0, NULL, kAntiAlias,  {0, 0, 0}},
    {kSn2ParamArithmetic, "Maths",      eSynthLibControlChoice,                  1, 0.0, 1.0, NULL, kArithmetic, {0, 0, 0}},
    {kSn2ParamHeadroom,   "Headroom",   eSynthLibControlDial,                    7, 0.0, 1.0, NULL, kHeadroom,   {0, 0, 0}},
    {kSn2ParamTails,      "Tails",      eSynthLibControlChoice,                  1, 0.0, 1.0, NULL, kAntiAlias,  {0, 0, 0}},
};
static const tSn2Control kPlay[]            = {
    {kSn2ParamPolyMode,   "Mode",    eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kPolyModes,   {0, 0, 0}},
    {kSn2ParamEnvTrigger, "Trigger", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kEnvTriggers, {0, 0, 0}},
};
static const tSn2Control kMixer[]           = {
    {kSn2ParamNoiseLevel,  "Noise",  eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamNoiseSoften, "Soften", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamRing13,      "1x3",    eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamRing23,      "2x3",    eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const char *const kChorusTypes[]     = {"QUAD", "CHORUS", "PHASER"};
static const char *const kOffOn[]           = {"OFF", "ON"};
static const tSn2Control kChorus[]          = {
    {kSn2ParamChorusType,     "Type",  eSynthLibControlChoice,   2,   0.0, 1.0, NULL, kChorusTypes, {0, 0, 0}},
    {kSn2ParamChorusSend,     "Send",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kSn2ParamChorusSpeed,    "Speed", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kSn2ParamChorusDepth,    "Depth", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kSn2ParamChorusFeedback, "Fback", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,         {0, 0, 0}},
};
static const char *const kDelayRatios[]     = {"1:1", "1:.75", ".75:1", "1:.66", ".66:1", "1:.5", ".5:1", "1:.33", ".33:1", "1:.25", ".25:1", "1:OFF", "OFF:1"};
static const char *const kDelaySyncs[]      = {"OFF", "32 T", "32", "16 T", "16", "8 T", "16 .", "8", "4 T", "8 .", "4", "2 T", "4 .", "2", "1B T", "2 .", "1B", "2B T", "1B .", "2B", "4B T", "3B", "5B T", "4B", "3B .", "7B T", "5B", "8B T", "6B", "7B", "5B .", "8B", "6B .", "7B .", "8B ."};
static const tSn2Control kDelay[]           = {
    {kSn2ParamDelaySync,     "Sync",  eSynthLibControlChoice,  34, 0.0, 1.0, NULL, kDelaySyncs,  {0, 0, 0}},
    {kSn2ParamDelayRatio,    "Ratio", eSynthLibControlChoice,  12, 0.0, 1.0, NULL, kDelayRatios, {0, 0, 0}},
    {kSn2ParamDelaySend,     "Send",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kSn2ParamDelayTime,     "Time",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kSn2ParamDelayFeedback, "Fback", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kSn2ParamDelayDamp,     "Damp",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kSn2ParamDelayWidth,    "Width", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
};
static const char *const kReverbTypes[]     = {"GATE REV", "GATE RISE", "GATE GENT", "GATE FALL", "DRY CHMB", "ECHO CHMB", "SMALL RM", "BIG RM", "MEDIUM 1", "MEDIUM 2", "M PLATE 1", "M PLATE 2", "LARGE 1", "LARGE 2", "L PLATE 1", "L PLATE 2"};
static const tSn2Control kReverb[]          = {
    {kSn2ParamReverbType,  "Type",  eSynthLibControlChoice,  15, 0.0, 1.0, NULL, kReverbTypes, {0, 0, 0}},
    {kSn2ParamReverbSend,  "Send",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kSn2ParamReverbDecay, "Decay", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kSn2ParamReverbDamp,  "Damp",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
};
static const char *const kOrders[]          = {"D+R+C", "D>R>C", "D>C>R", "R>D>C", "R>C>D", "C>D>R", "C>R>D", "D+[R>C]", "D+[C>R]", "R+[D>C]", "R+[C>D]", "C+[D>R]", "C+[R>D]", "D>[R+C]", "R>[D+C]", "C>[D+R]", "[R+C]>D", "[D+C]>R", "[D+R]>C"};
static const tSn2Control kDrive[]           = {
    {kSn2ParamDistLevel,  "Level",  eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamDistComp,   "Comp",   eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamDistOutput, "Output", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tSn2Control kEq[]              = {
    {kSn2ParamEqBass,   "Bass",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamEqTreble, "Treble", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tSn2Control kEffectsMain[]     = {
    {kSn2ParamEffectsOrder, "Order", eSynthLibControlChoice,  18, 0.0, 1.0, NULL, kOrders, {0, 0, 0}},
    {kSn2ParamEffectsDry,   "Dry",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,    {0, 0, 0}},
};
#define COLOUR_CHORUS      {0.30, 0.70, 0.85}
#define COLOUR_DELAY       {0.85, 0.65, 0.30}
#define COLOUR_REVERB      {0.55, 0.45, 0.85}
#define COLOUR_DRIVE       {0.90, 0.40, 0.30}
#define COLOUR_EQ          {0.50, 0.75, 0.40}
// Draw notes §17: the envelopes as drawn - each stage's time, the level it goes to, and its curve
#define ENV_MAX_SECONDS    (30.0)
static const tEnvStage   kAmpEnvStages[]    = {
    {kSn2ParamAmpAttack,  SYNTHLIB_ENV_NONE,   1.0, eEnvCurveLinear,  SYNTHLIB_ENV_NONE, eEnvCurveLinear },
    {kSn2ParamAmpDecay,   kSn2ParamAmpSustain, 0.0, eEnvCurveFalling, SYNTHLIB_ENV_NONE, eEnvCurveFalling},
    {SYNTHLIB_ENV_NONE,   kSn2ParamAmpSustain, 0.0, eEnvCurveLinear,  SYNTHLIB_ENV_NONE, eEnvCurveLinear },
    {kSn2ParamAmpRelease, SYNTHLIB_ENV_NONE,   0.0, eEnvCurveFalling, SYNTHLIB_ENV_NONE, eEnvCurveFalling},
};
static const tEnvStage   kEnv2Stages[]      = {
    {kSn2ParamEnv2Delay,   SYNTHLIB_ENV_NONE,    0.0, eEnvCurveLinear,  SYNTHLIB_ENV_NONE, eEnvCurveLinear },
    {kSn2ParamEnv2Attack,  SYNTHLIB_ENV_NONE,    1.0, eEnvCurveLinear,  SYNTHLIB_ENV_NONE, eEnvCurveLinear },
    {kSn2ParamEnv2Decay,   kSn2ParamEnv2Sustain, 0.0, eEnvCurveFalling, SYNTHLIB_ENV_NONE, eEnvCurveFalling},
    {SYNTHLIB_ENV_NONE,    kSn2ParamEnv2Sustain, 0.0, eEnvCurveLinear,  SYNTHLIB_ENV_NONE, eEnvCurveLinear },
    {kSn2ParamEnv2Release, SYNTHLIB_ENV_NONE,    0.0, eEnvCurveFalling, SYNTHLIB_ENV_NONE, eEnvCurveFalling},
};
static const tEnvStage   kEnv3Stages[]      = {
    {kSn2ParamEnv3Delay,   SYNTHLIB_ENV_NONE,    0.0, eEnvCurveLinear,  SYNTHLIB_ENV_NONE, eEnvCurveLinear },
    {kSn2ParamEnv3Attack,  SYNTHLIB_ENV_NONE,    1.0, eEnvCurveLinear,  SYNTHLIB_ENV_NONE, eEnvCurveLinear },
    {kSn2ParamEnv3Decay,   kSn2ParamEnv3Sustain, 0.0, eEnvCurveFalling, SYNTHLIB_ENV_NONE, eEnvCurveFalling},
    {SYNTHLIB_ENV_NONE,    kSn2ParamEnv3Sustain, 0.0, eEnvCurveLinear,  SYNTHLIB_ENV_NONE, eEnvCurveLinear },
    {kSn2ParamEnv3Release, SYNTHLIB_ENV_NONE,    0.0, eEnvCurveFalling, SYNTHLIB_ENV_NONE, eEnvCurveFalling},
};
#define ENVELOPE(stages)    {stages, sizeof(stages) / sizeof(stages[0]), 0.0, ENV_MAX_SECONDS, SYNTHLIB_ENV_NONE}
static const tEnvelope   kAmpEnvShape       = ENVELOPE(kAmpEnvStages);
static const tEnvelope   kEnv2Shape         = ENVELOPE(kEnv2Stages);
static const tEnvelope   kEnv3Shape         = ENVELOPE(kEnv3Stages);

static const tSn2Section kEffectsPage[]     = {
    {"CHORUS", COLOUR_CHORUS,      kChorus,      COUNT(kChorus),      .envelope = NULL},
    {"DELAY",  COLOUR_DELAY,       kDelay,       COUNT(kDelay),       .envelope = NULL},
    {"REVERB", COLOUR_REVERB,      kReverb,      COUNT(kReverb),      .envelope = NULL},
    {"DRIVE",  COLOUR_DRIVE,       kDrive,       COUNT(kDrive),       .envelope = NULL},
    {"EQ",     COLOUR_EQ,          kEq,          COUNT(kEq),          .envelope = NULL},
    {"OUTPUT", RGB_SECTION_OUTPUT, kEffectsMain, COUNT(kEffectsMain), .envelope = NULL},
};
static const char *const kFxBypass[]        = {"On", "Bypass"};
static const tSn2Control kGlobalFx[]        = {
    {kSn2ParamEffectsBypass, "Effects", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kFxBypass, {0, 0, 0}},
    {kSn2ParamDelayOn,       "Delay",   eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOn,    {0, 0, 0}},
    {kSn2ParamReverbOn,      "Reverb",  eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOn,    {0, 0, 0}},
};
static const char *const kGlideStyles[]     = {"PORTA", "GLISS"};
static const char *const kGlideCurves[]     = {"LINEAR", "EXP"};
static const char *const kGlideTypes[]      = {"NORMAL", "AUTO", "2 DOWN", "2 UP", "5 DOWN", "5 UP", "7 DOWN", "7 UP", "12 DOWN", "12 UP"};
static const char *const kTriggers[]        = {"PERCUSS", "ENSEMBLE"};
static const tSn2Control kGlide[]           = {
    {kSn2ParamGlideTime,  "Time",    eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kSn2ParamGlideStyle, "Style",   eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kGlideStyles, {0, 0, 0}},
    {kSn2ParamGlideCurve, "Curve",   eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kGlideCurves, {0, 0, 0}},
    {kSn2ParamGlideType,  "Type",    eSynthLibControlChoice,   9, 0.0, 1.0, NULL, kGlideTypes,  {0, 0, 0}},
    {kSn2ParamOscTrigger, "Trigger", eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kTriggers,    {0, 0, 0}},
};
// sn2Osc notes §5-§8, in the order they act
static const tSn2Control kSync1[]           = {
    {kSn2ParamOscSync,         "Sync",    eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc1SyncSkew,    "Skew",    eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc1KeySync,     "Key",     eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc1SyncFormant, "Formant", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tSn2Control kSync2[]           = {
    {kSn2ParamOsc2Sync,        "Sync",    eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc2SyncSkew,    "Skew",    eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc2KeySync,     "Key",     eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc2SyncFormant, "Formant", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tSn2Control kSync3[]           = {
    {kSn2ParamOsc3Sync,        "Sync",    eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc3SyncSkew,    "Skew",    eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc3KeySync,     "Key",     eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc3SyncFormant, "Formant", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
#define COLOUR_OSC_1    {0.30, 0.55, 0.85}
#define COLOUR_MIXER    {0.30, 0.62, 0.72}
#define COLOUR_OSC_2    {0.30, 0.70, 0.60}
#define COLOUR_OSC_3    {0.85, 0.55, 0.30}
static const tSn2Section kOscillatorsPage[] = {
    {"OSC 1",      COLOUR_OSC_1,     kOsc1,  COUNT(kOsc1),  .envelope = NULL},
    {"MIXER",      COLOUR_MIXER,     kMixer, COUNT(kMixer), .envelope = NULL},
    {"OSC 2",      COLOUR_OSC_2,     kOsc2,  COUNT(kOsc2),  .envelope = NULL},
    {"GLIDE",      RGB_SECTION_PLAY, kGlide, COUNT(kGlide), .envelope = NULL},
    {"OSC 3",      COLOUR_OSC_3,     kOsc3,  COUNT(kOsc3),  .envelope = NULL},
    {"OSC 1 SYNC", COLOUR_OSC_1,     kSync1, COUNT(kSync1), .envelope = NULL},
    {"OSC 2 SYNC", COLOUR_OSC_2,     kSync2, COUNT(kSync2), .envelope = NULL},
    {"OSC 3 SYNC", COLOUR_OSC_3,     kSync3, COUNT(kSync3), .envelope = NULL},
};
static const tSn2Control kFilterEnvs[]      = {   // also on ENV, beside each envelope (sn2Draw notes §17)
    {kSn2ParamEnv2Cutoff, "Env 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamEnv3Cutoff, "Env 3", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tSn2Section kFilterPage[]      = {
    {"FILTER",        {0.90, 0.55, 0.20}, kFilter,     COUNT(kFilter),     .envelope = NULL},
    {"ENV TO CUTOFF", {0.90, 0.55, 0.20}, kFilterEnvs, COUNT(kFilterEnvs), .envelope = NULL},
};
static const tSn2Control kEnv2[]            = {
    {kSn2ParamEnv2Attack,      "Attack",  eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamEnv2Decay,       "Decay",   eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamEnv2Sustain,     "Sustain", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamEnv2SustainTime, "Time",    eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamEnv2SustainRate, "Rate",    eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamEnv2Release,     "Release", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamEnv2Velocity,    "Vel",     eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamEnv2Cutoff,      "Cutoff",  eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tSn2Control kEnv3[]            = {
    {kSn2ParamEnv3Attack,      "Attack",  eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamEnv3Decay,       "Decay",   eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamEnv3Sustain,     "Sustain", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamEnv3SustainTime, "Time",    eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamEnv3SustainRate, "Rate",    eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamEnv3Release,     "Release", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamEnv3Velocity,    "Vel",     eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamEnv3Cutoff,      "Cutoff",  eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tSn2Section kAmpPage[]         = {
    {"OUTPUT", RGB_SECTION_OUTPUT, kAmp, COUNT(kAmp), .envelope = NULL},
};
static const tSn2Section kEnvelopesPage[]   = {
    {"AMP ENV", {0.85, 0.75, 0.25}, kAmpEnv, COUNT(kAmpEnv), .envelope = &kAmpEnvShape},
    {"ENV 2",   {0.90, 0.55, 0.20}, kEnv2,   COUNT(kEnv2),   .envelope = &kEnv2Shape  },
    {"ENV 3",   {0.70, 0.45, 0.80}, kEnv3,   COUNT(kEnv3),   .envelope = &kEnv3Shape  },
};
static const char *const kLfoShapes[]       = {"Square", "Saw", "Triangle", "S+H"};
static const char *const kLfoRanges[]       = {"x1", "x10", "x100"};
static const char *const kLfoTriggers[]     = {"Freewheel", "Keysync"};
static const char *const kLfoFades[]        = {"In", "Out"};
#define LFO_CONTROLS(n)    {                                                                                          \
       {kSn2ParamLfo ## n ## Shape, "Shape", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kLfoShapes, {0, 0, 0}},       \
       {kSn2ParamLfo ## n ## Speed, "Speed", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},             \
       {kSn2ParamLfo ## n ## Range, "Range", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kLfoRanges, {0, 0, 0}},       \
       {kSn2ParamLfo ## n ## Delay, "Delay", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},             \
       {kSn2ParamLfo ## n ## Fade, "Fade", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kLfoFades, {0, 0, 0}},          \
       {kSn2ParamLfo ## n ## Offset, "Offset", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},           \
       {kSn2ParamLfo ## n ## Trigger, "Trigger", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kLfoTriggers, {0, 0, 0}}, \
       {kSn2ParamLfo ## n ## Cutoff, "Cutoff", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},         \
}
static const tSn2Control kLfo1[]            = LFO_CONTROLS(1);
static const tSn2Control kLfo2[]            = LFO_CONTROLS(2);
static const tSn2Section kLfoPage[]         = {
    {"LFO 1", {0.80, 0.55, 0.85}, kLfo1, COUNT(kLfo1), .envelope = NULL},
    {"LFO 2", {0.55, 0.80, 0.85}, kLfo2, COUNT(kLfo2), .envelope = NULL},
};
static const tSn2Control kBendWheel[]       = {
    {kSn2ParamPitchBend, "Bend",  eSynthLibControlDial, 16383, -8192.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamModWheel,  "Wheel", eSynthLibControlDial,   127,     0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tSn2Control kBendRange[]       = {
    {kSn2ParamOsc1BendRange, "Osc 1", eSynthLibControlDial, 24, -12.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc2BendRange, "Osc 2", eSynthLibControlDial, 24, -12.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc3BendRange, "Osc 3", eSynthLibControlDial, 24, -12.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tSn2Control kWheelPitch[]      = {
    {kSn2ParamOsc1WheelPitch, "Osc 1", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc2WheelPitch, "Osc 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc3WheelPitch, "Osc 3", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tSn2Control kWheelLevel[]      = {
    {kSn2ParamOsc1WheelLevel,   "Osc 1", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc2WheelLevel,   "Osc 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc3WheelLevel,   "Osc 3", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamRing13WheelLevel, "1x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamRing23WheelLevel, "2x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamNoiseWheelLevel,  "Noise", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tSn2Control kWheelFilter[]     = {
    {kSn2ParamWheelCutoff,    "Cutoff", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamWheelResonance, "Res",    eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
#define COLOUR_BEND_RANGE      {0.30, 0.55, 0.85}
#define COLOUR_WHEEL_PITCH     {0.30, 0.70, 0.60}
#define COLOUR_WHEEL_LEVEL     {0.85, 0.55, 0.30}
#define COLOUR_WHEEL_FILTER    {0.90, 0.55, 0.20}
static const tSn2Section kWheelPage[]       = {
    {"BEND / WHEEL", RGB_SECTION_CONTROL, kBendWheel,   COUNT(kBendWheel),   .envelope = NULL},
    {"BEND RANGE",   COLOUR_BEND_RANGE,   kBendRange,   COUNT(kBendRange),   .envelope = NULL},
    {"WHEEL PITCH",  COLOUR_WHEEL_PITCH,  kWheelPitch,  COUNT(kWheelPitch),  .envelope = NULL},
    {"WHEEL LEVEL",  COLOUR_WHEEL_LEVEL,  kWheelLevel,  COUNT(kWheelLevel),  .envelope = NULL},
    {"WHEEL FILTER", COLOUR_WHEEL_FILTER, kWheelFilter, COUNT(kWheelFilter), .envelope = NULL},
};
static const tSn2Control kEnv2Level[]       = {
    {kSn2ParamOsc1Env2Level,   "Osc 1", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc2Env2Level,   "Osc 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc3Env2Level,   "Osc 3", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamRing13Env2Level, "1x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamRing23Env2Level, "2x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamNoiseEnv2Level,  "Noise", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tSn2Control kEnv3Level[]       = {
    {kSn2ParamOsc1Env3Level,   "Osc 1", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc2Env3Level,   "Osc 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc3Env3Level,   "Osc 3", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamRing13Env3Level, "1x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamRing23Env3Level, "2x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamNoiseEnv3Level,  "Noise", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tSn2Control kLfo1Level[]       = {
    {kSn2ParamOsc1Lfo1Level,   "Osc 1", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc2Lfo1Level,   "Osc 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc3Lfo1Level,   "Osc 3", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamRing13Lfo1Level, "1x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamRing23Lfo1Level, "2x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamNoiseLfo1Level,  "Noise", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tSn2Control kLfo2Level[]       = {
    {kSn2ParamOsc1Lfo2Level,   "Osc 1", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc2Lfo2Level,   "Osc 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamOsc3Lfo2Level,   "Osc 3", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamRing13Lfo2Level, "1x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamRing23Lfo2Level, "2x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kSn2ParamNoiseLfo2Level,  "Noise", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tSn2Section kLevelsPage[]      = {
    {"Env 2 TO LEVEL", {0.90, 0.55, 0.20}, kEnv2Level, COUNT(kEnv2Level), .envelope = NULL},
    {"Env 3 TO LEVEL", {0.70, 0.45, 0.80}, kEnv3Level, COUNT(kEnv3Level), .envelope = NULL},
    {"LFO 1 TO LEVEL", {0.30, 0.70, 0.60}, kLfo1Level, COUNT(kLfo1Level), .envelope = NULL},
    {"LFO 2 TO LEVEL", {0.30, 0.55, 0.85}, kLfo2Level, COUNT(kLfo2Level), .envelope = NULL},
};
static const char *const kChannels[]        = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"};
static const tSn2Control kHardware[]        = {
    {kSn2ParamHwLink,    "Link",    eSynthLibControlChoice,  1, 0.0, 1.0, NULL, kOffOn,    {0, 0, 0}},
    {kSn2ParamHwChannel, "Channel", eSynthLibControlChoice, 15, 0.0, 1.0, NULL, kChannels, {0, 0, 0}},
    {kSn2ParamReceiveCc, "CC In", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}},   // sn2Plugin notes §24
};
static const char *const kUnisonNames[]     = {"OFF", "2", "3", "4", "5", "6", "7", "8"};
static const tSn2Control kUnison[]          = {
    {kSn2ParamUnison,       "Voices", eSynthLibControlChoice,   7, 0.0, 1.0, NULL, kUnisonNames, {0, 0, 0}},
    {kSn2ParamUnisonDetune, "Detune", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
};
static const tSn2Control kPan[]             = {
    {kSn2ParamPan,        "Pan",     eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,   {0, 0, 0}},
    {kSn2ParamPanSpeed,   "Speed",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,   {0, 0, 0}},
    {kSn2ParamPanDepth,   "Depth",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,   {0, 0, 0}},
    {kSn2ParamPanEffects, "Effects", eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}},
};
static const char *const kArpBanks[]        = {"MONO", "POLY", "USER"};
static const char *const kArpSyncs[]        = {"OFF", "32 T", "32", "16 T", "16", "8 T", "16 .", "8", "4 T", "8 .", "4", "2 T", "4 .", "2", "1B T", "2 .", "1B", "2B T", "1B .", "2B", "4B T", "3B", "5B T", "4B", "3B .", "7B T", "5B", "8B T", "6B", "7B", "5B .", "8B", "6B .", "7B .", "8B ."};
static const char *const kArpGates[]        = {"25%", "50%", "75%", "99%"};
static const char *const kArpOctaves[]      = {"1", "2", "3", "4"};
static const char *const kArpFills[]        = {"OFF UP", "ON UP", "OFF DOWN", "ON DOWN", "OFF PLAY", "ON PLAY"};
static const char *const kArpVelocities[]   = {"PLAYED", "FULL", "HALF", "PROG"};
static const char *const kArpQuantises[]    = {"OFF", "MODE 1", "MODE 2", "MODE 3", "MODE 4"};
static const char *const kArpLatchTypes[]   = {"CONSTANT", "PATTERN"};
static const tSn2Control kArp[]             = {
    {kSn2ParamArpOn,      "Arp",     eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kOffOn,      {0, 0, 0}},
    {kSn2ParamArpBank,    "Bank",    eSynthLibControlChoice,   2, 0.0, 1.0, NULL, kArpBanks,   {0, 0, 0}},
    {kSn2ParamArpPattern, "Pattern", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kSn2ParamArpOctaves, "Octaves", eSynthLibControlChoice,   3, 0.0, 1.0, NULL, kArpOctaves, {0, 0, 0}},
    {kSn2ParamArpFill,    "Fill In", eSynthLibControlChoice,   5, 0.0, 1.0, NULL, kArpFills,   {0, 0, 0}},
};
static const tSn2Control kArpRhythm[]       = {
    {kSn2ParamArpSync,      "Sync",     eSynthLibControlChoice, 34, 0.0, 1.0, NULL, kArpSyncs,      {0, 0, 0}},
    {kSn2ParamArpGate,      "Gate",     eSynthLibControlChoice,  3, 0.0, 1.0, NULL, kArpGates,      {0, 0, 0}},
    {kSn2ParamArpVelocity,  "Velocity", eSynthLibControlChoice,  3, 0.0, 1.0, NULL, kArpVelocities, {0, 0, 0}},
    {kSn2ParamArpKeysync,   "Keysync",  eSynthLibControlChoice,  1, 0.0, 1.0, NULL, kOffOn,         {0, 0, 0}},
    {kSn2ParamArpQuantise,  "Quantise", eSynthLibControlChoice,  4, 0.0, 1.0, NULL, kArpQuantises,  {0, 0, 0}},
    {kSn2ParamArpLatch,     "Latch",    eSynthLibControlChoice,  1, 0.0, 1.0, NULL, kOffOn,         {0, 0, 0}},
    {kSn2ParamArpLatchType, "Type",     eSynthLibControlChoice,  1, 0.0, 1.0, NULL, kArpLatchTypes, {0, 0, 0}},
};
static const tSn2Section kArpPage[]         = {
    {"ARPEGGIATOR", {0.55, 0.75, 0.40}, kArp,       COUNT(kArp),       .envelope = NULL},
    {"RHYTHM",      {0.55, 0.75, 0.40}, kArpRhythm, COUNT(kArpRhythm), .envelope = NULL},
};
#define COLOUR_EFFECTS    {0.65, 0.55, 0.85}
static const tSn2Section kGlobalPage[]      = {
    {"PLUG-IN",  RGB_SECTION_PLUGIN, kVoices,   COUNT(kVoices),   .envelope = NULL},
    {"HARDWARE", RGB_SECTION_PLUGIN, kHardware, COUNT(kHardware), .envelope = NULL},
    {"PLAY",     RGB_SECTION_PLAY,   kPlay,     COUNT(kPlay),     .envelope = NULL},
    {"UNISON",   RGB_SECTION_PLAY,   kUnison,   COUNT(kUnison),   .envelope = NULL},
    {"EFFECTS",  COLOUR_EFFECTS,     kGlobalFx, COUNT(kGlobalFx), .envelope = NULL},
    {"PAN",      RGB_SECTION_OUTPUT, kPan,      COUNT(kPan),      .envelope = NULL},
};

const tSn2Page           gSn2Pages[]        = {
    {"OSC",     kOscillatorsPage, COUNT(kOscillatorsPage)},
    {"FILTER",  kFilterPage,      COUNT(kFilterPage)     },
    {"AMP",     kAmpPage,         COUNT(kAmpPage)        },
    {"ENV",     kEnvelopesPage,   COUNT(kEnvelopesPage)  },
    {"LFO",     kLfoPage,         COUNT(kLfoPage)        },
    {"MOD",     kWheelPage,       COUNT(kWheelPage)      },
    {"LEVELS",  kLevelsPage,      COUNT(kLevelsPage)     },
    {"EFFECTS", kEffectsPage,     COUNT(kEffectsPage)    },
    {"ARP",     kArpPage,         COUNT(kArpPage)        },
    {"GLOBAL",  kGlobalPage,      COUNT(kGlobalPage)     },
};
const uint32_t           gSn2PageCount      = sizeof(gSn2Pages) / sizeof(gSn2Pages[0]);

tSn2EffectsSound sn2_effects_sound(const double * v, double tempo) {
    return (tSn2EffectsSound){
        .dry            = v[kSn2ParamEffectsDry] * 127.0,
        .chorusSend     = v[kSn2ParamChorusSend] * 127.0,
        .chorusSpeed    = v[kSn2ParamChorusSpeed] * 127.0,
        .chorusDepth    = v[kSn2ParamChorusDepth] * 127.0,
        .chorusFeedback = v[kSn2ParamChorusFeedback] * 127.0,
        .chorusType     = (int)lround(v[kSn2ParamChorusType] * 2.0),
        .delayOn        = v[kSn2ParamDelayOn] > 0.5,
        .delaySend      = v[kSn2ParamDelaySend] * 127.0,
        .delayTime      = v[kSn2ParamDelayTime] * 127.0,
        .delayFeedback  = v[kSn2ParamDelayFeedback] * 127.0,
        .delayDamp      = v[kSn2ParamDelayDamp] * 127.0,
        .delayWidth     = v[kSn2ParamDelayWidth] * 127.0,
        .delayRatio     = (int)lround(v[kSn2ParamDelayRatio] * 12.0),
        .delaySync      = (int)lround(v[kSn2ParamDelaySync] * 34.0),
        .tempo          = tempo,
        .reverbOn       = v[kSn2ParamReverbOn] > 0.5,
        .order          = (int)lround(v[kSn2ParamEffectsOrder] * 18.0),
        .reverbSend     = v[kSn2ParamReverbSend] * 127.0,
        .reverbDecay    = v[kSn2ParamReverbDecay] * 127.0,
        .reverbDamp     = v[kSn2ParamReverbDamp] * 127.0,
        .reverbType     = (int)lround(v[kSn2ParamReverbType] * 15.0),
        .distLevel      = v[kSn2ParamDistLevel] * 127.0,
        .distComp       = v[kSn2ParamDistComp] * 127.0,
        .distOutput     = v[kSn2ParamDistOutput] * 127.0,
        .eqBass         = v[kSn2ParamEqBass] * 127.0,
        .eqTreble       = v[kSn2ParamEqTreble] * 127.0,
        .pan            = v[kSn2ParamPan] * 127.0,
        .panSpeed       = v[kSn2ParamPanSpeed] * 127.0,
        .panDepth       = v[kSn2ParamPanDepth] * 127.0,
        .panEffects     = v[kSn2ParamPanEffects] > 0.5,
    };
}

// voices notes §15: pitch and cutoff go as the square of the amount, width in step with it
static double lfo_semis(double normalized) {
    double d = (normalized * 127.0) - 64.0;

    return ((d < 0.0) ? -1.0 : 1.0) * d * d * 768.0 / 43691.0;
}

// sn2Voices notes §15
static double sn2_lfo_hz(double speed, int range) {
    return (speed * speed / 1638.4) * pow(10.0, range);
}

void sn2_controls_sound(const double * v, double tempo, tSn2Sound * sound) {
    for (int l = 0; l < SN2_LFOS; l++) {
        int    at    = l * (kSn2ParamLfo2Shape - kSn2ParamLfo1Shape);
        double speed = v[kSn2ParamLfo1Speed + at] * 127.0;

        sound->lfo[l]       = (tSn2LfoSound){
            .shape   = (int)lround(v[kSn2ParamLfo1Shape + at] * 3.0),
            .hz      = sn2_lfo_hz(speed, (int)lround(v[kSn2ParamLfo1Range + at] * 2.0)),
            .soften  = sn2_fixed_lfo_soften(v[kSn2ParamLfo1Soften + l] * 127.0),
            .fade    = sn2_fixed_lfo_delay(v[kSn2ParamLfo1Delay + at] * 127.0, v[kSn2ParamLfo1Fade + l] > 0.5),
            .fadeOut = v[kSn2ParamLfo1Fade + l] > 0.5,
            .offset  = v[kSn2ParamLfo1Offset + at],
            .keyed   = v[kSn2ParamLfo1Trigger + at] > 0.5,
        };
        int    sync  = (int)lround(v[kSn2ParamLfo1Sync + l] * 34.0);

        if (sync > 0) {   // sn2Voices notes §15: locked to the host's tempo
            sound->lfo[l].hz = sn2_fixed_lfo_sync_hz(sync) * tempo / 120.0;
        }
        sound->lfoCutoff[l] = lfo_semis(v[kSn2ParamLfo1Cutoff + at]);

        for (int o = 0; o < SN2_OSCS; o++) {
            sound->osc[o].lfoPitch[l] = lfo_semis(v[kSn2ParamOsc1Lfo1Pitch + at + (2 * o)]);
            sound->osc[o].lfoWidth[l] = ((v[kSn2ParamOsc1Lfo1Width + at + (2 * o)] * 127.0) - 64.0) / 64.0;
            sound->osc[o].syncLfo[l]  = 2.0 * ((v[((l == 0) ? kSn2ParamOsc1SyncLfo1 : kSn2ParamOsc1SyncLfo2) + o] * 127.0) - 64.0); // sn2Osc notes §5
            sound->osc[o].syncEnv2    = 2.0 * ((v[kSn2ParamOsc1SyncEnv2 + o] * 127.0) - 64.0);
            sound->osc[o].envPitch[0] = 2.0 * lfo_semis(v[kSn2ParamOsc1PitchEnv2 + o]);                                             // sn2Voices notes §22: twice the LFOs', which count half
            sound->osc[o].envPitch[1] = 2.0 * lfo_semis(v[kSn2ParamOsc1PitchEnv3 + o]);
        }
    }

    sound->bend           = (2.0 * v[kSn2ParamPitchBend]) - 1.0;
    sound->wheel          = v[kSn2ParamModWheel];
    sound->unison         = (int)lround(v[kSn2ParamUnison] * 7.0);
    sound->unison        += (sound->unison > 0) ? 1 : 0;   // sn2Voices notes §24: 2 to 8
    sound->unisonDetune   = (int)lround(v[kSn2ParamUnisonDetune] * 127.0);
    sound->pedal          = v[kSn2ParamSustainPedal] >= 0.5;
    sound->piano          = v[kSn2ParamSameNote] >= 0.5;
    sound->mono           = v[kSn2ParamPolyMode] > 0.5;
    sound->fm13           = v[kSn2ParamFm13] > 0.5;       // sn2Voices notes §18
    sound->oneShot        = v[kSn2ParamOneShot] > 0.5;    // sn2Envelope notes §9
    sound->oscsAround     = v[kSn2ParamOscsBypass] > 0.5; // sn2Voices notes §20

    // sn2Voices notes §19
    static const int kWheel[SN2_LEVEL_SLOTS] = {kSn2ParamOsc1WheelLevel, kSn2ParamOsc2WheelLevel, kSn2ParamOsc3WheelLevel, kSn2ParamRing13WheelLevel, kSn2ParamRing23WheelLevel, kSn2ParamNoiseWheelLevel};

    for (int s = 0; s < SN2_LEVEL_SLOTS; s++) {
        sound->levelRoute[s][0] = ((v[kWheel[s]] * 127.0) - 64.0) / 64.0;

        for (int r = 1; r < SN2_LEVEL_ROUTES; r++) {
            sound->levelRoute[s][r] = ((v[kSn2ParamOsc1Env2Level + ((r - 1) * SN2_LEVEL_SLOTS) + s] * 127.0) - 64.0) / 64.0;
        }
    }

    sound->fm23           = v[kSn2ParamFm23] > 0.5;
    sound->fmNoise        = v[kSn2ParamFmNoise] > 0.5;
    sound->legato         = v[kSn2ParamEnvTrigger] > 0.5;
    sound->wheelCutoff    = (v[kSn2ParamWheelCutoff] * 127.0) - 64.0;
    sound->wheelResonance = (v[kSn2ParamWheelResonance] * 127.0) - 64.0;

    sound->noiseRoute[0]  = (v[kSn2ParamNoiseHardWheel] * 127.0) - 64.0;  // sn2Voices notes §23: the wheel, Env 2, Env 3, LFO 1, LFO 2

    for (int r = 0; r < 4; r++) {
        sound->noiseRoute[1 + r] = (v[kSn2ParamNoiseHardEnv2 + r] * 127.0) - 64.0;
    }

    for (int r = 0; r < 4; r++) {
        sound->resRoute[r] = (v[kSn2ParamResEnv2 + r] * 127.0) - 64.0;
    }

    for (int e = 0; e < 3; e++) {   // sn2Envelope notes §5
        int repeats = (int)lround(v[kSn2ParamAmpRepeats + e] * 127.0);

        sound->envTrack[e]   = (int)lround(v[kSn2ParamAmpKeyTime + e] * 127.0);
        sound->envRepeats[e] = (repeats >= 127) ? INT_MAX : repeats;
    }

    sound->env[0].delay   = v[kSn2ParamEnv2Delay] * 127.0;
    sound->env[1].delay   = v[kSn2ParamEnv3Delay] * 127.0;

    for (int o = 0; o < SN2_OSCS; o++) {
        sound->osc[o].bendRange      = (v[kSn2ParamOsc1BendRange + o] * 24.0) - 12.0;
        sound->osc[o].wheelPitch     = (v[kSn2ParamOsc1WheelPitch + o] * 127.0) - 64.0;
        sound->osc[o].syncEnv3       = 2.0 * ((v[kSn2ParamOsc1SyncEnv3 + o] * 127.0) - 64.0);  // sn2Osc notes §5
        sound->osc[o].syncWheel      = 2.0 * ((v[kSn2ParamOsc1SyncWheel + o] * 127.0) - 64.0);
        sound->osc[o].skew           = ((v[kSn2ParamOsc1SyncSkew + o] * 127.0) - 64.0) / 64.0; // sn2Osc notes §6
        sound->osc[o].softenRoute[0] = (v[kSn2ParamOsc1HardWheel + (5 * o)] * 127.0) - 64.0;   // sn2Voices notes §23: the wheel, Env 2, Env 3, LFO 1, LFO 2

        for (int r = 0; r < 4; r++) {
            sound->osc[o].softenRoute[1 + r] = (v[kSn2ParamOsc1SoftenEnv2 + (5 * o) + r] * 127.0) - 64.0;
        }

        for (int r = 0; r < 3; r++) {   // sn2Voices notes §23: Osc 1's wheel route is an eighth of the others'
            sound->osc[o].widthRoute[r] = ((v[kSn2ParamOsc1WidthWheel + (3 * o) + r] * 127.0) - 64.0) / (((o == 0) && (r == 0)) ? 256.0 : 32.0);
        }

        sound->osc[o].keySync        = 2.0 * v[kSn2ParamOsc1KeySync + o] * 127.0 / 128.0;            // sn2Osc notes §8
        sound->osc[o].windowFall     = (127.0 - (v[kSn2ParamOsc1SyncFormant + o] * 127.0)) / 4096.0; // sn2Osc notes §7
    }
}

// ---- values in their units - notes §4, from the engine's own laws ------------------------------------------------

static const char *const kSyncNames[] = {
    "Off",     "32nd T", "32nd",    "16th T", "16th",    "8th T",  "16th .",  "8th",     "4th T",  "8th .",   "4th",    "2nd T",  "4th .",   "2nd",    "1 Bar T", "2nd .",   "1 Bar", "2 Bar T",
    "1 Bar .", "2 Bars", "4 Bar T", "3 Bars", "5 Bar T", "4 Bars", "3 Bar .", "7 Bar T", "5 Bars", "8 Bar T", "6 Bars", "7 Bars", "5 Bar .", "8 Bars", "6 Bar .", "7 Bar .", "8 Bar ."
};

static bool db_text(double dial, char * out, size_t len) {
    if (dial < 0.5) {
        snprintf(out, len, "-inf dB");
    } else {
        snprintf(out, len, "%.1f dB", 20.0 * log10(dial / 127.0));
    }
    return true;
}

static bool ms_text(double ms, char * out, size_t len) {
    if (ms < 10.0) {
        snprintf(out, len, "%.1f ms", ms);
    } else if (ms < 1000.0) {
        snprintf(out, len, "%.0f ms", ms);
    } else {
        snprintf(out, len, (ms < 10000.0) ? "%.2f s" : "%.1f s", ms / 1000.0);
    }
    return true;
}

static bool hz_text(double hz, char * out, size_t len) {
    if (hz < 1.0) {
        snprintf(out, len, "%.3f Hz", hz);
    } else if (hz < 100.0) {
        snprintf(out, len, "%.2f Hz", hz);
    } else if (hz < 1000.0) {
        snprintf(out, len, "%.0f Hz", hz);
    } else {
        snprintf(out, len, "%.2f kHz", hz / 1000.0);
    }
    return true;
}

static double steps_ms(double steps) {
    return steps * 1000.0 * SN2_ENV_TICK / SN2_ENGINE_HZ;
}

// An envelope's dial: a straight line's whole time, a fall's time to half, 127 of Sustain Time for ever
static bool env_text(tSn2EnvLaw law, double dial, char * out, size_t len) {
    double step = sn2_fixed_env_step(law, dial, 0);

    if (step <= 0.0) {
        snprintf(out, len, "Hold");
        return true;
    }

    if ((law == eSn2EnvDecay) || (law == eSn2EnvRelease)) {
        return ms_text(steps_ms((step >= 1.0) ? 1.0 : (log(0.5) / log(1.0 - step))), out, len);
    }
    return ms_text(steps_ms(fmax(1.0, ((law == eSn2EnvTime) ? 0.5 : 1.0) / step)), out, len);
}

// Draw notes §17: the times the unit text gives, a fall drawn to a sixteenth (four halves)
double sn2_env_view_seconds(uint32_t paramId, double normalized, void * user) {
    double     dial = round(normalized * 127.0);
    tSn2EnvLaw law  = eSn2EnvDecay;
    double     step;

    (void)user;

    switch (paramId) {
        case kSn2ParamAmpAttack:
        case kSn2ParamEnv2Attack:
        case kSn2ParamEnv3Attack:
            law = eSn2EnvAttack;
            break;

        case kSn2ParamEnv2Delay:
        case kSn2ParamEnv3Delay:

            if (dial <= 0.0) {
                return 0.0;
            }
            law = eSn2EnvDelay;
            break;

        case kSn2ParamAmpRelease:
            law = eSn2EnvRelease;
            break;

        default:
            break;
    }
    step = sn2_fixed_env_step(law, dial, 0);

    if (step <= 0.0) {
        return ENV_MAX_SECONDS;
    }

    if ((law == eSn2EnvDecay) || (law == eSn2EnvRelease)) {
        return 4.0 * steps_ms((step >= 1.0) ? 1.0 : (log(0.5) / log(1.0 - step))) / 1000.0;
    }
    return steps_ms(fmax(1.0, 1.0 / step)) / 1000.0;
}

double sn2_env_view_level(uint32_t paramId, double normalized, void * user) {
    double level = round(normalized * 127.0) / 128.0;

    (void)user;
    return (paramId == kSn2ParamAmpSustain) ? (level * level) : level;   // as sn2_env_shape has it
}

bool sn2_param_units(uint32_t id, const double * values, char * out, size_t len) {
    double v    = values[id];
    double dial = round(v * 127.0);

    switch (id) {
        case kSn2ParamVolume:
        case kSn2ParamMaster:
        case kSn2ParamOscLevel:
        case kSn2ParamOsc2Level:
        case kSn2ParamOsc3Level:
        case kSn2ParamEffectsDry:
        case kSn2ParamChorusSend:
        case kSn2ParamDelaySend:
        case kSn2ParamReverbSend:
            return db_text(dial, out, len);

        case kSn2ParamNoiseLevel:
            return (values[kSn2ParamFmNoise] <= 0.5) && db_text(dial, out, len);   // an FM depth is no level

        case kSn2ParamRing13:
            return (values[kSn2ParamFm13] <= 0.5) && db_text(dial, out, len);

        case kSn2ParamRing23:
            return (values[kSn2ParamFm23] <= 0.5) && db_text(dial, out, len);

        case kSn2ParamAmpAttack:
        case kSn2ParamEnv2Attack:
        case kSn2ParamEnv3Attack:
            return env_text(eSn2EnvAttack, dial, out, len);

        case kSn2ParamAmpDecay:
        case kSn2ParamEnv2Decay:
        case kSn2ParamEnv3Decay:
        case kSn2ParamEnv2Release:
        case kSn2ParamEnv3Release:
            return env_text(eSn2EnvDecay, dial, out, len);

        case kSn2ParamAmpRelease:
            return env_text(eSn2EnvRelease, dial, out, len);

        case kSn2ParamAmpSustainTime:
        case kSn2ParamEnv2SustainTime:
        case kSn2ParamEnv3SustainTime:
            return env_text(eSn2EnvTime, dial, out, len);

        case kSn2ParamEnv2Delay:
        case kSn2ParamEnv3Delay:
            return (dial > 0.0) ? env_text(eSn2EnvDelay, dial, out, len) : ms_text(0.0, out, len);

        case kSn2ParamLfo1Speed:
        case kSn2ParamLfo2Speed:
        {
            int l    = (id == kSn2ParamLfo1Speed) ? 0 : 1;
            int sync = (int)lround(values[kSn2ParamLfo1Sync + l] * 34.0);

            if (sync > 0) {
                snprintf(out, len, "%s", kSyncNames[sync]);
                return true;
            }
            return hz_text(sn2_lfo_hz(dial, (int)lround(values[(l == 0) ? kSn2ParamLfo1Range : kSn2ParamLfo2Range] * 2.0)), out, len);
        }

        case kSn2ParamLfo1Sync:
        case kSn2ParamLfo2Sync:
            snprintf(out, len, "%s", kSyncNames[lround(v * 34.0)]);
            return true;

        case kSn2ParamLfo1Delay:
        case kSn2ParamLfo2Delay:
        {
            bool   fadeOut = values[(id == kSn2ParamLfo1Delay) ? kSn2ParamLfo1Fade : kSn2ParamLfo2Fade] > 0.5;
            double step    = sn2_fixed_lfo_delay(dial, fadeOut);

            return ms_text(steps_ms(fadeOut ? (log(0.5) / log(fmax(1e-9, 1.0 + step))) : (1.0 / step)), out, len);
        }

        case kSn2ParamGlideTime:

            if (dial < 0.5) {
                snprintf(out, len, "Off");
                return true;
            }
            return ms_text(1000.0 * sn2_glide_seconds(dial, values[kSn2ParamGlideCurve] > 0.5, 12.0), out, len);

        case kSn2ParamDelayTime:

            if (values[kSn2ParamDelaySync] * 34.0 >= 0.5) {
                snprintf(out, len, "%s", kSyncNames[lround(values[kSn2ParamDelaySync] * 34.0)]);
                return true;
            }
            return ms_text(sn2_effects_delay_ms(dial), out, len);

        case kSn2ParamCutoff:
            return hz_text(sn2_filter_hz(dial), out, len);

        case kSn2ParamOscSync:
        case kSn2ParamOsc2Sync:
        case kSn2ParamOsc3Sync:
            snprintf(out, len, "%.1f st", fmin(dial, 120.0) / 2.0);
            return true;

        case kSn2ParamOsc1SyncSkew:
        case kSn2ParamOsc2SyncSkew:
        case kSn2ParamOsc3SyncSkew:
            snprintf(out, len, (dial == 64.0) ? "0.0 st" : "%+.1f st", (dial - 64.0) * 12.0 / 64.0);
            return true;

        case kSn2ParamOsc1Fine:
        case kSn2ParamOsc2Fine:
        case kSn2ParamOsc3Fine:
            snprintf(out, len, (dial == 64.0) ? "0 ct" : "%+.0f ct", dial - 64.0);
            return true;

        case kSn2ParamPulseWidth:
        case kSn2ParamOsc2Width:
        case kSn2ParamOsc3Width:
            snprintf(out, len, "%.0f %%", dial * 100.0 / 128.0);
            return true;

        case kSn2ParamUnisonDetune:
        {
            int n = (int)lround(values[kSn2ParamUnison] * 7.0) + 1;

            if (n < 2) {
                return false;   // off: the number
            }
            snprintf(out, len, "%d ct", sn2_unison_cents(n, n - 1, (int)dial) - sn2_unison_cents(n, 0, (int)dial));   // from the flattest voice to the sharpest
            return true;
        }

        default:
            return false;
    }
}
