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

#include <math.h>

#include "prophParams.h"
#include "synthlibDefs.h"
#include "prophVoices.h"

#ifndef ALIKE_HEADROOM_DEFAULT     // the MPC build: 0 dB (AllAlike do-mpc)
#define ALIKE_HEADROOM_DEFAULT    (2.0 / 7.0)
#endif

#ifndef ALIKE_ANTIALIAS_DEFAULT   // the MPC build: Off (AllAlike tools/do-mpc)
#define ALIKE_ANTIALIAS_DEFAULT    (1.0)
#endif

#define LIST                       SYNTHLIB_PARAM_LIST

// notes §1: the panel's 0..127 is each dial's plain range, as on the instrument
const tSynthLibParam       gProphParams[kProphParamCount] = {
    {kProphParamVoiceLimit,       "Voices",                  "Voices",   eSynthLibUnitGeneric,   1.0, PROPH_MAX_VOICES, 15.0 / (PROPH_MAX_VOICES - 1), PROPH_MAX_VOICES - 1, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamVolume,           "Prog Level",              "Level",    eSynthLibUnitGeneric,   0.0,            127.0,                 100.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOscShape,         "Osc Shape",               "Shape",    eSynthLibUnitIndexed,   0.0,              2.0,                           0.0,                    2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamPulseWidth,       "Osc Pulse Width",         "PW",       eSynthLibUnitGeneric,   0.0,            127.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamCutoff,           "Filter 1 Cutoff",         "Cutoff",   eSynthLibUnitGeneric,   0.0,             99.0,                           1.0,                   99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamResonance,        "Filter 1 Resonance",      "Reso",     eSynthLibUnitGeneric,   0.0,             99.0,                           0.0,                   99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamFilterType,       "Filter 1 Type",           "Type",     eSynthLibUnitIndexed,   0.0,              4.0,                          0.25,                    4, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamFilterSlope,      "Filter Slope",            "Slope",    eSynthLibUnitIndexed,   0.0,              2.0,                           0.0,                    2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamAmpAttack,        "Amp EG Attack Time",      "Attack",   eSynthLibUnitGeneric,   0.0,             99.0,                           0.0,                   99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamAmpDecay,         "Amp EG Decay Time",       "Decay",    eSynthLibUnitGeneric,   0.0,             99.0,                   50.0 / 99.0,                   99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamAmpSustain,       "Amp EG Sustain Level",    "Sustain",  eSynthLibUnitGeneric,   0.0,             99.0,                           1.0,                   99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamAmpSustainTime,   "Amp Sustain Time",        "Time",     eSynthLibUnitGeneric,   0.0,            127.0,                           1.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamAmpRelease,       "Amp EG Release Time",     "Release",  eSynthLibUnitGeneric,   0.0,             99.0,                   20.0 / 99.0,                   99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamProgram,          "Program",                 "Program",  eSynthLibUnitGeneric,   0.0,            127.0,                      0.000000,                  127, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_PROGRAM | SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE},
    {kProphParamBank,             "Bank Select",             "Bank",     eSynthLibUnitGeneric,   0.0,            127.0,                      0.000000,                  127,                       32, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kProphParamOscSoften,        "Osc Soften",              "Soften",   eSynthLibUnitGeneric,   0.0,            127.0,                           1.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOscLevel,         "Osc Level",               "Level",    eSynthLibUnitGeneric,   0.0,            127.0,                           1.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc2Shape,        "Osc 2 Shape",             "Shape",    eSynthLibUnitIndexed,   0.0,              2.0,                           0.0,                    2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamOsc2Width,        "Osc 2 Pulse Width",       "PW",       eSynthLibUnitGeneric,   0.0,            127.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc2Soften,       "Osc 2 Soften",            "Soften",   eSynthLibUnitGeneric,   0.0,            127.0,                           1.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc2Level,        "Osc 2 Level",             "Level",    eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc3Shape,        "Osc 3 Shape",             "Shape",    eSynthLibUnitIndexed,   0.0,              2.0,                           0.0,                    2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamOsc3Width,        "Osc 3 Pulse Width",       "PW",       eSynthLibUnitGeneric,   0.0,            127.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc3Soften,       "Osc 3 Soften",            "Soften",   eSynthLibUnitGeneric,   0.0,            127.0,                           1.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc3Level,        "Osc 3 Level",             "Level",    eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc1Octave,       "Osc 1 Octave",            "Octave",   eSynthLibUnitGeneric,  -2.0,              2.0,                           0.5,                    4, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc1Semitone,     "Osc 1 Semitone",          "Semi",     eSynthLibUnitGeneric, -12.0,             12.0,                           0.5,                   24, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc1Fine,         "Osc 1 Fine Tune",         "Fine",     eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc2Octave,       "Osc 2 Octave",            "Octave",   eSynthLibUnitGeneric,  -2.0,              2.0,                           0.5,                    4, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc2Semitone,     "Osc 2 Semitone",          "Semi",     eSynthLibUnitGeneric, -12.0,             12.0,                           0.5,                   24, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc2Fine,         "Osc 2 Fine Tune",         "Fine",     eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc3Octave,       "Osc 3 Octave",            "Octave",   eSynthLibUnitGeneric,  -2.0,              2.0,                           0.5,                    4, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc3Semitone,     "Osc 3 Semitone",          "Semi",     eSynthLibUnitGeneric, -12.0,             12.0,                           0.5,                   24, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc3Fine,         "Osc 3 Fine Tune",         "Fine",     eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamFilterTrack,      "Filter Tracking",         "Track",    eSynthLibUnitGeneric,   0.0,            127.0,                           1.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamFilterDrive,      "Filter Overdrive",        "Drive",    eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamAmpVelocity,      "Amp Velocity",            "Velocity", eSynthLibUnitGeneric,   0.0,            127.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamEnv2Attack,       "Env 2 Attack",            "Attack",   eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamEnv2Decay,        "Env 2 Decay",             "Decay",    eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamEnv2Sustain,      "Env 2 Sustain",           "Sustain",  eSynthLibUnitGeneric,   0.0,            127.0,                           1.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamEnv2Release,      "Env 2 Release",           "Release",  eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamEnv2Velocity,     "Env 2 Velocity",          "Vel",      eSynthLibUnitGeneric,   0.0,            127.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamEnv2Cutoff,       "Env 2 to Cutoff",         "Cutoff",   eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamEnv3Attack,       "Env 3 Attack",            "Attack",   eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamEnv3Decay,        "Env 3 Decay",             "Decay",    eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamEnv3Sustain,      "Env 3 Sustain",           "Sustain",  eSynthLibUnitGeneric,   0.0,            127.0,                           1.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamEnv3Release,      "Env 3 Release",           "Release",  eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamEnv3Velocity,     "Env 3 Velocity",          "Vel",      eSynthLibUnitGeneric,   0.0,            127.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamEnv3Cutoff,       "Env 3 to Cutoff",         "Cutoff",   eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamNoiseLevel,       "Noise Level",             "Noise",    eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamNoiseSoften,      "Noise Soften",            "Soften",   eSynthLibUnitGeneric,   0.0,            127.0,                           1.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamRing13,           "Ring 1x3",                "1x3",      eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamRing23,           "Ring 2x3",                "2x3",      eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamFilterQ,          "Filter Q Normalise",      "Q Norm",   eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamEffectsDry,       "Effects Dry",             "Dry",      eSynthLibUnitGeneric,   0.0,            127.0,                           1.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamChorusSend,       "Chorus Send",             "Send",     eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamChorusSpeed,      "Chorus Speed",            "Speed",    eSynthLibUnitGeneric,   0.0,            127.0,                  27.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamChorusDepth,      "Chorus Depth",            "Depth",    eSynthLibUnitGeneric,   0.0,            127.0,                  33.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamChorusFeedback,   "Chorus Feedback",         "Fback",    eSynthLibUnitGeneric,   0.0,            127.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamChorusType,       "Chorus Type",             "Type",     eSynthLibUnitIndexed,   0.0,              2.0,                           0.5,                    2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamDelayOn,          "Global Delay",            "Delay",    eSynthLibUnitIndexed,   0.0,              1.0,                           1.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamReverbOn,         "Global Reverb",           "Reverb",   eSynthLibUnitIndexed,   0.0,              1.0,                           1.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamDelaySend,        "Delay Send",              "Send",     eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamDelayTime,        "Delay Time",              "Time",     eSynthLibUnitGeneric,   0.0,            127.0,                  75.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamDelayFeedback,    "Delay Feedback",          "Fback",    eSynthLibUnitGeneric,   0.0,            127.0,                  50.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamDelayDamp,        "Delay HF Damp",           "Damp",     eSynthLibUnitGeneric,   0.0,            127.0,                  20.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamDelayWidth,       "Delay Width",             "Width",    eSynthLibUnitGeneric,   0.0,            127.0,                           1.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamDelayRatio,       "Delay Ratio",             "Ratio",    eSynthLibUnitIndexed,   0.0,             12.0,                           0.0,                   12, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamDelaySync,        "Delay Sync",              "Sync",     eSynthLibUnitIndexed,   0.0,             34.0,                           0.0,                   34, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamGlideTime,        "Glide Time",              "Time",     eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamGlideStyle,       "Glide Style",             "Style",    eSynthLibUnitIndexed,   0.0,              1.0,                           0.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamGlideCurve,       "Glide Curve",             "Curve",    eSynthLibUnitIndexed,   0.0,              1.0,                           1.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamGlideType,        "Glide Type",              "Type",     eSynthLibUnitIndexed,   0.0,              9.0,                     1.0 / 9.0,                    9, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamReverbSend,       "Reverb Send",             "Send",     eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamReverbDecay,      "Reverb Decay",            "Decay",    eSynthLibUnitGeneric,   0.0,            127.0,                  80.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamReverbDamp,       "Reverb HF Damp",          "Damp",     eSynthLibUnitGeneric,   0.0,            127.0,                  18.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamReverbType,       "Reverb Type",             "Type",     eSynthLibUnitIndexed,   0.0,             15.0,                    9.0 / 15.0,                   15, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamEffectsOrder,     "Effects Order",           "Order",    eSynthLibUnitIndexed,   0.0,             18.0,                           0.0,                   18, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamOscTrigger,       "Osc Trigger",             "Trigger",  eSynthLibUnitIndexed,   0.0,              1.0,                           0.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamDistLevel,        "Distortion Level",        "Level",    eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamDistComp,         "Distortion Compensation", "Comp",     eSynthLibUnitGeneric,   0.0,            127.0,                 112.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamDistOutput,       "Distortion Output",       "Output",   eSynthLibUnitGeneric,   0.0,            127.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamEqBass,           "EQ Bass",                 "Bass",     eSynthLibUnitGeneric,   0.0,            127.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamEqTreble,         "EQ Treble",               "Treble",   eSynthLibUnitGeneric,   0.0,            127.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamPitchBend,        "Pitch Bend",              "Bend",     eSynthLibUnitGeneric,   0.0,              1.0,                           0.5,                    0, SYNTHLIB_MIDI_PITCH_BEND, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kProphParamModWheel,         "Mod Wheel",               "Wheel",    eSynthLibUnitGeneric,   0.0,              1.0,                           0.0,                    0, SYNTHLIB_MIDI_MOD_WHEEL,  SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_PICKUP                          },
    {kProphParamOsc1BendRange,    "Osc 1 Bend Range",        "Bend",     eSynthLibUnitGeneric, -12.0,             12.0,                   14.0 / 24.0,                   24, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc2BendRange,    "Osc 2 Bend Range",        "Bend",     eSynthLibUnitGeneric, -12.0,             12.0,                   14.0 / 24.0,                   24, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc3BendRange,    "Osc 3 Bend Range",        "Bend",     eSynthLibUnitGeneric, -12.0,             12.0,                   14.0 / 24.0,                   24, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc1WheelPitch,   "Osc 1 Wheel Pitch",       "Wheel",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc2WheelPitch,   "Osc 2 Wheel Pitch",       "Wheel",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc3WheelPitch,   "Osc 3 Wheel Pitch",       "Wheel",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc1WheelLevel,   "Osc 1 Wheel Level",       "Wheel",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc2WheelLevel,   "Osc 2 Wheel Level",       "Wheel",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc3WheelLevel,   "Osc 3 Wheel Level",       "Wheel",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamWheelCutoff,      "Wheel Cutoff",            "Wheel",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamWheelResonance,   "Wheel Resonance",         "Wheel",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamPolyMode,         "Poly Mode",               "Mode",     eSynthLibUnitIndexed,   0.0,              1.0,                           0.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamEnvTrigger,       "Env Trigger",             "Trigger",  eSynthLibUnitIndexed,   0.0,              1.0,                           0.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamMaster,           "Master Volume",           "Master",   eSynthLibUnitGeneric,   0.0,            127.0,                           1.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamEffectsBypass,    "Effects Bypass",          "Effects",  eSynthLibUnitIndexed,   0.0,              1.0,                           0.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamSustainPedal,     "Sustain Pedal",           "Pedal",    eSynthLibUnitGeneric,   0.0,              1.0,                           0.0,                    0, SYNTHLIB_MIDI_SUSTAIN,    SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kProphParamLfo1Shape,        "LFO 1 Shape",             "Shape",    eSynthLibUnitIndexed,   0.0,              3.0,                     2.0 / 3.0,                    3, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamLfo1Speed,        "LFO 1 Speed",             "Speed",    eSynthLibUnitGeneric,   0.0,            127.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamLfo1Range,        "LFO 1 Range",             "Range",    eSynthLibUnitIndexed,   0.0,              2.0,                           0.0,                    2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamLfo1Delay,        "LFO 1 Delay",             "Delay",    eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamLfo1Offset,       "LFO 1 Offset",            "Offset",   eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamLfo1Trigger,      "LFO 1 Trigger",           "Trigger",  eSynthLibUnitIndexed,   0.0,              1.0,                           1.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamLfo1Cutoff,       "LFO 1 to Cutoff",         "Cutoff",   eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc1Lfo1Pitch,    "Osc 1 LFO 1 Pitch",       "Pitch",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc1Lfo1Width,    "Osc 1 LFO 1 Width",       "Width",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc2Lfo1Pitch,    "Osc 2 LFO 1 Pitch",       "Pitch",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc2Lfo1Width,    "Osc 2 LFO 1 Width",       "Width",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc3Lfo1Pitch,    "Osc 3 LFO 1 Pitch",       "Pitch",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc3Lfo1Width,    "Osc 3 LFO 1 Width",       "Width",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamLfo2Shape,        "LFO 2 Shape",             "Shape",    eSynthLibUnitIndexed,   0.0,              3.0,                     2.0 / 3.0,                    3, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamLfo2Speed,        "LFO 2 Speed",             "Speed",    eSynthLibUnitGeneric,   0.0,            127.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamLfo2Range,        "LFO 2 Range",             "Range",    eSynthLibUnitIndexed,   0.0,              2.0,                           0.0,                    2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamLfo2Delay,        "LFO 2 Delay",             "Delay",    eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamLfo2Offset,       "LFO 2 Offset",            "Offset",   eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamLfo2Trigger,      "LFO 2 Trigger",           "Trigger",  eSynthLibUnitIndexed,   0.0,              1.0,                           1.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamLfo2Cutoff,       "LFO 2 to Cutoff",         "Cutoff",   eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc1Lfo2Pitch,    "Osc 1 LFO 2 Pitch",       "Pitch",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc1Lfo2Width,    "Osc 1 LFO 2 Width",       "Width",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc2Lfo2Pitch,    "Osc 2 LFO 2 Pitch",       "Pitch",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc2Lfo2Width,    "Osc 2 LFO 2 Width",       "Width",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc3Lfo2Pitch,    "Osc 3 LFO 2 Pitch",       "Pitch",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc3Lfo2Width,    "Osc 3 LFO 2 Width",       "Width",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamLfo1Fade,         "LFO 1 Fade",              "Fade",     eSynthLibUnitIndexed,   0.0,              1.0,                           0.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamLfo2Fade,         "LFO 2 Fade",              "Fade",     eSynthLibUnitIndexed,   0.0,              1.0,                           0.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamHwLink,           "Link Hardware",           "Link",     eSynthLibUnitIndexed,   0.0,              1.0,                           0.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamHwChannel,        "Hardware MIDI Channel",   "Channel",  eSynthLibUnitGeneric,   1.0,             16.0,                    6.0 / 15.0,                   15, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamHwDevice,         "Hardware Device ID",      "Device",   eSynthLibUnitGeneric,   0.0,            127.0,                   6.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamPan,              "Pan",                     "Pan",      eSynthLibUnitGeneric,   0.0,            127.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamPanSpeed,         "Pan Speed",               "Speed",    eSynthLibUnitGeneric,   0.0,            127.0,                  34.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamPanDepth,         "Pan Depth",               "Depth",    eSynthLibUnitGeneric,   0.0,            127.0,                           0.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamPanEffects,       "Pan Effects",             "Effects",  eSynthLibUnitIndexed,   0.0,              1.0,                           1.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamAntiAlias,        "Anti-alias",              "AA",       eSynthLibUnitIndexed,   0.0,              1.0, ALIKE_ANTIALIAS_DEFAULT,                          1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamSameNote,         "Same Note",               "Same",     eSynthLibUnitIndexed,   0.0,              1.0,                           1.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamFm13,             "FM 1x3",                  "FM 1x3",   eSynthLibUnitIndexed,   0.0,              1.0,                           0.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamFm23,             "FM 2x3",                  "FM 2x3",   eSynthLibUnitIndexed,   0.0,              1.0,                           0.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamFmNoise,          "FM Noise",                "FM Noise", eSynthLibUnitIndexed,   0.0,              1.0,                           0.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamAmpSustainRate,   "Amp Sustain Rate",        "Rate",     eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamEnv2SustainTime,  "Env 2 Sustain Time",      "Time",     eSynthLibUnitGeneric,   0.0,            127.0,                           1.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamEnv2SustainRate,  "Env 2 Sustain Rate",      "Rate",     eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamEnv3SustainTime,  "Env 3 Sustain Time",      "Time",     eSynthLibUnitGeneric,   0.0,            127.0,                           1.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamEnv3SustainRate,  "Env 3 Sustain Rate",      "Rate",     eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOneShot,          "One Shot",                "One Shot", eSynthLibUnitIndexed,   0.0,              1.0,                           0.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamOscsBypass,       "Filter Oscs Bypass",      "Bypass",   eSynthLibUnitIndexed,   0.0,              1.0,                           0.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamRing13WheelLevel, "1x3 Wheel Level",         "Wheel",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamRing23WheelLevel, "2x3 Wheel Level",         "Wheel",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamNoiseWheelLevel,  "Noise Wheel Level",       "Wheel",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc1Env2Level,    "Osc 1 Env 2 Level",       "Env 2",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc2Env2Level,    "Osc 2 Env 2 Level",       "Env 2",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc3Env2Level,    "Osc 3 Env 2 Level",       "Env 2",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamRing13Env2Level,  "1x3 Env 2 Level",         "Env 2",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamRing23Env2Level,  "2x3 Env 2 Level",         "Env 2",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamNoiseEnv2Level,   "Noise Env 2 Level",       "Env 2",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc1Env3Level,    "Osc 1 Env 3 Level",       "Env 3",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc2Env3Level,    "Osc 2 Env 3 Level",       "Env 3",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc3Env3Level,    "Osc 3 Env 3 Level",       "Env 3",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamRing13Env3Level,  "1x3 Env 3 Level",         "Env 3",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamRing23Env3Level,  "2x3 Env 3 Level",         "Env 3",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamNoiseEnv3Level,   "Noise Env 3 Level",       "Env 3",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc1Lfo1Level,    "Osc 1 LFO 1 Level",       "LFO 1",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc2Lfo1Level,    "Osc 2 LFO 1 Level",       "LFO 1",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc3Lfo1Level,    "Osc 3 LFO 1 Level",       "LFO 1",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamRing13Lfo1Level,  "1x3 LFO 1 Level",         "LFO 1",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamRing23Lfo1Level,  "2x3 LFO 1 Level",         "LFO 1",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamNoiseLfo1Level,   "Noise LFO 1 Level",       "LFO 1",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc1Lfo2Level,    "Osc 1 LFO 2 Level",       "LFO 2",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc2Lfo2Level,    "Osc 2 LFO 2 Level",       "LFO 2",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc3Lfo2Level,    "Osc 3 LFO 2 Level",       "LFO 2",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamRing13Lfo2Level,  "1x3 LFO 2 Level",         "LFO 2",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamRing23Lfo2Level,  "2x3 LFO 2 Level",         "LFO 2",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamNoiseLfo2Level,   "Noise LFO 2 Level",       "LFO 2",    eSynthLibUnitGeneric, -64.0,             63.0,                  64.0 / 127.0,                  127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamArithmetic,       "Arithmetic",              "Maths",    eSynthLibUnitIndexed,   0.0,              1.0,                           0.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamAmpStart,         "Amp EG Start Level",      "Start",    eSynthLibUnitGeneric,   0.0,             99.0,                           0.0,                   99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamAmpAttackLevel,   "Amp EG Attack Level",     "A.Level",  eSynthLibUnitGeneric,   0.0,             99.0,                           1.0,                   99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamAmpBreak,         "Amp EG Break Point",      "Break",    eSynthLibUnitGeneric,   0.0,             99.0,                           1.0,                   99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamAmpSlope,         "Amp EG Slope Time",       "Slope",    eSynthLibUnitGeneric,   0.0,             99.0,                   50.0 / 99.0,                   99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamHeadroom,         "Headroom",                "Head",     eSynthLibUnitIndexed,   0.0,              7.0, ALIKE_HEADROOM_DEFAULT,                           7, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamTails,            "Tails",                   "Tails",    eSynthLibUnitIndexed,   0.0,              1.0,                           1.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamStdWave,          "OSC1 Wave",               "Wave",     eSynthLibUnitIndexed,   0.0,              1.0,                           0.0,                    1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kProphParamStdEdge,          "OSC1 Wave Edge",          "Edge",     eSynthLibUnitGeneric,   0.0,             99.0,                           1.0,                   99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamStdWaveLevel,     "OSC1 Wave Level",         "Wave Lvl", eSynthLibUnitGeneric,   0.0,             99.0,                           1.0,                   99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamStdRampLevel,     "OSC1 Ramp Level",         "Ramp Lvl", eSynthLibUnitGeneric,   0.0,             99.0,                           0.0,                   99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamStdWaveForm,      "OSC1 Wave Form",          "Form",     eSynthLibUnitGeneric, -99.0,             99.0,                           0.5,                  198, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamOsc1Mix,          "OSC1 Mixer Level",        "Mix",      eSynthLibUnitGeneric,   0.0,             99.0,                           1.0,                   99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kProphParamFilterTrim,       "Filter 1 Input Trim",     "Trim",     eSynthLibUnitGeneric,   0.0,             99.0,                           1.0,                   99, SYNTHLIB_MIDI_NONE,                                                                             0},
};

#define COUNT(table)    (sizeof(table) / sizeof((table)[0]))   // ../Docs/panel-layout.md: never a count by hand

static const char *const   kShapes[]      = {"SAW", "SQUARE", "DOUBLE"};
static const char *const   kFilters[]     = {"THRU", "LPF", "HPF", "BPF", "BRF"};                            // filter notes §3
static const char *const   kSlopes[]      = {"12", "18", "24"};

static const tProphControl kOsc1[]        = {
    {kProphParamOscShape,     "Shape",  eSynthLibControlChoice,   2,   0.0, 1.0, NULL, kShapes, {0, 0, 0}},
    {kProphParamOsc1Octave,   "Octave", eSynthLibControlDial,     4,  -2.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kProphParamOsc1Semitone, "Semi",   eSynthLibControlDial,    24, -12.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kProphParamOsc1Fine,     "Fine",   eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kProphParamPulseWidth,   "Width",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kProphParamOscSoften,    "Soften", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kProphParamOscLevel,     "Level",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,    {0, 0, 0}},
};
static const tProphControl kOsc2[]        = {
    {kProphParamOsc2Shape,    "Shape",  eSynthLibControlChoice,   2,   0.0, 1.0, NULL, kShapes, {0, 0, 0}},
    {kProphParamOsc2Octave,   "Octave", eSynthLibControlDial,     4,  -2.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kProphParamOsc2Semitone, "Semi",   eSynthLibControlDial,    24, -12.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kProphParamOsc2Fine,     "Fine",   eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kProphParamOsc2Width,    "Width",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kProphParamOsc2Soften,   "Soften", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kProphParamOsc2Level,    "Level",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,    {0, 0, 0}},
};
static const char *const   kFmOnOff[]     = {"OFF", "ON"};
static const tProphControl kOsc3[]        = {
    {kProphParamOsc3Shape,    "Shape",  eSynthLibControlChoice,   2,   0.0, 1.0, NULL, kShapes,  {0, 0, 0}},
    {kProphParamOsc3Octave,   "Octave", eSynthLibControlDial,     4,  -2.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kProphParamOsc3Semitone, "Semi",   eSynthLibControlDial,    24, -12.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kProphParamOsc3Fine,     "Fine",   eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kProphParamOsc3Width,    "Width",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kProphParamOsc3Soften,   "Soften", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kProphParamOsc3Level,    "Level",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kProphParamFm13,         "FM 1x3", eSynthLibControlChoice,   1,   0.0, 1.0, NULL, kFmOnOff, {0, 0, 0}},   // prophVoices notes §18: Osc 3 is what they modulate
    {kProphParamFm23,         "FM 2x3", eSynthLibControlChoice,   1,   0.0, 1.0, NULL, kFmOnOff, {0, 0, 0}},
    {kProphParamFmNoise,      "FM Nse", eSynthLibControlChoice,   1,   0.0, 1.0, NULL, kFmOnOff, {0, 0, 0}},
};
static const tProphControl kFilter[]      = {
    {kProphParamFilterTrim,  "Trim",    eSynthLibControlDial,    99, 0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kProphParamCutoff,      "Cutoff",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kProphParamResonance,   "Reso",    eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kProphParamFilterType,  "Type",    eSynthLibControlChoice,   4, 0.0, 1.0, NULL, kFilters, {0, 0, 0}},
    {kProphParamFilterSlope, "Slope",   eSynthLibControlChoice,   2, 0.0, 1.0, NULL, kSlopes,  {0, 0, 0}},
    {kProphParamFilterTrack, "Track",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kProphParamFilterDrive, "Drive",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kProphParamFilterQ,     "Q Norm",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kProphParamOscsBypass,  "Osc Byp", eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kFmOnOff, {0, 0, 0}},
};
static const tProphControl kAmpEnv[]      = {
    {kProphParamAmpAttack,      "Attack",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kProphParamAmpDecay,       "Decay",   eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kProphParamAmpSustain,     "Sustain", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kProphParamAmpSustainTime, "Time",    eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kProphParamAmpSustainRate, "Rate",    eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kProphParamAmpRelease,     "Release", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kProphParamAmpVelocity,    "Vel",     eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kProphParamOneShot,        "1 Shot",  eSynthLibControlChoice,   1,   0.0, 1.0, NULL, kFmOnOff, {0, 0, 0}},
};
static const tProphControl kAmp[]         = {
    {kProphParamVolume, "Prog Level", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamMaster, "Master",     eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const char *const   kPolyModes[]   = {"Poly", "Mono"};
static const char *const   kEnvTriggers[] = {"Retrigger", "Legato"};
static const char *const   kArithmetic[]  = {"FLOAT", "FIXED"};
static const char *const   kAntiAlias[]   = {"OFF", "ON"};
static const char *const   kHeadroom[]    = {"0 DB", "-3 DB", "-6 DB", "-9 DB", "-12 DB", "-18 DB", "-24 DB", "-30 DB"};   // SynthLib synthlibHeadroom.h notes §1
static const char *const   kSameNote[]    = {"STACK", "PIANO"};
static const tProphControl kVoices[]      = {
    {kProphParamVoiceLimit, "Voices",     eSynthLibControlDial,   PROPH_MAX_VOICES - 1, 1.0, 1.0, NULL, NULL,        {0, 0, 0}},    // ../Docs/panel-layout.md
    {kProphParamSameNote,   "Same Note",  eSynthLibControlChoice,                    1, 0.0, 1.0, NULL, kSameNote,   {0, 0, 0}},
    {kProphParamAntiAlias,  "Anti-alias", eSynthLibControlChoice,                    1, 0.0, 1.0, NULL, kAntiAlias,  {0, 0, 0}},
    {kProphParamArithmetic, "Maths",      eSynthLibControlChoice,                    1, 0.0, 1.0, NULL, kArithmetic, {0, 0, 0}},
    {kProphParamHeadroom,   "Headroom",   eSynthLibControlDial,                      7, 0.0, 1.0, NULL, kHeadroom,   {0, 0, 0}},
    {kProphParamTails,      "Tails",      eSynthLibControlChoice,                    1, 0.0, 1.0, NULL, kAntiAlias,  {0, 0, 0}},
};
static const tProphControl kPlay[]        = {
    {kProphParamPolyMode,   "Mode",    eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kPolyModes,   {0, 0, 0}},
    {kProphParamEnvTrigger, "Trigger", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kEnvTriggers, {0, 0, 0}},
};
static const tProphControl kMixer[]       = {
    {kProphParamNoiseLevel,  "Noise",  eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamNoiseSoften, "Soften", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamRing13,      "1x3",    eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamRing23,      "2x3",    eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const char *const   kChorusTypes[] = {"QUAD", "CHORUS", "PHASER"};
static const char *const   kOffOn[]       = {"OFF", "ON"};
static const tProphControl kChorus[]      = {
    {kProphParamChorusType,     "Type",  eSynthLibControlChoice,   2,   0.0, 1.0, NULL, kChorusTypes, {0, 0, 0}},
    {kProphParamChorusSend,     "Send",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kProphParamChorusSpeed,    "Speed", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kProphParamChorusDepth,    "Depth", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kProphParamChorusFeedback, "Fback", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,         {0, 0, 0}},
};
static const char *const   kDelayRatios[] = {"1:1", "1:.75", ".75:1", "1:.66", ".66:1", "1:.5", ".5:1", "1:.33", ".33:1", "1:.25", ".25:1", "1:OFF", "OFF:1"};
static const char *const   kDelaySyncs[]  = {"OFF", "32 T", "32", "16 T", "16", "8 T", "16 .", "8", "4 T", "8 .", "4", "2 T", "4 .", "2", "1B T", "2 .", "1B", "2B T", "1B .", "2B", "4B T", "3B", "5B T", "4B", "3B .", "7B T", "5B", "8B T", "6B", "7B", "5B .", "8B", "6B .", "7B .", "8B ."};
static const tProphControl kDelay[]       = {
    {kProphParamDelaySync,     "Sync",  eSynthLibControlChoice,  34, 0.0, 1.0, NULL, kDelaySyncs,  {0, 0, 0}},
    {kProphParamDelayRatio,    "Ratio", eSynthLibControlChoice,  12, 0.0, 1.0, NULL, kDelayRatios, {0, 0, 0}},
    {kProphParamDelaySend,     "Send",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kProphParamDelayTime,     "Time",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kProphParamDelayFeedback, "Fback", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kProphParamDelayDamp,     "Damp",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kProphParamDelayWidth,    "Width", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
};
static const char *const   kReverbTypes[] = {"GATE REV", "GATE RISE", "GATE GENT", "GATE FALL", "DRY CHMB", "ECHO CHMB", "SMALL RM", "BIG RM", "MEDIUM 1", "MEDIUM 2", "M PLATE 1", "M PLATE 2", "LARGE 1", "LARGE 2", "L PLATE 1", "L PLATE 2"};
static const tProphControl kReverb[]      = {
    {kProphParamReverbType,  "Type",  eSynthLibControlChoice,  15, 0.0, 1.0, NULL, kReverbTypes, {0, 0, 0}},
    {kProphParamReverbSend,  "Send",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kProphParamReverbDecay, "Decay", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kProphParamReverbDamp,  "Damp",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
};
static const char *const   kOrders[]      = {"D+R+C", "D>R>C", "D>C>R", "R>D>C", "R>C>D", "C>D>R", "C>R>D", "D+[R>C]", "D+[C>R]", "R+[D>C]", "R+[C>D]", "C+[D>R]", "C+[R>D]", "D>[R+C]", "R>[D+C]", "C>[D+R]", "[R+C]>D", "[D+C]>R", "[D+R]>C"};
static const tProphControl kDrive[]       = {
    {kProphParamDistLevel,  "Level",  eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamDistComp,   "Comp",   eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamDistOutput, "Output", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kEq[]          = {
    {kProphParamEqBass,   "Bass",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamEqTreble, "Treble", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kEffectsMain[] = {
    {kProphParamEffectsOrder, "Order", eSynthLibControlChoice,  18, 0.0, 1.0, NULL, kOrders, {0, 0, 0}},
    {kProphParamEffectsDry,   "Dry",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,    {0, 0, 0}},
};
#define COLOUR_CHORUS      {0.30, 0.70, 0.85}
#define COLOUR_DELAY       {0.85, 0.65, 0.30}
#define COLOUR_REVERB      {0.55, 0.45, 0.85}
#define COLOUR_DRIVE       {0.90, 0.40, 0.30}
#define COLOUR_EQ          {0.50, 0.75, 0.40}
// Draw notes §17: the amp EG as drawn - Start, Attack to its level, Decay to the Break Point, Slope to Sustain, Release
#define ENV_MAX_SECONDS    (30.0)
#define ENV_RATE           (48000.0)   // only to turn samples into seconds
static const tEnvStage     kAmpEgStages[] = {
    {kProphParamAmpAttack,  kProphParamAmpAttackLevel, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kProphParamAmpDecay,   kProphParamAmpBreak,       0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kProphParamAmpSlope,   kProphParamAmpSustain,     0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {SYNTHLIB_ENV_NONE,     kProphParamAmpSustain,     0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kProphParamAmpRelease, SYNTHLIB_ENV_NONE,         0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
};
static const tEnvelope     kAmpEgShape    = {kAmpEgStages, sizeof(kAmpEgStages) / sizeof(kAmpEgStages[0]), 0.0, ENV_MAX_SECONDS, kProphParamAmpStart};

double proph_env_view_seconds(uint32_t paramId, double normalized, void * user) {
    double        dial = round(normalized * 99.0);
    tProphEgShape shape;

    (void)user;
    proph_eg_shape(0.0, dial, 0.0, dial, 0.0, dial, 0.0, dial, ENV_RATE, &shape);

    switch (paramId) {
        case kProphParamAmpAttack:
            return shape.attack / ENV_RATE;

        case kProphParamAmpDecay:
            return shape.decay / ENV_RATE;

        case kProphParamAmpSlope:
            return shape.slope / ENV_RATE;

        default:
            return shape.release / ENV_RATE;
    }
}

double proph_env_view_level(uint32_t paramId, double normalized, void * user) {
    tProphEgShape shape;
    double        dial = round(normalized * 99.0);

    (void)paramId;
    (void)user;
    proph_eg_shape(dial, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, ENV_RATE, &shape);
    return shape.start;   // every level is the dial over 99
}

static const tProphSection kEffectsPage[]                            = {
    {"CHORUS", COLOUR_CHORUS,      kChorus,      COUNT(kChorus),      .envelope = NULL},
    {"DELAY",  COLOUR_DELAY,       kDelay,       COUNT(kDelay),       .envelope = NULL},
    {"REVERB", COLOUR_REVERB,      kReverb,      COUNT(kReverb),      .envelope = NULL},
    {"DRIVE",  COLOUR_DRIVE,       kDrive,       COUNT(kDrive),       .envelope = NULL},
    {"EQ",     COLOUR_EQ,          kEq,          COUNT(kEq),          .envelope = NULL},
    {"OUTPUT", RGB_SECTION_OUTPUT, kEffectsMain, COUNT(kEffectsMain), .envelope = NULL},
};
static const char *const   kFxBypass[]                               = {"On", "Bypass"};
static const tProphControl kGlobalFx[]                               = {
    {kProphParamEffectsBypass, "Effects", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kFxBypass, {0, 0, 0}},
    {kProphParamDelayOn,       "Delay",   eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOn,    {0, 0, 0}},
    {kProphParamReverbOn,      "Reverb",  eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOn,    {0, 0, 0}},
};
static const char *const   kGlideStyles[]                            = {"PORTA", "GLISS"};
static const char *const   kGlideCurves[]                            = {"LINEAR", "EXP"};
static const char *const   kGlideTypes[]                             = {"NORMAL", "AUTO", "2 DOWN", "2 UP", "5 DOWN", "5 UP", "7 DOWN", "7 UP", "12 DOWN", "12 UP"};
static const char *const   kTriggers[]                               = {"PERCUSS", "ENSEMBLE"};
static const tProphControl kGlide[]                                  = {
    {kProphParamGlideTime,  "Time",    eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kProphParamGlideStyle, "Style",   eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kGlideStyles, {0, 0, 0}},
    {kProphParamGlideCurve, "Curve",   eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kGlideCurves, {0, 0, 0}},
    {kProphParamGlideType,  "Type",    eSynthLibControlChoice,   9, 0.0, 1.0, NULL, kGlideTypes,  {0, 0, 0}},
    {kProphParamOscTrigger, "Trigger", eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kTriggers,    {0, 0, 0}},
};
#define COLOUR_OSC_1    {0.30, 0.55, 0.85}
#define COLOUR_MIXER    {0.30, 0.62, 0.72}
#define COLOUR_OSC_2    {0.30, 0.70, 0.60}
#define COLOUR_OSC_3    {0.85, 0.55, 0.30}
static const tProphSection kOscillatorsPage[]                        = {
    {"OSC 1", COLOUR_OSC_1,     kOsc1,  COUNT(kOsc1),  .envelope = NULL},
    {"MIXER", COLOUR_MIXER,     kMixer, COUNT(kMixer), .envelope = NULL},
    {"OSC 2", COLOUR_OSC_2,     kOsc2,  COUNT(kOsc2),  .envelope = NULL},
    {"GLIDE", RGB_SECTION_PLAY, kGlide, COUNT(kGlide), .envelope = NULL},
    {"OSC 3", COLOUR_OSC_3,     kOsc3,  COUNT(kOsc3),  .envelope = NULL},
};
static const tProphSection kFilterPage[]                             = {
    {"FILTER", {0.90, 0.55, 0.20}, kFilter, COUNT(kFilter), .envelope = NULL},
};
static const tProphControl kEnv2[]                                   = {
    {kProphParamEnv2Attack,      "Attack",  eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamEnv2Decay,       "Decay",   eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamEnv2Sustain,     "Sustain", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamEnv2SustainTime, "Time",    eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamEnv2SustainRate, "Rate",    eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamEnv2Release,     "Release", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamEnv2Velocity,    "Vel",     eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamEnv2Cutoff,      "Cutoff",  eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kEnv3[]                                   = {
    {kProphParamEnv3Attack,      "Attack",  eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamEnv3Decay,       "Decay",   eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamEnv3Sustain,     "Sustain", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamEnv3SustainTime, "Time",    eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamEnv3SustainRate, "Rate",    eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamEnv3Release,     "Release", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamEnv3Velocity,    "Vel",     eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamEnv3Cutoff,      "Cutoff",  eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphSection kAmpPage[]                                = {
    {"OUTPUT", RGB_SECTION_OUTPUT, kAmp, COUNT(kAmp), .envelope = NULL},
};
static const tProphSection kEnvelopesPage[]                          = {
    {"AMP ENV", {0.85, 0.75, 0.25}, kAmpEnv, COUNT(kAmpEnv), .envelope = NULL},
    {"ENV 2",   {0.90, 0.55, 0.20}, kEnv2,   COUNT(kEnv2),   .envelope = NULL},
    {"ENV 3",   {0.70, 0.45, 0.80}, kEnv3,   COUNT(kEnv3),   .envelope = NULL},
};
static const char *const   kLfoShapes[]                              = {"Square", "Saw", "Triangle", "S+H"};
static const char *const   kLfoRanges[]                              = {"x1", "x10", "x100"};
static const char *const   kLfoTriggers[]                            = {"Free", "Key"};
static const char *const   kLfoFades[]                               = {"In", "Out"};
#define LFO_CONTROLS(n)    {                                                                                            \
       {kProphParamLfo ## n ## Shape, "Shape", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kLfoShapes, {0, 0, 0}},       \
       {kProphParamLfo ## n ## Speed, "Speed", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},             \
       {kProphParamLfo ## n ## Range, "Range", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kLfoRanges, {0, 0, 0}},       \
       {kProphParamLfo ## n ## Delay, "Delay", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},             \
       {kProphParamLfo ## n ## Fade, "Fade", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kLfoFades, {0, 0, 0}},          \
       {kProphParamLfo ## n ## Offset, "Offset", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},           \
       {kProphParamLfo ## n ## Trigger, "Trigger", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kLfoTriggers, {0, 0, 0}}, \
       {kProphParamLfo ## n ## Cutoff, "Cutoff", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},         \
}
static const tProphControl kLfo1[]                                   = LFO_CONTROLS(1);
static const tProphControl kLfo2[]                                   = LFO_CONTROLS(2);
static const tProphSection kLfoPage[]                                = {
    {"LFO 1", {0.80, 0.55, 0.85}, kLfo1, COUNT(kLfo1), .envelope = NULL},
    {"LFO 2", {0.55, 0.80, 0.85}, kLfo2, COUNT(kLfo2), .envelope = NULL},
};
static const tProphControl kBendWheel[]                              = {
    {kProphParamPitchBend, "Bend",  eSynthLibControlDial, 16383, -8192.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamModWheel,  "Wheel", eSynthLibControlDial,   127,     0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kBendRange[]                              = {
    {kProphParamOsc1BendRange, "Osc 1", eSynthLibControlDial, 24, -12.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamOsc2BendRange, "Osc 2", eSynthLibControlDial, 24, -12.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamOsc3BendRange, "Osc 3", eSynthLibControlDial, 24, -12.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kWheelPitch[]                             = {
    {kProphParamOsc1WheelPitch, "Osc 1", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamOsc2WheelPitch, "Osc 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamOsc3WheelPitch, "Osc 3", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kWheelLevel[]                             = {
    {kProphParamOsc1WheelLevel,   "Osc 1", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamOsc2WheelLevel,   "Osc 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamOsc3WheelLevel,   "Osc 3", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamRing13WheelLevel, "1x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamRing23WheelLevel, "2x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamNoiseWheelLevel,  "Noise", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kWheelFilter[]                            = {
    {kProphParamWheelCutoff,    "Cutoff", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamWheelResonance, "Res",    eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
#define COLOUR_BEND_RANGE      {0.30, 0.55, 0.85}
#define COLOUR_WHEEL_PITCH     {0.30, 0.70, 0.60}
#define COLOUR_WHEEL_LEVEL     {0.85, 0.55, 0.30}
#define COLOUR_WHEEL_FILTER    {0.90, 0.55, 0.20}
static const tProphSection kWheelPage[]                              = {
    {"BEND / WHEEL", RGB_SECTION_CONTROL, kBendWheel,   COUNT(kBendWheel),   .envelope = NULL},
    {"BEND RANGE",   COLOUR_BEND_RANGE,   kBendRange,   COUNT(kBendRange),   .envelope = NULL},
    {"WHEEL PITCH",  COLOUR_WHEEL_PITCH,  kWheelPitch,  COUNT(kWheelPitch),  .envelope = NULL},
    {"WHEEL LEVEL",  COLOUR_WHEEL_LEVEL,  kWheelLevel,  COUNT(kWheelLevel),  .envelope = NULL},
    {"WHEEL FILTER", COLOUR_WHEEL_FILTER, kWheelFilter, COUNT(kWheelFilter), .envelope = NULL},
};
static const tProphControl kEnv2Level[]                              = {
    {kProphParamOsc1Env2Level,   "Osc 1", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamOsc2Env2Level,   "Osc 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamOsc3Env2Level,   "Osc 3", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamRing13Env2Level, "1x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamRing23Env2Level, "2x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamNoiseEnv2Level,  "Noise", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kEnv3Level[]                              = {
    {kProphParamOsc1Env3Level,   "Osc 1", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamOsc2Env3Level,   "Osc 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamOsc3Env3Level,   "Osc 3", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamRing13Env3Level, "1x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamRing23Env3Level, "2x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamNoiseEnv3Level,  "Noise", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kLfo1Level[]                              = {
    {kProphParamOsc1Lfo1Level,   "Osc 1", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamOsc2Lfo1Level,   "Osc 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamOsc3Lfo1Level,   "Osc 3", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamRing13Lfo1Level, "1x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamRing23Lfo1Level, "2x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamNoiseLfo1Level,  "Noise", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kLfo2Level[]                              = {
    {kProphParamOsc1Lfo2Level,   "Osc 1", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamOsc2Lfo2Level,   "Osc 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamOsc3Lfo2Level,   "Osc 3", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamRing13Lfo2Level, "1x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamRing23Lfo2Level, "2x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamNoiseLfo2Level,  "Noise", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphSection kLevelsPage[]                             = {
    {"Env 2 TO LEVEL", {0.90, 0.55, 0.20}, kEnv2Level, COUNT(kEnv2Level), .envelope = NULL},
    {"Env 3 TO LEVEL", {0.70, 0.45, 0.80}, kEnv3Level, COUNT(kEnv3Level), .envelope = NULL},
    {"LFO 1 TO LEVEL", {0.30, 0.70, 0.60}, kLfo1Level, COUNT(kLfo1Level), .envelope = NULL},
    {"LFO 2 TO LEVEL", {0.30, 0.55, 0.85}, kLfo2Level, COUNT(kLfo2Level), .envelope = NULL},
};
static const tProphControl kHardware[]                               = {
    {kProphParamHwLink,    "Link",    eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}},
    {kProphParamHwChannel, "Channel", eSynthLibControlDial,    15, 1.0, 1.0, NULL, NULL,   {0, 0, 0}},
    {kProphParamHwDevice,  "Device",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,   {0, 0, 0}},
};
static const tProphControl kPan[]                                    = {
    {kProphParamPan,        "Pan",     eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,   {0, 0, 0}},
    {kProphParamPanSpeed,   "Speed",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,   {0, 0, 0}},
    {kProphParamPanDepth,   "Depth",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,   {0, 0, 0}},
    {kProphParamPanEffects, "Effects", eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}},
};
#define COLOUR_EFFECTS    {0.65, 0.55, 0.85}
static const char *const   kOsc1Shapes[]                             = {"SAW", "PULSE"};
static const tProphControl kProphOsc1[]                              = { // design: the Standard oscillator
    {kProphParamOsc1Octave,   "Octave",   eSynthLibControlDial,     4,  -2.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kProphParamOsc1Semitone, "Semi",     eSynthLibControlDial,    24, -12.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kProphParamOsc1Fine,     "Fine",     eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kProphParamStdWave,      "Wave",     eSynthLibControlChoice,   1,   0.0, 1.0, NULL, kOsc1Shapes, {0, 0, 0}},
    {kProphParamStdWaveForm,  "Form",     eSynthLibControlDial,   198, -99.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kProphParamStdEdge,      "Edge",     eSynthLibControlDial,    99,   0.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kProphParamStdWaveLevel, "Wave Lvl", eSynthLibControlDial,    99,   0.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kProphParamStdRampLevel, "Ramp Lvl", eSynthLibControlDial,    99,   0.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kProphParamOsc1Mix,      "Mix",      eSynthLibControlDial,    99,   0.0, 1.0, NULL, NULL,        {0, 0, 0}},
};
static const tProphControl kProphFilter1[]                           = {
    {kProphParamFilterType, "Type",   eSynthLibControlChoice,  4, 0.0, 1.0, NULL, kFilters, {0, 0, 0}},
    {kProphParamCutoff,     "Cutoff", eSynthLibControlDial,   99, 0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kProphParamResonance,  "Reso",   eSynthLibControlDial,   99, 0.0, 1.0, NULL, NULL,     {0, 0, 0}},
};
static const tProphControl kProphAmpEg[]                             = {
    {kProphParamAmpStart,       "Start",   eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamAmpAttack,      "Attack",  eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamAmpAttackLevel, "A.Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamAmpDecay,       "Decay",   eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamAmpBreak,       "Break",   eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamAmpSlope,       "Slope",   eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamAmpSustain,     "Sustain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamAmpRelease,     "Release", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphSection kProphOscPage[]                           = {
    {"OSC 1", COLOUR_OSC_1, kProphOsc1, COUNT(kProphOsc1), .envelope = NULL},
};
static const tProphSection kProphFilterPage[]                        = {
    {"FILTER 1", {0.90, 0.55, 0.20}, kProphFilter1, COUNT(kProphFilter1), .envelope = NULL},
};
static const tProphSection kProphAmpPage[]                           = {
    {"AMP EG", {0.85, 0.75, 0.25}, kProphAmpEg, COUNT(kProphAmpEg), .envelope = &kAmpEgShape},
};
static const tProphSection kGlobalPage[]                             = {
    {"PLUG-IN",  RGB_SECTION_PLUGIN, kVoices,   COUNT(kVoices),   .envelope = NULL},
    {"HARDWARE", RGB_SECTION_PLUGIN, kHardware, COUNT(kHardware), .envelope = NULL},
    {"PLAY",     RGB_SECTION_PLAY,   kPlay,     COUNT(kPlay),     .envelope = NULL},
    {"EFFECTS",  COLOUR_EFFECTS,     kGlobalFx, COUNT(kGlobalFx), .envelope = NULL},
    {"PAN",      RGB_SECTION_OUTPUT, kPan,      COUNT(kPan),      .envelope = NULL},
};

const tProphPage           gProphPages[]                             = {
    {"OSC",    kProphOscPage,    COUNT(kProphOscPage)   },
    {"FILTER", kProphFilterPage, COUNT(kProphFilterPage)},
    {"AMP EG", kProphAmpPage,    COUNT(kProphAmpPage)   },
    {"GLOBAL", kGlobalPage,      COUNT(kGlobalPage)     },
};
const uint32_t             gProphPageCount                           = COUNT(gProphPages);

// the skeleton's pages, kept to rebuild from as each part becomes the instrument's (design: Global first)
static const tProphPage    kInheritedPages[] __attribute__((unused)) = {
    {"OSCS",   kOscillatorsPage, COUNT(kOscillatorsPage)}, {"FILTER",  kFilterPage,  COUNT(kFilterPage) }, {"AMP",   kAmpPage,   COUNT(kAmpPage)  },
    {"ENVS",   kEnvelopesPage,   COUNT(kEnvelopesPage)  }, {"LFO",     kLfoPage,     COUNT(kLfoPage)    }, {"WHEEL", kWheelPage, COUNT(kWheelPage)},
    {"LEVELS", kLevelsPage,      COUNT(kLevelsPage)     }, {"EFFECTS", kEffectsPage, COUNT(kEffectsPage)},
};

tProphEffectsSound proph_effects_sound(const double * v, double tempo) {
    return (tProphEffectsSound){
        .dry            = v[kProphParamEffectsDry] * 127.0,
        .chorusSend     = v[kProphParamChorusSend] * 127.0,
        .chorusSpeed    = v[kProphParamChorusSpeed] * 127.0,
        .chorusDepth    = v[kProphParamChorusDepth] * 127.0,
        .chorusFeedback = v[kProphParamChorusFeedback] * 127.0,
        .chorusType     = (int)lround(v[kProphParamChorusType] * 2.0),
        .delayOn        = v[kProphParamDelayOn] > 0.5,
        .delaySend      = v[kProphParamDelaySend] * 127.0,
        .delayTime      = v[kProphParamDelayTime] * 127.0,
        .delayFeedback  = v[kProphParamDelayFeedback] * 127.0,
        .delayDamp      = v[kProphParamDelayDamp] * 127.0,
        .delayWidth     = v[kProphParamDelayWidth] * 127.0,
        .delayRatio     = (int)lround(v[kProphParamDelayRatio] * 12.0),
        .delaySync      = (int)lround(v[kProphParamDelaySync] * 34.0),
        .tempo          = tempo,
        .reverbOn       = v[kProphParamReverbOn] > 0.5,
        .order          = (int)lround(v[kProphParamEffectsOrder] * 18.0),
        .reverbSend     = v[kProphParamReverbSend] * 127.0,
        .reverbDecay    = v[kProphParamReverbDecay] * 127.0,
        .reverbDamp     = v[kProphParamReverbDamp] * 127.0,
        .reverbType     = (int)lround(v[kProphParamReverbType] * 15.0),
        .distLevel      = v[kProphParamDistLevel] * 127.0,
        .distComp       = v[kProphParamDistComp] * 127.0,
        .distOutput     = v[kProphParamDistOutput] * 127.0,
        .eqBass         = v[kProphParamEqBass] * 127.0,
        .eqTreble       = v[kProphParamEqTreble] * 127.0,
        .pan            = v[kProphParamPan] * 127.0,
        .panSpeed       = v[kProphParamPanSpeed] * 127.0,
        .panDepth       = v[kProphParamPanDepth] * 127.0,
        .panEffects     = v[kProphParamPanEffects] > 0.5,
    };
}

// voices notes §15: pitch and cutoff go as the square of the amount, width in step with it
static double lfo_semis(double normalized) {
    double d = (normalized * 127.0) - 64.0;

    return ((d < 0.0) ? -1.0 : 1.0) * d * d / 57.6;
}

static double lfo_delay(double dial) {
    if (dial <= 0.0) {
        return 0.0;
    }
    return (dial < 64.0) ? exp(-1.08 + (0.0417 * (dial - 64.0))) : exp(-1.08 + (0.0525 * (dial - 64.0)));
}

void proph_controls_sound(const double * v, tProphSound * sound) {
    for (int l = 0; l < PROPH_LFOS; l++) {
        int    at    = l * (kProphParamLfo2Shape - kProphParamLfo1Shape);
        double speed = v[kProphParamLfo1Speed + at] * 127.0;

        sound->lfo[l]       = (tProphLfoSound){
            .shape   = (int)lround(v[kProphParamLfo1Shape + at] * 3.0),
            .hz      = (speed * speed / 1638.4) * pow(10.0, lround(v[kProphParamLfo1Range + at] * 2.0)),
            .delay   = lfo_delay(v[kProphParamLfo1Delay + at] * 127.0),
            .fadeOut = v[kProphParamLfo1Fade + l] > 0.5,
            .offset  = v[kProphParamLfo1Offset + at],
            .keyed   = v[kProphParamLfo1Trigger + at] > 0.5,
        };
        sound->lfoCutoff[l] = lfo_semis(v[kProphParamLfo1Cutoff + at]);

        for (int o = 0; o < PROPH_OSCS; o++) {
            sound->osc[o].lfoPitch[l] = lfo_semis(v[kProphParamOsc1Lfo1Pitch + at + (2 * o)]);
            sound->osc[o].lfoWidth[l] = ((v[kProphParamOsc1Lfo1Width + at + (2 * o)] * 127.0) - 64.0) / 64.0;
        }
    }

    sound->bend           = (2.0 * v[kProphParamPitchBend]) - 1.0;
    sound->wheel          = v[kProphParamModWheel];
    sound->pedal          = v[kProphParamSustainPedal] >= 0.5;
    sound->piano          = v[kProphParamSameNote] >= 0.5;
    sound->mono           = v[kProphParamPolyMode] > 0.5;
    sound->fm13           = v[kProphParamFm13] > 0.5;       // prophVoices notes §18
    sound->oneShot        = v[kProphParamOneShot] > 0.5;    // prophEnvelope notes §9
    sound->oscsAround     = v[kProphParamOscsBypass] > 0.5; // prophVoices notes §20

    // prophVoices notes §19
    static const int kWheel[PROPH_LEVEL_SLOTS] = {kProphParamOsc1WheelLevel, kProphParamOsc2WheelLevel, kProphParamOsc3WheelLevel, kProphParamRing13WheelLevel, kProphParamRing23WheelLevel, kProphParamNoiseWheelLevel};

    for (int s = 0; s < PROPH_LEVEL_SLOTS; s++) {
        sound->levelRoute[s][0] = ((v[kWheel[s]] * 127.0) - 64.0) / 64.0;

        for (int r = 1; r < PROPH_LEVEL_ROUTES; r++) {
            sound->levelRoute[s][r] = ((v[kProphParamOsc1Env2Level + ((r - 1) * PROPH_LEVEL_SLOTS) + s] * 127.0) - 64.0) / 64.0;
        }
    }

    sound->fm23           = v[kProphParamFm23] > 0.5;
    sound->fmNoise        = v[kProphParamFmNoise] > 0.5;
    sound->legato         = v[kProphParamEnvTrigger] > 0.5;
    sound->wheelCutoff    = (v[kProphParamWheelCutoff] * 127.0) - 64.0;
    sound->wheelResonance = (v[kProphParamWheelResonance] * 127.0) - 64.0;

    for (int o = 0; o < PROPH_OSCS; o++) {
        sound->osc[o].bendRange  = (v[kProphParamOsc1BendRange + o] * 24.0) - 12.0;
        sound->osc[o].wheelPitch = (v[kProphParamOsc1WheelPitch + o] * 127.0) - 64.0;
    }
}
