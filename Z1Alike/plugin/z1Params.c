/*
 * Z1Alike - the parameters and the panel pages.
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
// Notes: Docs/code-notes/z1Params.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "z1Params.h"
#include "synthlibDefs.h"
#include "z1Voices.h"
#include "z1Effect.h"

#ifndef ALIKE_HEADROOM_DEFAULT     // the MPC build: 0 dB (AllAlike do-mpc)
#define ALIKE_HEADROOM_DEFAULT    (5.0 / 7.0)
#endif

#ifndef ALIKE_ANTIALIAS_DEFAULT   // the MPC build: Off (AllAlike tools/do-mpc)
#define ALIKE_ANTIALIAS_DEFAULT    (1.0)
#endif

#define LIST                       SYNTHLIB_PARAM_LIST

// notes §1: the panel's 0..127 is each dial's plain range, as on the instrument
const tSynthLibParam     gZ1Params[kZ1ParamCount] = {
    {kZ1ParamVoiceLimit,                           "Voices",                                          "Voices",    eSynthLibUnitGeneric,    1.0, Z1_MAX_VOICES, (18.0 - 1.0) / (Z1_MAX_VOICES - 1), Z1_MAX_VOICES - 1, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamVolume,                               "Prog Level",                                      "Level",     eSynthLibUnitGeneric,    0.0,         127.0,                      100.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOscShape,                             "Osc Shape",                                       "Shape",     eSynthLibUnitIndexed,    0.0,           2.0,                                0.0,                 2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamPulseWidth,                           "Osc Pulse Width",                                 "PW",        eSynthLibUnitGeneric,    0.0,         127.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamCutoff,                               "Filter 1 Cutoff",                                 "Cutoff",    eSynthLibUnitGeneric,    0.0,          99.0,                                1.0,                99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamResonance,                            "Filter 1 Resonance",                              "Reso",      eSynthLibUnitGeneric,    0.0,          99.0,                        40.0 / 99.0,                99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamFilterType,                           "Filter 1 Type",                                   "Type",      eSynthLibUnitIndexed,    0.0,           5.0,                                0.2,                 5, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamFilterSlope,                          "Filter Slope",                                    "Slope",     eSynthLibUnitIndexed,    0.0,           2.0,                                0.0,                 2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamAmpAttack,                            "Amp EG Attack Time",                              "Attack",    eSynthLibUnitGeneric,    0.0,          99.0,                        20.0 / 99.0,                99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamAmpDecay,                             "Amp EG Decay Time",                               "Decay",     eSynthLibUnitGeneric,    0.0,          99.0,                        20.0 / 99.0,                99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamAmpSustain,                           "Amp EG Sustain Level",                            "Sustain",   eSynthLibUnitGeneric,    0.0,          99.0,                                1.0,                99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamAmpSustainTime,                       "Amp Sustain Time",                                "Time",      eSynthLibUnitGeneric,    0.0,         127.0,                                1.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamAmpRelease,                           "Amp EG Release Time",                             "Release",   eSynthLibUnitGeneric,    0.0,          99.0,                        20.0 / 99.0,                99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamProgram,                              "Program",                                         "Program",   eSynthLibUnitGeneric,    0.0,         127.0,                           0.000000,               127, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_PROGRAM | SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE},
    {kZ1ParamBank,                                 "Bank Select",                                     "Bank",      eSynthLibUnitGeneric,    0.0,         127.0,                           0.000000,               127,                       32, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamOscSoften,                            "Osc Soften",                                      "Soften",    eSynthLibUnitGeneric,    0.0,         127.0,                                1.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOscLevel,                             "Osc Level",                                       "Level",     eSynthLibUnitGeneric,    0.0,         127.0,                                1.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc2Shape,                            "Osc 2 Shape",                                     "Shape",     eSynthLibUnitIndexed,    0.0,           2.0,                                0.0,                 2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamOsc2Width,                            "Osc 2 Pulse Width",                               "PW",        eSynthLibUnitGeneric,    0.0,         127.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc2Soften,                           "Osc 2 Soften",                                    "Soften",    eSynthLibUnitGeneric,    0.0,         127.0,                                1.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc2Level,                            "Osc 2 Level",                                     "Level",     eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc3Shape,                            "Osc 3 Shape",                                     "Shape",     eSynthLibUnitIndexed,    0.0,           2.0,                                0.0,                 2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamOsc3Width,                            "Osc 3 Pulse Width",                               "PW",        eSynthLibUnitGeneric,    0.0,         127.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc3Soften,                           "Osc 3 Soften",                                    "Soften",    eSynthLibUnitGeneric,    0.0,         127.0,                                1.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc3Level,                            "Osc 3 Level",                                     "Level",     eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc1Octave,                           "Osc 1 Octave",                                    "Octave",    eSynthLibUnitGeneric,   -2.0,           2.0,                                0.5,                 4, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc1Semitone,                         "Osc 1 Semitone",                                  "Semi",      eSynthLibUnitGeneric,  -12.0,          12.0,                                0.5,                24, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc1Fine,                             "Osc 1 Fine Tune",                                 "Fine",      eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc2Octave,                           "Osc 2 Octave",                                    "Octave",    eSynthLibUnitGeneric,   -2.0,           2.0,                                0.5,                 4, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc2Semitone,                         "Osc 2 Semitone",                                  "Semi",      eSynthLibUnitGeneric,  -12.0,          12.0,                                0.5,                24, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc2Fine,                             "Osc 2 Fine Tune",                                 "Fine",      eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc3Octave,                           "Osc 3 Octave",                                    "Octave",    eSynthLibUnitGeneric,   -2.0,           2.0,                                0.5,                 4, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc3Semitone,                         "Osc 3 Semitone",                                  "Semi",      eSynthLibUnitGeneric,  -12.0,          12.0,                                0.5,                24, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc3Fine,                             "Osc 3 Fine Tune",                                 "Fine",      eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamFilterTrack,                          "Filter Tracking",                                 "Track",     eSynthLibUnitGeneric,    0.0,         127.0,                                1.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamFilterDrive,                          "Filter Overdrive",                                "Drive",     eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamAmpVelocity,                          "Amp Velocity",                                    "Velocity",  eSynthLibUnitGeneric,    0.0,         127.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamEnv2Attack,                           "Env 2 Attack",                                    "Attack",    eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamEnv2Decay,                            "Env 2 Decay",                                     "Decay",     eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamEnv2Sustain,                          "Env 2 Sustain",                                   "Sustain",   eSynthLibUnitGeneric,    0.0,         127.0,                                1.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamEnv2Release,                          "Env 2 Release",                                   "Release",   eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamEnv2Velocity,                         "Env 2 Velocity",                                  "Vel",       eSynthLibUnitGeneric,    0.0,         127.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamEnv3Attack,                           "Env 3 Attack",                                    "Attack",    eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamEnv3Decay,                            "Env 3 Decay",                                     "Decay",     eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamEnv3Sustain,                          "Env 3 Sustain",                                   "Sustain",   eSynthLibUnitGeneric,    0.0,         127.0,                                1.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamEnv3Release,                          "Env 3 Release",                                   "Release",   eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamEnv3Velocity,                         "Env 3 Velocity",                                  "Vel",       eSynthLibUnitGeneric,    0.0,         127.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamEnv2Cutoff,                           "Env 2 to Cutoff",                                 "Cutoff",    eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamEnv3Cutoff,                           "Env 3 to Cutoff",                                 "Cutoff",    eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamNoiseLevel,                           "Noise Level",                                     "Noise",     eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamNoiseSoften,                          "Noise Soften",                                    "Soften",    eSynthLibUnitGeneric,    0.0,         127.0,                                1.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamRing13,                               "Ring 1x3",                                        "1x3",       eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamRing23,                               "Ring 2x3",                                        "2x3",       eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamFilterQ,                              "Filter Q Normalise",                              "Q Norm",    eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamEffectsDry,                           "Effects Dry",                                     "Dry",       eSynthLibUnitGeneric,    0.0,         127.0,                                1.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamChorusSend,                           "Chorus Send",                                     "Send",      eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamChorusSpeed,                          "Chorus Speed",                                    "Speed",     eSynthLibUnitGeneric,    0.0,         127.0,                       27.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamChorusDepth,                          "Chorus Depth",                                    "Depth",     eSynthLibUnitGeneric,    0.0,         127.0,                       33.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamChorusFeedback,                       "Chorus Feedback",                                 "Fback",     eSynthLibUnitGeneric,    0.0,         127.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamChorusType,                           "Chorus Type",                                     "Type",      eSynthLibUnitIndexed,    0.0,           2.0,                                0.5,                 2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamDelayOn,                              "Global Delay",                                    "Delay",     eSynthLibUnitIndexed,    0.0,           1.0,                                1.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamReverbOn,                             "Global Reverb",                                   "Reverb",    eSynthLibUnitIndexed,    0.0,           1.0,                                1.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamDelaySend,                            "Delay Send",                                      "Send",      eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamDelayTime,                            "Delay Time (unused)",                             "Time",      eSynthLibUnitGeneric,    0.0,         127.0,                       75.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamDelayFeedback,                        "Delay Feedback (unused)",                         "Fback",     eSynthLibUnitGeneric,    0.0,         127.0,                       50.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamDelayDamp,                            "Delay HF Damp",                                   "Damp",      eSynthLibUnitGeneric,    0.0,         127.0,                       20.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamDelayWidth,                           "Delay Width",                                     "Width",     eSynthLibUnitGeneric,    0.0,         127.0,                                1.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamDelayRatio,                           "Delay Ratio",                                     "Ratio",     eSynthLibUnitIndexed,    0.0,          12.0,                                0.0,                12, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamDelaySync,                            "Delay Sync",                                      "Sync",      eSynthLibUnitIndexed,    0.0,          34.0,                                0.0,                34, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamGlideTime,                            "Glide Time",                                      "Time",      eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamGlideStyle,                           "Glide Style",                                     "Style",     eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamGlideCurve,                           "Glide Curve",                                     "Curve",     eSynthLibUnitIndexed,    0.0,           1.0,                                1.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamGlideType,                            "Glide Type",                                      "Type",      eSynthLibUnitIndexed,    0.0,           9.0,                          1.0 / 9.0,                 9, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamReverbSend,                           "Reverb Send",                                     "Send",      eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamReverbDecay,                          "Reverb Decay",                                    "Decay",     eSynthLibUnitGeneric,    0.0,         127.0,                       80.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamReverbDamp,                           "Reverb HF Damp",                                  "Damp",      eSynthLibUnitGeneric,    0.0,         127.0,                       18.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamReverbType,                           "Reverb Type",                                     "Type",      eSynthLibUnitIndexed,    0.0,          15.0,                         9.0 / 15.0,                15, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamEffectsOrder,                         "Effects Order",                                   "Order",     eSynthLibUnitIndexed,    0.0,          18.0,                                0.0,                18, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamOscTrigger,                           "Osc Trigger",                                     "Trigger",   eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamDistLevel,                            "Distortion Level (unused)",                       "Level",     eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamDistComp,                             "Distortion Compensation",                         "Comp",      eSynthLibUnitGeneric,    0.0,         127.0,                      112.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamDistOutput,                           "Distortion Output",                               "Output",    eSynthLibUnitGeneric,    0.0,         127.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamEqBass,                               "EQ Bass",                                         "Bass",      eSynthLibUnitGeneric,    0.0,         127.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamEqTreble,                             "EQ Treble",                                       "Treble",    eSynthLibUnitGeneric,    0.0,         127.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamPitchBend,                            "Pitch Bend",                                      "Bend",      eSynthLibUnitGeneric,    0.0,           1.0,                                0.5,                 0, SYNTHLIB_MIDI_PITCH_BEND, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamModWheel,                             "Mod Wheel",                                       "Wheel",     eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0, SYNTHLIB_MIDI_MOD_WHEEL,  SYNTHLIB_PARAM_PICKUP                                                  },
    {kZ1ParamOsc1BendRange,                        "Osc 1 Bend Range",                                "Bend",      eSynthLibUnitGeneric,  -12.0,          12.0,                        14.0 / 24.0,                24, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc2BendRange,                        "Osc 2 Bend Range",                                "Bend",      eSynthLibUnitGeneric,  -12.0,          12.0,                        14.0 / 24.0,                24, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc3BendRange,                        "Osc 3 Bend Range",                                "Bend",      eSynthLibUnitGeneric,  -12.0,          12.0,                        14.0 / 24.0,                24, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc1WheelPitch,                       "Osc 1 Wheel Pitch",                               "Wheel",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc2WheelPitch,                       "Osc 2 Wheel Pitch",                               "Wheel",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc3WheelPitch,                       "Osc 3 Wheel Pitch",                               "Wheel",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc1WheelLevel,                       "Osc 1 Wheel Level",                               "Wheel",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc2WheelLevel,                       "Osc 2 Wheel Level",                               "Wheel",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc3WheelLevel,                       "Osc 3 Wheel Level",                               "Wheel",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamWheelCutoff,                          "Wheel Cutoff",                                    "Wheel",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamWheelResonance,                       "Wheel Resonance",                                 "Wheel",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamPolyMode,                             "Poly Mode",                                       "Mode",      eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamEnvTrigger,                           "Env Trigger",                                     "Trigger",   eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamMaster,                               "Master Volume",                                   "Master",    eSynthLibUnitGeneric,    0.0,         127.0,                                1.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamEffectsBypass,                        "Effects Bypass",                                  "Effects",   eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamSustainPedal,                         "Sustain Pedal",                                   "Pedal",     eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0, SYNTHLIB_MIDI_SUSTAIN,    SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamLfo1Shape,                            "LFO 1 Shape",                                     "Shape",     eSynthLibUnitIndexed,    0.0,           3.0,                          2.0 / 3.0,                 3, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamLfo1Speed,                            "LFO 1 Speed",                                     "Speed",     eSynthLibUnitGeneric,    0.0,         127.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamLfo1Range,                            "LFO 1 Range",                                     "Range",     eSynthLibUnitIndexed,    0.0,           2.0,                                0.0,                 2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamLfo1Delay,                            "LFO 1 Delay",                                     "Delay",     eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamLfo1Offset,                           "LFO 1 Offset",                                    "Offset",    eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamLfo1Trigger,                          "LFO 1 Trigger",                                   "Trigger",   eSynthLibUnitIndexed,    0.0,           1.0,                                1.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamLfo1Cutoff,                           "LFO 1 to Cutoff",                                 "Cutoff",    eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc1Lfo1Pitch,                        "Osc 1 LFO 1 Pitch",                               "Pitch",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc1Lfo1Width,                        "Osc 1 LFO 1 Width",                               "Width",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc2Lfo1Pitch,                        "Osc 2 LFO 1 Pitch",                               "Pitch",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc2Lfo1Width,                        "Osc 2 LFO 1 Width",                               "Width",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc3Lfo1Pitch,                        "Osc 3 LFO 1 Pitch",                               "Pitch",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc3Lfo1Width,                        "Osc 3 LFO 1 Width",                               "Width",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamLfo2Shape,                            "LFO 2 Shape",                                     "Shape",     eSynthLibUnitIndexed,    0.0,           3.0,                          2.0 / 3.0,                 3, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamLfo2Speed,                            "LFO 2 Speed",                                     "Speed",     eSynthLibUnitGeneric,    0.0,         127.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamLfo2Range,                            "LFO 2 Range",                                     "Range",     eSynthLibUnitIndexed,    0.0,           2.0,                                0.0,                 2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamLfo2Delay,                            "LFO 2 Delay",                                     "Delay",     eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamLfo2Offset,                           "LFO 2 Offset",                                    "Offset",    eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamLfo2Trigger,                          "LFO 2 Trigger",                                   "Trigger",   eSynthLibUnitIndexed,    0.0,           1.0,                                1.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamLfo2Cutoff,                           "LFO 2 to Cutoff",                                 "Cutoff",    eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc1Lfo2Pitch,                        "Osc 1 LFO 2 Pitch",                               "Pitch",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc1Lfo2Width,                        "Osc 1 LFO 2 Width",                               "Width",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc2Lfo2Pitch,                        "Osc 2 LFO 2 Pitch",                               "Pitch",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc2Lfo2Width,                        "Osc 2 LFO 2 Width",                               "Width",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc3Lfo2Pitch,                        "Osc 3 LFO 2 Pitch",                               "Pitch",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc3Lfo2Width,                        "Osc 3 LFO 2 Width",                               "Width",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamLfo1Fade,                             "LFO 1 Fade",                                      "Fade",      eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamLfo2Fade,                             "LFO 2 Fade",                                      "Fade",      eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamHwLink,                               "Link Hardware",                                   "Link",      eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamHwChannel,                            "Hardware MIDI Channel (unused)",                  "Unused",    eSynthLibUnitGeneric,    1.0,          16.0,                         6.0 / 15.0,                15, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamHwDevice,                             "Hardware MIDI Channel",                           "Channel",   eSynthLibUnitGeneric,    1.0,          16.0,                                0.0,                15, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamPan,                                  "Pan",                                             "Pan",       eSynthLibUnitGeneric,    0.0,         127.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamPanSpeed,                             "Pan Speed",                                       "Speed",     eSynthLibUnitGeneric,    0.0,         127.0,                       34.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamPanDepth,                             "Pan Depth",                                       "Depth",     eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamPanEffects,                           "Pan Effects",                                     "Effects",   eSynthLibUnitIndexed,    0.0,           1.0,                                1.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamAntiAlias,                            "Anti-alias",                                      "AA",        eSynthLibUnitIndexed,    0.0,           1.0, ALIKE_ANTIALIAS_DEFAULT,                            1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamSameNote,                             "Same Note",                                       "Same",      eSynthLibUnitIndexed,    0.0,           1.0,                                1.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamFm13,                                 "FM 1x3",                                          "FM 1x3",    eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamFm23,                                 "FM 2x3",                                          "FM 2x3",    eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamFmNoise,                              "FM Noise",                                        "FM Noise",  eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamAmpSustainRate,                       "Amp Sustain Rate",                                "Rate",      eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamEnv2SustainTime,                      "Env 2 Sustain Time",                              "Time",      eSynthLibUnitGeneric,    0.0,         127.0,                                1.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamEnv2SustainRate,                      "Env 2 Sustain Rate",                              "Rate",      eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamEnv3SustainTime,                      "Env 3 Sustain Time",                              "Time",      eSynthLibUnitGeneric,    0.0,         127.0,                                1.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamEnv3SustainRate,                      "Env 3 Sustain Rate",                              "Rate",      eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOneShot,                              "One Shot",                                        "One Shot",  eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamOscsBypass,                           "Filter Oscs Bypass",                              "Bypass",    eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamRing13WheelLevel,                     "1x3 Wheel Level",                                 "Wheel",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamRing23WheelLevel,                     "2x3 Wheel Level",                                 "Wheel",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamNoiseWheelLevel,                      "Noise Wheel Level",                               "Wheel",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc1Env2Level,                        "Osc 1 Env 2 Level",                               "Env 2",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc2Env2Level,                        "Osc 2 Env 2 Level",                               "Env 2",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc3Env2Level,                        "Osc 3 Env 2 Level",                               "Env 2",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamRing13Env2Level,                      "1x3 Env 2 Level",                                 "Env 2",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamRing23Env2Level,                      "2x3 Env 2 Level",                                 "Env 2",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamNoiseEnv2Level,                       "Noise Env 2 Level",                               "Env 2",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc1Env3Level,                        "Osc 1 Env 3 Level",                               "Env 3",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc2Env3Level,                        "Osc 2 Env 3 Level",                               "Env 3",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc3Env3Level,                        "Osc 3 Env 3 Level",                               "Env 3",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamRing13Env3Level,                      "1x3 Env 3 Level",                                 "Env 3",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamRing23Env3Level,                      "2x3 Env 3 Level",                                 "Env 3",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamNoiseEnv3Level,                       "Noise Env 3 Level",                               "Env 3",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc1Lfo1Level,                        "Osc 1 LFO 1 Level",                               "LFO 1",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc2Lfo1Level,                        "Osc 2 LFO 1 Level",                               "LFO 1",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc3Lfo1Level,                        "Osc 3 LFO 1 Level",                               "LFO 1",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamRing13Lfo1Level,                      "1x3 LFO 1 Level",                                 "LFO 1",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamRing23Lfo1Level,                      "2x3 LFO 1 Level",                                 "LFO 1",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamNoiseLfo1Level,                       "Noise LFO 1 Level",                               "LFO 1",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc1Lfo2Level,                        "Osc 1 LFO 2 Level",                               "LFO 2",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc2Lfo2Level,                        "Osc 2 LFO 2 Level",                               "LFO 2",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc3Lfo2Level,                        "Osc 3 LFO 2 Level",                               "LFO 2",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamRing13Lfo2Level,                      "1x3 LFO 2 Level",                                 "LFO 2",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamRing23Lfo2Level,                      "2x3 LFO 2 Level",                                 "LFO 2",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamNoiseLfo2Level,                       "Noise LFO 2 Level",                               "LFO 2",     eSynthLibUnitGeneric,  -64.0,          63.0,                       64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamArithmetic,                           "Arithmetic",                                      "Maths",     eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamAmpStart,                             "Amp EG Start Level",                              "Start",     eSynthLibUnitGeneric,    0.0,          99.0,                                1.0,                99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamAmpAttackLevel,                       "Amp EG Attack Level",                             "A.Level",   eSynthLibUnitGeneric,    0.0,          99.0,                                1.0,                99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamAmpBreak,                             "Amp EG Break Point",                              "Break",     eSynthLibUnitGeneric,    0.0,          99.0,                                1.0,                99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamAmpSlope,                             "Amp EG Slope Time",                               "Slope",     eSynthLibUnitGeneric,    0.0,          99.0,                        20.0 / 99.0,                99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamHeadroom,                             "Headroom",                                        "Head",      eSynthLibUnitIndexed,    0.0,           7.0, ALIKE_HEADROOM_DEFAULT,                             7, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamTails,                                "Tails",                                           "Tails",     eSynthLibUnitIndexed,    0.0,           1.0,                                1.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamStdWave,                              "OSC1 Wave",                                       "Wave",      eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamStdEdge,                              "OSC1 Wave Edge",                                  "Edge",      eSynthLibUnitGeneric,    0.0,          99.0,                                1.0,                99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamStdWaveLevel,                         "OSC1 Wave Level",                                 "Wave Lvl",  eSynthLibUnitGeneric,    0.0,          99.0,                                1.0,                99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamStdRampLevel,                         "OSC1 Triangle Level",                             "Tri Lvl",   eSynthLibUnitGeneric,    0.0,          99.0,                                0.0,                99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamStdWaveForm,                          "OSC1 Wave Form",                                  "Form",      eSynthLibUnitGeneric,  -99.0,          99.0,                                0.5,               198, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOsc1Mix,                              "OSC1 Mixer Level",                                "Mix",       eSynthLibUnitGeneric,    0.0,          99.0,                        80.0 / 99.0,                99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamFilterTrim,                           "Filter 1 Input Trim",                             "Trim",      eSynthLibUnitGeneric,    0.0,          99.0,                                1.0,                99, SYNTHLIB_MIDI_NONE,                                                                             0},
#include "z1ProgramParams.inc"
    {kZ1ParamAftertouch,                           "Aftertouch",                                      "AT",        eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0, SYNTHLIB_MIDI_AFTERTOUCH, SYNTHLIB_PARAM_PICKUP                                                  },
    {kZ1ParamFirstHostCc + 0,                      "Wheel 3 Up (CC#2)",                               "W3 Up",     eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                        2, SYNTHLIB_PARAM_PICKUP                                                  },
    {kZ1ParamFirstHostCc + 1,                      "Wheel 3 Down (CC#3)",                             "W3 Down",   eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                        3, SYNTHLIB_PARAM_PICKUP                                                  },
    {kZ1ParamFirstHostCc + 2,                      "Foot Pedal (CC#4)",                               "Pedal",     eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                        4, SYNTHLIB_PARAM_PICKUP                                                  },
    {kZ1ParamFirstHostCc + 3,                      "CC#5",                                            "CC5",       eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                        5, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamFirstHostCc + 4,                      "CC#8",                                            "CC8",       eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                        8, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamFirstHostCc + 5,                      "CC#9",                                            "CC9",       eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                        9, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamFirstHostCc + 6,                      "CC#12",                                           "CC12",      eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                       12, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamFirstHostCc + 7,                      "CC#13",                                           "CC13",      eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                       13, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamFirstHostCc + 8,                      "CC#14",                                           "CC14",      eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                       14, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamFirstHostCc + 9,                      "CC#15",                                           "CC15",      eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                       15, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamFirstHostCc + 10,                     "X-Y Pad X (CC#16)",                               "Pad X",     eSynthLibUnitGeneric,    0.0,           1.0,                       64.0 / 127.0,                 0,                       16, SYNTHLIB_PARAM_PICKUP                                                  },
    {kZ1ParamFirstHostCc + 11,                     "X-Y Pad Y (CC#17)",                               "Pad Y",     eSynthLibUnitGeneric,    0.0,           1.0,                       64.0 / 127.0,                 0,                       17, SYNTHLIB_PARAM_PICKUP                                                  },
    {kZ1ParamFirstHostCc + 12,                     "CC#18",                                           "CC18",      eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                       18, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamFirstHostCc + 13,                     "Knob 1 (CC#19)",                                  "Knob 1",    eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                       19, SYNTHLIB_PARAM_PICKUP                                                  },
    {kZ1ParamFirstHostCc + 14,                     "Knob 2 (CC#20)",                                  "Knob 2",    eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                       20, SYNTHLIB_PARAM_PICKUP                                                  },
    {kZ1ParamFirstHostCc + 15,                     "Knob 3 (CC#21)",                                  "Knob 3",    eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                       21, SYNTHLIB_PARAM_PICKUP                                                  },
    {kZ1ParamFirstHostCc + 16,                     "Knob 4 (CC#22)",                                  "Knob 4",    eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                       22, SYNTHLIB_PARAM_PICKUP                                                  },
    {kZ1ParamFirstHostCc + 17,                     "Knob 5 (CC#23)",                                  "Knob 5",    eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                       23, SYNTHLIB_PARAM_PICKUP                                                  },
    {kZ1ParamFirstHostCc + 18,                     "CC#24",                                           "CC24",      eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                       24, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamFirstHostCc + 19,                     "CC#25",                                           "CC25",      eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                       25, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamFirstHostCc + 20,                     "CC#26",                                           "CC26",      eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                       26, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamFirstHostCc + 21,                     "CC#27",                                           "CC27",      eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                       27, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamFirstHostCc + 22,                     "CC#28",                                           "CC28",      eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                       28, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamFirstHostCc + 23,                     "CC#29",                                           "CC29",      eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                       29, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamFirstHostCc + 24,                     "CC#30",                                           "CC30",      eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                       30, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamFirstHostCc + 25,                     "CC#31",                                           "CC31",      eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 0,                       31, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamArpOn,                                "Arpeggiator",                                     "Arp",       eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamArpPattern,                           "Arp Pattern",                                     "Pattern",   eSynthLibUnitIndexed,    0.0,          19.0,                                0.0,                19, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamArpOctave,                            "Arp Octave",                                      "Octave",    eSynthLibUnitGeneric,    1.0,           4.0,                                0.0,                 3, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamArpLatch,                             "Arp Latch",                                       "Latch",     eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamArpKeySync,                           "Arp Key Sync",                                    "Key Sync",  eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamArpVelKnob,                           "Arp Velocity Knob",                               "Vel Knob",  eSynthLibUnitGeneric, -127.0,         127.0,                                0.5,               254, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamArpGateKnob,                          "Arp Gate Knob",                                   "Gate Knob", eSynthLibUnitGeneric, -127.0,         127.0,                                0.5,               254, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamArpResolution,                        "Arp Resolution",                                  "Reso",      eSynthLibUnitIndexed,    0.0,           5.0,                                0.2,                 5, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamArpSort,                              "Arp Sort",                                        "Sort",      eSynthLibUnitIndexed,    0.0,           1.0,                                1.0,                 1, SYNTHLIB_MIDI_NONE,       LIST | SYNTHLIB_PARAM_NO_SAVE                                          },
    {kZ1ParamArpScanBottom,                        "Arp Scan Bottom",                                 "Bottom",    eSynthLibUnitGeneric,    0.0,         127.0,                                0.0,               127, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_NO_SAVE                                                 },
    {kZ1ParamArpScanTop,                           "Arp Scan Top",                                    "Top",       eSynthLibUnitGeneric,    0.0,         127.0,                                1.0,               127, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_NO_SAVE                                                 },
    {kZ1ParamArpVelocity,                          "Arp Velocity",                                    "Velocity",  eSynthLibUnitGeneric,    1.0,         129.0,                        127.0 / 128,               128, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_NO_SAVE                                                 },
    {kZ1ParamArpSwing,                             "Arp Swing",                                       "Swing",     eSynthLibUnitPercent,  -50.0,          50.0,                                0.5,               100, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_NO_SAVE                                                 },
    {kZ1ParamArpGate,                              "Arp Gate",                                        "Gate",      eSynthLibUnitGeneric,    0.0,         101.0,                         80.0 / 101,               101, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_NO_SAVE                                                 },
    {kZ1ParamArpLength,                            "Arp Pattern Length",                              "Length",    eSynthLibUnitGeneric,    1.0,          36.0,                                1.0,                35, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_NO_SAVE                                                 },
    {kZ1ParamArpType,                              "Arp Type",                                        "Type",      eSynthLibUnitIndexed,    0.0,           3.0,                                0.0,                 3, SYNTHLIB_MIDI_NONE,       LIST | SYNTHLIB_PARAM_NO_SAVE                                          },
    {kZ1ParamArpOctMotion,                         "Arp Octave Motion",                               "Oct Move",  eSynthLibUnitIndexed,    0.0,           3.0,                                0.0,                 3, SYNTHLIB_MIDI_NONE,       LIST | SYNTHLIB_PARAM_NO_SAVE                                          },
    {kZ1ParamArpStep,                              "Arp Step",                                        "Step",      eSynthLibUnitGeneric,    1.0,          36.0,                                0.0,                35, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_NO_SAVE                                                 },
    {kZ1ParamArpStepFlam,                          "Arp Step Flam",                                   "Flam",      eSynthLibUnitGeneric,  -99.0,          99.0,                                0.5,               198, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_NO_SAVE                                                 },
    {kZ1ParamArpStepVelocity,                      "Arp Step Velocity",                               "Step Vel",  eSynthLibUnitGeneric,    1.0,         128.0,                                1.0,               127, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_NO_SAVE                                                 },
    {kZ1ParamArpStepGate,                          "Arp Step Gate",                                   "Step Gate", eSynthLibUnitGeneric,    0.0,         101.0,                         80.0 / 101,               101, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_NO_SAVE                                                 },
    {kZ1ParamArpStepPitch,                         "Arp Step Pitch",                                  "Pitch",     eSynthLibUnitGeneric,  -48.0,          48.0,                                0.5,                96, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_NO_SAVE                                                 },
    {kZ1ParamStdSineLevel,                         "OSC1 Sine Level",                                 "Sine Lvl",  eSynthLibUnitGeneric,    0.0,          99.0,                                0.0,                99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamStd2SineLevel,                        "OSC2 Std.OSC Sine Level",                         "Sine Lvl",  eSynthLibUnitGeneric,    0.0,          99.0,                                0.0,                99, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamAmpStartFrom,                         "Amp Start",                                       "Amp Start", eSynthLibUnitIndexed,    0.0,           1.0,                                1.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
#include "z1OwnParams.inc"   // notes §33
#include "z1BlockParams.inc" // notes §23
    {kZ1ParamOsc1Type,                             "OSC1 Type",                                       "OSC1",      eSynthLibUnitIndexed,    0.0,          12.0,                                0.0,                12, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamOsc2Type,                             "OSC2 Type",                                       "OSC2",      eSynthLibUnitIndexed,    0.0,           8.0,                                0.0,                 8, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
#include "z1LateParams.inc"                                                                                                                                                                                                                                                                                                // notes §25
#include "z1BlockLateParams.inc"                                                                                                                                                                                                                                                                                           // notes §26
    {kZ1ParamSw1Function,                          "SW1 Function",                                    "SW1 Fn",    eSynthLibUnitIndexed,    0.0,           7.0,                                0.0,                 7, SYNTHLIB_MIDI_NONE,       LIST                                                                   }, // notes §27
    {kZ1ParamSw1Mode,                              "SW1 Mode",                                        "SW1 Mode",  eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamSw2Function,                          "SW2 Function",                                    "SW2 Fn",    eSynthLibUnitIndexed,    0.0,           7.0,                                0.0,                 7, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamSw2Mode,                              "SW2 Mode",                                        "SW2 Mode",  eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamFootSwFunction,                       "Foot SW Function",                                "FSW Fn",    eSynthLibUnitIndexed,    0.0,          12.0,                                0.0,                12, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamFootSwMode,                           "Foot SW Mode",                                    "FSW Mode",  eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamPedalFunction,                        "Pedal Function",                                  "Pedal Fn",  eSynthLibUnitIndexed,    0.0,           5.0,                                0.0,                 5, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamPadHold,                              "Pad Hold",                                        "Hold",      eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamSw1,                                  "SW1 (CC#80)",                                     "SW1",       eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1,                       80, LIST                                                                   },
    {kZ1ParamSw2,                                  "SW2 (CC#81)",                                     "SW2",       eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1,                       81, LIST                                                                   },
    {kZ1ParamFootSw,                               "Foot Switch (CC#82)",                             "Foot SW",   eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1,                       82, LIST                                                                   },
#include "z1BlockLate2Params.inc" // notes §29
    {kZ1ParamStdTriPhase,                          "OSC1 Triangle Phase Shift",                       "Tri Phase", eSynthLibUnitGeneric,  -99.0,          99.0,                                0.5,               198, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamStd2TriPhase,                         "OSC2 Std.OSC Triangle Phase Shift",               "Tri Phase", eSynthLibUnitGeneric,  -99.0,          99.0,                                0.5,               198, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1POsc1VPMOSCCarrierShapeType,               "OSC1 VPM OSC Carrier Wave Shape Type",            "Shp Type",  eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1POsc2VPMOSCCarrierShapeType,               "OSC2 VPM OSC Carrier Wave Shape Type",            "Shp Type",  eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamFxSend,                               "Effect Send",                                     "Send",      eSynthLibUnitGeneric,    0.0,         100.0,                                1.0,               100, SYNTHLIB_MIDI_NONE,                                                                             0}, // notes §32
    {kZ1ParamFxSendModSource,                      "Effect Send Mod Source",                          "Send Src",  eSynthLibUnitIndexed,    0.0,          48.0,                                0.0,                48, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamFxSendModIntensity,                   "Effect Send Mod Intensity",                       "Send Int",  eSynthLibUnitGeneric,  -99.0,          99.0,                                0.5,               198, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamFx1Type,                              "Effect1 Select",                                  "Effect 1",  eSynthLibUnitIndexed,    0.0,          14.0,                         6.0 / 14.0,                14, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamFx2Type,                              "Effect2 Select",                                  "Effect 2",  eSynthLibUnitIndexed,    0.0,          10.0,                         6.0 / 10.0,                10, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamMasterFxType,                         "Master Effect Select",                            "Master",    eSynthLibUnitIndexed,    0.0,           2.0,                                0.0,                 2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamFilterLink,                           "Filter Link",                                     "Link",      eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   }, // notes §34
    {kZ1ParamCcPortamento,                         "Portamento SW (CC#65)",                           "CC65",      eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 1,                       65, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         }, // notes §35
    {kZ1ParamCcSostenuto,                          "Sostenuto (CC#66)",                               "CC66",      eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 1,                       66, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamCcUnison,                             "Unison SW (CC#75)",                               "CC75",      eSynthLibUnitGeneric,    0.0,           1.0,                                0.0,                 1,                       75, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamCcMasterFx,                           "Master Fx Off/On (CC#92)",                        "CC92",      eSynthLibUnitGeneric,    0.0,           1.0,                                1.0,                 1,                       92, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamCcFx1,                                "Effect1 Off/On (CC#94)",                          "CC94",      eSynthLibUnitGeneric,    0.0,           1.0,                                1.0,                 1,                       94, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamCcFx2,                                "Effect2 Off/On (CC#95)",                          "CC95",      eSynthLibUnitGeneric,    0.0,           1.0,                                1.0,                 1,                       95, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamCcVolume,                             "Volume (CC#7)",                                   "CC7",       eSynthLibUnitGeneric,    0.0,           1.0,                                1.0,                 0,                        7, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1ParamCcExpression,                         "Expression (CC#11)",                              "CC11",      eSynthLibUnitGeneric,    0.0,           1.0,                                1.0,                 0,                       11, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kZ1POSC1WaveShapeBalanceModSource,            "OSC1 Wave Shape Balance Mod.Source",              "Bal Src",   eSynthLibUnitIndexed,    0.0,         134.0,                                0.0,               134, SYNTHLIB_MIDI_NONE,       LIST                                                                   }, // notes §36
    {kZ1POSC1WaveShapeBalanceModIntensity,         "OSC1 Wave Shape Balance Mod.Intensity",           "Bal Int",   eSynthLibUnitGeneric,  -99.0,          99.0,                                0.5,               198, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1POSC2WaveShapeBalanceModSource,            "OSC2 Wave Shape Balance Mod.Source",              "Bal Src",   eSynthLibUnitIndexed,    0.0,         134.0,                                0.0,               134, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1POSC2WaveShapeBalanceModIntensity,         "OSC2 Wave Shape Balance Mod.Intensity",           "Bal Int",   eSynthLibUnitGeneric,  -99.0,          99.0,                                0.5,               198, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1POsc1VPMOSCCarrierLevelMod2Source,         "OSC1 VPM OSC Carrier Level Mod2.Source",          "CarLv Src", eSynthLibUnitIndexed,    0.0,         134.0,                                0.0,               134, SYNTHLIB_MIDI_NONE,       LIST                                                                   }, // notes §37
    {kZ1POsc1VPMOSCCarrierLevelMod2Intensity,      "OSC1 VPM OSC Carrier Level Mod2.Intensity",       "CarLv Int", eSynthLibUnitGeneric,  -99.0,          99.0,                                0.5,               198, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1POsc1VPMOSCCarrierTableShapeMod2Source,    "OSC1 VPM OSC Carrier Table Shape Mod2.Source",    "Shape Src", eSynthLibUnitIndexed,    0.0,         134.0,                                0.0,               134, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1POsc1VPMOSCCarrierTableShapeMod2Intensity, "OSC1 VPM OSC Carrier Table Shape Mod2.Intensity", "Shape Int", eSynthLibUnitGeneric,  -99.0,          99.0,                                0.5,               198, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1POsc1VPMOSCModulatorPitchMod2Source,       "OSC1 VPM OSC Modulator Pitch Mod2.Source",        "Freq Src",  eSynthLibUnitIndexed,    0.0,         134.0,                                0.0,               134, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1POsc1VPMOSCModulatorPitchMod2Intensity,    "OSC1 VPM OSC Modulator Pitch Mod2.Intensity",     "Freq Int",  eSynthLibUnitGeneric,  -99.0,          99.0,                                0.5,               198, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1POsc1VPMOSCModulatorLevelMod2Source,       "OSC1 VPM OSC Modulator Level Mod2.Source",        "ModLv Src", eSynthLibUnitIndexed,    0.0,         134.0,                                0.0,               134, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1POsc1VPMOSCModulatorLevelMod2Intensity,    "OSC1 VPM OSC Modulator Level Mod2.Intensity",     "ModLv Int", eSynthLibUnitGeneric,  -99.0,          99.0,                                0.5,               198, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1POsc2VPMOSCCarrierLevelMod2Source,         "OSC2 VPM OSC Carrier Level Mod2.Source",          "CarLv Src", eSynthLibUnitIndexed,    0.0,         134.0,                                0.0,               134, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1POsc2VPMOSCCarrierLevelMod2Intensity,      "OSC2 VPM OSC Carrier Level Mod2.Intensity",       "CarLv Int", eSynthLibUnitGeneric,  -99.0,          99.0,                                0.5,               198, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1POsc2VPMOSCCarrierTableShapeMod2Source,    "OSC2 VPM OSC Carrier Table Shape Mod2.Source",    "Shape Src", eSynthLibUnitIndexed,    0.0,         134.0,                                0.0,               134, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1POsc2VPMOSCCarrierTableShapeMod2Intensity, "OSC2 VPM OSC Carrier Table Shape Mod2.Intensity", "Shape Int", eSynthLibUnitGeneric,  -99.0,          99.0,                                0.5,               198, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1POsc2VPMOSCModulatorPitchMod2Source,       "OSC2 VPM OSC Modulator Pitch Mod2.Source",        "Freq Src",  eSynthLibUnitIndexed,    0.0,         134.0,                                0.0,               134, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1POsc2VPMOSCModulatorPitchMod2Intensity,    "OSC2 VPM OSC Modulator Pitch Mod2.Intensity",     "Freq Int",  eSynthLibUnitGeneric,  -99.0,          99.0,                                0.5,               198, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1POsc2VPMOSCModulatorLevelMod2Source,       "OSC2 VPM OSC Modulator Level Mod2.Source",        "ModLv Src", eSynthLibUnitIndexed,    0.0,         134.0,                                0.0,               134, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1POsc2VPMOSCModulatorLevelMod2Intensity,    "OSC2 VPM OSC Modulator Level Mod2.Intensity",     "ModLv Int", eSynthLibUnitGeneric,  -99.0,          99.0,                                0.5,               198, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1POsc1ReedOSCPressureMod2Source,            "OSC1 Reed OSC Pressure Mod2.Source",              "Prs2 Src",  eSynthLibUnitIndexed,    0.0,         134.0,                                0.0,               134, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1POsc1ReedOSCPressureMod2Intensity,         "OSC1 Reed OSC Pressure Mod2.Intensity",           "Prs2 Int",  eSynthLibUnitGeneric,  -99.0,          99.0,                                0.5,               198, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1POsc1BrassOSCPressureMod2Source,           "OSC1 Brass OSC Pressure Mod2.Source",             "Prs2 Src",  eSynthLibUnitIndexed,    0.0,         134.0,                                0.0,               134, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1POsc1BrassOSCPressureMod2Intensity,        "OSC1 Brass OSC Pressure Mod2.Intensity",          "Prs2 Int",  eSynthLibUnitGeneric,  -99.0,          99.0,                                0.5,               198, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamRetriggerController,                  "Retrigger Controller",                            "Retrig",    eSynthLibUnitIndexed,    0.0,         134.0,                                0.0,               134, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamRetriggerThreshold,                   "Retrigger Control Threshold",                     "Retr Thr",  eSynthLibUnitGeneric,    1.0,         127.0,                         63.0 / 126,               126, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamOscReset,                             "Osc Reset",                                       "Osc Reset", eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamArpKeyboard,                          "Arp Keyboard",                                    "Keyboard",  eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamArpAuto,                              "Arp From Program",                                "Prog Arp",  eSynthLibUnitIndexed,    0.0,           1.0,                                1.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamArpTone0 + 0,                         "Arp Step Tone 0",                                 "Tone 0",    eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST | SYNTHLIB_PARAM_NO_SAVE                                          },
    {kZ1ParamArpTone0 + 1,                         "Arp Step Tone 1",                                 "Tone 1",    eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST | SYNTHLIB_PARAM_NO_SAVE                                          },
    {kZ1ParamArpTone0 + 2,                         "Arp Step Tone 2",                                 "Tone 2",    eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST | SYNTHLIB_PARAM_NO_SAVE                                          },
    {kZ1ParamArpTone0 + 3,                         "Arp Step Tone 3",                                 "Tone 3",    eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST | SYNTHLIB_PARAM_NO_SAVE                                          },
    {kZ1ParamArpTone0 + 4,                         "Arp Step Tone 4",                                 "Tone 4",    eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST | SYNTHLIB_PARAM_NO_SAVE                                          },
    {kZ1ParamArpTone0 + 5,                         "Arp Step Tone 5",                                 "Tone 5",    eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST | SYNTHLIB_PARAM_NO_SAVE                                          },
    {kZ1ParamArpTone0 + 6,                         "Arp Step Tone 6",                                 "Tone 6",    eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST | SYNTHLIB_PARAM_NO_SAVE                                          },
    {kZ1ParamArpTone0 + 7,                         "Arp Step Tone 7",                                 "Tone 7",    eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST | SYNTHLIB_PARAM_NO_SAVE                                          },
    {kZ1ParamArpTone0 + 8,                         "Arp Step Tone 8",                                 "Tone 8",    eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST | SYNTHLIB_PARAM_NO_SAVE                                          },
    {kZ1ParamArpTone0 + 9,                         "Arp Step Tone 9",                                 "Tone 9",    eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST | SYNTHLIB_PARAM_NO_SAVE                                          },
    {kZ1ParamArpTiming,                            "Arp Timing",                                      "Timing",    eSynthLibUnitIndexed,    0.0,           3.0,                                0.0,                 3, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamMasterTune,                           "Master Tune",                                     "Tune",      eSynthLibUnitGeneric,  420.0,         460.0,                                0.5,                40, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamUserScale0 + 0,                       "User Scale C",                                    "C",         eSynthLibUnitGeneric, -100.0,         100.0,                                0.5,               200, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamUserScale0 + 1,                       "User Scale C#",                                   "C#",        eSynthLibUnitGeneric, -100.0,         100.0,                                0.5,               200, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamUserScale0 + 2,                       "User Scale D",                                    "D",         eSynthLibUnitGeneric, -100.0,         100.0,                                0.5,               200, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamUserScale0 + 3,                       "User Scale D#",                                   "D#",        eSynthLibUnitGeneric, -100.0,         100.0,                                0.5,               200, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamUserScale0 + 4,                       "User Scale E",                                    "E",         eSynthLibUnitGeneric, -100.0,         100.0,                                0.5,               200, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamUserScale0 + 5,                       "User Scale F",                                    "F",         eSynthLibUnitGeneric, -100.0,         100.0,                                0.5,               200, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamUserScale0 + 6,                       "User Scale F#",                                   "F#",        eSynthLibUnitGeneric, -100.0,         100.0,                                0.5,               200, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamUserScale0 + 7,                       "User Scale G",                                    "G",         eSynthLibUnitGeneric, -100.0,         100.0,                                0.5,               200, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamUserScale0 + 8,                       "User Scale G#",                                   "G#",        eSynthLibUnitGeneric, -100.0,         100.0,                                0.5,               200, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamUserScale0 + 9,                       "User Scale A",                                    "A",         eSynthLibUnitGeneric, -100.0,         100.0,                                0.5,               200, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamUserScale0 + 10,                      "User Scale A#",                                   "A#",        eSynthLibUnitGeneric, -100.0,         100.0,                                0.5,               200, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamUserScale0 + 11,                      "User Scale B",                                    "B",         eSynthLibUnitGeneric, -100.0,         100.0,                                0.5,               200, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kZ1ParamHwEngine,                              "Plug-in Engine",                                 "Engine",    eSynthLibUnitIndexed,    0.0,           1.0,                                1.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kZ1ParamHwNotes,                               "Notes to Hardware",                                "Notes",     eSynthLibUnitIndexed,    0.0,           1.0,                                0.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
};

// notes §23
const tZ1BlockField      gZ1BlockFields[]   = {
#include "z1BlockFields.inc"
};
const uint32_t           gZ1BlockFieldCount = sizeof(gZ1BlockFields) / sizeof(gZ1BlockFields[0]);


#define COUNT(table)    (sizeof(table) / sizeof((table)[0]))   // ../Docs/panel-layout.md: never a count by hand

static const char *const kShapes[]          = {"SAW", "SQUARE", "DOUBLE"};
static const char *const kFilters[]         = {"THRU", "LPF", "HPF", "BPF", "BRF", "2BPF"};                          // filter notes §3
static const char *const kSlopes[]          = {"12", "18", "24"};

static const tZ1Control  kOsc1[]            = {
    {kZ1ParamOscShape,     "Shape",  eSynthLibControlChoice,   2,   0.0, 1.0, NULL, kShapes, {0, 0, 0}},
    {kZ1ParamOsc1Octave,   "Octave", eSynthLibControlDial,     4,  -2.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kZ1ParamOsc1Semitone, "Semi",   eSynthLibControlDial,    24, -12.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kZ1ParamOsc1Fine,     "Fine",   eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kZ1ParamPulseWidth,   "Width",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kZ1ParamOscSoften,    "Soften", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kZ1ParamOscLevel,     "Level",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,    {0, 0, 0}},
};
static const tZ1Control  kOsc2[]            = {
    {kZ1ParamOsc2Shape,    "Shape",  eSynthLibControlChoice,   2,   0.0, 1.0, NULL, kShapes, {0, 0, 0}},
    {kZ1ParamOsc2Octave,   "Octave", eSynthLibControlDial,     4,  -2.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kZ1ParamOsc2Semitone, "Semi",   eSynthLibControlDial,    24, -12.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kZ1ParamOsc2Fine,     "Fine",   eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kZ1ParamOsc2Width,    "Width",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kZ1ParamOsc2Soften,   "Soften", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kZ1ParamOsc2Level,    "Level",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,    {0, 0, 0}},
};
static const char *const kFmOnOff[]         = {"OFF", "ON"};
static const tZ1Control  kOsc3[]            = {
    {kZ1ParamOsc3Shape,    "Shape",  eSynthLibControlChoice,   2,   0.0, 1.0, NULL, kShapes,  {0, 0, 0}},
    {kZ1ParamOsc3Octave,   "Octave", eSynthLibControlDial,     4,  -2.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kZ1ParamOsc3Semitone, "Semi",   eSynthLibControlDial,    24, -12.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kZ1ParamOsc3Fine,     "Fine",   eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kZ1ParamOsc3Width,    "Width",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kZ1ParamOsc3Soften,   "Soften", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kZ1ParamOsc3Level,    "Level",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kZ1ParamFm13,         "FM 1x3", eSynthLibControlChoice,   1,   0.0, 1.0, NULL, kFmOnOff, {0, 0, 0}},   // z1Voices notes §18: Osc 3 is what they modulate
    {kZ1ParamFm23,         "FM 2x3", eSynthLibControlChoice,   1,   0.0, 1.0, NULL, kFmOnOff, {0, 0, 0}},
    {kZ1ParamFmNoise,      "FM Nse", eSynthLibControlChoice,   1,   0.0, 1.0, NULL, kFmOnOff, {0, 0, 0}},
};
static const tZ1Control  kFilter[]          = {
    {kZ1ParamFilterTrim,  "Trim",    eSynthLibControlDial,    99, 0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kZ1ParamCutoff,      "Cutoff",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kZ1ParamResonance,   "Reso",    eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kZ1ParamFilterType,  "Type",    eSynthLibControlChoice,   5, 0.0, 1.0, NULL, kFilters, {0, 0, 0}},
    {kZ1ParamFilterSlope, "Slope",   eSynthLibControlChoice,   2, 0.0, 1.0, NULL, kSlopes,  {0, 0, 0}},
    {kZ1ParamFilterDrive, "Drive",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kZ1ParamFilterQ,     "Q Norm",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kZ1ParamOscsBypass,  "Osc Byp", eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kFmOnOff, {0, 0, 0}},
};
static const tZ1Control  kAmpEnv[]          = {
    {kZ1ParamAmpAttack,      "Attack",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kZ1ParamAmpDecay,       "Decay",   eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kZ1ParamAmpSustain,     "Sustain", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kZ1ParamAmpSustainTime, "Time",    eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kZ1ParamAmpSustainRate, "Rate",    eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kZ1ParamAmpRelease,     "Release", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kZ1ParamAmpVelocity,    "Vel",     eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,     {0, 0, 0}},
    {kZ1ParamOneShot,        "1 Shot",  eSynthLibControlChoice,   1,   0.0, 1.0, NULL, kFmOnOff, {0, 0, 0}},
};
static const tZ1Control  kAmp[]             = {
    {kZ1ParamVolume, "Prog Level", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamMaster, "Master",     eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const char *const kPolyModes[]       = {"Poly", "Mono"};
static const char *const kEnvTriggers[]     = {"Retrigger", "Legato"};
static const char *const kArithmetic[]      = {"FLOAT", "FIXED"};
static const char *const kAntiAlias[]       = {"OFF", "ON"};
static const char *const kHeadroom[]        = {"-30 DB", "-24 DB", "-18 DB", "-12 DB", "-9 DB", "-6 DB", "-3 DB", "0 DB"}; // SynthLib synthlibHeadroom.h notes §1
static const char *const kSameNote[]        = {"STACK", "PIANO"};
static const char *const kVpmShapeType[]    = {"TYPE1", "TYPE2"};                                                          // notes §31
static const char *const kAmpStart[]        = {"ZERO", "CURRENT"};                                                         // voices notes §48
static const tZ1Control  kVoices[]          = {
    {kZ1ParamMasterTune,   "Tune",       eSynthLibControlDial,                  40, 420.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kZ1ParamVoiceLimit,   "Voices",     eSynthLibControlDial,   Z1_MAX_VOICES - 1,   1.0, 1.0, NULL, NULL,        {0, 0, 0}}, // ../Docs/panel-layout.md
    {kZ1ParamSameNote,     "Same Note",  eSynthLibControlChoice,                 1,   0.0, 1.0, NULL, kSameNote,   {0, 0, 0}},
    {kZ1ParamAntiAlias,    "Anti-alias", eSynthLibControlChoice,                 1,   0.0, 1.0, NULL, kAntiAlias,  {0, 0, 0}},
    {kZ1ParamArithmetic,   "Maths",      eSynthLibControlChoice,                 1,   0.0, 1.0, NULL, kArithmetic, {0, 0, 0}},
    {kZ1ParamHeadroom,     "Headroom",   eSynthLibControlDial,                   7,   0.0, 1.0, NULL, kHeadroom,   {0, 0, 0}},
    {kZ1ParamOscReset,     "Osc Reset",  eSynthLibControlChoice,                 1,   0.0, 1.0, NULL, kAntiAlias,  {0, 0, 0}}, // voices notes §70
    {kZ1ParamTails,        "Tails",      eSynthLibControlChoice,                 1,   0.0, 1.0, NULL, kAntiAlias,  {0, 0, 0}},
    {kZ1ParamAmpStartFrom, "Amp Start",  eSynthLibControlChoice,                 1,   0.0, 1.0, NULL, kAmpStart,   {0, 0, 0}},
};
static const tZ1Control  kUserScale[]       = { // voices notes §39
    {kZ1ParamUserScale0 + 0,  "C",  eSynthLibControlDial, 200, -100.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamUserScale0 + 1,  "C#", eSynthLibControlDial, 200, -100.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamUserScale0 + 2,  "D",  eSynthLibControlDial, 200, -100.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamUserScale0 + 3,  "D#", eSynthLibControlDial, 200, -100.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamUserScale0 + 4,  "E",  eSynthLibControlDial, 200, -100.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamUserScale0 + 5,  "F",  eSynthLibControlDial, 200, -100.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamUserScale0 + 6,  "F#", eSynthLibControlDial, 200, -100.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamUserScale0 + 7,  "G",  eSynthLibControlDial, 200, -100.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamUserScale0 + 8,  "G#", eSynthLibControlDial, 200, -100.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamUserScale0 + 9,  "A",  eSynthLibControlDial, 200, -100.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamUserScale0 + 10, "A#", eSynthLibControlDial, 200, -100.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamUserScale0 + 11, "B",  eSynthLibControlDial, 200, -100.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control  kPlay[]            = {
    {kZ1ParamPolyMode,   "Mode",    eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kPolyModes,   {0, 0, 0}},
    {kZ1ParamEnvTrigger, "Trigger", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kEnvTriggers, {0, 0, 0}},
};
static const tZ1Control  kMixer[]           = {
    {kZ1ParamNoiseLevel,  "Noise",  eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamNoiseSoften, "Soften", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamRing13,      "1x3",    eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamRing23,      "2x3",    eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const char *const kChorusTypes[]     = {"QUAD", "CHORUS", "PHASER"};
static const char *const kOffOn[]           = {"OFF", "ON"};
static const char *const kChannels[]        = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"};
static const tZ1Control  kChorus[]          = {
    {kZ1ParamChorusType,     "Type",  eSynthLibControlChoice,   2,   0.0, 1.0, NULL, kChorusTypes, {0, 0, 0}},
    {kZ1ParamChorusSend,     "Send",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kZ1ParamChorusSpeed,    "Speed", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kZ1ParamChorusDepth,    "Depth", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kZ1ParamChorusFeedback, "Fback", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,         {0, 0, 0}},
};
static const char *const kDelayRatios[]     = {"1:1", "1:.75", ".75:1", "1:.66", ".66:1", "1:.5", ".5:1", "1:.33", ".33:1", "1:.25", ".25:1", "1:OFF", "OFF:1"};
static const char *const kDelaySyncs[]      = {"OFF", "32 T", "32", "16 T", "16", "8 T", "16 .", "8", "4 T", "8 .", "4", "2 T", "4 .", "2", "1B T", "2 .", "1B", "2B T", "1B .", "2B", "4B T", "3B", "5B T", "4B", "3B .", "7B T", "5B", "8B T", "6B", "7B", "5B .", "8B", "6B .", "7B .", "8B ."};
static const tZ1Control  kDelay[]           = {
    {kZ1ParamDelaySync,     "Sync",  eSynthLibControlChoice,  34, 0.0, 1.0, NULL, kDelaySyncs,  {0, 0, 0}},
    {kZ1ParamDelayRatio,    "Ratio", eSynthLibControlChoice,  12, 0.0, 1.0, NULL, kDelayRatios, {0, 0, 0}},
    {kZ1ParamDelaySend,     "Send",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kZ1ParamDelayTime,     "Time",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kZ1ParamDelayFeedback, "Fback", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kZ1ParamDelayDamp,     "Damp",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kZ1ParamDelayWidth,    "Width", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
};
static const char *const kReverbTypes[]     = {"GATE REV", "GATE RISE", "GATE GENT", "GATE FALL", "DRY CHMB", "ECHO CHMB", "SMALL RM", "BIG RM", "MEDIUM 1", "MEDIUM 2", "M PLATE 1", "M PLATE 2", "LARGE 1", "LARGE 2", "L PLATE 1", "L PLATE 2"};
static const tZ1Control  kReverb[]          = {
    {kZ1ParamReverbType,  "Type",  eSynthLibControlChoice,  15, 0.0, 1.0, NULL, kReverbTypes, {0, 0, 0}},
    {kZ1ParamReverbSend,  "Send",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kZ1ParamReverbDecay, "Decay", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kZ1ParamReverbDamp,  "Damp",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
};
static const char *const kOrders[]          = {"D+R+C", "D>R>C", "D>C>R", "R>D>C", "R>C>D", "C>D>R", "C>R>D", "D+[R>C]", "D+[C>R]", "R+[D>C]", "R+[C>D]", "C+[D>R]", "C+[R>D]", "D>[R+C]", "R>[D+C]", "C>[D+R]", "[R+C]>D", "[D+C]>R", "[D+R]>C"};
static const tZ1Control  kDrive[]           = {
    {kZ1ParamDistLevel,  "Level",  eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamDistComp,   "Comp",   eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamDistOutput, "Output", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control  kEq[]              = {
    {kZ1ParamEqBass,   "Bass",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamEqTreble, "Treble", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control  kEffectsMain[]     = {
    {kZ1ParamEffectsOrder, "Order", eSynthLibControlChoice,  18, 0.0, 1.0, NULL, kOrders, {0, 0, 0}},
    {kZ1ParamEffectsDry,   "Dry",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,    {0, 0, 0}},
};
#define COLOUR_CHORUS      {0.30, 0.70, 0.85}
#define COLOUR_DELAY       {0.85, 0.65, 0.30}
#define COLOUR_REVERB      {0.55, 0.45, 0.85}
#define COLOUR_DRIVE       {0.90, 0.40, 0.30}
#define COLOUR_EQ          {0.50, 0.75, 0.40}
// Draw notes §17: the amp EG as drawn - Start, Attack to its level, Decay to the Break Point, Slope to Sustain, Release
#define ENV_MAX_SECONDS    (30.0)
#define ENV_RATE           (48000.0)   // only to turn samples into seconds
static const tEnvStage   kAmpEgStages[]     = {
    {kZ1ParamAmpAttack,  kZ1ParamAmpAttackLevel, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kZ1ParamAmpDecay,   kZ1ParamAmpBreak,       0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kZ1ParamAmpSlope,   kZ1ParamAmpSustain,     0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {SYNTHLIB_ENV_NONE,  kZ1ParamAmpSustain,     0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kZ1ParamAmpRelease, SYNTHLIB_ENV_NONE,      0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
};
static const tEnvelope   kAmpEgShape        = {kAmpEgStages, sizeof(kAmpEgStages) / sizeof(kAmpEgStages[0]), 0.0, ENV_MAX_SECONDS, kZ1ParamAmpStart};

double z1_env_view_seconds(uint32_t paramId, double normalized, void * user) {
    double     dial = round(normalized * 99.0);
    tZ1EgShape shape;

    (void)user;
    z1_eg_shape(0.0, dial, 0.0, dial, 0.0, dial, 0.0, dial, ENV_RATE, &shape);

    switch (paramId) {
        case kZ1ParamAmpAttack:
            return shape.attack / ENV_RATE;

        case kZ1ParamAmpDecay:
            return shape.decay / ENV_RATE;

        case kZ1ParamAmpSlope:
            return shape.slope / ENV_RATE;

        default:
            return shape.release / ENV_RATE;
    }
}

double z1_env_view_level(uint32_t paramId, double normalized, void * user) {
    tZ1EgShape shape;
    double     dial = round(normalized * 99.0);

    (void)paramId;
    (void)user;
    z1_eg_shape(dial, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, ENV_RATE, &shape);
    return shape.start;   // every level is the dial over 99
}

static const tZ1Section  kEffectsPage[]     = {
    {"CHORUS", COLOUR_CHORUS,      kChorus,      COUNT(kChorus),      .envelope = NULL},
    {"DELAY",  COLOUR_DELAY,       kDelay,       COUNT(kDelay),       .envelope = NULL},
    {"REVERB", COLOUR_REVERB,      kReverb,      COUNT(kReverb),      .envelope = NULL},
    {"DRIVE",  COLOUR_DRIVE,       kDrive,       COUNT(kDrive),       .envelope = NULL},
    {"EQ",     COLOUR_EQ,          kEq,          COUNT(kEq),          .envelope = NULL},
    {"OUTPUT", RGB_SECTION_OUTPUT, kEffectsMain, COUNT(kEffectsMain), .envelope = NULL},
};
static const char *const kFxBypass[]        = {"On", "Bypass"};
static const tZ1Control  kGlobalFx[]        = {
    {kZ1ParamEffectsBypass, "Effects", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kFxBypass, {0, 0, 0}},
};
static const char *const kGlideStyles[]     = {"PORTA", "GLISS"};
static const char *const kGlideCurves[]     = {"LINEAR", "EXP"};
static const char *const kGlideTypes[]      = {"NORMAL", "AUTO", "2 DOWN", "2 UP", "5 DOWN", "5 UP", "7 DOWN", "7 UP", "12 DOWN", "12 UP"};
static const tZ1Control  kGlide[]           = {
    {kZ1ParamGlideTime,  "Time",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kZ1ParamGlideStyle, "Style", eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kGlideStyles, {0, 0, 0}},
    {kZ1ParamGlideCurve, "Curve", eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kGlideCurves, {0, 0, 0}},
    {kZ1ParamGlideType,  "Type",  eSynthLibControlChoice,   9, 0.0, 1.0, NULL, kGlideTypes,  {0, 0, 0}},
};
#define COLOUR_OSC_1    {0.30, 0.55, 0.85}
#define COLOUR_MIXER    {0.30, 0.62, 0.72}
#define COLOUR_OSC_2    {0.30, 0.70, 0.60}
#define COLOUR_OSC_3    {0.85, 0.55, 0.30}
static const tZ1Section  kOscillatorsPage[] = {
    {"OSC 1", COLOUR_OSC_1,     kOsc1,  COUNT(kOsc1),  .envelope = NULL},
    {"MIXER", COLOUR_MIXER,     kMixer, COUNT(kMixer), .envelope = NULL},
    {"OSC 2", COLOUR_OSC_2,     kOsc2,  COUNT(kOsc2),  .envelope = NULL},
    {"GLIDE", RGB_SECTION_PLAY, kGlide, COUNT(kGlide), .envelope = NULL},
    {"OSC 3", COLOUR_OSC_3,     kOsc3,  COUNT(kOsc3),  .envelope = NULL},
};
static const tZ1Section  kFilterPage[]      = {
    {"FILTER", {0.90, 0.55, 0.20}, kFilter, COUNT(kFilter), .envelope = NULL},
};
static const tZ1Control  kEnv2[]            = {
    {kZ1ParamEnv2Attack,      "Attack",  eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamEnv2Decay,       "Decay",   eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamEnv2Sustain,     "Sustain", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamEnv2SustainTime, "Time",    eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamEnv2SustainRate, "Rate",    eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamEnv2Release,     "Release", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamEnv2Velocity,    "Vel",     eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamEnv2Cutoff,      "Cutoff",  eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control  kEnv3[]            = {
    {kZ1ParamEnv3Attack,      "Attack",  eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamEnv3Decay,       "Decay",   eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamEnv3Sustain,     "Sustain", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamEnv3SustainTime, "Time",    eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamEnv3SustainRate, "Rate",    eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamEnv3Release,     "Release", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamEnv3Velocity,    "Vel",     eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamEnv3Cutoff,      "Cutoff",  eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Section  kAmpPage[]         = {
    {"OUTPUT", RGB_SECTION_OUTPUT, kAmp, COUNT(kAmp), .envelope = NULL},
};
static const tZ1Section  kEnvelopesPage[]   = {
    {"AMP ENV", {0.85, 0.75, 0.25}, kAmpEnv, COUNT(kAmpEnv), .envelope = NULL},
    {"ENV 2",   {0.90, 0.55, 0.20}, kEnv2,   COUNT(kEnv2),   .envelope = NULL},
    {"ENV 3",   {0.70, 0.45, 0.80}, kEnv3,   COUNT(kEnv3),   .envelope = NULL},
};
static const char *const kLfoShapes[]       = {"Square", "Saw", "Triangle", "S+H"};
static const char *const kLfoRanges[]       = {"x1", "x10", "x100"};
static const char *const kLfoTriggers[]     = {"Free", "Key"};
static const char *const kLfoFades[]        = {"In", "Out"};
#define LFO_CONTROLS(n)    {                                                                                         \
       {kZ1ParamLfo ## n ## Shape, "Shape", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kLfoShapes, {0, 0, 0}},       \
       {kZ1ParamLfo ## n ## Speed, "Speed", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},             \
       {kZ1ParamLfo ## n ## Range, "Range", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kLfoRanges, {0, 0, 0}},       \
       {kZ1ParamLfo ## n ## Delay, "Delay", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},             \
       {kZ1ParamLfo ## n ## Fade, "Fade", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kLfoFades, {0, 0, 0}},          \
       {kZ1ParamLfo ## n ## Offset, "Offset", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},           \
       {kZ1ParamLfo ## n ## Trigger, "Trigger", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kLfoTriggers, {0, 0, 0}}, \
       {kZ1ParamLfo ## n ## Cutoff, "Cutoff", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},         \
}
static const tZ1Control  kLfo1[]            = LFO_CONTROLS(1);
static const tZ1Control  kLfo2[]            = LFO_CONTROLS(2);
static const tZ1Section  kLfoPage[]         = {
    {"LFO 1", {0.80, 0.55, 0.85}, kLfo1, COUNT(kLfo1), .envelope = NULL},
    {"LFO 2", {0.55, 0.80, 0.85}, kLfo2, COUNT(kLfo2), .envelope = NULL},
};
static const tZ1Control  kBendWheel[]       = {
    {kZ1ParamPitchBend, "Bend",  eSynthLibControlDial, 16383, -8192.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamModWheel,  "Wheel", eSynthLibControlDial,   127,     0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control  kBendRange[]       = {
    {kZ1ParamOsc1BendRange, "Osc 1", eSynthLibControlDial, 24, -12.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamOsc2BendRange, "Osc 2", eSynthLibControlDial, 24, -12.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamOsc3BendRange, "Osc 3", eSynthLibControlDial, 24, -12.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control  kWheelPitch[]      = {
    {kZ1ParamOsc1WheelPitch, "Osc 1", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamOsc2WheelPitch, "Osc 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamOsc3WheelPitch, "Osc 3", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control  kWheelLevel[]      = {
    {kZ1ParamOsc1WheelLevel,   "Osc 1", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamOsc2WheelLevel,   "Osc 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamOsc3WheelLevel,   "Osc 3", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamRing13WheelLevel, "1x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamRing23WheelLevel, "2x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamNoiseWheelLevel,  "Noise", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control  kWheelFilter[]     = {
    {kZ1ParamWheelCutoff,    "Cutoff", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamWheelResonance, "Res",    eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
#define COLOUR_BEND_RANGE      {0.30, 0.55, 0.85}
#define COLOUR_WHEEL_PITCH     {0.30, 0.70, 0.60}
#define COLOUR_WHEEL_LEVEL     {0.85, 0.55, 0.30}
#define COLOUR_WHEEL_FILTER    {0.90, 0.55, 0.20}
static const tZ1Section  kWheelPage[]       = {
    {"BEND / WHEEL", RGB_SECTION_CONTROL, kBendWheel,   COUNT(kBendWheel),   .envelope = NULL},
    {"BEND RANGE",   COLOUR_BEND_RANGE,   kBendRange,   COUNT(kBendRange),   .envelope = NULL},
    {"WHEEL PITCH",  COLOUR_WHEEL_PITCH,  kWheelPitch,  COUNT(kWheelPitch),  .envelope = NULL},
    {"WHEEL LEVEL",  COLOUR_WHEEL_LEVEL,  kWheelLevel,  COUNT(kWheelLevel),  .envelope = NULL},
    {"WHEEL FILTER", COLOUR_WHEEL_FILTER, kWheelFilter, COUNT(kWheelFilter), .envelope = NULL},
};
static const tZ1Control  kEnv2Level[]       = {
    {kZ1ParamOsc1Env2Level,   "Osc 1", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamOsc2Env2Level,   "Osc 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamOsc3Env2Level,   "Osc 3", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamRing13Env2Level, "1x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamRing23Env2Level, "2x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamNoiseEnv2Level,  "Noise", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control  kEnv3Level[]       = {
    {kZ1ParamOsc1Env3Level,   "Osc 1", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamOsc2Env3Level,   "Osc 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamOsc3Env3Level,   "Osc 3", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamRing13Env3Level, "1x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamRing23Env3Level, "2x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamNoiseEnv3Level,  "Noise", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control  kLfo1Level[]       = {
    {kZ1ParamOsc1Lfo1Level,   "Osc 1", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamOsc2Lfo1Level,   "Osc 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamOsc3Lfo1Level,   "Osc 3", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamRing13Lfo1Level, "1x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamRing23Lfo1Level, "2x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamNoiseLfo1Level,  "Noise", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control  kLfo2Level[]       = {
    {kZ1ParamOsc1Lfo2Level,   "Osc 1", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamOsc2Lfo2Level,   "Osc 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamOsc3Lfo2Level,   "Osc 3", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamRing13Lfo2Level, "1x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamRing23Lfo2Level, "2x3",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamNoiseLfo2Level,  "Noise", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Section  kLevelsPage[]      = {
    {"Env 2 TO LEVEL", {0.90, 0.55, 0.20}, kEnv2Level, COUNT(kEnv2Level), .envelope = NULL},
    {"Env 3 TO LEVEL", {0.70, 0.45, 0.80}, kEnv3Level, COUNT(kEnv3Level), .envelope = NULL},
    {"LFO 1 TO LEVEL", {0.30, 0.70, 0.60}, kLfo1Level, COUNT(kLfo1Level), .envelope = NULL},
    {"LFO 2 TO LEVEL", {0.30, 0.55, 0.85}, kLfo2Level, COUNT(kLfo2Level), .envelope = NULL},
};
static const tZ1Control  kHardware[]        = {
    {kZ1ParamHwLink,   "Link",    eSynthLibControlChoice,  1, 0.0, 1.0, NULL, kOffOn,    {0, 0, 0}},
    {kZ1ParamHwEngine,   "Engine",  eSynthLibControlChoice,  1, 0.0, 1.0, NULL, kOffOn,    {0, 0, 0}},
    {kZ1ParamHwNotes,   "Notes",  eSynthLibControlChoice,  1, 0.0, 1.0, NULL, kOffOn,    {0, 0, 0}},
    {kZ1ParamHwDevice, "Channel", eSynthLibControlChoice, 15, 0.0, 1.0, NULL, kChannels, {0, 0, 0}},     // z1Hardware notes §2
};
static const tZ1Control  kPan[]             = {
    {kZ1ParamPan,        "Pan",     eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,   {0, 0, 0}},
    {kZ1ParamPanSpeed,   "Speed",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,   {0, 0, 0}},
    {kZ1ParamPanDepth,   "Depth",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,   {0, 0, 0}},
    {kZ1ParamPanEffects, "Effects", eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}},
};
#define COLOUR_EFFECTS    {0.65, 0.55, 0.85}
static const char *const kOsc1Shapes[]      = {"SAW", "PULSE"};
static const tZ1Control  kWheels[]          = {                         // notes §21
    {kZ1ParamModWheel,   "Wheel 2", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamWheel3Up,   "W3 Up",   eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamWheel3Down, "W3 Down", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const char *const kOffOnUpper[]      = {"OFF", "ON"};
static const char *const kLatch[]           = {"LATCH", "UNLATCH"};
static const char *const kSw1Functions[]    = {"MOD.SW1", "MASTER FX OFF/ON", "EFFECT1 OFF/ON", "EFFECT2 OFF/ON", "OCTAVE UP", "OCTAVE DOWN", "MONO SW", "UNISON"};
static const char *const kSw2Functions[]    = {"MOD.SW2", "MASTER FX OFF/ON", "EFFECT1 OFF/ON", "EFFECT2 OFF/ON", "OCTAVE UP", "OCTAVE DOWN", "MONO SW", "UNISON"};
static const char *const kFootSwFunctions[] = {
    "FOOT SW",   "MIDI DAMPER", "MIDI PORTAMENTO SW", "MIDI SOSTENUTO", "MASTER FX OFF/ON", "EFFECT1 OFF/ON", "EFFECT2 OFF/ON",
    "OCTAVE UP", "OCTAVE DOWN", "MONO SW",            "UNISON",         "ARPEGGIO OFF/ON",  "PAD HOLD"
};
static const char *const kPedalFunctions[]  = {"FOOT PEDAL", "MIDI BREATH CONTROL", "MIDI PORTAMENTO TIME", "MIDI VOLUME", "MIDI PANPOT", "MIDI EXPRESSION"};
static const tZ1Control  kPad[]             = {   // notes §27: the pad itself is drawn beside these
    {kZ1ParamPadX,    "X",    eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kZ1ParamPadY,    "Y",    eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kZ1ParamPadHold, "Hold", eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kOffOnUpper, {0, 0, 0}},
};
static const tZ1Control  kKnobs[]           = {
    {kZ1ParamKnob1,     "Knob 1", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamKnob1 + 1, "Knob 2", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamKnob1 + 2, "Knob 3", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamKnob1 + 3, "Knob 4", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamKnob1 + 4, "Knob 5", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control  kSwitches[]        = {
    {kZ1ParamSw1,         "SW1",      eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOnUpper,   {0, 0, 0}},
    {kZ1ParamSw1Function, "Function", eSynthLibControlChoice, 7, 0.0, 1.0, NULL, kSw1Functions, {0, 0, 0}},
    {kZ1ParamSw1Mode,     "Mode",     eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kLatch,        {0, 0, 0}},
    {kZ1ParamSw2,         "SW2",      eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOnUpper,   {0, 0, 0}},
    {kZ1ParamSw2Function, "Function", eSynthLibControlChoice, 7, 0.0, 1.0, NULL, kSw2Functions, {0, 0, 0}},
    {kZ1ParamSw2Mode,     "Mode",     eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kLatch,        {0, 0, 0}},
};
static const tZ1Control  kFoot[]            = {
    {kZ1ParamFootSw,         "Foot SW",  eSynthLibControlChoice,  1, 0.0, 1.0, NULL, kOffOnUpper,      {0, 0, 0}},
    {kZ1ParamFootSwFunction, "Function", eSynthLibControlChoice, 12, 0.0, 1.0, NULL, kFootSwFunctions, {0, 0, 0}},
    {kZ1ParamFootSwMode,     "Mode",     eSynthLibControlChoice,  1, 0.0, 1.0, NULL, kLatch,           {0, 0, 0}},
    {kZ1ParamPedalFunction,  "Pedal",    eSynthLibControlChoice,  5, 0.0, 1.0, NULL, kPedalFunctions,  {0, 0, 0}},
};
static const tZ1Control  kPedalPressure[]   = {
    {kZ1ParamFootPedal,  "Pedal",    eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamAftertouch, "Pressure", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Section  kControllersPage[] = {
    {"WHEELS",        RGB_SECTION_CONTROL, kWheels,        COUNT(kWheels),        .envelope = NULL},
    {"PEDAL & TOUCH", RGB_SECTION_CONTROL, kPedalPressure, COUNT(kPedalPressure), .envelope = NULL},
    {"X-Y PAD",       RGB_SECTION_CONTROL, kPad,           COUNT(kPad),           .newRow   = true, .envelope = NULL},
    {"KNOBS",         RGB_SECTION_CONTROL, kKnobs,         COUNT(kKnobs),         .envelope = NULL},
    {"SWITCHES",      RGB_SECTION_CONTROL, kSwitches,      COUNT(kSwitches),      .newRow   = true, .envelope = NULL},
    {"FOOT",          RGB_SECTION_CONTROL, kFoot,          COUNT(kFoot),          .envelope = NULL},
};
static const tZ1Section  kGlobalPage[]      = {
    {"PLUG-IN",      RGB_SECTION_PLUGIN, kVoices,    COUNT(kVoices),    .envelope = NULL},
    {"HARDWARE",     RGB_SECTION_PLUGIN, kHardware,  COUNT(kHardware),  .envelope = NULL},
    {"PLAY",         RGB_SECTION_PLAY,   kPlay,      COUNT(kPlay),      .envelope = NULL},
    {"EFFECTS",      COLOUR_EFFECTS,     kGlobalFx,  COUNT(kGlobalFx),  .envelope = NULL},
    {"PAN",          RGB_SECTION_OUTPUT, kPan,       COUNT(kPan),       .envelope = NULL},
    {"USER SCALE 1", RGB_SECTION_PLAY,   kUserScale, COUNT(kUserScale), .newRow   = true, .envelope = NULL},
};

// The arpeggiator - z1Arp notes §1
static const char *const kArpPatterns[]     = {
    "UP",   "DOWN", "ALT1", "ALT2", "RANDOM", "U1-1", "U1-2", "U1-3", "U1-4", "U1-5",
    "U2-1", "U2-2", "U2-3", "U2-4", "U2-5",   "U3-1", "U3-2", "U3-3", "U3-4", "U3-5"
};
static const char *const kArpOctaves[]      = {"1", "2", "3", "4"};
static const char *const kArpResolutions[]  = {"1/16 T", "1/16", "1/8 T", "1/8", "1/4 T", "1/4"};
static const char *const kArpTypes[]        = {"AS PLAYED", "FILL", "RUN UP", "UP&DOWN"};
static const char *const kArpMotions[]      = {"UP", "DOWN", "BOTH", "PARA"};
static const char *const kArpTimings[]      = {"EXACT", "LATENCY", "JITTER", "BOTH"};
static const tZ1Control  kArpMain[]         = {
    {kZ1ParamArpOn,         "Arp",      eSynthLibControlChoice,  1, 0.0, 1.0, NULL, kOffOn,          {0, 0, 0}},
    {kZ1ParamArpPattern,    "Pattern",  eSynthLibControlChoice, 19, 0.0, 1.0, NULL, kArpPatterns,    {0, 0, 0}},
    {kZ1ParamArpResolution, "Reso",     eSynthLibControlChoice,  5, 0.0, 1.0, NULL, kArpResolutions, {0, 0, 0}},
    {kZ1ParamArpOctave,     "Octave",   eSynthLibControlChoice,  3, 0.0, 1.0, NULL, kArpOctaves,     {0, 0, 0}},
    {kZ1ParamArpLatch,      "Latch",    eSynthLibControlChoice,  1, 0.0, 1.0, NULL, kOffOn,          {0, 0, 0}},
    {kZ1ParamArpKeySync,    "Key Sync", eSynthLibControlChoice,  1, 0.0, 1.0, NULL, kOffOn,          {0, 0, 0}},
    {kZ1ParamArpKeyboard,   "Keyboard", eSynthLibControlChoice,  1, 0.0, 1.0, NULL, kOffOn,          {0, 0, 0}},
    {kZ1ParamArpAuto,       "Prog Arp", eSynthLibControlChoice,  1, 0.0, 1.0, NULL, kOffOn,          {0, 0, 0}},
    {kZ1ParamArpTiming,     "Timing",   eSynthLibControlChoice,  3, 0.0, 1.0, NULL, kArpTimings,     {0, 0, 0}},
};
static const tZ1Control  kArpKnobs[]        = {
    {kZ1ParamArpGateKnob, "Gate",     eSynthLibControlDial, 254, -127.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamArpVelKnob,  "Velocity", eSynthLibControlDial, 254, -127.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control  kArpPattern[]      = {
    {kZ1ParamArpSort,      "Sort",     eSynthLibControlChoice,   1,   0.0, 1.0, NULL, kOffOn,      {0, 0, 0}},
    {kZ1ParamArpGate,      "Gate",     eSynthLibControlDial,   101,   0.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kZ1ParamArpVelocity,  "Velocity", eSynthLibControlDial,   128,   1.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kZ1ParamArpSwing,     "Swing",    eSynthLibControlDial,   100, -50.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kZ1ParamArpLength,    "Length",   eSynthLibControlDial,    35,   1.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kZ1ParamArpType,      "Type",     eSynthLibControlChoice,   3,   0.0, 1.0, NULL, kArpTypes,   {0, 0, 0}},
    {kZ1ParamArpOctMotion, "Oct Move", eSynthLibControlChoice,   3,   0.0, 1.0, NULL, kArpMotions, {0, 0, 0}},
};
static const tZ1Control  kArpScan[]         = {
    {kZ1ParamArpScanBottom, "Bottom", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamArpScanTop,    "Top",    eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control  kArpStep[]         = {
    {kZ1ParamArpStep,         "Step",     eSynthLibControlDial,  35,   1.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamArpStepPitch,    "Pitch",    eSynthLibControlDial,  96, -48.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamArpStepGate,     "Gate",     eSynthLibControlDial, 101,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamArpStepVelocity, "Velocity", eSynthLibControlDial, 127,   1.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamArpStepFlam,     "Flam",     eSynthLibControlDial, 198, -99.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control  kArpTones[]        = {
    {kZ1ParamArpTone0 + 0, "0", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}},
    {kZ1ParamArpTone0 + 1, "1", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}},
    {kZ1ParamArpTone0 + 2, "2", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}},
    {kZ1ParamArpTone0 + 3, "3", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}},
    {kZ1ParamArpTone0 + 4, "4", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}},
    {kZ1ParamArpTone0 + 5, "5", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}},
    {kZ1ParamArpTone0 + 6, "6", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}},
    {kZ1ParamArpTone0 + 7, "7", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}},
    {kZ1ParamArpTone0 + 8, "8", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}},
    {kZ1ParamArpTone0 + 9, "9", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}},
};
static const tZ1Section  kArpPage[]         = {
    {"ARPEGGIATOR",  RGB_SECTION_PLAY,    kArpMain,    COUNT(kArpMain),    .envelope = NULL},
    {"KNOBS",        RGB_SECTION_CONTROL, kArpKnobs,   COUNT(kArpKnobs),   .envelope = NULL},
    {"PATTERN",      RGB_SECTION_PLAY,    kArpPattern, COUNT(kArpPattern), .newRow   = true, .envelope = NULL},
    {"SCAN ZONE",    RGB_SECTION_CONTROL, kArpScan,    COUNT(kArpScan),    .envelope = NULL},
    {"STEP (U1-U3)", RGB_SECTION_PLAY,    kArpStep,    COUNT(kArpStep),    .newRow   = true, .envelope = NULL},
    {"TONES",        RGB_SECTION_PLAY,    kArpTones,   COUNT(kArpTones),   .envelope = NULL},
};

static void note_text(int note, char * out, size_t len) {
    static const char *const names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

    snprintf(out, len, "%s%d", names[note % 12], (note / 12) - 1);
}

bool z1_arp_text(uint32_t id, double normalized, char * out, size_t len) {
    static const char *const offOn[] = {"OFF", "ON"};
    bool                     own     = (id == kZ1ParamArpKeyboard) || (id == kZ1ParamArpAuto) || (id == kZ1ParamArpTiming) || ((id >= kZ1ParamArpTone0) && (id <= kZ1ParamArpTone9));

    if (((id < kZ1ParamArpOn) || (id > kZ1ParamArpStepPitch)) && !own) {
        return false;
    }
    const tSynthLibParam *   p       = &gZ1Params[id];
    long                     step    = lround(normalized * p->stepCount);
    int                      plain   = (int)lround(p->plainMin) + (int)step;

    switch (id) {
        case kZ1ParamArpPattern:
            snprintf(out, len, "%s", kArpPatterns[step]);
            break;
        case kZ1ParamArpResolution:
            snprintf(out, len, "%s", kArpResolutions[step]);
            break;
        case kZ1ParamArpType:
            snprintf(out, len, "%s", kArpTypes[step]);
            break;
        case kZ1ParamArpOctMotion:
            snprintf(out, len, "%s", kArpMotions[step]);
            break;
        case kZ1ParamArpTiming:
            snprintf(out, len, "%s", kArpTimings[step]);
            break;
        case kZ1ParamArpScanBottom:
        case kZ1ParamArpScanTop:
            note_text(plain, out, len);
            break;
        case kZ1ParamArpVelocity:
        case kZ1ParamArpStepVelocity:

            if (plain > 127) {
                snprintf(out, len, "%s", (plain == 128) ? "KEY" : "STEP");
            } else {
                snprintf(out, len, "%d", plain);
            }
            break;
        case kZ1ParamArpGate:

            if (plain > 100) {
                snprintf(out, len, "STEP");
            } else {
                snprintf(out, len, "%d%%", plain);
            }
            break;
        case kZ1ParamArpStepGate:

            if ((plain == 0) || (plain > 100)) {
                snprintf(out, len, "%s", (plain == 0) ? "OFF" : "LGAT");
            } else {
                snprintf(out, len, "%d%%", plain);
            }
            break;
        case kZ1ParamArpSwing:
            snprintf(out, len, "%+d%%", plain);
            break;
        case kZ1ParamArpVelKnob:
        case kZ1ParamArpGateKnob:
        case kZ1ParamArpStepFlam:
        case kZ1ParamArpStepPitch:
            snprintf(out, len, "%+d", plain);
            break;
        case kZ1ParamArpOctave:
        case kZ1ParamArpLength:
        case kZ1ParamArpStep:
            snprintf(out, len, "%d", plain);
            break;
        default:
            snprintf(out, len, "%s", offOn[step != 0]);
    }
    return true;
}

#include "z1ProgramPages.inc"   // notes §19: every page but GLOBAL

// the skeleton's pages, kept to rebuild from as each part becomes the instrument's (design: Global first)
static const tZ1Page kInheritedPages[] __attribute__((unused)) = {
    {"OSCS",   kOscillatorsPage, COUNT(kOscillatorsPage)}, {"FILTER",  kFilterPage,  COUNT(kFilterPage) }, {"AMP",   kAmpPage,   COUNT(kAmpPage)  },
    {"ENVS",   kEnvelopesPage,   COUNT(kEnvelopesPage)  }, {"LFO",     kLfoPage,     COUNT(kLfoPage)    }, {"WHEEL", kWheelPage, COUNT(kWheelPage)},
    {"LEVELS", kLevelsPage,      COUNT(kLevelsPage)     }, {"EFFECTS", kEffectsPage, COUNT(kEffectsPage)},
};

tZ1EffectsSound z1_effects_sound(const double * v, double tempo) {
    return (tZ1EffectsSound){
        .dry            = v[kZ1ParamEffectsDry] * 127.0,
        .chorusSend     = v[kZ1ParamChorusSend] * 127.0,
        .chorusSpeed    = v[kZ1ParamChorusSpeed] * 127.0,
        .chorusDepth    = v[kZ1ParamChorusDepth] * 127.0,
        .chorusFeedback = v[kZ1ParamChorusFeedback] * 127.0,
        .chorusType     = (int)lround(v[kZ1ParamChorusType] * 2.0),
        .delayOn        = v[kZ1ParamDelayOn] > 0.5,
        .delaySend      = v[kZ1ParamDelaySend] * 127.0,
        .delayTime      = v[kZ1ParamDelayTime] * 127.0,
        .delayFeedback  = v[kZ1ParamDelayFeedback] * 127.0,
        .delayDamp      = v[kZ1ParamDelayDamp] * 127.0,
        .delayWidth     = v[kZ1ParamDelayWidth] * 127.0,
        .delayRatio     = (int)lround(v[kZ1ParamDelayRatio] * 12.0),
        .delaySync      = (int)lround(v[kZ1ParamDelaySync] * 34.0),
        .tempo          = tempo,
        .reverbOn       = v[kZ1ParamReverbOn] > 0.5,
        .order          = (int)lround(v[kZ1ParamEffectsOrder] * 18.0),
        .reverbSend     = v[kZ1ParamReverbSend] * 127.0,
        .reverbDecay    = v[kZ1ParamReverbDecay] * 127.0,
        .reverbDamp     = v[kZ1ParamReverbDamp] * 127.0,
        .reverbType     = (int)lround(v[kZ1ParamReverbType] * 15.0),
        .distLevel      = v[kZ1ParamDistLevel] * 127.0,
        .distComp       = v[kZ1ParamDistComp] * 127.0,
        .distOutput     = v[kZ1ParamDistOutput] * 127.0,
        .eqBass         = v[kZ1ParamEqBass] * 127.0,
        .eqTreble       = v[kZ1ParamEqTreble] * 127.0,
        .pan            = v[kZ1ParamPan] * 127.0,
        .panSpeed       = v[kZ1ParamPanSpeed] * 127.0,
        .panDepth       = v[kZ1ParamPanDepth] * 127.0,
        .panEffects     = v[kZ1ParamPanEffects] > 0.5,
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

// notes §35: the function each list entry of SW1/SW2 and of the Foot SW sets
static const uint8_t kSwFunctions[8]    = {eZ1FnMod, eZ1FnMasterFx, eZ1FnFx1, eZ1FnFx2, eZ1FnOctaveUp, eZ1FnOctaveDown, eZ1FnMono, eZ1FnUnison};
static const uint8_t kFootFunctions[13] = {
    eZ1FnMod,      eZ1FnDamper,     eZ1FnPortamento, eZ1FnSostenuto, eZ1FnMasterFx, eZ1FnFx1, eZ1FnFx2,
    eZ1FnOctaveUp, eZ1FnOctaveDown, eZ1FnMono,       eZ1FnUnison,    eZ1FnArpeggio, eZ1FnPadHold
};

// the function switch 0 (SW1), 1 (SW2) or 2 (Foot SW) is set to, and whether it is on
static tZ1Function switch_function(const double * v, int which) {
    static const uint32_t kFunction[3] = {kZ1ParamSw1Function, kZ1ParamSw2Function, kZ1ParamFootSwFunction};
    int                   n            = (int)lround(v[kFunction[which]] * ((which == 2) ? 12.0 : 7.0));

    return (tZ1Function)((which == 2) ? kFootFunctions[n] : kSwFunctions[n & 7]);
}

static bool switch_on(const double * v, int which) {
    static const uint32_t kSwitch[3] = {kZ1ParamSw1, kZ1ParamSw2, kZ1ParamFootSw};

    return v[kSwitch[which]] >= 0.5;
}

static bool cc_param_on(const double * v, int cc) {
    for (int c = 0; c < Z1_HOST_CCS; c++) {
        if (gZ1HostCcs[c] == cc) {
            return v[kZ1ParamFirstHostCc + c] >= 0.5;
        }
    }

    return false;
}

bool z1_function_on(const double * v, tZ1Function fn) {
    for (int w = 0; w < 3; w++) {
        if ((fn != eZ1FnMod) && (switch_function(v, w) == fn) && switch_on(v, w)) {
            return true;
        }
    }

    switch (fn) {
        case eZ1FnMono:       return cc_param_on(v, 18);

        case eZ1FnUnison:     return v[kZ1ParamCcUnison] >= 0.5;

        case eZ1FnDamper:     return v[kZ1ParamSustainPedal] >= 0.5;

        case eZ1FnPortamento: return v[kZ1ParamCcPortamento] >= 0.5;

        case eZ1FnSostenuto:  return v[kZ1ParamCcSostenuto] >= 0.5;

        default:              return false;
    }
}

bool z1_effect_on(const double * v, int slot) {
    static const tZ1Function kFn[3] = {eZ1FnFx1, eZ1FnFx2, eZ1FnMasterFx};
    static const uint32_t    kCc[3] = {kZ1ParamCcFx1, kZ1ParamCcFx2, kZ1ParamCcMasterFx};

    if ((slot < 0) || (slot > 2) || (v[kCc[slot]] < 0.5)) {
        return false;
    }

    for (int w = 0; w < 3; w++) {
        if ((switch_function(v, w) == kFn[slot]) && !switch_on(v, w)) {
            return false;
        }
    }

    return true;
}

int z1_octave_shift(const double * v) {
    return 12 * ((z1_function_on(v, eZ1FnOctaveUp) ? 1 : 0) - (z1_function_on(v, eZ1FnOctaveDown) ? 1 : 0));
}

static int pedal_function(const double * v) {
    return (int)lround(v[kZ1ParamPedalFunction] * 5.0);
}

double z1_pedal_level(const double * v) {
    int    f    = pedal_function(v);
    double p    = v[kZ1ParamFootPedal];

    double host = v[kZ1ParamCcVolume] * v[kZ1ParamCcVolume] * v[kZ1ParamCcExpression] * v[kZ1ParamCcExpression];   // notes §35: measured on the Z1

    return host * (((f == 3) || (f == 5)) ? (p * p) : 1.0);
}

bool z1_pedal_pan(const double * v, double * pan) {
    *pan = v[kZ1ParamFootPedal] * 127.0;
    return pedal_function(v) == 4;
}

double z1_control_rest(const double * v, uint32_t id) {
    static const uint32_t kSwitch[3] = {kZ1ParamSw1, kZ1ParamSw2, kZ1ParamFootSw};
    static const uint32_t kMode[3]   = {kZ1ParamSw1Mode, kZ1ParamSw2Mode, kZ1ParamFootSwMode};

    for (int w = 0; w < 3; w++) {
        tZ1Function fn = switch_function(v, w);

        if ((id == kSwitch[w]) && (fn >= eZ1FnMasterFx) && (fn <= eZ1FnFx2)) {
            return (v[kMode[w]] < 0.5) ? 1.0 : 0.0;   // an effect switch starts on, unless it is momentary
        }
    }

    if (id == kZ1ParamFootPedal) {
        int f = pedal_function(v);

        return ((f == 3) || (f == 5)) ? 1.0 : ((f == 4) ? (64.0 / 127.0) : 0.0);
    }
    return gZ1Params[id].defaultNormalized;
}

void z1_controls_sound(const double * v, tZ1Sound * sound) {
    for (int l = 0; l < Z1_LFOS; l++) {
        int    at    = l * (kZ1ParamLfo2Shape - kZ1ParamLfo1Shape);
        double speed = v[kZ1ParamLfo1Speed + at] * 127.0;

        sound->lfo[l]       = (tZ1LfoSound){
            .shape   = (int)lround(v[kZ1ParamLfo1Shape + at] * 3.0),
            .hz      = (speed * speed / 1638.4) * pow(10.0, lround(v[kZ1ParamLfo1Range + at] * 2.0)),
            .delay   = lfo_delay(v[kZ1ParamLfo1Delay + at] * 127.0),
            .fadeOut = v[kZ1ParamLfo1Fade + l] > 0.5,
            .offset  = v[kZ1ParamLfo1Offset + at],
            .keyed   = v[kZ1ParamLfo1Trigger + at] > 0.5,
        };
        sound->lfoCutoff[l] = lfo_semis(v[kZ1ParamLfo1Cutoff + at]);

        for (int o = 0; o < Z1_OSCS; o++) {
            sound->osc[o].lfoPitch[l] = lfo_semis(v[kZ1ParamOsc1Lfo1Pitch + at + (2 * o)]);
            sound->osc[o].lfoWidth[l] = ((v[kZ1ParamOsc1Lfo1Width + at + (2 * o)] * 127.0) - 64.0) / 64.0;
        }
    }

    sound->bend                  = (2.0 * v[kZ1ParamPitchBend]) - 1.0;
    sound->wheel                 = v[kZ1ParamModWheel];
    sound->aftertouch            = v[kZ1ParamAftertouch];

    memset(sound->cc, 0, sizeof(sound->cc));
    sound->cc[1]                 = v[kZ1ParamModWheel];

    for (int c = 0; c < Z1_HOST_CCS; c++) {
        sound->cc[gZ1HostCcs[c]] = v[kZ1ParamFirstHostCc + c];
    }

    // notes §27, §35: a switch is the Mod source (CC#80-82) only while it is set to Mod; the pedal sends the controller its function names
    sound->cc[80]                = ((switch_function(v, 0) == eZ1FnMod) && switch_on(v, 0)) ? 1.0 : 0.0;
    sound->cc[81]                = ((switch_function(v, 1) == eZ1FnMod) && switch_on(v, 1)) ? 1.0 : 0.0;
    sound->cc[82]                = ((switch_function(v, 2) == eZ1FnMod) && switch_on(v, 2)) ? 1.0 : 0.0;

    static const uint8_t kPedalCc[6] = {4, 2, 5, 7, 10, 11};
    int                  pedalFn     = pedal_function(v);

    sound->cc[4]                 = 0.0;
    sound->cc[kPedalCc[pedalFn]] = fmax(sound->cc[kPedalCc[pedalFn]], v[kZ1ParamFootPedal]);

    sound->pedal                 = z1_function_on(v, eZ1FnDamper);
    sound->portaOn               = sound->portaOn || z1_function_on(v, eZ1FnPortamento);

    if (pedalFn == 2) {
        sound->portaTime = v[kZ1ParamFootPedal] * 99.0;   // notes §35
    }
    sound->piano                 = v[kZ1ParamSameNote] >= 0.5;
    sound->ampFromCurrent        = v[kZ1ParamAmpStartFrom] >= 0.5;                                     // voices notes §48
    sound->oscReset              = v[kZ1ParamOscReset] >= 0.5;                                         // voices notes §70
    sound->masterTune            = 12.0 * log2((420.0 + round(v[kZ1ParamMasterTune] * 40.0)) / 440.0); // voices notes §73

    for (int n = 0; n < 12; n++) {   // voices notes §39
        sound->userScale[n] = (float)(round((v[kZ1ParamUserScale0 + n] * 200.0) - 100.0) / 100.0);
    }

    sound->mono                  = (v[kZ1ParamPolyMode] > 0.5) || z1_function_on(v, eZ1FnMono);
    sound->fm13                  = v[kZ1ParamFm13] > 0.5;                                              // z1Voices notes §18
    sound->oneShot               = v[kZ1ParamOneShot] > 0.5;                                           // z1Envelope notes §9
    sound->oscsAround            = v[kZ1ParamOscsBypass] > 0.5;                                        // z1Voices notes §20

    // z1Voices notes §19
    static const int kWheel[Z1_LEVEL_SLOTS] = {kZ1ParamOsc1WheelLevel, kZ1ParamOsc2WheelLevel, kZ1ParamOsc3WheelLevel, kZ1ParamRing13WheelLevel, kZ1ParamRing23WheelLevel, kZ1ParamNoiseWheelLevel};

    for (int s = 0; s < Z1_LEVEL_SLOTS; s++) {
        sound->levelRoute[s][0] = ((v[kWheel[s]] * 127.0) - 64.0) / 64.0;

        for (int r = 1; r < Z1_LEVEL_ROUTES; r++) {
            sound->levelRoute[s][r] = ((v[kZ1ParamOsc1Env2Level + ((r - 1) * Z1_LEVEL_SLOTS) + s] * 127.0) - 64.0) / 64.0;
        }
    }

    sound->fm23                  = v[kZ1ParamFm23] > 0.5;
    sound->fmNoise               = v[kZ1ParamFmNoise] > 0.5;
    sound->legato                = v[kZ1ParamEnvTrigger] > 0.5;
    sound->wheelCutoff           = (v[kZ1ParamWheelCutoff] * 127.0) - 64.0;
    sound->wheelResonance        = (v[kZ1ParamWheelResonance] * 127.0) - 64.0;

    for (int o = 0; o < Z1_OSCS; o++) {
        sound->osc[o].bendRange  = (v[kZ1ParamOsc1BendRange + o] * 24.0) - 12.0;
        sound->osc[o].wheelPitch = (v[kZ1ParamOsc1WheelPitch + o] * 127.0) - 64.0;
    }
}

// notes §24
tZ1Model z1_type_model(int type) {
    static const uint8_t kModels[Z1_OSC_TYPES] = {
        kZ1ModelStd,   kZ1ModelComb,   kZ1ModelVpm,   kZ1ModelReson, kZ1ModelMod,   kZ1ModelCross, kZ1ModelSync,
        kZ1ModelOrgan, kZ1ModelEPiano, kZ1ModelBrass, kZ1ModelReed,  kZ1ModelPluck, kZ1ModelBowed,
    };

    return ((type >= 0) && (type < Z1_OSC_TYPES)) ? (tZ1Model)kModels[type] : kZ1ModelStd;
}

// notes §24
bool z1_model_built(tZ1Model model) {
    (void)model;   // z1BowedOsc: since 2026-12-18 every type
    return true;
}

// notes §24
tZ1Model z1_slot_model(const double * values, int slot) {
    if (slot >= 3) {   // notes §32: an effect slot's "model" is its type
        uint32_t fx = (slot == 3) ? kZ1ParamFx1Type : ((slot == 4) ? kZ1ParamFx2Type : kZ1ParamMasterFxType);

        return (tZ1Model)lround(values[fx] * gZ1Params[fx].stepCount);
    }
    uint32_t id = (slot == 2) ? kZ1ParamOsc2Type : kZ1ParamOsc1Type;

    return z1_type_model((int)lround(values[id] * gZ1Params[id].stepCount));
}

// notes §23: the Z1's 49 sources onto the engine's numbering (z1Voices.h); the effects' on/off switches it has not
int z1_engine_source(int z1Source) {
    static const uint8_t kSources[49] = {
        0,     1,   2,  3,   4,   6,   7,   8,   9,  10,  11, 112, 113, 114, 115, 116, 117,
        118,  14,  15, 17, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130, 131,
        132, 133, 134, 20,  80,  82,  18,  23,  26,  27,  21,  81,   0,   0,   0,
    };

    return ((z1Source >= 0) && (z1Source < 49)) ? kSources[z1Source] : 0;
}

// notes §23: the oscillator types and effects the engine plays so far
bool z1_block_played(uint32_t paramId) {
    for (uint32_t i = 0; i < gZ1BlockFieldCount; i++) {
        if (gZ1BlockFields[i].paramId == paramId) {
            uint8_t m = gZ1BlockFields[i].model;

            if (gZ1BlockFields[i].slot >= 3) {   // notes §32
                return z1_effect_played(gZ1BlockFields[i].slot, m);
            }

            if ((m == kZ1ModelReed) || (m == kZ1ModelBrass)) {   // notes §29: the stages after the model
                return gZ1BlockFields[i].paramId >= kZ1PBOSC1ReedHPFFc;
            }

            if (m == kZ1ModelPluck) {   // pluckOsc notes §15, §18
                return true;
            }

            if (m == kZ1ModelBowed) {   // z1BowedOsc notes §1
                return gZ1BlockFields[i].slot == 1;
            }

            if (m == kZ1ModelEPiano) {
                return gZ1BlockFields[i].slot <= 2;
            }
            return (gZ1BlockFields[i].slot <= 2) && ((m == kZ1ModelMod) || (m == kZ1ModelCross) || (m == kZ1ModelSync) || (m == kZ1ModelReson) || (m == kZ1ModelOrgan) || (m == kZ1ModelComb));
        }
    }

    return false;
}

// notes §23: a list's entry from 0, a dial's value as shown
double z1_block_plain(const double * values, uint32_t paramId) {
    const tSynthLibParam * p = &gZ1Params[paramId];

    if (p->flags & SYNTHLIB_PARAM_LIST) {
        return (double)lround(values[paramId] * p->stepCount);
    }
    return p->plainMin + (values[paramId] * (p->plainMax - p->plainMin));
}

// notes §19: a Prophecy parameter's text for the host, as its control shows it
bool z1_program_text(uint32_t paramId, double normalized, char * out, size_t len) {
    for (uint32_t p = 0; p < gZ1PageCount; p++) {
        for (uint32_t s = 0; s < gZ1Pages[p].count; s++) {
            const tZ1Section * section = &gZ1Pages[p].sections[s];

            for (uint32_t c = 0; c < section->count; c++) {
                const tZ1Control * control = &section->controls[c];
                long               step    = lround(normalized * control->steps);

                if (control->paramId != paramId) {
                    continue;
                }
                step = (step < 0) ? 0 : ((step > control->steps) ? control->steps : step);

                if (control->names != NULL) {
                    snprintf(out, len, "%s", control->names[step]);
                } else {
                    snprintf(out, len, (control->plainMin < 0.0) ? "%+.0f" : "%.0f", control->plainMin + ((double)step * control->plainStep));
                }
                return true;
            }
        }
    }

    return false;
}

// z1Voices notes §28: the controllers the factory programs name, less those with a meaning of their own (6 Data Entry, 7 Volume, 10 Pan, 11 Expression)
const uint8_t gZ1HostCcs[Z1_HOST_CCS] = {2, 3, 4, 5, 8, 9, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31};
