/*
 * Nl3Alike - the parameters and the panel pages.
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
// Notes: Docs/code-notes/nl3Params.md - "// notes §k" refers there.

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "nl3Params.h"
#include "synthlibCcIn.h"
#include "nl3Envelope.h"
#include "nl3Voices.h"
#include "synthlibDefs.h"

#ifndef ALIKE_HEADROOM_DEFAULT     // the MPC build: 0 dB (AllAlike do-mpc)
#define ALIKE_HEADROOM_DEFAULT    (5.0 / 7.0)
#endif

#ifndef ALIKE_ANTIALIAS_DEFAULT   // the MPC build: Off (AllAlike tools/do-mpc)
#define ALIKE_ANTIALIAS_DEFAULT    (1.0)
#endif
#ifndef ALIKE_SAME_NOTE_DEFAULT    // the MPC build: Piano (AllAlike do-mpc)
#define ALIKE_SAME_NOTE_DEFAULT    (0.0)
#endif

#define LIST                       SYNTHLIB_PARAM_LIST

// notes §1: the panel's 0..127 is each dial's plain range, as on the instrument; morph offsets -128..127
const tSynthLibParam     gNl3Params[kNl3ParamCount] = {
    {kNl3ParamVoiceLimit,                       "Voices",                                 "Voices",     eSynthLibUnitGeneric,    1.0, NL3_MAX_VOICES, 23.0 / (NL3_MAX_VOICES - 1), NL3_MAX_VOICES - 1, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMaster,                           "Master Volume",                          "Master",     eSynthLibUnitGeneric,    0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamArithmetic,                       "Arithmetic",                             "Maths",      eSynthLibUnitIndexed,    0.0,            1.0,                         0.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamAliasing,                         "Anti-alias",                             "AA",         eSynthLibUnitIndexed,    0.0,            1.0, ALIKE_ANTIALIAS_DEFAULT,                      1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamSameNote,                         "Same Note",                              "Same",       eSynthLibUnitIndexed,    0.0,            1.0, ALIKE_SAME_NOTE_DEFAULT,                      1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamProgram,                          "Program",                                "Program",    eSynthLibUnitGeneric,    0.0,          127.0,                         0.0,                127, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_PROGRAM | SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE},
    {kNl3ParamBank,                             "Bank Select",                            "Bank",       eSynthLibUnitGeneric,    0.0,          127.0,                         0.0,                127,                       32, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kNl3ParamPitchBend,                        "Pitch Bend",                             "Bend",       eSynthLibUnitGeneric,    0.0,            1.0,                         0.5,                  0, SYNTHLIB_MIDI_PITCH_BEND, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kNl3ParamModWheel,                         "Mod Wheel",                              "Wheel",      eSynthLibUnitGeneric,    0.0,            1.0,                         0.0,                  0, SYNTHLIB_MIDI_MOD_WHEEL,  SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_PICKUP                          },
    {kNl3ParamSustainPedal,                     "Sustain Pedal",                          "Pedal",      eSynthLibUnitGeneric,    0.0,            1.0,                         0.0,                  0, SYNTHLIB_MIDI_SUSTAIN,    SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kNl3ParamHwLink,                           "Link Hardware",                          "Link",       eSynthLibUnitIndexed,    0.0,            1.0,                         0.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamHwChannel,                        "Hardware MIDI Channel",                  "Channel",    eSynthLibUnitGeneric,    1.0,           16.0,                  1.0 / 15.0,                 15, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamHwDevice,                         "Hardware Device ID",                     "Device",     eSynthLibUnitGeneric,    0.0,          127.0,                         1.0,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamOsc1Waveform,                     "Osc 1 Waveform",                         "Wave",       eSynthLibUnitIndexed,    0.0,            5.0,                    0.000000,                  5, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamOsc1Shape,                        "Osc 1 Shape",                            "Shape",      eSynthLibUnitGeneric,    0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamOsc1Sync,                         "Osc 1 Sync",                             "Sync",       eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamOsc1SyncTune,                     "Osc 1 Sync Detune",                      "Detune",     eSynthLibUnitGeneric,    0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamOsc1NoiseSeed,                    "Osc 1 Sync Noise Timbre",                "Timbre",     eSynthLibUnitGeneric,    0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamOsc1FmAmount,                     "Osc 1 FM Amount",                        "FM",         eSynthLibUnitGeneric,    0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamOsc2Waveform,                     "Osc 2 Waveform",                         "Wave",       eSynthLibUnitIndexed,    0.0,            5.0,                    0.000000,                  5, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamOsc2Shape,                        "Osc 2 Shape",                            "Shape",      eSynthLibUnitGeneric,    0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamOsc2Sync,                         "Osc 2 Sync",                             "Sync",       eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamOsc2Coarse,                       "Osc 2 Coarse Tune",                      "Coarse",     eSynthLibUnitGeneric,    0.0,          127.0,                    0.503937,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamOsc2Fine,                         "Osc 2 Fine Tune",                        "Fine",       eSynthLibUnitGeneric,    0.0,          127.0,                    0.503937,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamOsc2Kbt,                          "Osc 2 Keyboard Track Off",               "KBT Off",    eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamOsc2Partial,                      "Osc 2 Partial",                          "Partial",    eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamOsc2SyncTune,                     "Osc 2 Sync Detune",                      "Detune",     eSynthLibUnitGeneric,    0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamOsc2NoiseSeed,                    "Osc 2 Sync Noise Timbre",                "Timbre",     eSynthLibUnitGeneric,    0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamOsc2FmAmount,                     "Osc 2 FM Amount",                        "FM",         eSynthLibUnitGeneric,    0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamOsc2Carrier,                      "Osc 2 Dual Sine Carrier",                "Carrier",    eSynthLibUnitGeneric,    0.0,          127.0,                    0.157480,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamOsc2Modulator,                    "Osc 2 Dual Sine Modulator",              "Mod",        eSynthLibUnitGeneric,    0.0,          127.0,                    0.165354,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamOsc2NoiseType,                    "Osc 2 Noise Type",                       "N Type",     eSynthLibUnitGeneric,    0.0,          127.0,                    0.503937,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamOsc2NoiseFreq,                    "Osc 2 Noise Frequency",                  "N Freq",     eSynthLibUnitGeneric,    0.0,          127.0,                    0.787402,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamOscModAmount,                     "Osc Mod Amount",                         "Amount",     eSynthLibUnitGeneric,    0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamOscModType,                       "Osc Mod Type",                           "Type",       eSynthLibUnitIndexed,    0.0,            5.0,                    0.600000,                  5, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamOscMix,                           "Osc Mix",                                "Mix",        eSynthLibUnitGeneric,    0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamOscMixNoise,                      "Osc Mix Noise 3",                        "Noise3",     eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamFilterMode,                       "Filter Mode",                            "Mode",       eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamFilterType,                       "Filter Type",                            "Type",       eSynthLibUnitIndexed,    0.0,            5.0,                    0.000000,                  5, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamFilterSlope,                      "Filter Slope",                           "Slope",      eSynthLibUnitIndexed,    0.0,            2.0,                    0.500000,                  2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamFilter2Type,                      "Multi Filter Type",                      "Multi",      eSynthLibUnitIndexed,    0.0,            5.0,                    0.000000,                  5, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamCutoff,                           "Filter Frequency 1",                     "Freq 1",     eSynthLibUnitGeneric,    0.0,          127.0,                    1.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamCutoff2,                          "Filter Frequency 2",                     "Freq 2",     eSynthLibUnitGeneric,    0.0,          127.0,                    0.787402,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamResonance,                        "Filter Resonance",                       "Res",        eSynthLibUnitGeneric,    0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamFilterDist,                       "Filter Distortion",                      "Dist",       eSynthLibUnitGeneric,    0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamFilterTrack,                      "Filter Keyboard Track",                  "KB Track",   eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamFilterBypass,                     "Filter Osc 2 Bypass",                    "Osc2 Byp",   eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamFilter2Env,                       "Filter 2 Envelope",                      "F2 Env",     eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamFEnvAttack,                       "Filter Env Attack",                      "Attack",     eSynthLibUnitGeneric,    0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamFEnvDecay,                        "Filter Env Decay",                       "Decay",      eSynthLibUnitGeneric,    0.0,          127.0,                    0.503937,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamFEnvSustain,                      "Filter Env Sustain",                     "Sustain",    eSynthLibUnitGeneric,    0.0,          127.0,                    1.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamFEnvRelease,                      "Filter Env Release",                     "Release",    eSynthLibUnitGeneric,    0.0,          127.0,                    0.078740,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamFEnvAmount,                       "Filter Env Amount",                      "Amount",     eSynthLibUnitGeneric,    0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamFEnvVelocity,                     "Filter Env Velocity",                    "Vel",        eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamFEnvInvert,                       "Filter Env Invert",                      "Invert",     eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamFEnvExpAttack,                    "Filter Env Exp Attack",                  "Exp Att",    eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamAmpAttack,                        "Amp Env Attack",                         "Attack",     eSynthLibUnitGeneric,    0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamAmpDecay,                         "Amp Env Decay",                          "Decay",      eSynthLibUnitGeneric,    0.0,          127.0,                    0.503937,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamAmpSustain,                       "Amp Env Sustain",                        "Sustain",    eSynthLibUnitGeneric,    0.0,          127.0,                    1.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamAmpRelease,                       "Amp Env Release",                        "Release",    eSynthLibUnitGeneric,    0.0,          127.0,                    0.078740,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamAmpExpAttack,                     "Amp Env Exp Attack",                     "Exp Att",    eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamLevel,                            "Output Level",                           "Level",      eSynthLibUnitGeneric,    0.0,          127.0,                    0.787402,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamLfo1Rate,                         "LFO 1 Rate",                             "Rate",       eSynthLibUnitGeneric,    0.0,          127.0,                    0.393701,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamLfo1Amount,                       "LFO 1 Amount",                           "Amount",     eSynthLibUnitGeneric,    0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamLfo1Waveform,                     "LFO 1 Waveform",                         "Wave",       eSynthLibUnitIndexed,    0.0,            5.0,                    0.200000,                  5, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamLfo1Dest,                         "LFO 1 Destination",                      "Dest",       eSynthLibUnitIndexed,    0.0,           11.0,                    0.545455,                 11, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamLfo1EnvKbs,                       "LFO 1 Env/KB Sync",                      "Env/KBS",    eSynthLibUnitIndexed,    0.0,            2.0,                    0.000000,                  2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamLfo1Mono,                         "LFO 1 Mono",                             "Mono",       eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamLfo1Invert,                       "LFO 1 Invert",                           "Invert",     eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamLfo1ClockSync,                    "LFO 1 Clock Sync",                       "Clock",      eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamLfo1Divisor,                      "LFO 1 Clock Divisor",                    "Divisor",    eSynthLibUnitGeneric,    0.0,          127.0,                    0.543307,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamLfo2Rate,                         "LFO 2 Rate",                             "Rate",       eSynthLibUnitGeneric,    0.0,          127.0,                    0.393701,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamLfo2Amount,                       "LFO 2 Amount",                           "Amount",     eSynthLibUnitGeneric,    0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamLfo2Waveform,                     "LFO 2 Waveform",                         "Wave",       eSynthLibUnitIndexed,    0.0,            5.0,                    0.000000,                  5, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamLfo2Dest,                         "LFO 2 Destination",                      "Dest",       eSynthLibUnitIndexed,    0.0,           11.0,                    0.636364,                 11, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamLfo2EnvKbs,                       "LFO 2 Env/KB Sync",                      "Env/KBS",    eSynthLibUnitIndexed,    0.0,            2.0,                    0.000000,                  2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamLfo2Mono,                         "LFO 2 Mono",                             "Mono",       eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamLfo2Invert,                       "LFO 2 Invert",                           "Invert",     eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamLfo2ClockSync,                    "LFO 2 Clock Sync",                       "Clock",      eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamLfo2Divisor,                      "LFO 2 Clock Divisor",                    "Divisor",    eSynthLibUnitGeneric,    0.0,          127.0,                    0.543307,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMEnvAttack,                       "Mod Env Attack",                         "Attack",     eSynthLibUnitGeneric,    0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMEnvDecay,                        "Mod Env Decay/Release",                  "Dec/Rel",    eSynthLibUnitGeneric,    0.0,          127.0,                    0.503937,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMEnvAmount,                       "Mod Env Amount",                         "Amount",     eSynthLibUnitGeneric,    0.0,          127.0,                    0.000000,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMEnvDest,                         "Mod Env Destination",                    "Dest",       eSynthLibUnitIndexed,    0.0,           11.0,                    0.818182,                 11, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamMEnvInvert,                       "Mod Env Invert",                         "Invert",     eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamMEnvRelease,                      "Mod Env Decay or Release",               "Mode",       eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamMEnvRepeat,                       "Mod Env Repeat",                         "Repeat",     eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamMEnvExpAttack,                    "Mod Env Exp Attack",                     "Exp Att",    eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamGlideRate,                        "Glide Rate",                             "Rate",       eSynthLibUnitGeneric,    0.0,          127.0,                    0.503937,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamGlideMode,                        "Glide Mode",                             "Glide",      eSynthLibUnitIndexed,    0.0,            2.0,                    0.000000,                  2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamVibratoRate,                      "Vibrato Rate",                           "Rate",       eSynthLibUnitGeneric,    0.0,          127.0,                    0.503937,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamVibratoAmount,                    "Vibrato Amount",                         "Amount",     eSynthLibUnitGeneric,    0.0,          100.0,                         0.6,                100, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamVibratoSource,                    "Vibrato Source",                         "Source",     eSynthLibUnitIndexed,    0.0,            2.0,                    0.000000,                  2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamMono,                             "Mono",                                   "Mono",       eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamLegato,                           "Legato",                                 "Legato",     eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamMonoPriority,                     "Mono Note Priority",                     "Priority",   eSynthLibUnitIndexed,    0.0,            2.0,                    0.000000,                  2, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamUnison,                           "Unison",                                 "Unison",     eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamUnisonDetune,                     "Unison Detune",                          "Detune",     eSynthLibUnitGeneric,    0.0,          127.0,                    0.503937,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamOctaveShift,                      "Octave Shift",                           "Octave",     eSynthLibUnitIndexed,    0.0,            4.0,                    0.500000,                  4, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamTranspose,                        "Transpose",                              "Transp",     eSynthLibUnitGeneric,    0.0,          127.0,                    0.377953,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamChordMemory,                      "Chord Memory",                           "Chord",      eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpRun,                           "Arpeggio Run",                           "Run",        eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpRate,                          "Arpeggio Rate",                          "Rate",       eSynthLibUnitGeneric,    0.0,          127.0,                    0.503937,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamArpMode,                          "Arpeggio Direction",                     "Dir",        eSynthLibUnitIndexed,    0.0,            3.0,                    0.000000,                  3, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpRange,                         "Arpeggio Range",                         "Range",      eSynthLibUnitIndexed,    0.0,            3.0,                    0.000000,                  3, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpKbdSync,                       "Arpeggio Keyboard Sync",                 "KB Sync",    eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpClockSync,                     "Arpeggio Clock Sync",                    "Clock",      eSynthLibUnitIndexed,    0.0,            1.0,                    0.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpDivisor,                       "Arpeggio Clock Divisor",                 "Divisor",    eSynthLibUnitGeneric,    0.0,          127.0,                    0.543307,                127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_Lfo1Rate,              "Wheel Morph Lfo1 Rate",                  "L1 Rate",    eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_Lfo1Amount,            "Wheel Morph Lfo1 Amount",                "L1 Amt",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_Lfo2Rate,              "Wheel Morph Lfo2 Rate",                  "L2 Rate",    eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_Lfo2Amount,            "Wheel Morph Lfo2 Amount",                "L2 Amt",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_ModEnvAttack,          "Wheel Morph Mod Env Attack",             "ME Att",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_ModEnvDecayRelease,    "Wheel Morph Mod Env Decay Release",      "ME Dec",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_ModEnvAmount,          "Wheel Morph Mod Env Amount",             "ME Amt",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_Osc2FinePitch,         "Wheel Morph Osc2 Fine Pitch",            "O2 Fine",    eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_Osc2CoarsePitch,       "Wheel Morph Osc2 Coarse Pitch",          "O2 Crs",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_Oscmod,                "Wheel Morph Oscmod",                     "OscMod",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_Oscmix,                "Wheel Morph Oscmix",                     "OscMix",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_Osc1Shape,             "Wheel Morph Osc1 Shape",                 "O1 Shp",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_Osc2Shape,             "Wheel Morph Osc2 Shape",                 "O2 Shp",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_AmpEnvAttack,          "Wheel Morph Amp Env Attack",             "A Att",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_AmpEnvDecay,           "Wheel Morph Amp Env Decay",              "A Dec",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_AmpEnvSustain,         "Wheel Morph Amp Env Sustain",            "A Sus",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_AmpEnvRelease,         "Wheel Morph Amp Env Release",            "A Rel",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_FiltEnvAttack,         "Wheel Morph Filt Env Attack",            "F Att",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_FiltEnvDecay,          "Wheel Morph Filt Env Decay",             "F Dec",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_FiltEnvSustain,        "Wheel Morph Filt Env Sustain",           "F Sus",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_FiltEnvRelease,        "Wheel Morph Filt Env Release",           "F Rel",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_FiltEnvAmount,         "Wheel Morph Filt Env Amount",            "F Amt",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_FiltFrequency1,        "Wheel Morph Filt Frequency1",            "Freq 1",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_FiltFrequency2,        "Wheel Morph Filt Frequency2",            "Freq 2",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_FiltResonance,         "Wheel Morph Filt Resonance",             "Res",        eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphWheel_OutputLevel,           "Wheel Morph Output Level",               "Level",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_Lfo1Rate,              "Aftertouch Morph Lfo1 Rate",             "L1 Rate",    eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_Lfo1Amount,            "Aftertouch Morph Lfo1 Amount",           "L1 Amt",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_Lfo2Rate,              "Aftertouch Morph Lfo2 Rate",             "L2 Rate",    eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_Lfo2Amount,            "Aftertouch Morph Lfo2 Amount",           "L2 Amt",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_ModEnvAttack,          "Aftertouch Morph Mod Env Attack",        "ME Att",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_ModEnvDecayRelease,    "Aftertouch Morph Mod Env Decay Release", "ME Dec",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_ModEnvAmount,          "Aftertouch Morph Mod Env Amount",        "ME Amt",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_Osc2FinePitch,         "Aftertouch Morph Osc2 Fine Pitch",       "O2 Fine",    eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_Osc2CoarsePitch,       "Aftertouch Morph Osc2 Coarse Pitch",     "O2 Crs",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_Oscmod,                "Aftertouch Morph Oscmod",                "OscMod",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_Oscmix,                "Aftertouch Morph Oscmix",                "OscMix",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_Osc1Shape,             "Aftertouch Morph Osc1 Shape",            "O1 Shp",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_Osc2Shape,             "Aftertouch Morph Osc2 Shape",            "O2 Shp",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_AmpEnvAttack,          "Aftertouch Morph Amp Env Attack",        "A Att",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_AmpEnvDecay,           "Aftertouch Morph Amp Env Decay",         "A Dec",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_AmpEnvSustain,         "Aftertouch Morph Amp Env Sustain",       "A Sus",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_AmpEnvRelease,         "Aftertouch Morph Amp Env Release",       "A Rel",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_FiltEnvAttack,         "Aftertouch Morph Filt Env Attack",       "F Att",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_FiltEnvDecay,          "Aftertouch Morph Filt Env Decay",        "F Dec",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_FiltEnvSustain,        "Aftertouch Morph Filt Env Sustain",      "F Sus",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_FiltEnvRelease,        "Aftertouch Morph Filt Env Release",      "F Rel",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_FiltEnvAmount,         "Aftertouch Morph Filt Env Amount",       "F Amt",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_FiltFrequency1,        "Aftertouch Morph Filt Frequency1",       "Freq 1",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_FiltFrequency2,        "Aftertouch Morph Filt Frequency2",       "Freq 2",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_FiltResonance,         "Aftertouch Morph Filt Resonance",        "Res",        eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphTouch_OutputLevel,           "Aftertouch Morph Output Level",          "Level",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_Lfo1Rate,           "Velocity Morph Lfo1 Rate",               "L1 Rate",    eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_Lfo1Amount,         "Velocity Morph Lfo1 Amount",             "L1 Amt",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_Lfo2Rate,           "Velocity Morph Lfo2 Rate",               "L2 Rate",    eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_Lfo2Amount,         "Velocity Morph Lfo2 Amount",             "L2 Amt",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_ModEnvAttack,       "Velocity Morph Mod Env Attack",          "ME Att",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_ModEnvDecayRelease, "Velocity Morph Mod Env Decay Release",   "ME Dec",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_ModEnvAmount,       "Velocity Morph Mod Env Amount",          "ME Amt",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_Osc2FinePitch,      "Velocity Morph Osc2 Fine Pitch",         "O2 Fine",    eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_Osc2CoarsePitch,    "Velocity Morph Osc2 Coarse Pitch",       "O2 Crs",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_Oscmod,             "Velocity Morph Oscmod",                  "OscMod",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_Oscmix,             "Velocity Morph Oscmix",                  "OscMix",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_Osc1Shape,          "Velocity Morph Osc1 Shape",              "O1 Shp",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_Osc2Shape,          "Velocity Morph Osc2 Shape",              "O2 Shp",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_AmpEnvAttack,       "Velocity Morph Amp Env Attack",          "A Att",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_AmpEnvDecay,        "Velocity Morph Amp Env Decay",           "A Dec",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_AmpEnvSustain,      "Velocity Morph Amp Env Sustain",         "A Sus",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_AmpEnvRelease,      "Velocity Morph Amp Env Release",         "A Rel",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_FiltEnvAttack,      "Velocity Morph Filt Env Attack",         "F Att",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_FiltEnvDecay,       "Velocity Morph Filt Env Decay",          "F Dec",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_FiltEnvSustain,     "Velocity Morph Filt Env Sustain",        "F Sus",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_FiltEnvRelease,     "Velocity Morph Filt Env Release",        "F Rel",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_FiltEnvAmount,      "Velocity Morph Filt Env Amount",         "F Amt",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_FiltFrequency1,     "Velocity Morph Filt Frequency1",         "Freq 1",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_FiltFrequency2,     "Velocity Morph Filt Frequency2",         "Freq 2",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_FiltResonance,      "Velocity Morph Filt Resonance",          "Res",        eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphVelocity_OutputLevel,        "Velocity Morph Output Level",            "Level",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_Lfo1Rate,                "Keyboard Morph Lfo1 Rate",               "L1 Rate",    eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_Lfo1Amount,              "Keyboard Morph Lfo1 Amount",             "L1 Amt",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_Lfo2Rate,                "Keyboard Morph Lfo2 Rate",               "L2 Rate",    eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_Lfo2Amount,              "Keyboard Morph Lfo2 Amount",             "L2 Amt",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_ModEnvAttack,            "Keyboard Morph Mod Env Attack",          "ME Att",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_ModEnvDecayRelease,      "Keyboard Morph Mod Env Decay Release",   "ME Dec",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_ModEnvAmount,            "Keyboard Morph Mod Env Amount",          "ME Amt",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_Osc2FinePitch,           "Keyboard Morph Osc2 Fine Pitch",         "O2 Fine",    eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_Osc2CoarsePitch,         "Keyboard Morph Osc2 Coarse Pitch",       "O2 Crs",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_Oscmod,                  "Keyboard Morph Oscmod",                  "OscMod",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_Oscmix,                  "Keyboard Morph Oscmix",                  "OscMix",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_Osc1Shape,               "Keyboard Morph Osc1 Shape",              "O1 Shp",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_Osc2Shape,               "Keyboard Morph Osc2 Shape",              "O2 Shp",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_AmpEnvAttack,            "Keyboard Morph Amp Env Attack",          "A Att",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_AmpEnvDecay,             "Keyboard Morph Amp Env Decay",           "A Dec",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_AmpEnvSustain,           "Keyboard Morph Amp Env Sustain",         "A Sus",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_AmpEnvRelease,           "Keyboard Morph Amp Env Release",         "A Rel",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_FiltEnvAttack,           "Keyboard Morph Filt Env Attack",         "F Att",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_FiltEnvDecay,            "Keyboard Morph Filt Env Decay",          "F Dec",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_FiltEnvSustain,          "Keyboard Morph Filt Env Sustain",        "F Sus",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_FiltEnvRelease,          "Keyboard Morph Filt Env Release",        "F Rel",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_FiltEnvAmount,           "Keyboard Morph Filt Env Amount",         "F Amt",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_FiltFrequency1,          "Keyboard Morph Filt Frequency1",         "Freq 1",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_FiltFrequency2,          "Keyboard Morph Filt Frequency2",         "Freq 2",     eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_FiltResonance,           "Keyboard Morph Filt Resonance",          "Res",        eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamMorphKbd_OutputLevel,             "Keyboard Morph Output Level",            "Level",      eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamChordCount,                       "Chord Count",                            "Count",      eSynthLibUnitGeneric,    0.0,           15.0,                    0.000000,                 15, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamChordNote0,                       "Chord Note 1",                           "Note",       eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamChordNote1,                       "Chord Note 2",                           "Note",       eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamChordNote2,                       "Chord Note 3",                           "Note",       eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamChordNote3,                       "Chord Note 4",                           "Note",       eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamChordNote4,                       "Chord Note 5",                           "Note",       eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamChordNote5,                       "Chord Note 6",                           "Note",       eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamChordNote6,                       "Chord Note 7",                           "Note",       eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamChordNote7,                       "Chord Note 8",                           "Note",       eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamChordNote8,                       "Chord Note 9",                           "Note",       eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamChordNote9,                       "Chord Note 10",                          "Note",       eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamChordNote10,                      "Chord Note 11",                          "Note",       eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamChordNote11,                      "Chord Note 12",                          "Note",       eSynthLibUnitGeneric, -128.0,          127.0,                    0.501961,                255, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamArpVariation,                     "Arpeggio Mode",                          "Mode",       eSynthLibUnitIndexed,    0.0,            3.0,                    0.000000,                  3, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpSubDirection,                  "Arpeggio Sub Direction",                 "Sub Dir",    eSynthLibUnitIndexed,    0.0,            4.0,                    0.000000,                  4, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpSubRange,                      "Arpeggio Sub Range",                     "Sub Rng",    eSynthLibUnitIndexed,    0.0,            7.0,                    0.142857,                  7, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpMaskLength,                    "Arpeggio Mask Length",                   "Length",     eSynthLibUnitIndexed,    0.0,           15.0,                    1.000000,                 15, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpMask1,                         "Arpeggio Mask Step 1",                   "1",          eSynthLibUnitIndexed,    0.0,            1.0,                    1.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpMask2,                         "Arpeggio Mask Step 2",                   "2",          eSynthLibUnitIndexed,    0.0,            1.0,                    1.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpMask3,                         "Arpeggio Mask Step 3",                   "3",          eSynthLibUnitIndexed,    0.0,            1.0,                    1.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpMask4,                         "Arpeggio Mask Step 4",                   "4",          eSynthLibUnitIndexed,    0.0,            1.0,                    1.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpMask5,                         "Arpeggio Mask Step 5",                   "5",          eSynthLibUnitIndexed,    0.0,            1.0,                    1.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpMask6,                         "Arpeggio Mask Step 6",                   "6",          eSynthLibUnitIndexed,    0.0,            1.0,                    1.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpMask7,                         "Arpeggio Mask Step 7",                   "7",          eSynthLibUnitIndexed,    0.0,            1.0,                    1.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpMask8,                         "Arpeggio Mask Step 8",                   "8",          eSynthLibUnitIndexed,    0.0,            1.0,                    1.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpMask9,                         "Arpeggio Mask Step 9",                   "9",          eSynthLibUnitIndexed,    0.0,            1.0,                    1.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpMask10,                        "Arpeggio Mask Step 10",                  "10",         eSynthLibUnitIndexed,    0.0,            1.0,                    1.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpMask11,                        "Arpeggio Mask Step 11",                  "11",         eSynthLibUnitIndexed,    0.0,            1.0,                    1.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpMask12,                        "Arpeggio Mask Step 12",                  "12",         eSynthLibUnitIndexed,    0.0,            1.0,                    1.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpMask13,                        "Arpeggio Mask Step 13",                  "13",         eSynthLibUnitIndexed,    0.0,            1.0,                    1.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpMask14,                        "Arpeggio Mask Step 14",                  "14",         eSynthLibUnitIndexed,    0.0,            1.0,                    1.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpMask15,                        "Arpeggio Mask Step 15",                  "15",         eSynthLibUnitIndexed,    0.0,            1.0,                    1.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamArpMask16,                        "Arpeggio Mask Step 16",                  "16",         eSynthLibUnitIndexed,    0.0,            1.0,                    1.000000,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamPressure,                         "Channel Pressure",                       "Press",      eSynthLibUnitGeneric,    0.0,            1.0,                         0.0,                  0, SYNTHLIB_MIDI_AFTERTOUCH, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kNl3ParamHeadroom,                         "Headroom",                               "Head",       eSynthLibUnitIndexed,    0.0,            7.0, ALIKE_HEADROOM_DEFAULT,                       7, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamTails,                            "Tails",                                  "Tails",      eSynthLibUnitIndexed,    0.0,            1.0,                         1.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamAftertouch,                       "Aftertouch",                             "Aftertouch", eSynthLibUnitIndexed,    0.0,            1.0,                         1.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamReceiveCc,                        "Receive CCs",                            "CC In",      eSynthLibUnitIndexed,    0.0,            1.0,                         0.0,                  1, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    SYNTHLIB_CC_IN_ROWS(kNl3ParamCcIn),   // SynthLib synthlibCcIn notes §1
    {kNl3ParamMasterTune,                       "Master Tune",                            "Tune",       eSynthLibUnitGeneric,  420.0,          460.0,                         0.5,                 40, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kNl3ParamOscReset,                         "Osc Reset",                              "Osc Reset",  eSynthLibUnitIndexed,    0.0,            1.0,                         0.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamHwEngine,                          "Plug-in Engine",                        "Engine",     eSynthLibUnitIndexed,    0.0,            1.0,                         1.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kNl3ParamHwNotes,                           "Notes to Hardware",                       "Notes",      eSynthLibUnitIndexed,    0.0,            1.0,                         0.0,                  1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
};

// notes §3: measured on the instrument
const tNl3Field          gNl3Fields[] = {
    {kNl3ParamOsc1Waveform,                      370, 3, false},
    {kNl3ParamOsc1Shape,                          16, 7, false},
    {kNl3ParamOsc1Sync,                          373, 1, false},
    {kNl3ParamOsc1SyncTune,                      212, 7, false},
    {kNl3ParamOsc1NoiseSeed,                     226, 7, false},
    {kNl3ParamOsc1FmAmount,                      240, 7, false},
    {kNl3ParamOsc2Waveform,                      374, 3, false},
    {kNl3ParamOsc2Shape,                          37, 7, false},
    {kNl3ParamOsc2Sync,                          377, 1, false},
    {kNl3ParamOsc2Coarse,                         23, 7, false},
    {kNl3ParamOsc2Fine,                           30, 7, false},
    {kNl3ParamOsc2Kbt,                           378, 1, false},
    {kNl3ParamOsc2Partial,                       379, 1, false},
    {kNl3ParamOsc2SyncTune,                      219, 7, false},
    {kNl3ParamOsc2NoiseSeed,                     233, 7, false},
    {kNl3ParamOsc2FmAmount,                      247, 7, false},
    {kNl3ParamOsc2Carrier,                       254, 7, false},
    {kNl3ParamOsc2Modulator,                     268, 7, false},
    {kNl3ParamOsc2NoiseType,                     261, 7, false},
    {kNl3ParamOsc2NoiseFreq,                     275, 7, false},
    {kNl3ParamOscModAmount,                       51, 7, false},
    {kNl3ParamOscModType,                        380, 3, false},
    {kNl3ParamOscMix,                             44, 7, false},
    {kNl3ParamOscMixNoise,                       437, 1, false},
    {kNl3ParamFilterMode,                        428, 1, false},
    {kNl3ParamFilterType,                        417, 3, false},
    {kNl3ParamFilterSlope,                       420, 2, false},
    {kNl3ParamFilter2Type,                       430, 3, false},
    {kNl3ParamCutoff,                            177, 7, false},
    {kNl3ParamCutoff2,                           191, 7, false},
    {kNl3ParamResonance,                         184, 7, false},
    {kNl3ParamFilterDist,                        205, 7, false},
    {kNl3ParamFilterTrack,                       423, 1, false},
    {kNl3ParamFilterBypass,                      433, 1, false},
    {kNl3ParamFilter2Env,                        429, 1, false},
    {kNl3ParamFEnvAttack,                        121, 7, false},
    {kNl3ParamFEnvDecay,                         128, 7, false},
    {kNl3ParamFEnvSustain,                       135, 7, false},
    {kNl3ParamFEnvRelease,                       142, 7, false},
    {kNl3ParamFEnvAmount,                        170, 7, false},
    {kNl3ParamFEnvVelocity,                      422, 1, false},
    {kNl3ParamFEnvInvert,                        424, 1, false},
    {kNl3ParamFEnvExpAttack,                     427, 1, false},
    {kNl3ParamAmpAttack,                          86, 7, false},
    {kNl3ParamAmpDecay,                           93, 7, false},
    {kNl3ParamAmpSustain,                        100, 7, false},
    {kNl3ParamAmpRelease,                        107, 7, false},
    {kNl3ParamAmpExpAttack,                      425, 1, false},
    {kNl3ParamLevel,                             114, 7, false},
    {kNl3ParamLfo1Rate,                           58, 7, false},
    {kNl3ParamLfo1Amount,                         65, 7, false},
    {kNl3ParamLfo1Waveform,                      383, 3, false},
    {kNl3ParamLfo1Dest,                          386, 4, false},
    {kNl3ParamLfo1EnvKbs,                        390, 2, false},
    {kNl3ParamLfo1Mono,                          393, 1, false},
    {kNl3ParamLfo1Invert,                        395, 1, false},
    {kNl3ParamLfo1ClockSync,                     434, 1, false},
    {kNl3ParamLfo1Divisor,                       333, 7, false},
    {kNl3ParamLfo2Rate,                           72, 7, false},
    {kNl3ParamLfo2Amount,                         79, 7, false},
    {kNl3ParamLfo2Waveform,                      396, 3, false},
    {kNl3ParamLfo2Dest,                          399, 4, false},
    {kNl3ParamLfo2EnvKbs,                        403, 2, false},
    {kNl3ParamLfo2Mono,                          406, 1, false},
    {kNl3ParamLfo2Invert,                        408, 1, false},
    {kNl3ParamLfo2ClockSync,                     435, 1, false},
    {kNl3ParamLfo2Divisor,                       340, 7, false},
    {kNl3ParamMEnvAttack,                        149, 7, false},
    {kNl3ParamMEnvDecay,                         156, 7, false},
    {kNl3ParamMEnvAmount,                        163, 7, false},
    {kNl3ParamMEnvDest,                          411, 4, false},
    {kNl3ParamMEnvInvert,                        410, 1, false},
    {kNl3ParamMEnvRelease,                       415, 1, false},
    {kNl3ParamMEnvRepeat,                        416, 1, false},
    {kNl3ParamMEnvExpAttack,                     426, 1, false},
    {kNl3ParamGlideRate,                         298, 7, false},
    {kNl3ParamGlideMode,                         438, 2, false},
    {kNl3ParamVibratoRate,                       312, 7, false},
    {kNl3ParamVibratoAmount,                     319, 7, false},
    {kNl3ParamVibratoSource,                     440, 2, false},
    {kNl3ParamMono,                              442, 1, false},
    {kNl3ParamLegato,                            475, 1, false},
    {kNl3ParamMonoPriority,                      476, 2, false},
    {kNl3ParamUnison,                            445, 1, false},
    {kNl3ParamUnisonDetune,                      198, 7, false},
    {kNl3ParamOctaveShift,                       446, 3, false},
    {kNl3ParamTranspose,                         347, 7, false},
    {kNl3ParamChordMemory,                       449, 1, false},
    {kNl3ParamArpRun,                            443, 1, false},
    {kNl3ParamArpRate,                           305, 7, false},
    {kNl3ParamArpMode,                           450, 3, false},
    {kNl3ParamArpRange,                          453, 3, false},
    {kNl3ParamArpKbdSync,                        456, 1, false},
    {kNl3ParamArpClockSync,                      436, 1, false},
    {kNl3ParamArpDivisor,                        326, 7, false},
    {kNl3ParamMorphWheel_Lfo1Rate,               478, 8, true },
    {kNl3ParamMorphWheel_Lfo1Amount,             486, 8, true },
    {kNl3ParamMorphWheel_Lfo2Rate,               494, 8, true },
    {kNl3ParamMorphWheel_Lfo2Amount,             502, 8, true },
    {kNl3ParamMorphWheel_ModEnvAttack,           510, 8, true },
    {kNl3ParamMorphWheel_ModEnvDecayRelease,     518, 8, true },
    {kNl3ParamMorphWheel_ModEnvAmount,           526, 8, true },
    {kNl3ParamMorphWheel_Osc2FinePitch,          534, 8, true },
    {kNl3ParamMorphWheel_Osc2CoarsePitch,        542, 8, true },
    {kNl3ParamMorphWheel_Oscmod,                 550, 8, true },
    {kNl3ParamMorphWheel_Oscmix,                 558, 8, true },
    {kNl3ParamMorphWheel_Osc1Shape,              566, 8, true },
    {kNl3ParamMorphWheel_Osc2Shape,              574, 8, true },
    {kNl3ParamMorphWheel_AmpEnvAttack,           582, 8, true },
    {kNl3ParamMorphWheel_AmpEnvDecay,            590, 8, true },
    {kNl3ParamMorphWheel_AmpEnvSustain,          598, 8, true },
    {kNl3ParamMorphWheel_AmpEnvRelease,          606, 8, true },
    {kNl3ParamMorphWheel_FiltEnvAttack,          614, 8, true },
    {kNl3ParamMorphWheel_FiltEnvDecay,           622, 8, true },
    {kNl3ParamMorphWheel_FiltEnvSustain,         630, 8, true },
    {kNl3ParamMorphWheel_FiltEnvRelease,         638, 8, true },
    {kNl3ParamMorphWheel_FiltEnvAmount,          646, 8, true },
    {kNl3ParamMorphWheel_FiltFrequency1,         654, 8, true },
    {kNl3ParamMorphWheel_FiltFrequency2,         662, 8, true },
    {kNl3ParamMorphWheel_FiltResonance,          670, 8, true },
    {kNl3ParamMorphWheel_OutputLevel,            678, 8, true },
    {kNl3ParamMorphTouch_Lfo1Rate,               686, 8, true },
    {kNl3ParamMorphTouch_Lfo1Amount,             694, 8, true },
    {kNl3ParamMorphTouch_Lfo2Rate,               702, 8, true },
    {kNl3ParamMorphTouch_Lfo2Amount,             710, 8, true },
    {kNl3ParamMorphTouch_ModEnvAttack,           718, 8, true },
    {kNl3ParamMorphTouch_ModEnvDecayRelease,     726, 8, true },
    {kNl3ParamMorphTouch_ModEnvAmount,           734, 8, true },
    {kNl3ParamMorphTouch_Osc2FinePitch,          742, 8, true },
    {kNl3ParamMorphTouch_Osc2CoarsePitch,        750, 8, true },
    {kNl3ParamMorphTouch_Oscmod,                 758, 8, true },
    {kNl3ParamMorphTouch_Oscmix,                 766, 8, true },
    {kNl3ParamMorphTouch_Osc1Shape,              774, 8, true },
    {kNl3ParamMorphTouch_Osc2Shape,              782, 8, true },
    {kNl3ParamMorphTouch_AmpEnvAttack,           790, 8, true },
    {kNl3ParamMorphTouch_AmpEnvDecay,            798, 8, true },
    {kNl3ParamMorphTouch_AmpEnvSustain,          806, 8, true },
    {kNl3ParamMorphTouch_AmpEnvRelease,          814, 8, true },
    {kNl3ParamMorphTouch_FiltEnvAttack,          822, 8, true },
    {kNl3ParamMorphTouch_FiltEnvDecay,           830, 8, true },
    {kNl3ParamMorphTouch_FiltEnvSustain,         838, 8, true },
    {kNl3ParamMorphTouch_FiltEnvRelease,         846, 8, true },
    {kNl3ParamMorphTouch_FiltEnvAmount,          854, 8, true },
    {kNl3ParamMorphTouch_FiltFrequency1,         862, 8, true },
    {kNl3ParamMorphTouch_FiltFrequency2,         870, 8, true },
    {kNl3ParamMorphTouch_FiltResonance,          878, 8, true },
    {kNl3ParamMorphTouch_OutputLevel,            886, 8, true },
    {kNl3ParamMorphVelocity_Lfo1Rate,            894, 8, true },
    {kNl3ParamMorphVelocity_Lfo1Amount,          902, 8, true },
    {kNl3ParamMorphVelocity_Lfo2Rate,            910, 8, true },
    {kNl3ParamMorphVelocity_Lfo2Amount,          918, 8, true },
    {kNl3ParamMorphVelocity_ModEnvAttack,        926, 8, true },
    {kNl3ParamMorphVelocity_ModEnvDecayRelease,  934, 8, true },
    {kNl3ParamMorphVelocity_ModEnvAmount,        942, 8, true },
    {kNl3ParamMorphVelocity_Osc2FinePitch,       950, 8, true },
    {kNl3ParamMorphVelocity_Osc2CoarsePitch,     958, 8, true },
    {kNl3ParamMorphVelocity_Oscmod,              966, 8, true },
    {kNl3ParamMorphVelocity_Oscmix,              974, 8, true },
    {kNl3ParamMorphVelocity_Osc1Shape,           982, 8, true },
    {kNl3ParamMorphVelocity_Osc2Shape,           990, 8, true },
    {kNl3ParamMorphVelocity_AmpEnvAttack,        998, 8, true },
    {kNl3ParamMorphVelocity_AmpEnvDecay,        1006, 8, true },
    {kNl3ParamMorphVelocity_AmpEnvSustain,      1014, 8, true },
    {kNl3ParamMorphVelocity_AmpEnvRelease,      1022, 8, true },
    {kNl3ParamMorphVelocity_FiltEnvAttack,      1030, 8, true },
    {kNl3ParamMorphVelocity_FiltEnvDecay,       1038, 8, true },
    {kNl3ParamMorphVelocity_FiltEnvSustain,     1046, 8, true },
    {kNl3ParamMorphVelocity_FiltEnvRelease,     1054, 8, true },
    {kNl3ParamMorphVelocity_FiltEnvAmount,      1062, 8, true },
    {kNl3ParamMorphVelocity_FiltFrequency1,     1070, 8, true },
    {kNl3ParamMorphVelocity_FiltFrequency2,     1078, 8, true },
    {kNl3ParamMorphVelocity_FiltResonance,      1086, 8, true },
    {kNl3ParamMorphVelocity_OutputLevel,        1094, 8, true },
    {kNl3ParamMorphKbd_Lfo1Rate,                1102, 8, true },
    {kNl3ParamMorphKbd_Lfo1Amount,              1110, 8, true },
    {kNl3ParamMorphKbd_Lfo2Rate,                1118, 8, true },
    {kNl3ParamMorphKbd_Lfo2Amount,              1126, 8, true },
    {kNl3ParamMorphKbd_ModEnvAttack,            1134, 8, true },
    {kNl3ParamMorphKbd_ModEnvDecayRelease,      1142, 8, true },
    {kNl3ParamMorphKbd_ModEnvAmount,            1150, 8, true },
    {kNl3ParamMorphKbd_Osc2FinePitch,           1158, 8, true },
    {kNl3ParamMorphKbd_Osc2CoarsePitch,         1166, 8, true },
    {kNl3ParamMorphKbd_Oscmod,                  1174, 8, true },
    {kNl3ParamMorphKbd_Oscmix,                  1182, 8, true },
    {kNl3ParamMorphKbd_Osc1Shape,               1190, 8, true },
    {kNl3ParamMorphKbd_Osc2Shape,               1198, 8, true },
    {kNl3ParamMorphKbd_AmpEnvAttack,            1206, 8, true },
    {kNl3ParamMorphKbd_AmpEnvDecay,             1214, 8, true },
    {kNl3ParamMorphKbd_AmpEnvSustain,           1222, 8, true },
    {kNl3ParamMorphKbd_AmpEnvRelease,           1230, 8, true },
    {kNl3ParamMorphKbd_FiltEnvAttack,           1238, 8, true },
    {kNl3ParamMorphKbd_FiltEnvDecay,            1246, 8, true },
    {kNl3ParamMorphKbd_FiltEnvSustain,          1254, 8, true },
    {kNl3ParamMorphKbd_FiltEnvRelease,          1262, 8, true },
    {kNl3ParamMorphKbd_FiltEnvAmount,           1270, 8, true },
    {kNl3ParamMorphKbd_FiltFrequency1,          1278, 8, true },
    {kNl3ParamMorphKbd_FiltFrequency2,          1286, 8, true },
    {kNl3ParamMorphKbd_FiltResonance,           1294, 8, true },
    {kNl3ParamMorphKbd_OutputLevel,             1302, 8, true },
    {kNl3ParamChordCount,                       1310, 4, false},   // voices notes §47
    {kNl3ParamChordNote0,                       1314, 8, true },
    {kNl3ParamChordNote1,                       1322, 8, true },
    {kNl3ParamChordNote2,                       1330, 8, true },
    {kNl3ParamChordNote3,                       1338, 8, true },
    {kNl3ParamChordNote4,                       1346, 8, true },
    {kNl3ParamChordNote5,                       1354, 8, true },
    {kNl3ParamChordNote6,                       1362, 8, true },
    {kNl3ParamChordNote7,                       1370, 8, true },
    {kNl3ParamChordNote8,                       1378, 8, true },
    {kNl3ParamChordNote9,                       1386, 8, true },
    {kNl3ParamChordNote10,                      1394, 8, true },
    {kNl3ParamChordNote11,                      1402, 8, true },
    {kNl3ParamArpVariation,                      367, 3, false}, // arp notes §1
    {kNl3ParamArpSubDirection,                   358, 4, false},
    {kNl3ParamArpSubRange,                       362, 5, false},
    {kNl3ParamArpMaskLength,                     354, 4, false},
    {kNl3ParamArpMask1,                          466, 1, false},
    {kNl3ParamArpMask2,                          465, 1, false},
    {kNl3ParamArpMask3,                          464, 1, false},
    {kNl3ParamArpMask4,                          463, 1, false},
    {kNl3ParamArpMask5,                          462, 1, false},
    {kNl3ParamArpMask6,                          461, 1, false},
    {kNl3ParamArpMask7,                          460, 1, false},
    {kNl3ParamArpMask8,                          459, 1, false},
    {kNl3ParamArpMask9,                          474, 1, false},
    {kNl3ParamArpMask10,                         473, 1, false},
    {kNl3ParamArpMask11,                         472, 1, false},
    {kNl3ParamArpMask12,                         471, 1, false},
    {kNl3ParamArpMask13,                         470, 1, false},
    {kNl3ParamArpMask14,                         469, 1, false},
    {kNl3ParamArpMask15,                         468, 1, false},
    {kNl3ParamArpMask16,                         467, 1, false},
};
const uint32_t           gNl3FieldCount      = sizeof(gNl3Fields) / sizeof(gNl3Fields[0]);

// notes §4: the names of each switch's positions
static const char *const kChoiceArithmetic[] = {"FLOAT", "FIXED"};
static const char *const kChoiceAliasing[]   = {"OFF", "ON"};
static const char *const kChoiceHeadroom[]   = {"-30 DB", "-24 DB", "-18 DB", "-12 DB", "-9 DB", "-6 DB", "-3 DB", "0 DB"};   // SynthLib synthlibHeadroom.h notes §1
static const char *const kChoiceSameNote[]   = {"STACK", "PIANO"};
static const char *const kChoiceWave[]       = {"SAW", "PULSE", "TRI", "SINE", "NOISE", "DUAL SINE"};
static const char *const kChoiceOffon[]      = {"OFF", "ON"};
static const char *const kChoiceOscmod[]     = {"DM", "DIST", "FILT", "FM", "DFM", "RM"};
static const char *const kChoiceLfowave[]    = {"TRI", "SAW", "SQUARE", "RANDOM", "SMOOTH", "SPECIAL"};
static const char *const kChoiceLfo1dest[]   = {"OSC 1", "OSC 2", "OSC 1+2", "FILT 1", "FILT 2", "FILT 1+2", "SHAPE 1", "SHAPE 2", "SHAPE 1+2", "OSCMOD", "OSCMIX", "AMP"};
static const char *const kChoiceLfo2dest[]   = {"OSC 1", "OSC 2", "OSC 1+2", "FILT 1", "FILT 2", "FILT 1+2", "SHAPE 1", "SHAPE 2", "SHAPE 1+2", "OSCMOD", "RES", "PAN"};
static const char *const kChoiceModenvdest[] = {"OSC 1", "OSC 2", "OSC 1+2", "FILT 1", "FILT 2", "FILT 1+2", "SHAPE 1", "SHAPE 2", "SHAPE 1+2", "OSCMOD", "OSCMIX", "LFO 1"};
static const char *const kChoiceEnvkbs[]     = {"OFF", "ENV", "KB SYNC"};
static const char *const kChoiceDecrel[]     = {"DECAY", "RELEASE"};
static const char *const kChoiceFtype[]      = {"LP", "HP", "BP", "BR", "CLASSIC", "DIST LP"};
static const char *const kChoiceSlope[]      = {"6 dB", "12 dB", "24 dB"};
static const char *const kChoiceFmode[]      = {"SINGLE", "MULTI"};
static const char *const kChoiceF2type[]     = {"LP-BP", "LP-HP", "HP>LP", "BP-BP", "PEAK", "NOTCH"};
static const char *const kChoiceGlide[]      = {"OFF", "ON", "AUTO"};
static const char *const kChoiceVibsrc[]     = {"OFF", "A.TOUCH", "WHEEL"}; // voices notes §31: stored 1 is aftertouch, 2 the wheel
static const char *const kChoicePrio[]       = {"OFF", "LO", "HI"};         // arp notes §4: stored 1 is the lowest note, 2 the highest (the manual has them swapped)
static const char *const kChoiceOctave[]     = {"-2", "-1", "0", "+1", "+2"};
static const char *const kChoiceArpmode[]    = {"UP", "DOWN", "UP/DOWN", "RANDOM"};
static const char *const kChoiceArprange[]   = {"1", "2", "3", "4"};
static const char *const kChoiceArpvar[]     = {"NORMAL", "SUB", "MASK", "SUB+MASK"};
static const char *const kChoiceArpsub[]     = {"UP", "DOWN", "UP/DOWN", "RANDOM", "STILL"};
static const char *const kChoiceArpsubrng[]  = {"1", "2", "3", "4", "5", "6", "7", "8"};
static const char *const kChoiceArpmasklen[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"};
static const char *const kChoiceArpstep[]    = {"REST", "ON"};

static const char *const kChoiceDevice[]     = {       // the instrument's own names: 1-127, All
    "1",   "2",   "3",   "4",   "5",   "6",   "7",   "8",   "9",   "10",  "11",  "12",  "13",  "14",  "15",  "16",
    "17",  "18",  "19",  "20",  "21",  "22",  "23",  "24",  "25",  "26",  "27",  "28",  "29",  "30",  "31",  "32",
    "33",  "34",  "35",  "36",  "37",  "38",  "39",  "40",  "41",  "42",  "43",  "44",  "45",  "46",  "47",  "48",
    "49",  "50",  "51",  "52",  "53",  "54",  "55",  "56",  "57",  "58",  "59",  "60",  "61",  "62",  "63",  "64",
    "65",  "66",  "67",  "68",  "69",  "70",  "71",  "72",  "73",  "74",  "75",  "76",  "77",  "78",  "79",  "80",
    "81",  "82",  "83",  "84",  "85",  "86",  "87",  "88",  "89",  "90",  "91",  "92",  "93",  "94",  "95",  "96",
    "97",  "98",  "99",  "100", "101", "102", "103", "104", "105", "106", "107", "108", "109", "110", "111", "112",
    "113", "114", "115", "116", "117", "118", "119", "120", "121", "122", "123", "124", "125", "126", "127", "All",
};

const char * const * nl3_param_choices(uint32_t id) {
    switch (id) {
        case kNl3ParamHwDevice:
            return kChoiceDevice;

        case kNl3ParamArithmetic:
            return kChoiceArithmetic;

        case kNl3ParamAliasing:
            return kChoiceAliasing;

        case kNl3ParamHeadroom:
            return kChoiceHeadroom;

        case kNl3ParamReceiveCc:
        case kNl3ParamOscReset:
        case kNl3ParamTails:
        case kNl3ParamAftertouch:
            return kChoiceAliasing;   // OFF, ON

        case kNl3ParamSameNote:
            return kChoiceSameNote;

        case kNl3ParamHwEngine:
        case kNl3ParamHwNotes:
        case kNl3ParamHwLink:
            return kChoiceOffon;

        case kNl3ParamOsc1Waveform:
        case kNl3ParamOsc2Waveform:
            return kChoiceWave;

        case kNl3ParamOsc1Sync:
        case kNl3ParamOsc2Sync:
        case kNl3ParamOsc2Kbt:
        case kNl3ParamOsc2Partial:
        case kNl3ParamOscMixNoise:
        case kNl3ParamFilterTrack:
        case kNl3ParamFilterBypass:
        case kNl3ParamFilter2Env:
        case kNl3ParamFEnvVelocity:
        case kNl3ParamFEnvInvert:
        case kNl3ParamFEnvExpAttack:
        case kNl3ParamAmpExpAttack:
        case kNl3ParamLfo1Mono:
        case kNl3ParamLfo1Invert:
        case kNl3ParamLfo1ClockSync:
        case kNl3ParamLfo2Mono:
        case kNl3ParamLfo2Invert:
        case kNl3ParamLfo2ClockSync:
        case kNl3ParamMEnvInvert:
        case kNl3ParamMEnvRepeat:
        case kNl3ParamMEnvExpAttack:
        case kNl3ParamMono:
        case kNl3ParamLegato:
        case kNl3ParamUnison:
        case kNl3ParamChordMemory:
        case kNl3ParamArpRun:
        case kNl3ParamArpKbdSync:
        case kNl3ParamArpClockSync:
            return kChoiceOffon;

        case kNl3ParamOscModType:
            return kChoiceOscmod;

        case kNl3ParamFilterMode:
            return kChoiceFmode;

        case kNl3ParamFilterType:
            return kChoiceFtype;

        case kNl3ParamFilterSlope:
            return kChoiceSlope;

        case kNl3ParamFilter2Type:
            return kChoiceF2type;

        case kNl3ParamLfo1Waveform:
        case kNl3ParamLfo2Waveform:
            return kChoiceLfowave;

        case kNl3ParamLfo1Dest:
            return kChoiceLfo1dest;

        case kNl3ParamLfo1EnvKbs:
        case kNl3ParamLfo2EnvKbs:
            return kChoiceEnvkbs;

        case kNl3ParamLfo2Dest:
            return kChoiceLfo2dest;

        case kNl3ParamMEnvDest:
            return kChoiceModenvdest;

        case kNl3ParamMEnvRelease:
            return kChoiceDecrel;

        case kNl3ParamGlideMode:
            return kChoiceGlide;

        case kNl3ParamVibratoSource:
            return kChoiceVibsrc;

        case kNl3ParamMonoPriority:
            return kChoicePrio;

        case kNl3ParamOctaveShift:
            return kChoiceOctave;

        case kNl3ParamArpMode:
            return kChoiceArpmode;

        case kNl3ParamArpRange:
            return kChoiceArprange;

        case kNl3ParamArpVariation:
            return kChoiceArpvar;

        case kNl3ParamArpSubDirection:
            return kChoiceArpsub;

        case kNl3ParamArpSubRange:
            return kChoiceArpsubrng;

        case kNl3ParamArpMaskLength:
            return kChoiceArpmasklen;

        default:
            return ((id >= kNl3ParamArpMask1) && (id <= kNl3ParamArpMask16)) ? kChoiceArpstep : NULL;
    }
}

#define nl3_choices_Osc1Waveform     kChoiceWave
#define nl3_choices_Osc2Waveform     kChoiceWave
#define nl3_choices_Osc1Sync         kChoiceOffon
#define nl3_choices_Osc2Sync         kChoiceOffon
#define nl3_choices_Osc2Kbt          kChoiceOffon
#define nl3_choices_Osc2Partial      kChoiceOffon
#define nl3_choices_OscMixNoise      kChoiceOffon
#define nl3_choices_FilterTrack      kChoiceOffon
#define nl3_choices_FilterBypass     kChoiceOffon
#define nl3_choices_Filter2Env       kChoiceOffon
#define nl3_choices_FEnvVelocity     kChoiceOffon
#define nl3_choices_FEnvInvert       kChoiceOffon
#define nl3_choices_FEnvExpAttack    kChoiceOffon
#define nl3_choices_AmpExpAttack     kChoiceOffon
#define nl3_choices_Lfo1Mono         kChoiceOffon
#define nl3_choices_Lfo1Invert       kChoiceOffon
#define nl3_choices_Lfo1ClockSync    kChoiceOffon
#define nl3_choices_Lfo2Mono         kChoiceOffon
#define nl3_choices_Lfo2Invert       kChoiceOffon
#define nl3_choices_Lfo2ClockSync    kChoiceOffon
#define nl3_choices_MEnvInvert       kChoiceOffon
#define nl3_choices_MEnvRepeat       kChoiceOffon
#define nl3_choices_MEnvExpAttack    kChoiceOffon
#define nl3_choices_Mono             kChoiceOffon
#define nl3_choices_Legato           kChoiceOffon
#define nl3_choices_Unison           kChoiceOffon
#define nl3_choices_ChordMemory      kChoiceOffon
#define nl3_choices_ArpRun           kChoiceOffon
#define nl3_choices_ArpKbdSync       kChoiceOffon
#define nl3_choices_ArpClockSync     kChoiceOffon
#define nl3_choices_OscModType       kChoiceOscmod
#define nl3_choices_FilterMode       kChoiceFmode
#define nl3_choices_FilterType       kChoiceFtype
#define nl3_choices_FilterSlope      kChoiceSlope
#define nl3_choices_Filter2Type      kChoiceF2type
#define nl3_choices_Lfo1Waveform     kChoiceLfowave
#define nl3_choices_Lfo2Waveform     kChoiceLfowave
#define nl3_choices_Lfo1Dest         kChoiceLfo1dest
#define nl3_choices_Lfo1EnvKbs       kChoiceEnvkbs
#define nl3_choices_Lfo2EnvKbs       kChoiceEnvkbs
#define nl3_choices_Lfo2Dest         kChoiceLfo2dest
#define nl3_choices_MEnvDest         kChoiceModenvdest
#define nl3_choices_MEnvRelease      kChoiceDecrel
#define nl3_choices_GlideMode        kChoiceGlide
#define nl3_choices_VibratoSource    kChoiceVibsrc
#define nl3_choices_MonoPriority     kChoicePrio
#define nl3_choices_OctaveShift      kChoiceOctave
#define nl3_choices_ArpMode          kChoiceArpmode
#define nl3_choices_ArpRange         kChoiceArprange
#define nl3_choices_Arithmetic       kChoiceArithmetic
#define nl3_choices_Aliasing         kChoiceAliasing
#define nl3_choices_SameNote         kChoiceSameNote
#define nl3_choices_HwLink           kChoiceOffon

// ---- the panel - notes §2 ------------------------------------------------------------------------------------
static const tNl3Control kOsc1[] = {
    {kNl3ParamOsc1Waveform,  "Wave",   eSynthLibControlChoice,   5, 0.0, 1.0, NULL, nl3_choices_Osc1Waveform, {0, 0, 0}},
    {kNl3ParamOsc1Shape,     "Shape",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kNl3ParamOsc1Sync,      "Sync",   eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_Osc1Sync,     {0, 0, 0}},
    {kNl3ParamOsc1SyncTune,  "Detune", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kNl3ParamOsc1NoiseSeed, "Timbre", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kNl3ParamOsc1FmAmount,  "FM",     eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
};
static const tNl3Control kOsc2[]                = {
    {kNl3ParamOsc2Waveform, "Wave",    eSynthLibControlChoice,   5, 0.0, 1.0, NULL, nl3_choices_Osc2Waveform, {0, 0, 0}},
    {kNl3ParamOsc2Shape,    "Shape",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kNl3ParamOsc2Sync,     "Sync",    eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_Osc2Sync,     {0, 0, 0}},
    {kNl3ParamOsc2Coarse,   "Coarse",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kNl3ParamOsc2Fine,     "Fine",    eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kNl3ParamOsc2Kbt,      "KBT Off", eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_Osc2Kbt,      {0, 0, 0}},
    {kNl3ParamOsc2Partial,  "Partial", eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_Osc2Partial,  {0, 0, 0}},
};
static const tNl3Control kOsc2More[]            = {
    {kNl3ParamOsc2SyncTune,  "Detune",  eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamOsc2NoiseSeed, "Timbre",  eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamOsc2FmAmount,  "FM",      eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamOsc2Carrier,   "Carrier", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamOsc2Modulator, "Mod",     eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamOsc2NoiseType, "N Type",  eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamOsc2NoiseFreq, "N Freq",  eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tNl3Control kOscMod[]              = {
    {kNl3ParamOscModAmount, "Amount", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                    {0, 0, 0}},
    {kNl3ParamOscModType,   "Type",   eSynthLibControlChoice,   5, 0.0, 1.0, NULL, nl3_choices_OscModType,  {0, 0, 0}},
    {kNl3ParamOscMix,       "Mix",    eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                    {0, 0, 0}},
    {kNl3ParamOscMixNoise,  "Noise3", eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_OscMixNoise, {0, 0, 0}},
};
static const tNl3Control kFilter[]              = {
    {kNl3ParamFilterMode,   "Mode",     eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_FilterMode,   {0, 0, 0}},
    {kNl3ParamFilterType,   "Type",     eSynthLibControlChoice,   5, 0.0, 1.0, NULL, nl3_choices_FilterType,   {0, 0, 0}},
    {kNl3ParamFilterSlope,  "Slope",    eSynthLibControlChoice,   2, 0.0, 1.0, NULL, nl3_choices_FilterSlope,  {0, 0, 0}},
    {kNl3ParamFilter2Type,  "Multi",    eSynthLibControlChoice,   5, 0.0, 1.0, NULL, nl3_choices_Filter2Type,  {0, 0, 0}},
    {kNl3ParamCutoff,       "Freq 1",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kNl3ParamCutoff2,      "Freq 2",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kNl3ParamResonance,    "Res",      eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kNl3ParamFilterDist,   "Dist",     eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kNl3ParamFilterTrack,  "KB Track", eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_FilterTrack,  {0, 0, 0}},
    {kNl3ParamFilterBypass, "Osc2 Byp", eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_FilterBypass, {0, 0, 0}},
    {kNl3ParamFilter2Env,   "F2 Env",   eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_Filter2Env,   {0, 0, 0}},
};
static const tNl3Control kFilterEnv[]           = {
    {kNl3ParamFEnvAttack,    "Attack",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                      {0, 0, 0}},
    {kNl3ParamFEnvDecay,     "Decay",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                      {0, 0, 0}},
    {kNl3ParamFEnvSustain,   "Sustain", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                      {0, 0, 0}},
    {kNl3ParamFEnvRelease,   "Release", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                      {0, 0, 0}},
    {kNl3ParamFEnvAmount,    "Amount",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                      {0, 0, 0}},
    {kNl3ParamFEnvVelocity,  "Vel",     eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_FEnvVelocity,  {0, 0, 0}},
    {kNl3ParamFEnvInvert,    "Invert",  eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_FEnvInvert,    {0, 0, 0}},
    {kNl3ParamFEnvExpAttack, "Exp Att", eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_FEnvExpAttack, {0, 0, 0}},
};
static const tNl3Control kAmpEnv[]              = {
    {kNl3ParamAmpAttack,    "Attack",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kNl3ParamAmpDecay,     "Decay",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kNl3ParamAmpSustain,   "Sustain", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kNl3ParamAmpRelease,   "Release", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kNl3ParamAmpExpAttack, "Exp Att", eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_AmpExpAttack, {0, 0, 0}},
};
static const tNl3Control kLfo1[]                = {
    {kNl3ParamLfo1Rate,      "Rate",    eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                      {0, 0, 0}},
    {kNl3ParamLfo1Amount,    "Amount",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                      {0, 0, 0}},
    {kNl3ParamLfo1Waveform,  "Wave",    eSynthLibControlChoice,   5, 0.0, 1.0, NULL, nl3_choices_Lfo1Waveform,  {0, 0, 0}},
    {kNl3ParamLfo1Dest,      "Dest",    eSynthLibControlChoice,  11, 0.0, 1.0, NULL, nl3_choices_Lfo1Dest,      {0, 0, 0}},
    {kNl3ParamLfo1EnvKbs,    "Env/KBS", eSynthLibControlChoice,   2, 0.0, 1.0, NULL, nl3_choices_Lfo1EnvKbs,    {0, 0, 0}},
    {kNl3ParamLfo1Mono,      "Mono",    eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_Lfo1Mono,      {0, 0, 0}},
    {kNl3ParamLfo1Invert,    "Invert",  eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_Lfo1Invert,    {0, 0, 0}},
    {kNl3ParamLfo1ClockSync, "Clock",   eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_Lfo1ClockSync, {0, 0, 0}},
    {kNl3ParamLfo1Divisor,   "Divisor", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                      {0, 0, 0}},
};
static const tNl3Control kLfo2[]                = {
    {kNl3ParamLfo2Rate,      "Rate",    eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                      {0, 0, 0}},
    {kNl3ParamLfo2Amount,    "Amount",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                      {0, 0, 0}},
    {kNl3ParamLfo2Waveform,  "Wave",    eSynthLibControlChoice,   5, 0.0, 1.0, NULL, nl3_choices_Lfo2Waveform,  {0, 0, 0}},
    {kNl3ParamLfo2Dest,      "Dest",    eSynthLibControlChoice,  11, 0.0, 1.0, NULL, nl3_choices_Lfo2Dest,      {0, 0, 0}},
    {kNl3ParamLfo2EnvKbs,    "Env/KBS", eSynthLibControlChoice,   2, 0.0, 1.0, NULL, nl3_choices_Lfo2EnvKbs,    {0, 0, 0}},
    {kNl3ParamLfo2Mono,      "Mono",    eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_Lfo2Mono,      {0, 0, 0}},
    {kNl3ParamLfo2Invert,    "Invert",  eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_Lfo2Invert,    {0, 0, 0}},
    {kNl3ParamLfo2ClockSync, "Clock",   eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_Lfo2ClockSync, {0, 0, 0}},
    {kNl3ParamLfo2Divisor,   "Divisor", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                      {0, 0, 0}},
};
static const tNl3Control kModEnv[]              = {
    {kNl3ParamMEnvAttack,    "Attack",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                      {0, 0, 0}},
    {kNl3ParamMEnvDecay,     "Dec/Rel", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                      {0, 0, 0}},
    {kNl3ParamMEnvAmount,    "Amount",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                      {0, 0, 0}},
    {kNl3ParamMEnvDest,      "Dest",    eSynthLibControlChoice,  11, 0.0, 1.0, NULL, nl3_choices_MEnvDest,      {0, 0, 0}},
    {kNl3ParamMEnvInvert,    "Invert",  eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_MEnvInvert,    {0, 0, 0}},
    {kNl3ParamMEnvRelease,   "Mode",    eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_MEnvRelease,   {0, 0, 0}},
    {kNl3ParamMEnvRepeat,    "Repeat",  eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_MEnvRepeat,    {0, 0, 0}},
    {kNl3ParamMEnvExpAttack, "Exp Att", eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_MEnvExpAttack, {0, 0, 0}},
};
static const tNl3Control kGlide[]               = {
    {kNl3ParamGlideRate, "Rate",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                  {0, 0, 0}},
    {kNl3ParamGlideMode, "Glide", eSynthLibControlChoice,   2, 0.0, 1.0, NULL, nl3_choices_GlideMode, {0, 0, 0}},
};
static const tNl3Control kVibrato[]             = {
    {kNl3ParamVibratoRate,   "Rate",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                      {0, 0, 0}},
    {kNl3ParamVibratoAmount, "Amount", eSynthLibControlDial,   100, 0.0, 1.0, NULL, NULL,                      {0, 0, 0}},
    {kNl3ParamVibratoSource, "Source", eSynthLibControlChoice,   2, 0.0, 1.0, NULL, nl3_choices_VibratoSource, {0, 0, 0}},
};
static const tNl3Control kVoice[]               = {
    {kNl3ParamMono,         "Mono",     eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_Mono,         {0, 0, 0}},
    {kNl3ParamLegato,       "Legato",   eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_Legato,       {0, 0, 0}},
    {kNl3ParamMonoPriority, "Priority", eSynthLibControlChoice,   2, 0.0, 1.0, NULL, nl3_choices_MonoPriority, {0, 0, 0}},
    {kNl3ParamUnison,       "Unison",   eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_Unison,       {0, 0, 0}},
    {kNl3ParamUnisonDetune, "Detune",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kNl3ParamOctaveShift,  "Octave",   eSynthLibControlChoice,   4, 0.0, 1.0, NULL, nl3_choices_OctaveShift,  {0, 0, 0}},
    {kNl3ParamTranspose,    "Transp",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kNl3ParamChordMemory,  "Chord",    eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_ChordMemory,  {0, 0, 0}},
};
static const tNl3Control kArp[]                 = {   // arp notes §1: no KB Sync - the instrument clears it
    {kNl3ParamArpRun,       "Run",     eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_ArpRun,       {0, 0, 0}},
    {kNl3ParamArpRate,      "Rate",    eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kNl3ParamArpMode,      "Dir",     eSynthLibControlChoice,   3, 0.0, 1.0, NULL, nl3_choices_ArpMode,      {0, 0, 0}},
    {kNl3ParamArpRange,     "Octaves", eSynthLibControlChoice,   3, 0.0, 1.0, NULL, nl3_choices_ArpRange,     {0, 0, 0}},
    {kNl3ParamArpClockSync, "Clock",   eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_ArpClockSync, {0, 0, 0}},
    {kNl3ParamArpDivisor,   "Divisor", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
};
static const tNl3Control kArpMenu[]             = {
    {kNl3ParamArpVariation,    "Mode",    eSynthLibControlChoice,  3, 0.0, 1.0, NULL, kChoiceArpvar,     {0, 0, 0}},
    {kNl3ParamArpSubDirection, "Sub Dir", eSynthLibControlChoice,  4, 0.0, 1.0, NULL, kChoiceArpsub,     {0, 0, 0}},
    {kNl3ParamArpSubRange,     "Sub Rng", eSynthLibControlChoice,  7, 0.0, 1.0, NULL, kChoiceArpsubrng,  {0, 0, 0}},
    {kNl3ParamArpMaskLength,   "Length",  eSynthLibControlChoice, 15, 0.0, 1.0, NULL, kChoiceArpmasklen, {0, 0, 0}},
};
static const tNl3Control kArpMaskA[]            = {
    {kNl3ParamArpMask1, "1", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kChoiceArpstep, {0, 0, 0}},
    {kNl3ParamArpMask2, "2", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kChoiceArpstep, {0, 0, 0}},
    {kNl3ParamArpMask3, "3", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kChoiceArpstep, {0, 0, 0}},
    {kNl3ParamArpMask4, "4", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kChoiceArpstep, {0, 0, 0}},
    {kNl3ParamArpMask5, "5", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kChoiceArpstep, {0, 0, 0}},
    {kNl3ParamArpMask6, "6", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kChoiceArpstep, {0, 0, 0}},
    {kNl3ParamArpMask7, "7", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kChoiceArpstep, {0, 0, 0}},
    {kNl3ParamArpMask8, "8", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kChoiceArpstep, {0, 0, 0}},
};
static const tNl3Control kArpMaskB[]            = {
    {kNl3ParamArpMask9,  "9",  eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kChoiceArpstep, {0, 0, 0}},
    {kNl3ParamArpMask10, "10", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kChoiceArpstep, {0, 0, 0}},
    {kNl3ParamArpMask11, "11", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kChoiceArpstep, {0, 0, 0}},
    {kNl3ParamArpMask12, "12", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kChoiceArpstep, {0, 0, 0}},
    {kNl3ParamArpMask13, "13", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kChoiceArpstep, {0, 0, 0}},
    {kNl3ParamArpMask14, "14", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kChoiceArpstep, {0, 0, 0}},
    {kNl3ParamArpMask15, "15", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kChoiceArpstep, {0, 0, 0}},
    {kNl3ParamArpMask16, "16", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kChoiceArpstep, {0, 0, 0}},
};
static const tNl3Control kMorphWheelOsc[]       = {
    {kNl3ParamMorphWheel_Osc2FinePitch,   "O2 Fine", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_Osc2CoarsePitch, "O2 Crs",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_Oscmod,          "OscMod",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_Oscmix,          "OscMix",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_Osc1Shape,       "O1 Shp",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_Osc2Shape,       "O2 Shp",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tNl3Control kMorphWheelAmp[]       = {
    {kNl3ParamMorphWheel_AmpEnvAttack,  "A Att", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_AmpEnvDecay,   "A Dec", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_AmpEnvSustain, "A Sus", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_AmpEnvRelease, "A Rel", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_OutputLevel,   "Level", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tNl3Control kMorphWheelLfo[]       = {
    {kNl3ParamMorphWheel_Lfo1Rate,           "L1 Rate", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_Lfo1Amount,         "L1 Amt",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_Lfo2Rate,           "L2 Rate", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_Lfo2Amount,         "L2 Amt",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_ModEnvAttack,       "ME Att",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_ModEnvDecayRelease, "ME Dec",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_ModEnvAmount,       "ME Amt",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tNl3Control kMorphWheelFilter[]    = {
    {kNl3ParamMorphWheel_FiltEnvAttack,  "F Att",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_FiltEnvDecay,   "F Dec",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_FiltEnvSustain, "F Sus",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_FiltEnvRelease, "F Rel",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_FiltEnvAmount,  "F Amt",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_FiltFrequency1, "Freq 1", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_FiltFrequency2, "Freq 2", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphWheel_FiltResonance,  "Res",    eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tNl3Control kMorphTouchOsc[]       = {
    {kNl3ParamMorphTouch_Osc2FinePitch,   "O2 Fine", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_Osc2CoarsePitch, "O2 Crs",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_Oscmod,          "OscMod",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_Oscmix,          "OscMix",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_Osc1Shape,       "O1 Shp",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_Osc2Shape,       "O2 Shp",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tNl3Control kMorphTouchAmp[]       = {
    {kNl3ParamMorphTouch_AmpEnvAttack,  "A Att", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_AmpEnvDecay,   "A Dec", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_AmpEnvSustain, "A Sus", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_AmpEnvRelease, "A Rel", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_OutputLevel,   "Level", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tNl3Control kMorphTouchLfo[]       = {
    {kNl3ParamMorphTouch_Lfo1Rate,           "L1 Rate", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_Lfo1Amount,         "L1 Amt",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_Lfo2Rate,           "L2 Rate", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_Lfo2Amount,         "L2 Amt",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_ModEnvAttack,       "ME Att",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_ModEnvDecayRelease, "ME Dec",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_ModEnvAmount,       "ME Amt",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tNl3Control kMorphTouchFilter[]    = {
    {kNl3ParamMorphTouch_FiltEnvAttack,  "F Att",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_FiltEnvDecay,   "F Dec",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_FiltEnvSustain, "F Sus",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_FiltEnvRelease, "F Rel",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_FiltEnvAmount,  "F Amt",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_FiltFrequency1, "Freq 1", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_FiltFrequency2, "Freq 2", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphTouch_FiltResonance,  "Res",    eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tNl3Control kMorphVelocityOsc[]    = {
    {kNl3ParamMorphVelocity_Osc2FinePitch,   "O2 Fine", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_Osc2CoarsePitch, "O2 Crs",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_Oscmod,          "OscMod",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_Oscmix,          "OscMix",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_Osc1Shape,       "O1 Shp",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_Osc2Shape,       "O2 Shp",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tNl3Control kMorphVelocityAmp[]    = {
    {kNl3ParamMorphVelocity_AmpEnvAttack,  "A Att", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_AmpEnvDecay,   "A Dec", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_AmpEnvSustain, "A Sus", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_AmpEnvRelease, "A Rel", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_OutputLevel,   "Level", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tNl3Control kMorphVelocityLfo[]    = {
    {kNl3ParamMorphVelocity_Lfo1Rate,           "L1 Rate", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_Lfo1Amount,         "L1 Amt",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_Lfo2Rate,           "L2 Rate", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_Lfo2Amount,         "L2 Amt",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_ModEnvAttack,       "ME Att",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_ModEnvDecayRelease, "ME Dec",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_ModEnvAmount,       "ME Amt",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tNl3Control kMorphVelocityFilter[] = {
    {kNl3ParamMorphVelocity_FiltEnvAttack,  "F Att",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_FiltEnvDecay,   "F Dec",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_FiltEnvSustain, "F Sus",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_FiltEnvRelease, "F Rel",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_FiltEnvAmount,  "F Amt",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_FiltFrequency1, "Freq 1", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_FiltFrequency2, "Freq 2", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphVelocity_FiltResonance,  "Res",    eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tNl3Control kMorphKbdOsc[]         = {
    {kNl3ParamMorphKbd_Osc2FinePitch,   "O2 Fine", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_Osc2CoarsePitch, "O2 Crs",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_Oscmod,          "OscMod",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_Oscmix,          "OscMix",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_Osc1Shape,       "O1 Shp",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_Osc2Shape,       "O2 Shp",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tNl3Control kMorphKbdAmp[]         = {
    {kNl3ParamMorphKbd_AmpEnvAttack,  "A Att", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_AmpEnvDecay,   "A Dec", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_AmpEnvSustain, "A Sus", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_AmpEnvRelease, "A Rel", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_OutputLevel,   "Level", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tNl3Control kMorphKbdLfo[]         = {
    {kNl3ParamMorphKbd_Lfo1Rate,           "L1 Rate", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_Lfo1Amount,         "L1 Amt",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_Lfo2Rate,           "L2 Rate", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_Lfo2Amount,         "L2 Amt",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_ModEnvAttack,       "ME Att",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_ModEnvDecayRelease, "ME Dec",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_ModEnvAmount,       "ME Amt",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tNl3Control kMorphKbdFilter[]      = {
    {kNl3ParamMorphKbd_FiltEnvAttack,  "F Att",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_FiltEnvDecay,   "F Dec",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_FiltEnvSustain, "F Sus",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_FiltEnvRelease, "F Rel",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_FiltEnvAmount,  "F Amt",  eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_FiltFrequency1, "Freq 1", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_FiltFrequency2, "Freq 2", eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMorphKbd_FiltResonance,  "Res",    eSynthLibControlDial, 255, -128.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tNl3Control kOutput[]              = {
    {kNl3ParamLevel,  "Level",  eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kNl3ParamMaster, "Master", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tNl3Control kPlugin[]              = {
    {kNl3ParamMasterTune, "Tune",       eSynthLibControlDial,                   40, 420.0, 1.0, NULL, NULL,                   {0, 0, 0}},
    {kNl3ParamVoiceLimit, "Voices",     eSynthLibControlDial,   NL3_MAX_VOICES - 1,   1.0, 1.0, NULL, NULL,                   {0, 0, 0}}, // ../Docs/panel-layout.md
    {kNl3ParamSameNote,   "Same Note",  eSynthLibControlChoice,                  1,   0.0, 1.0, NULL, nl3_choices_SameNote,   {0, 0, 0}},
    {kNl3ParamAliasing,   "Anti-alias", eSynthLibControlChoice,                  1,   0.0, 1.0, NULL, nl3_choices_Aliasing,   {0, 0, 0}},
    {kNl3ParamArithmetic, "Maths",      eSynthLibControlChoice,                  1,   0.0, 1.0, NULL, nl3_choices_Arithmetic, {0, 0, 0}},
    {kNl3ParamHeadroom,   "Headroom",   eSynthLibControlDial,                    7,   0.0, 1.0, NULL, kChoiceHeadroom,        {0, 0, 0}},
    {kNl3ParamAftertouch, "Aftertouch", eSynthLibControlChoice,                  1,   0.0, 1.0, NULL, kChoiceAliasing,        {0, 0, 0}},
    {kNl3ParamOscReset,   "Osc Reset",  eSynthLibControlChoice,                  1,   0.0, 1.0, NULL, kChoiceAliasing,        {0, 0, 0}},
    {kNl3ParamTails,      "Tails",      eSynthLibControlChoice,                  1,   0.0, 1.0, NULL, kChoiceAliasing,        {0, 0, 0}},
};
static const char *const kChannels[]            = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"};
static const tNl3Control kHardware[]            = {
    {kNl3ParamHwLink,    "Link",     eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_HwLink, {0, 0, 0}},
    {kNl3ParamHwEngine,    "Engine",   eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_HwLink, {0, 0, 0}},
    {kNl3ParamHwNotes,    "Notes",   eSynthLibControlChoice,   1, 0.0, 1.0, NULL, nl3_choices_HwLink, {0, 0, 0}},
    {kNl3ParamHwChannel, "Channel",  eSynthLibControlChoice,  15, 0.0, 1.0, NULL, kChannels,          {0, 0, 0}},
    {kNl3ParamHwDevice,  "SysEx ID", eSynthLibControlChoice, 127, 0.0, 1.0, NULL, kChoiceDevice,      {0, 0, 0}},
    {kNl3ParamReceiveCc, "CC In",    eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kChoiceAliasing,    {0, 0, 0}}, // nl3Plugin notes §26
};

// Draw notes §19: the envelopes as drawn - each stage's time, the level it goes to, and its curve
#define ENV_MAX_SECONDS    (20.0)
static const tEnvStage   kFilterEnvStages[]     = {
    {kNl3ParamFEnvAttack,  SYNTHLIB_ENV_NONE,    1.0, eEnvCurveLinear,  kNl3ParamFEnvExpAttack, eEnvCurveRising },
    {kNl3ParamFEnvDecay,   kNl3ParamFEnvSustain, 0.0, eEnvCurveFalling, SYNTHLIB_ENV_NONE,      eEnvCurveFalling},
    {SYNTHLIB_ENV_NONE,    kNl3ParamFEnvSustain, 0.0, eEnvCurveLinear,  SYNTHLIB_ENV_NONE,      eEnvCurveLinear },
    {kNl3ParamFEnvRelease, SYNTHLIB_ENV_NONE,    0.0, eEnvCurveFalling, SYNTHLIB_ENV_NONE,      eEnvCurveFalling},
};
static const tEnvStage   kAmpEnvStages[]        = {
    {kNl3ParamAmpAttack,  SYNTHLIB_ENV_NONE,   1.0, eEnvCurveLinear,  kNl3ParamAmpExpAttack, eEnvCurveRising },
    {kNl3ParamAmpDecay,   kNl3ParamAmpSustain, 0.0, eEnvCurveFalling, SYNTHLIB_ENV_NONE,     eEnvCurveFalling},
    {SYNTHLIB_ENV_NONE,   kNl3ParamAmpSustain, 0.0, eEnvCurveLinear,  SYNTHLIB_ENV_NONE,     eEnvCurveLinear },
    {kNl3ParamAmpRelease, SYNTHLIB_ENV_NONE,   0.0, eEnvCurveFalling, SYNTHLIB_ENV_NONE,     eEnvCurveFalling},
};
static const tEnvStage   kModEnvStages[]        = {
    {kNl3ParamMEnvAttack, SYNTHLIB_ENV_NONE, 1.0, eEnvCurveLinear,  kNl3ParamMEnvExpAttack, eEnvCurveRising },
    {kNl3ParamMEnvDecay,  SYNTHLIB_ENV_NONE, 0.0, eEnvCurveFalling, SYNTHLIB_ENV_NONE,      eEnvCurveFalling},
};
#define ENVELOPE(stages)    {stages, sizeof(stages) / sizeof(stages[0]), 0.0, ENV_MAX_SECONDS, SYNTHLIB_ENV_NONE}
static const tEnvelope   kFilterEnvShape        = ENVELOPE(kFilterEnvStages);
static const tEnvelope   kAmpEnvShape           = ENVELOPE(kAmpEnvStages);
static const tEnvelope   kModEnvShape           = ENVELOPE(kModEnvStages);

double nl3_env_view_seconds(uint32_t paramId, double normalized, void * user) {
    double dial = normalized * 127.0;

    (void)user;

    if ((paramId == kNl3ParamFEnvAttack) || (paramId == kNl3ParamAmpAttack) || (paramId == kNl3ParamMEnvAttack)) {
        return nl3_env_attack_seconds(dial);
    }
    double half = nl3_env_half_seconds(dial);

    return (half <= 0.0) ? ENV_MAX_SECONDS : (4.0 * half);   // falling to a sixteenth; 0 holds
}

double nl3_env_view_level(uint32_t paramId, double normalized, void * user) {
    (void)user;
    return (paramId == kNl3ParamAmpSustain) ? (normalized * normalized) : normalized;   // envelope notes §3
}

#define SECTION(title, r, g, b, controls)             {title, {r, g, b}, controls, sizeof(controls) / sizeof(controls[0]), .envelope = NULL}
#define SECTION_ENV(title, r, g, b, controls, env)    {title, {r, g, b}, controls, sizeof(controls) / sizeof(controls[0]), .envelope = &env}
#define SECTION_RGB(title, rgb, controls)             {title, rgb, controls, sizeof(controls) / sizeof(controls[0]), .envelope = NULL} // a shared colour, ../Docs/panel-layout.md
static const tNl3Section kOscPage[]           = {SECTION("OSC 1", 0.30, 0.55, 0.85, kOsc1), SECTION("MOD / MIX", 0.30, 0.62, 0.72, kOscMod), SECTION("OSC 2", 0.30, 0.70, 0.60, kOsc2), SECTION("OSC 2 SYNC / FM / NOISE", 0.30, 0.70, 0.60, kOsc2More)};
static const tNl3Section kFilterPage[]        = {SECTION("FILTER", 0.90, 0.55, 0.20, kFilter), SECTION_ENV("FILTER ENV", 0.90, 0.70, 0.30, kFilterEnv, kFilterEnvShape)};
static const tNl3Section kAmpPage[]           = {SECTION_ENV("AMP ENV", 0.85, 0.75, 0.25, kAmpEnv, kAmpEnvShape), SECTION_RGB("OUTPUT", RGB_SECTION_OUTPUT, kOutput)};
static const tNl3Section kLfoPage[]           = {SECTION("LFO 1", 0.80, 0.55, 0.85, kLfo1), SECTION("LFO 2", 0.55, 0.80, 0.85, kLfo2)};
static const tNl3Section kModPage[]           = {SECTION_ENV("MOD ENV", 0.70, 0.45, 0.80, kModEnv, kModEnvShape)};
static const tNl3Section kPlayPage[]          = {SECTION_RGB("GLIDE", RGB_SECTION_PLAY, kGlide), SECTION_RGB("VIBRATO", RGB_SECTION_PLAY, kVibrato), SECTION_RGB("VOICE", RGB_SECTION_PLAY, kVoice)};
static const tNl3Section kArpPage[]           = {SECTION_RGB("ARPEGGIO", RGB_SECTION_PLAY, kArp), SECTION_RGB("SUB / MASK", RGB_SECTION_PLAY, kArpMenu), SECTION_RGB("MASK 1-8", RGB_SECTION_PLAY, kArpMaskA), SECTION_RGB("MASK 9-16", RGB_SECTION_PLAY, kArpMaskB)};
static const tNl3Section kMorphWheelPage[]    = {SECTION("WHEEL: LFO / MOD ENV", 0.85, 0.55, 0.30, kMorphWheelLfo), SECTION("WHEEL: AMP", 0.85, 0.55, 0.30, kMorphWheelAmp), SECTION("WHEEL: OSC", 0.85, 0.55, 0.30, kMorphWheelOsc), SECTION("WHEEL: FILTER", 0.85, 0.55, 0.30, kMorphWheelFilter)};
static const tNl3Section kMorphTouchPage[]    = {SECTION("AFTERTOUCH: LFO / MOD ENV", 0.85, 0.55, 0.30, kMorphTouchLfo), SECTION("AFTERTOUCH: AMP", 0.85, 0.55, 0.30, kMorphTouchAmp), SECTION("AFTERTOUCH: OSC", 0.85, 0.55, 0.30, kMorphTouchOsc), SECTION("AFTERTOUCH: FILTER", 0.85, 0.55, 0.30, kMorphTouchFilter)};
static const tNl3Section kMorphVelocityPage[] = {SECTION("VELOCITY: LFO / MOD ENV", 0.85, 0.55, 0.30, kMorphVelocityLfo), SECTION("VELOCITY: AMP", 0.85, 0.55, 0.30, kMorphVelocityAmp), SECTION("VELOCITY: OSC", 0.85, 0.55, 0.30, kMorphVelocityOsc), SECTION("VELOCITY: FILTER", 0.85, 0.55, 0.30, kMorphVelocityFilter)};
static const tNl3Section kMorphKbdPage[]      = {SECTION("KEYBOARD: LFO / MOD ENV", 0.85, 0.55, 0.30, kMorphKbdLfo), SECTION("KEYBOARD: AMP", 0.85, 0.55, 0.30, kMorphKbdAmp), SECTION("KEYBOARD: OSC", 0.85, 0.55, 0.30, kMorphKbdOsc), SECTION("KEYBOARD: FILTER", 0.85, 0.55, 0.30, kMorphKbdFilter)};
static const tNl3Section kGlobalPage[]        = {SECTION_RGB("PLUG-IN", RGB_SECTION_PLUGIN, kPlugin), SECTION_RGB("HARDWARE", RGB_SECTION_PLUGIN, kHardware)};

#define PAGE(title, sections)    {title, sections, sizeof(sections) / sizeof(sections[0])}
const tNl3Page           gNl3Pages[]          = {
    PAGE("OSC",  kOscPage),  PAGE("FILTER", kFilterPage), PAGE("AMP",   kAmpPage),        PAGE("LFO",   kLfoPage),        PAGE("MOD", kModPage),
    PAGE("PLAY", kPlayPage), PAGE("ARP",    kArpPage),    PAGE("WHEEL", kMorphWheelPage), PAGE("TOUCH", kMorphTouchPage), PAGE("VEL", kMorphVelocityPage),PAGE("KBD",kMorphKbdPage), {"PANEL", NULL, 0}, PAGE("GLOBAL", kGlobalPage),
};
const uint32_t           gNl3PageCount        = sizeof(gNl3Pages) / sizeof(gNl3Pages[0]);

// ---- the sound - notes §5: an interim mapping onto the engine as it stands, until each block is rebuilt -------

#define LFO_RATE_WORD       (22.493)        // voices notes §21: the phase step at Rate 0, words of 2^24 a cycle
#define LFO_RATE_STEPS      (9.0)           // Rate steps an octave
#define LFO_TICK_HZ         (22050.0)       // the LFOs step once every two samples
#define LFO_PITCH_CUBE      (16384.0)       // voices notes §21: semitones = Amount^3 / this
#define ENV_CUTOFF_SCALE    (1.0)           // voices notes §23: a semitone of cutoff an Amount step, at full envelope
#define BEND_SEMIS          (2.0)

static double plain(const double * v, uint32_t id) {
    return v[id] * gNl3Params[id].stepCount;
}

static int choice(const double * v, uint32_t id) {
    return (int)lround(plain(v, id));
}

static bool on(const double * v, uint32_t id) {
    return v[id] >= 0.5;
}

// voices notes §52: an eighth of a semitone a step from 48, six semitones at most
static double transpose_semis(int value) {
    return fmin(6.0, fmax(-6.0, (double)(value - 48) / 8.0));
}

// voices notes §21: the phase step, rounded as measured, in hertz
static double lfo_hz(double rate) {
    return round(LFO_RATE_WORD * exp2(rate / LFO_RATE_STEPS)) * LFO_TICK_HZ / 16777216.0;
}

// osc notes §16: Osc 2's Coarse - semitones, -64 to +63; or with Partial on a frequency ratio: from 25 (unison) up in
// halves to 10 and then whole partials to 94, down from it by binary fractions to 1/16
static double osc2_partial_ratio(long c) {
    if (c >= 44) {
        return 10.0 + (double)(c - 43);
    }

    if (c >= 25) {
        return 1.0 + (0.5 * (double)(c - 25));
    }

    if (c == 24) {
        return 0.75;
    }

    if (c >= 20) {
        return (double)(c - 15) / 16.0;
    }

    if (c >= 12) {
        return (double)(c - 3) / 64.0;
    }

    if (c >= 6) {
        return (double)(c + 5) / 128.0;
    }
    return (c >= 2) ? ((double)(c + 15) / 256.0) : (1.0 / 16.0);
}

static double osc2_coarse_semitones(double coarse, bool partial) {
    double c = fmin(127.0, fmax(0.0, coarse));

    return partial ? (12.0 * log2(osc2_partial_ratio(lround(c)))) : (c - 64.0);
}

// osc notes §19: Dual Sine's Carrier, in semitones from the note - partials 1/2, 1..9, or -1..+9 semitones
static double osc2_carrier_semitones(double dial, bool partial) {
    double c    = fmin(127.0, fmax(0.0, dial));
    long   step = partial ? (long)floor((10.0 * c) / 128.0) : (long)floor((11.0 * c) / 128.0);

    return partial ? (12.0 * log2((step == 0) ? 0.5 : (double)step)) : (double)(step - 1);
}

// ... and its Modulator, as a ratio
static double osc2_modulator_ratio(double dial, bool partial) {
    long m = lround(dial);

    return partial ? osc2_partial_ratio(m) : exp2(floor(((119.0 * (double)m) - 2432.0) / 128.0) / 12.0);
}

static double unison_step(double detune) {
    return (detune * detune / 8.0) - (0.08 * detune) + 7.45;   // voices notes §26
}

static double vibrato_semis(double amount) {
    return fmin(amount, 100.0) * 127.0 / 128.0 / 100.0;        // voices notes §31
}

static tNl3OscShape osc_shape(int waveform) {
    static const tNl3OscShape kShapes[] = {eNl3OscSaw, eNl3OscSquare, eNl3OscTriangle, eNl3OscSine}; // the instrument's Saw, Pulse, Triangle and Sine

    return ((waveform >= 0) && (waveform < 4)) ? kShapes[waveform] : eNl3OscSaw;                     // Noise and Dual Sine play as Saw for now
}

static double vibrato_hz(double rate);

// nl3Plugin notes §22: GLOBAL's Aftertouch Off reads every pressure as 0
static double pressure(const double * v) {
    return (v[kNl3ParamAftertouch] >= 0.5) ? v[kNl3ParamPressure] : 0.0;
}

void nl3_sound_from_values(const double * v, tNl3Sound * s) {
    static const int kLfoShape[6] = {2, 1, 0, 3, 4, 5};                                                               // the engine's Square, Saw, Triangle, S+H
    double           mix          = plain(v, kNl3ParamOscMix) / 127.0;
    double           mixX         = (plain(v, kNl3ParamOscMix) >= 127.0) ? 1.0 : (plain(v, kNl3ParamOscMix) / 128.0); // voices notes §36
    bool             noise3       = on(v, kNl3ParamOscMixNoise);
    int              slope        = choice(v, kNl3ParamFilterSlope);

    memset(s, 0, sizeof(*s));
    s->osc[0].shape     = osc_shape(choice(v, kNl3ParamOsc1Waveform));
    s->osc[0].noise     = choice(v, kNl3ParamOsc1Waveform) == 4;                                   // osc notes §15
    s->osc[0].width     = synthlib_word_value(nl3_pulse_width_word(plain(v, kNl3ParamOsc1Shape))); // osc notes §11
    s->osc[0].sync      = on(v, kNl3ParamOsc1Sync);                                                // osc notes §13
    s->osc[0].syncTune  = plain(v, kNl3ParamOsc1SyncTune);
    s->osc[0].level     = 1.0 - mix;
    s->osc[1].shape     = osc_shape(choice(v, kNl3ParamOsc2Waveform));
    s->osc[1].width     = synthlib_word_value(nl3_pulse_width_word(plain(v, kNl3ParamOsc2Shape)));
    s->osc[1].sync      = on(v, kNl3ParamOsc2Sync);
    s->osc[1].syncTune  = plain(v, kNl3ParamOsc2SyncTune);
    s->osc[1].semitones = osc2_coarse_semitones(plain(v, kNl3ParamOsc2Coarse), on(v, kNl3ParamOsc2Partial));   // osc notes §16
    s->osc[1].cents     = (plain(v, kNl3ParamOsc2Fine) - 64.0) * 50.0 / 64.0;
    s->osc[1].level     = noise3 ? 0.0 : mix;

    // osc notes §19: Dual Sine; Sync selects Dual Sine FM, whose modulator level is the FM Amount, not Shape
    for (int o = 0; o < 2; o++) {
        int wave = choice(v, (o == 0) ? kNl3ParamOsc1Waveform : kNl3ParamOsc2Waveform);

        if (wave == 5) {
            s->osc[o].dualSine = true;
            s->osc[o].dualFm   = s->osc[o].sync;
            s->osc[o].sync     = false;
            s->osc[o].shape    = eNl3OscSine;

            if (s->osc[o].dualFm) {
                s->osc[o].width = synthlib_word_value(nl3_pulse_width_word(plain(v, (o == 0) ? kNl3ParamOsc1FmAmount : kNl3ParamOsc2FmAmount)));
            }
        }
    }

    // osc notes §19: Osc 2 Noise - Fine picks the filter in thirds, Coarse gives way to the Noise Frequency
    if ((choice(v, kNl3ParamOsc2Waveform) == 4) && !s->osc[1].sync) {   // osc notes §22: synced, it keeps Coarse and Fine
        s->osc[1].noise2    = 1 + (int)(plain(v, kNl3ParamOsc2NoiseType) * 3.0 / 128.0);
        s->osc[1].semitones = plain(v, kNl3ParamOsc2NoiseFreq) - 64.0;
        s->osc[1].cents     = 0.0;
    }

    // osc notes §22: Noise with Sync is synched noise - its own waveform, Sync Noise Timbre choosing the restart
    for (int o = 0; o < 2; o++) {
        bool noiseWave = choice(v, (o == 0) ? kNl3ParamOsc1Waveform : kNl3ParamOsc2Waveform) == 4;

        if (noiseWave && s->osc[o].sync) {
            s->osc[o].syncNoise = true;
            s->osc[o].sync      = false;
            s->osc[o].noise     = false;
            s->osc[o].noise2    = 0;
            s->osc[o].syncSeed  = (((uint32_t)lround(plain(v, (o == 0) ? kNl3ParamOsc1NoiseSeed : kNl3ParamOsc2NoiseSeed)) * 15u) >> 7) << 19;
            s->osc[o].semitones = (o == 1) ? s->osc[o].semitones : 0.0;
        }
    }

    // osc notes §21: Keyboard Track off - Osc 2 from MIDI note 64: Coarse is the note itself, Partial plays no part, and
    // in Dual Sine A takes Coarse's note and B Modulator's, Carrier playing no part
    if (on(v, kNl3ParamOsc2Kbt)) {
        s->osc[1].fixedPitch = true;

        if (!s->osc[1].noise2) {
            s->osc[1].semitones = plain(v, kNl3ParamOsc2Coarse) - 64.0;
        }
    }

    if (s->osc[0].dualSine) {
        s->osc[0].dualRatio = s->osc[0].dualFm ? 1.0 : 2.0;   // an octave up, or 1:1 in FM
    }

    if (s->osc[1].dualSine) {   // Coarse and Fine give way to the Carrier and Modulator pitches, from the note
        double carrier = osc2_carrier_semitones(plain(v, kNl3ParamOsc2Carrier), on(v, kNl3ParamOsc2Partial));
        double b       = osc2_modulator_ratio(plain(v, kNl3ParamOsc2Modulator), on(v, kNl3ParamOsc2Partial));

        s->osc[1].semitones = carrier;
        s->osc[1].cents     = 0.0;
        s->osc[1].dualRatio = b / exp2(carrier / 12.0);

        if (s->osc[1].fixedPitch) {   // osc notes §21
            s->osc[1].semitones = plain(v, kNl3ParamOsc2Coarse) - 64.0;
            s->osc[1].dualRatio = exp2((plain(v, kNl3ParamOsc2Modulator) - plain(v, kNl3ParamOsc2Coarse)) / 12.0);
        }
    }
    s->osc[2].width   = 0.0;
    s->noiseLevel     = noise3 ? mix : 0.0;
    s->oscBypass      = on(v, kNl3ParamFilterBypass);   // voices notes §38
    s->mixX           = mixX;
    s->oscModType     = choice(v, kNl3ParamOscModType); // osc notes §17
    s->oscModAmount   = plain(v, kNl3ParamOscModAmount);

    for (int o = 0; o < NL3_OSCS; o++) {
        s->osc[o].bendRange = BEND_SEMIS;
    }

    s->cutoff         = plain(v, kNl3ParamCutoff);
    s->resonance      = plain(v, kNl3ParamResonance);
    s->level          = v[kNl3ParamLevel];
    s->masterTune     = 12.0 * log2((420.0 + plain(v, kNl3ParamMasterTune)) / 440.0);                                    // voices notes §53
    s->keyShift       = (12.0 * (choice(v, kNl3ParamOctaveShift) - 2)) + transpose_semis(choice(v, kNl3ParamTranspose)); // voices notes §33
    s->tracking       = on(v, kNl3ParamFilterTrack) ? 1.0 : 0.0;
    s->filterType     = (uint32_t)choice(v, kNl3ParamFilterType);                                                        // LP HP BP BR Classic Dist (filter notes)
    s->filterDist     = (plain(v, kNl3ParamFilterDist) >= 127.0) ? 1.0 : (plain(v, kNl3ParamFilterDist) / 128.0);        // filter notes §17
    s->filterSlope    = (uint32_t)slope;                                                                                 // 6, 12, 24 dB
    s->filterMulti    = choice(v, kNl3ParamFilterMode) == 1;
    s->filter2Type    = (uint32_t)choice(v, kNl3ParamFilter2Type);
    s->cutoff2        = plain(v, kNl3ParamCutoff2);
    s->filter2Env     = on(v, kNl3ParamFilter2Env);

    s->ampAttack      = plain(v, kNl3ParamAmpAttack);
    s->ampDecay       = plain(v, kNl3ParamAmpDecay);
    s->ampSustain     = plain(v, kNl3ParamAmpSustain);
    s->ampRelease     = plain(v, kNl3ParamAmpRelease);
    s->ampVelocity    = 64.0;
    s->ampExponential = on(v, kNl3ParamAmpExpAttack);
    s->unison         = on(v, kNl3ParamUnison);     // voices notes §26
    s->unisonStep     = unison_step(plain(v, kNl3ParamUnisonDetune));

    s->env[0]         = (tNl3ModEnv){
        .attack   = plain(v, kNl3ParamFEnvAttack), .decay = plain(v, kNl3ParamFEnvDecay),
        .sustain  = plain(v, kNl3ParamFEnvSustain), .release = plain(v, kNl3ParamFEnvRelease),
        .velocity = on(v, kNl3ParamFEnvVelocity) ? 127.0 : 64.0, .exponential = on(v, kNl3ParamFEnvExpAttack),
        .amount   = nl3_amount_steps(plain(v, kNl3ParamFEnvAmount)) * ENV_CUTOFF_SCALE, .invert = on(v, kNl3ParamFEnvInvert),   // voices notes §43
    };
    int  dest     = choice(v, kNl3ParamMEnvDest);
    bool modEnvAr = choice(v, kNl3ParamMEnvRelease) == 1;   // 1: AR

    s->env[1]         = (tNl3ModEnv){
        // envelope notes §6: AD falls to nothing held or not (Repeat starting it again while held); AR holds at the top
        .attack  = plain(v, kNl3ParamMEnvAttack), .decay = plain(v, kNl3ParamMEnvDecay), .sustain = modEnvAr ? 127.0 : 0.0,
        .release = plain(v, kNl3ParamMEnvDecay), .velocity = 64.0, .exponential = on(v, kNl3ParamMEnvExpAttack),
        .repeat  = !modEnvAr && on(v, kNl3ParamMEnvRepeat),
        .amount  = ((dest == 3) || (dest == 5)) ? (nl3_amount_steps(plain(v, kNl3ParamMEnvAmount)) * ENV_CUTOFF_SCALE) : 0.0, .invert = on(v, kNl3ParamMEnvInvert),
    };
    {
        // voices notes §24: pitch cubic in the Amount as the LFOs', Shape and Osc Mix a step a step; Invert is
        // env_both_ways()'s (voices notes §43) - a sign here as well cancelled it
        double amount = nl3_amount_steps(plain(v, kNl3ParamMEnvAmount));

        s->modEnvPitch[0] = ((dest == 0) || (dest == 2)) ? (amount * amount * amount / LFO_PITCH_CUBE) : 0.0;
        s->modEnvPitch[1] = ((dest == 1) || (dest == 2)) ? (amount * amount * amount / LFO_PITCH_CUBE) : 0.0;
        s->modEnvWidth[0] = ((dest == 6) || (dest == 8)) ? (amount / 128.0) : 0.0;
        s->modEnvWidth[1] = ((dest == 7) || (dest == 8)) ? (amount / 128.0) : 0.0;
        s->modEnvMix      = (dest == 10) ? (amount / 128.0) : 0.0;
        s->modEnvLfo1     = (dest == 11) ? amount : 0.0;
        s->modEnvOscMod   = (dest == 9) ? amount : 0.0;                                       // osc notes §17
        s->modEnvCutoff2  = ((dest == 4) || (dest == 5)) ? (amount * ENV_CUTOFF_SCALE) : 0.0; // voices notes §39
    }

    for (int l = 0; l < NL3_LFOS; l++) {
        uint32_t       at = (uint32_t)l * (kNl3ParamLfo2Rate - kNl3ParamLfo1Rate);
        tNl3LfoTargets t;

        s->lfo[l]             = (tNl3LfoSound){
            .shape  = kLfoShape[choice(v, kNl3ParamLfo1Waveform + at) % 6],
            .hz     = lfo_hz(plain(v, kNl3ParamLfo1Rate + at)),
            .keyed  = choice(v, kNl3ParamLfo1EnvKbs + at) >= 1,   // 1 Env, 2 KB Sync: both restart on a key
            .single = choice(v, kNl3ParamLfo1EnvKbs + at) == 1,   // voices notes §37
            .to     = choice(v, kNl3ParamLfo1Dest + at),
            .amount = plain(v, kNl3ParamLfo1Amount + at),
            .invert = on(v, kNl3ParamLfo1Invert + at),
            .mono   = on(v, kNl3ParamLfo1Mono + at),
            .beats  = on(v, kNl3ParamLfo1ClockSync + at) ? nl3_lfo_beats(choice(v, kNl3ParamLfo1Divisor + at)) : 0.0,   // voices notes §50
        };
        nl3_lfo_targets(l, s->lfo[l].to, s->lfo[l].amount, s->lfo[l].invert, &t);   // voices notes §21-22
        s->lfoCutoff[l]       = t.cutoff;
        s->lfoMix[l]          = t.mix;
        s->lfoAmp[l]          = t.amp;
        s->lfoCutoff2[l]      = t.cutoff2; // voices notes §39
        s->lfoOscMod[l]       = t.oscMod;
        s->lfoRes[l]          = t.res;     // voices notes §46
        s->lfoPan[l]          = t.pan;
        s->osc[0].lfoPitch[l] = t.pitch[0];
        s->osc[1].lfoPitch[l] = t.pitch[1];
        s->osc[0].lfoWidth[l] = t.width[0];
        s->osc[1].lfoWidth[l] = t.width[1];
    }

    // voices notes §31: a cent an Amount step to 100, scaled by the pressure or the wheel; 3.98 to 8 Hz
    {
        int    source = choice(v, kNl3ParamVibratoSource);
        double by     = (source == 1) ? pressure(v) : ((source == 2) ? v[kNl3ParamModWheel] : 0.0);

        s->vibratoSemis = vibrato_semis(plain(v, kNl3ParamVibratoAmount)) * (by * 127.0 / 128.0);
        s->vibratoHz    = vibrato_hz(plain(v, kNl3ParamVibratoRate));
    }
    s->glideTime   = (choice(v, kNl3ParamGlideMode) == 0) ? 0.0 : plain(v, kNl3ParamGlideRate);
    s->glideType   = (choice(v, kNl3ParamGlideMode) == 2) ? 1 : 0;
    s->mono        = on(v, kNl3ParamMono);
    s->stackDetune = plain(v, kNl3ParamUnisonDetune);
    s->priority    = choice(v, kNl3ParamMonoPriority);
    s->chordNotes  = 0;   // voices notes §47

    if (on(v, kNl3ParamChordMemory)) {
        s->chordNotes = (uint32_t)lround(plain(v, kNl3ParamChordCount));
        s->chordNotes = (s->chordNotes > NL3_CHORD_NOTES) ? NL3_CHORD_NOTES : s->chordNotes;

        for (uint32_t k = 0; k < s->chordNotes; k++) {
            s->chord[k] = (int8_t)(lround(plain(v, kNl3ParamChordNote0 + k)) - 128);
        }
    }
    s->legato      = on(v, kNl3ParamLegato);
    s->oscReset    = on(v, kNl3ParamOscReset);   // voices notes §56
    s->piano       = on(v, kNl3ParamSameNote);
    s->bend        = (2.0 * v[kNl3ParamPitchBend]) - 1.0;
    s->wheel       = v[kNl3ParamModWheel];
    s->pedal       = on(v, kNl3ParamSustainPedal);
}

// voices notes §31: measured at Rate 0, 32, 64, 96 and 127, straight between
static double vibrato_hz(double rate) {
    static const double kHz[5] = {3.976, 4.982, 6.033, 7.038, 7.998};
    double              at     = fmin(4.0, fmax(0.0, rate / 32.0));
    int                 i      = (at >= 3.0) ? 3 : (int)at;
    double              t      = (i == 3) ? ((rate - 96.0) / 31.0) : (at - i);

    return kHz[i] + (fmin(1.0, fmax(0.0, t)) * (kHz[i + 1] - kHz[i]));
}

// voices notes §25: the knob each of a group's 26 morph ranges moves, in the group's order
static const uint32_t kMorphTargets[26] = {
    kNl3ParamLfo1Rate,   kNl3ParamLfo1Amount,  kNl3ParamLfo2Rate,    kNl3ParamLfo2Amount,   kNl3ParamMEnvAttack, kNl3ParamMEnvDecay,
    kNl3ParamMEnvAmount, kNl3ParamOsc2Fine,    kNl3ParamOsc2Coarse,  kNl3ParamOscModAmount, kNl3ParamOscMix,     kNl3ParamOsc1Shape,
    kNl3ParamOsc2Shape,  kNl3ParamAmpAttack,   kNl3ParamAmpDecay,    kNl3ParamAmpSustain,   kNl3ParamAmpRelease, kNl3ParamFEnvAttack,
    kNl3ParamFEnvDecay,  kNl3ParamFEnvSustain, kNl3ParamFEnvRelease, kNl3ParamFEnvAmount,   kNl3ParamCutoff,     kNl3ParamCutoff2,
    kNl3ParamResonance,  kNl3ParamLevel,
};

// voices notes §25: range x source in knob steps, the groups adding, each knob held to its own range
// voices notes §45: what a Shape morph moves - the Shape knob edits another field in some modes: the sync pitch with
// Sync on, the FM Amount in Dual Sine FM, the timbre in synched noise
static uint32_t morph_shape_target(const double * v, uint32_t id) {
    int o    = (id == kNl3ParamOsc1Shape) ? 0 : ((id == kNl3ParamOsc2Shape) ? 1 : -1);

    // voices notes §45: Osc 2's Coarse and Fine edit the Carrier and Modulator in Dual Sine (Coarse stays Coarse with
    // Keyboard Track off), the Noise Frequency and Type in Noise
    if ((id == kNl3ParamOsc2Coarse) || (id == kNl3ParamOsc2Fine)) {
        int  wave   = choice(v, kNl3ParamOsc2Waveform);
        bool coarse = (id == kNl3ParamOsc2Coarse);

        if (wave == 5) {
            return coarse ? (on(v, kNl3ParamOsc2Kbt) ? id : kNl3ParamOsc2Carrier) : kNl3ParamOsc2Modulator;
        }
        return (wave == 4) ? (coarse ? kNl3ParamOsc2NoiseFreq : kNl3ParamOsc2NoiseType) : id;
    }

    if ((o < 0) || !on(v, (o == 0) ? kNl3ParamOsc1Sync : kNl3ParamOsc2Sync)) {
        return id;
    }
    int wave = choice(v, (o == 0) ? kNl3ParamOsc1Waveform : kNl3ParamOsc2Waveform);

    if (wave == 5) {
        return (o == 0) ? kNl3ParamOsc1FmAmount : kNl3ParamOsc2FmAmount;
    }

    if (wave == 4) {
        return (o == 0) ? kNl3ParamOsc1NoiseSeed : kNl3ParamOsc2NoiseSeed;
    }
    return (o == 0) ? kNl3ParamOsc1SyncTune : kNl3ParamOsc2SyncTune;
}

uint32_t nl3_param_knob_target(const double * values, uint32_t id) {
    return morph_shape_target(values, id);
}

bool nl3_morph_values(const double * v, float velocity, int note, double * out) {
    static const uint32_t kGroups[4] = {kNl3ParamMorphWheel_Lfo1Rate, kNl3ParamMorphTouch_Lfo1Rate, kNl3ParamMorphVelocity_Lfo1Rate, kNl3ParamMorphKbd_Lfo1Rate};
    double                wheel      = v[kNl3ParamModWheel];
    double                source[4]  = {
        (wheel >= 1.0) ? 1.0 : (wheel * 127.0 / 128.0),                                // 127 is the whole range
        (pressure(v) >= 1.0) ? 1.0 : (pressure(v) * 127.0 / 128.0),                    // aftertouch, as the wheel (law not yet measured)
        (double)velocity * 127.0 / 128.0,                                              // 127 is not quite all of it
        ((double)note + (12.0 * (choice(v, kNl3ParamOctaveShift) - 2)) - 36.0) / 48.0, // C2 to C6, and on past either end; the shifted note (voices notes §33)
    };
    bool                  any        = false;

    memcpy(out, v, sizeof(double) * kNl3ParamCount);

    for (int g = 0; g < 4; g++) {
        for (int k = 0; k < 26; k++) {
            double range = plain(v, kGroups[g] + (uint32_t)k) - 128.0;

            if ((range != 0.0) && (source[g] != 0.0)) {
                uint32_t id    = morph_shape_target(v, kMorphTargets[k]);
                double   steps = gNl3Params[id].stepCount;

                out[id] = fmin(1.0, fmax(0.0, out[id] + (range * source[g] / steps)));
                any     = true;
            }
        }
    }

    return any;
}

// arp notes §1: the arpeggiator's settings from the parameters
void nl3_arp_from_values(const double * v, tNl3ArpSettings * arp) {
    int variation = choice(v, kNl3ParamArpVariation);

    arp->run          = on(v, kNl3ParamArpRun);
    arp->direction    = choice(v, kNl3ParamArpMode);
    arp->octaves      = choice(v, kNl3ParamArpRange) + 1;
    arp->sub          = (variation == 1) || (variation == 3);
    arp->mask         = (variation == 2) || (variation == 3);
    arp->subDirection = choice(v, kNl3ParamArpSubDirection);
    arp->subRange     = choice(v, kNl3ParamArpSubRange) + 1;
    arp->maskLength   = choice(v, kNl3ParamArpMaskLength) + 1;
    arp->maskOn       = 0;

    for (int k = 0; k < NL3_ARP_MASK_STEPS; k++) {
        arp->maskOn |= on(v, (uint32_t)(kNl3ParamArpMask1 + k)) ? (uint16_t)(1u << k) : 0u;
    }

    arp->clockSync    = on(v, kNl3ParamArpClockSync);
    arp->rate         = plain(v, kNl3ParamArpRate);
    arp->divisor      = choice(v, kNl3ParamArpDivisor);
    arp->voiceMode    = on(v, kNl3ParamMono) ? (on(v, kNl3ParamLegato) ? 2 : 1) : (on(v, kNl3ParamLegato) ? 3 : 0);
    arp->priority     = choice(v, kNl3ParamMonoPriority);
}

// ---- values in their units - notes §6, from the engine's own laws ------------------------------------------------

static bool db_text(double gain, char * out, size_t len) {
    if (gain <= 0.0) {
        snprintf(out, len, "-inf dB");
    } else {
        double db = 20.0 * log10(gain);

        snprintf(out, len, "%.1f dB", (fabs(db) < 0.05) ? 0.0 : db);
    }
    return true;
}

static bool ms_text(double ms, char * out, size_t len) {
    if (ms < 10.0) {
        snprintf(out, len, "%.1f ms", ms);
    } else if (ms < 999.5) {
        snprintf(out, len, "%.0f ms", ms);
    } else {
        snprintf(out, len, (ms < 9995.0) ? "%.2f s" : "%.1f s", ms / 1000.0);
    }
    return true;
}

static bool hz_text(double hz, char * out, size_t len) {
    if (hz < 0.01) {
        snprintf(out, len, "%.4f Hz", hz);
    } else if (hz < 1.0) {
        snprintf(out, len, "%.3f Hz", hz);
    } else if (hz < 100.0) {
        snprintf(out, len, "%.2f Hz", hz);
    } else if (hz < 999.5) {
        snprintf(out, len, "%.0f Hz", hz);
    } else {
        snprintf(out, len, "%.2f kHz", hz / 1000.0);
    }
    return true;
}

// A distance either way: no sign on nothing
static bool signed_text(double value, int places, const char * unit, char * out, size_t len) {
    bool none = fabs(value) < (0.5 * pow(10.0, -places));

    snprintf(out, len, none ? "%.*f %s" : "%+.*f %s", places, none ? 0.0 : value, unit);
    return true;
}

static bool pitch_text(double semitones, bool partial, char * out, size_t len) {
    if (partial) {
        snprintf(out, len, "x %.4g", exp2(semitones / 12.0));
        return true;
    }
    return signed_text(semitones, 0, "st", out, len);
}

static bool half_text(double dial, char * out, size_t len) {
    if (dial >= 127.0) {
        snprintf(out, len, "Hold");
        return true;
    }
    return ms_text(1000.0 * nl3_env_half_seconds(dial), out, len);
}

static bool cutoff_text(double dial, char * out, size_t len) {
    if (dial >= 127.0) {
        snprintf(out, len, "Open");   // filter notes §4: the dial's top is no 127th step
        return true;
    }
    return hz_text(nl3_filter_hz(dial), out, len);
}

// An oscillator's Shape: the pulse's duty, and Osc 1's noise the corner it is closed to
static bool shape_text(int o, int wave, double dial, char * out, size_t len) {
    if (wave == 1) {
        snprintf(out, len, "%.1f %%", 50.0 * (1.0 - synthlib_word_value(nl3_pulse_width_word(dial))));   // osc notes §11
        return true;
    }
    return (o == 0) && (wave == 4) && cutoff_text(dial, out, len);
}

// Osc 2's pitch dials - osc notes §16, §19-21
static bool osc2_text(uint32_t id, const double * v, double dial, char * out, size_t len) {
    int  wave    = choice(v, kNl3ParamOsc2Waveform);
    bool partial = on(v, kNl3ParamOsc2Partial);
    bool fixed   = on(v, kNl3ParamOsc2Kbt);

    switch (id) {
        case kNl3ParamOsc2Coarse:

            if ((wave == 4) || ((wave == 5) && !fixed)) {
                return false;   // other dials set the pitch
            }
            return fixed ? hz_text(440.0 * exp2((dial - 69.0) / 12.0), out, len)
                         : pitch_text(osc2_coarse_semitones(dial, partial), partial, out, len);

        case kNl3ParamOsc2Fine:
            return (wave < 4) && signed_text((dial - 64.0) * 50.0 / 64.0, 1, "ct", out, len);

        case kNl3ParamOsc2Carrier:
            return (wave == 5) && !fixed && pitch_text(osc2_carrier_semitones(dial, partial), partial, out, len);

        case kNl3ParamOsc2Modulator:

            if (wave != 5) {
                return false;
            }
            return fixed ? hz_text(440.0 * exp2((dial - 69.0) / 12.0), out, len)
                         : pitch_text(12.0 * log2(osc2_modulator_ratio(dial, partial)), partial, out, len);

        default:
            return false;
    }
}

// How far an LFO or the Mod Env moves a pitch or a cutoff at its full swing
static bool lfo_amount_text(int l, int to, double dial, bool invert, char * out, size_t len) {
    tNl3LfoTargets t;

    nl3_lfo_targets(l, to, dial, invert, &t);

    if (to <= 2) {
        return signed_text((to == 1) ? t.pitch[1] : t.pitch[0], 2, "st", out, len);
    }
    return (to <= 5) && signed_text((invert ? -1.0 : 1.0) * ((to == 4) ? t.cutoff2 : t.cutoff), 0, "st", out, len);
}

bool nl3_param_units(uint32_t id, const double * values, char * out, size_t len) {
    static const char *const kDivisions[10]  = {"1/1", "1/2", "1/2 T", "1/4", "1/4 T", "1/8", "1/8 T", "1/16", "1/16 T", "1/32"};
    static const char *const kLfoPeriods[15] = {"32/1", "16/1", "8/1", "4/1", "2/1", "1/1", "1/2", "1/2 T", "1/4", "1/4 T", "1/8", "1/8 T", "1/16", "1/16 T", "1/32"};
    double                   dial            = round(plain(values, id));

    switch (id) {
        case kNl3ParamLevel:
            return db_text(dial * dial / (127.0 * 127.0), out, len);   // voices notes §14: the square

        case kNl3ParamMaster:
            return db_text(dial / 127.0, out, len);

        case kNl3ParamOsc1Shape:
            return shape_text(0, choice(values, kNl3ParamOsc1Waveform), dial, out, len);

        case kNl3ParamOsc2Shape:
            return shape_text(1, choice(values, kNl3ParamOsc2Waveform), dial, out, len);

        case kNl3ParamOsc1SyncTune:
        case kNl3ParamOsc2SyncTune:
            snprintf(out, len, "%.1f st", dial / 2.0);         // osc notes §13
            return true;

        case kNl3ParamOsc2Coarse:
        case kNl3ParamOsc2Fine:
        case kNl3ParamOsc2Carrier:
        case kNl3ParamOsc2Modulator:
            return osc2_text(id, values, dial, out, len);

        case kNl3ParamCutoff:
        case kNl3ParamCutoff2:
            return cutoff_text(dial, out, len);

        case kNl3ParamFEnvAttack:
        case kNl3ParamAmpAttack:
        case kNl3ParamMEnvAttack:
            return ms_text(1000.0 * nl3_env_attack_seconds(dial), out, len);

        case kNl3ParamFEnvDecay:
        case kNl3ParamFEnvRelease:
        case kNl3ParamAmpDecay:
        case kNl3ParamAmpRelease:
        case kNl3ParamMEnvDecay:
            return half_text(dial, out, len);

        case kNl3ParamAmpSustain:
        {
            double level = (dial >= 127.0) ? 1.0 : (dial / 128.0);

            return db_text(level * level, out, len);                   // envelope notes §3
        }

        case kNl3ParamFEnvAmount:
            return signed_text((on(values, kNl3ParamFEnvInvert) ? -1.0 : 1.0) * dial * ENV_CUTOFF_SCALE, 0, "st", out, len);

        case kNl3ParamMEnvAmount:
        {
            int    to   = choice(values, kNl3ParamMEnvDest);
            double sign = on(values, kNl3ParamMEnvInvert) ? -1.0 : 1.0;
            double cube = nl3_amount_steps(dial);

            if (to <= 2) {
                return signed_text(sign * cube * cube * cube / LFO_PITCH_CUBE, 2, "st", out, len);
            }
            return (to <= 5) && signed_text(sign * dial * ENV_CUTOFF_SCALE, 0, "st", out, len);
        }

        case kNl3ParamLfo1Rate:
        case kNl3ParamLfo2Rate:

            if (on(values, (id == kNl3ParamLfo1Rate) ? kNl3ParamLfo1ClockSync : kNl3ParamLfo2ClockSync)) {
                return false;   // the Divisor's
            }
            return hz_text(lfo_hz(dial), out, len);

        case kNl3ParamLfo1Divisor:
        case kNl3ParamLfo2Divisor:
            snprintf(out, len, "%s", kLfoPeriods[((int)dial * 15) >> 7]);   // voices notes §50
            return true;

        case kNl3ParamMasterTune:
            snprintf(out, len, "%.0f Hz", 420.0 + dial);
            return true;

        case kNl3ParamTranspose:
            return signed_text(transpose_semis((int)dial), 2, "st", out, len);

        case kNl3ParamLfo1Amount:
            return lfo_amount_text(0, choice(values, kNl3ParamLfo1Dest), dial, on(values, kNl3ParamLfo1Invert), out, len);

        case kNl3ParamLfo2Amount:
            return lfo_amount_text(1, choice(values, kNl3ParamLfo2Dest), dial, on(values, kNl3ParamLfo2Invert), out, len);

        case kNl3ParamGlideRate:

            if (dial < 1.0) {
                return false;
            }
            snprintf(out, len, (nl3_glide_rate(dial) < 10.0) ? "%.1f st/s" : "%.0f st/s", nl3_glide_rate(dial));
            return true;

        case kNl3ParamVibratoRate:
            return hz_text(vibrato_hz(dial), out, len);

        case kNl3ParamVibratoAmount:
            snprintf(out, len, "%.0f ct", 100.0 * vibrato_semis(dial));
            return true;

        case kNl3ParamUnisonDetune:
            snprintf(out, len, "%.1f ct", 2.0 * nl3_unison_cents(unison_step(dial)));   // voices notes §27: one copy as sharp as the other is flat
            return true;

        case kNl3ParamArpRate:
        {
            tNl3ArpSettings arp = {.clockSync = false, .rate = dial};

            if (on(values, kNl3ParamArpClockSync)) {
                return false;   // the Divisor's
            }
            return ms_text(1000.0 * nl3_arp_step_seconds(&arp, 120.0), out, len);
        }

        case kNl3ParamArpDivisor:
            snprintf(out, len, "%s", kDivisions[nl3_arp_division((int)dial)]);
            return true;

        default:
            return false;
    }
}
