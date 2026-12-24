/*
 * TiAlike - the parameters and the panel pages.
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
// Notes: Docs/code-notes/tiParams.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>

#include "tiParams.h"
#include "synthlibCcIn.h"
#include "synthlibDefs.h"
#include "tiEffects.h"
#include "tiEnvelope.h"
#include "tiFilter.h"
#include "tiLfo.h"
#include "tiVoices.h"

#ifndef ALIKE_HEADROOM_DEFAULT     // the MPC build: 0 dB (AllAlike do-mpc)
#define ALIKE_HEADROOM_DEFAULT    (5.0 / 7.0)
#endif

#ifndef ALIKE_ANTIALIAS_DEFAULT   // the MPC build: Off (AllAlike tools/do-mpc)
#define ALIKE_ANTIALIAS_DEFAULT    (1.0)
#endif
#ifndef ALIKE_SAME_NOTE_DEFAULT    // the MPC build: Piano (AllAlike do-mpc)
#define ALIKE_SAME_NOTE_DEFAULT    (0.0)
#endif

#ifndef TI_DEFAULT_VOICES
#define TI_DEFAULT_VOICES    (16)   // the MPC build passes 8 (plugin notes §18)
#endif

#define LIST                 SYNTHLIB_PARAM_LIST

// notes §1: the panel's 0..127 is each dial's plain range, as on the instrument
const tSynthLibParam     gTiParams[kTiParamCount] = {
    {kTiParamVoiceLimit,                      "Voices",                  "Voices",            eSynthLibUnitGeneric,   1.0, TI_MAX_VOICES, (TI_DEFAULT_VOICES - 1.0) / (TI_MAX_VOICES - 1), TI_MAX_VOICES - 1, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamVolume,                          "Volume",                  "Volume",            eSynthLibUnitGeneric,   0.0,         127.0,                                   100.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamOscShape,                        "Osc Shape",               "Shape",             eSynthLibUnitGeneric,   0.0,         127.0,                                    64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamPulseWidth,                      "Osc Pulse Width",         "PW",                eSynthLibUnitGeneric,   0.0,         127.0,                                             0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamCutoff,                          "Cutoff",                  "Cutoff",            eSynthLibUnitGeneric,   0.0,         127.0,                                             1.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamResonance,                       "Resonance",               "Reso",              eSynthLibUnitGeneric,   0.0,         127.0,                                             0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamFilterMode,                      "Filter Mode",             "Mode",              eSynthLibUnitIndexed,   0.0,           7.0,                                             0.0,                 7, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamCutoff2,                         "Cutoff 2",                "Cut 2",             eSynthLibUnitGeneric,   0.0,         127.0,                                    64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamResonance2,                      "Resonance 2",             "Reso 2",            eSynthLibUnitGeneric,   0.0,         127.0,                                             0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamFilter2Mode,                     "Filter 2 Mode",           "Mode 2",            eSynthLibUnitIndexed,   0.0,           3.0,                                             0.0,                 3, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamRouting,                         "Filter Routing",          "Route",             eSynthLibUnitIndexed,   0.0,           3.0,                                             0.0,                 3, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamBalance,                         "Filter Balance",          "Bal",               eSynthLibUnitGeneric,   0.0,         127.0,                                    64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamFilterLink,                      "Filter Link",             "Link",              eSynthLibUnitIndexed,   0.0,           1.0,                                             1.0,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamAmpAttack,                       "Amp Attack",              "Attack",            eSynthLibUnitGeneric,   0.0,         127.0,                                             0.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamAmpDecay,                        "Amp Decay",               "Decay",             eSynthLibUnitGeneric,   0.0,         127.0,                                             1.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamAmpSustain,                      "Amp Sustain",             "Sustain",           eSynthLibUnitGeneric,   0.0,         127.0,                                             1.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamAmpSustainTime,                  "Amp Sustain Time",        "Time",              eSynthLibUnitGeneric, -64.0,          63.0,                                    64.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamAmpRelease,                      "Amp Release",             "Release",           eSynthLibUnitGeneric,   0.0,         127.0,                                     4.0 / 127.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    // notes §3: not on the panel; the matrix reads them
    {kTiParamBend,                            "Pitch Bend",              "Pitch Bend",        eSynthLibUnitGeneric,   0.0,           1.0,                                             0.5,                 0, SYNTHLIB_MIDI_PITCH_BEND, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamPressure,                        "Channel Pressure",        "Channel Pressure",  eSynthLibUnitGeneric,   0.0,           1.0,                                               0,                 0, SYNTHLIB_MIDI_AFTERTOUCH, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamWheel,                           "Mod Wheel",               "Mod Wheel",         eSynthLibUnitGeneric,   0.0,           1.0,                                               0,                 0, SYNTHLIB_MIDI_MOD_WHEEL,  SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_PICKUP                          },
    {kTiParamBreath,                          "Breath",                  "Breath",            eSynthLibUnitGeneric,   0.0,           1.0,                                               0,                 0, SYNTHLIB_MIDI_BREATH,     SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamControl3,                        "Controller 3",            "Controller 3",      eSynthLibUnitGeneric,   0.0,           1.0,                                               0,                 0,                        3, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamFoot,                            "Foot Pedal",              "Foot Pedal",        eSynthLibUnitGeneric,   0.0,           1.0,                                               0,                 0, SYNTHLIB_MIDI_FOOT,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamData,                            "Data Entry",              "Data Entry",        eSynthLibUnitGeneric,   0.0,           1.0,                                               0,                 0,                        6, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamBalanceCc,                       "Balance",                 "Balance",           eSynthLibUnitGeneric,   0.0,           1.0,                                               0,                 0,                        8, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamControl9,                        "Controller 9",            "Controller 9",      eSynthLibUnitGeneric,   0.0,           1.0,                                               0,                 0,                        9, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamExpression,                      "Expression",              "Expression",        eSynthLibUnitGeneric,   0.0,           1.0,                                               0,                 0, SYNTHLIB_MIDI_EXPRESSION, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamControl12,                       "Controller 12",           "Controller 12",     eSynthLibUnitGeneric,   0.0,           1.0,                                               0,                 0,                       12, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamControl13,                       "Controller 13",           "Controller 13",     eSynthLibUnitGeneric,   0.0,           1.0,                                               0,                 0,                       13, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamControl14,                       "Controller 14",           "Controller 14",     eSynthLibUnitGeneric,   0.0,           1.0,                                               0,                 0,                       14, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamControl15,                       "Controller 15",           "Controller 15",     eSynthLibUnitGeneric,   0.0,           1.0,                                               0,                 0,                       15, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamControl16,                       "Controller 16",           "Controller 16",     eSynthLibUnitGeneric,   0.0,           1.0,                                               0,                 0,                       16, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamHold,                            "Hold Pedal",              "Hold Pedal",        eSynthLibUnitGeneric,   0.0,           1.0,                                               0,                 0, SYNTHLIB_MIDI_SUSTAIN,    SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamPortamentoSw,                    "Portamento Switch",       "Portamento Switch", eSynthLibUnitGeneric,   0.0,           1.0,                                               0,                 0,                       65, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamSostenuto,                       "Sostenuto",               "Sostenuto",         eSynthLibUnitGeneric,   0.0,           1.0,                                               0,                 0,                       66, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamOsc1Wave,                        "Osc 1 Wave",              "Wave",              eSynthLibUnitIndexed,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamOsc1Semi,                        "Osc 1 Semitone",          "Semi",              eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamOsc2Shape,                       "Osc 2 Shape",             "Shape",             eSynthLibUnitGeneric,   0.0,         127.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamOsc2Width,                       "Osc 2 Pulse Width",       "PW",                eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamOsc2Wave,                        "Osc 2 Wave",              "Wave",              eSynthLibUnitIndexed,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamOsc2Semi,                        "Osc 2 Semitone",          "Semi",              eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamOsc2Detune,                      "Osc 2 Detune",            "Detune",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.251969,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamFm,                              "FM Amount",               "FM",                eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamSync,                            "Osc Sync",                "Sync",              eSynthLibUnitIndexed,   0.0,           1.0,                                        0.000000,                 1, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamOscBalance,                      "Osc Balance",             "Bal",               eSynthLibUnitGeneric,   0.0,         127.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamSub,                             "Sub Volume",              "Sub",               eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamSubShape,                        "Sub Shape",               "Shape",             eSynthLibUnitIndexed,   0.0,           1.0,                                        0.000000,                 1, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamOscVolume,                       "Osc Volume",              "Volume",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamNoise,                           "Noise Volume",            "Noise",             eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamNoiseColor,                      "Noise Color",             "Color",             eSynthLibUnitGeneric,   0.0,         127.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamRing,                            "Ring Volume",             "Ring",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamEnvAmount1,                      "Filter 1 Env Amount",     "Env",               eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamEnvAmount2,                      "Filter 2 Env Amount",     "Env",               eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamKey1,                            "Filter 1 Keyfollow",      "Key",               eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamKey2,                            "Filter 2 Keyfollow",      "Key",               eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamSaturation,                      "Saturation Curve",        "Sat",               eSynthLibUnitIndexed,   0.0,          14.0,                                        0.000000,                14, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamFilterAttack,                    "Filter Attack",           "Attack",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamFilterDecay,                     "Filter Decay",            "Decay",             eSynthLibUnitGeneric,   0.0,         127.0,                                        0.362205,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamFilterSustain,                   "Filter Sustain",          "Sustain",           eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamFilterSustainTime,               "Filter Sustain Time",     "Time",              eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamFilterRelease,                   "Filter Release",          "Release",           eSynthLibUnitGeneric,   0.0,         127.0,                                        1.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamLfo1Rate,                        "LFO 1 Rate",              "Rate",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.377953,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamLfo1Shape,                       "LFO 1 Shape",             "Shape",             eSynthLibUnitIndexed,   0.0,          67.0,                                        0.014925,                67, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamLfo1Pitch,                       "LFO 1 to Osc 1",          "Pitch",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamLfo2Rate,                        "LFO 2 Rate",              "Rate",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.377953,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamLfo2Shape,                       "LFO 2 Shape",             "Shape",             eSynthLibUnitIndexed,   0.0,          67.0,                                        0.014925,                67, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamLfo2Cutoff,                      "LFO 2 to Cutoff",         "Cutoff",            eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamKeyMode,                         "Key Mode",                "Mode",              eSynthLibUnitIndexed,   0.0,           5.0,                                        0.000000,                 5, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamPortamento,                      "Portamento",              "Porta",             eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamPan,                             "Panorama",                "Pan",               eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamTranspose,                       "Transpose",               "Trans",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamPunch,                           "Punch",                   "Punch",             eSynthLibUnitGeneric,   0.0,         127.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamOsc3Mode,                        "Osc 3 Mode",              "Mode",              eSynthLibUnitGeneric,   0.0,          67.0,                                        0.000000,                67, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamOsc3Volume,                      "Osc 3 Volume",            "Volume",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamOsc3Semi,                        "Osc 3 Semitone",          "Semi",              eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamOsc3Detune,                      "Osc 3 Detune",            "Detune",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.314961,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamLfo3Rate,                        "LFO 3 Rate",              "Rate",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.740157,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamLfo3Shape,                       "LFO 3 Shape",             "Shape",             eSynthLibUnitIndexed,   0.0,          67.0,                                        0.014925,                67, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamLfo3Amount,                      "LFO 3 Amount",            "Amount",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamLfo3Fade,                        "LFO 3 Fade In",           "Fade",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamEnv3Attack,                      "Env 3 Attack",            "Attack",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.157480,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamEnv3Decay,                       "Env 3 Decay",             "Decay",             eSynthLibUnitGeneric,   0.0,         127.0,                                        0.551181,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamEnv3Sustain,                     "Env 3 Sustain",           "Sustain",           eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamEnv3SustainTime,                 "Env 3 Sustain Time",      "Time",              eSynthLibUnitGeneric, -64.0,          63.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamEnv3Release,                     "Env 3 Release",           "Release",           eSynthLibUnitGeneric,   0.0,         127.0,                                        0.551181,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamEnv4Attack,                      "Env 4 Attack",            "Attack",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.157480,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamEnv4Decay,                       "Env 4 Decay",             "Decay",             eSynthLibUnitGeneric,   0.0,         127.0,                                        0.551181,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamEnv4Sustain,                     "Env 4 Sustain",           "Sustain",           eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamEnv4SustainTime,                 "Env 4 Sustain Time",      "Time",              eSynthLibUnitGeneric, -64.0,          63.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamEnv4Release,                     "Env 4 Release",           "Release",           eSynthLibUnitGeneric,   0.0,         127.0,                                        0.551181,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamUnisonVoices,                    "Unison Voices",           "Voices",            eSynthLibUnitIndexed,   0.0,          15.0,                                        0.000000,                15, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamUnisonDetune,                    "Unison Detune",           "Detune",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.377953,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamUnisonSpread,                    "Unison Pan Spread",       "Spread",            eSynthLibUnitGeneric,   0.0,         127.0,                                        1.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamUnisonPhase,                     "Unison LFO Phase",        "Phase",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamOsc1Model,                       "Osc 1 Model",             "Model",             eSynthLibUnitIndexed,   0.0,           7.0,                                        0.000000,                 7, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamOsc2Model,                       "Osc 2 Model",             "Model",             eSynthLibUnitIndexed,   0.0,           7.0,                                        0.000000,                 7, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamMod1Source,                      "Slot 1 Source",           "Source",            eSynthLibUnitGeneric,   0.0,          39.0,                                        0.076923,                39, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamMod1Dest,                        "Slot 1 Destination",      "Dest",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.456693,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamMod1Amount,                      "Slot 1 Amount",           "Amount",            eSynthLibUnitGeneric, -64.0,          63.0,                                        0.787402,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamMod2Source,                      "Slot 2 Source",           "Source",            eSynthLibUnitGeneric,   0.0,          39.0,                                        0.000000,                39, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamMod2Dest,                        "Slot 2 Destination",      "Dest",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamMod2Amount,                      "Slot 2 Amount",           "Amount",            eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamMod3Source,                      "Slot 3 Source",           "Source",            eSynthLibUnitGeneric,   0.0,          39.0,                                        0.000000,                39, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamMod3Dest,                        "Slot 3 Destination",      "Dest",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamMod3Amount,                      "Slot 3 Amount",           "Amount",            eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamMod4Source,                      "Slot 4 Source",           "Source",            eSynthLibUnitGeneric,   0.0,          39.0,                                        0.076923,                39, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamMod4Dest,                        "Slot 4 Destination",      "Dest",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamMod4Amount,                      "Slot 4 Amount",           "Amount",            eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamMod5Source,                      "Slot 5 Source",           "Source",            eSynthLibUnitGeneric,   0.0,          39.0,                                        0.076923,                39, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamMod5Dest,                        "Slot 5 Destination",      "Dest",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamMod5Amount,                      "Slot 5 Amount",           "Amount",            eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamMod6Source,                      "Slot 6 Source",           "Source",            eSynthLibUnitGeneric,   0.0,          39.0,                                        0.076923,                39, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamMod6Dest,                        "Slot 6 Destination",      "Dest",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamMod6Amount,                      "Slot 6 Amount",           "Amount",            eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamArithmetic,                      "Arithmetic",              "Maths",             eSynthLibUnitIndexed,   0.0,           1.0,                                             0.0,                 1, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamHwLink,                          "Link Hardware",           "Link",              eSynthLibUnitIndexed,   0.0,           1.0,                                             0.0,                 1, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamDelayOn,                         "Global Delay",            "Delay",             eSynthLibUnitIndexed,   0.0,           1.0,                                             1.0,                 1, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamReverbOn,                        "Global Reverb",           "Reverb",            eSynthLibUnitIndexed,   0.0,           1.0,                                             1.0,                 1, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamA21Osc1Keyfollow,                "Osc 1 Key Follow",        "Key 1",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.755906,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA31Osc2Keyfollow,                "Osc 2 Key Follow",        "Key 2",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.755906,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA29Osc2FiltEnvAmt,               "Osc 2 Filter Env Amount", "2 Env",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA30FmFiltEnvAmt,                 "FM Filter Env Amount",    "FM Env",            eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB34OscFmMode,                    "FM Mode",                 "FM Mode",           eSynthLibUnitIndexed,   0.0,           6.0,                                        0.000000,                 6, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamB35OscInitPhase,                 "Osc Init Phase",          "Phase",             eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB30Filter1EnvPolarity,           "Filter 1 Env Polarity",   "Env 1",             eSynthLibUnitIndexed,   0.0,           1.0,                                        1.000000,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamB31Filter2EnvPolarity,           "Filter 2 Env Polarity",   "Env 2",             eSynthLibUnitIndexed,   0.0,           1.0,                                        1.000000,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamB33FilterKeytrackBase,           "Filter Key Base",         "Key Base",          eSynthLibUnitGeneric,   0.0,         127.0,                                        0.283465,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB47Osc1ShapeVelocity,            "Velocity Shape 1",        "Shape 1",           eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB48Osc2ShapeVelocity,            "Velocity Shape 2",        "Shape 2",           eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB49PulsewidthVelocity,           "Velocity PW",             "PW",                eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB50FmAmountVelocity,             "Velocity FM",             "FM",                eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB54Flt1EnvamtVelocity,           "Velocity Env 1",          "Env 1",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB55Flt2EnvamtVelocity,           "Velocity Env 2",          "Env 2",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB56Resonance1Velocity,           "Velocity Reso 1",         "Reso 1",            eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB57Resonance2Velocity,           "Velocity Reso 2",         "Reso 2",            eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB60AmpVelocity,                  "Velocity Amp",            "Amp",               eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB61PanoramaVelocity,             "Velocity Pan",            "Pan",               eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA69Lfo1EnvMode,                  "LFO 1 Env Mode",          "Env Mode",          eSynthLibUnitIndexed,   0.0,           1.0,                                        0.000000,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamA70Lfo1Mode,                     "LFO 1 Mode",              "Mode",              eSynthLibUnitIndexed,   0.0,           1.0,                                        0.000000,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamA71Lfo1Symmetry,                 "LFO 1 Symmetry",          "Symmetry",          eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA72Lfo1Keyfollow,                "LFO 1 Key",               "Key",               eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA73Lfo1Keytrigger,               "LFO 1 Trigger",           "Trigger",           eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB18Lfo1Clock,                    "LFO 1 Clock",             "Clock",             eSynthLibUnitIndexed,   0.0,          21.0,                                        0.000000,                21, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamA75Osc2Lfo1Amount,               "LFO 1 Osc 2",             "Osc 2",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA76PwLfo1Amount,                 "LFO 1 PW",                "PW",                eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA77ResoLfo1Amount,               "LFO 1 Reso",              "Reso",              eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA78FiltgainLfo1Amount,           "LFO 1 Gain",              "Gain",              eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA81Lfo2EnvMode,                  "LFO 2 Env Mode",          "Env Mode",          eSynthLibUnitIndexed,   0.0,           1.0,                                        0.000000,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamA82Lfo2Mode,                     "LFO 2 Mode",              "Mode",              eSynthLibUnitIndexed,   0.0,           1.0,                                        0.000000,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamA83Lfo2Symmetry,                 "LFO 2 Symmetry",          "Symmetry",          eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA84Lfo2Keyfollow,                "LFO 2 Key",               "Key",               eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA85Lfo2Keytrigger,               "LFO 2 Trigger",           "Trigger",           eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB19Lfo2Clock,                    "LFO 2 Clock",             "Clock",             eSynthLibUnitIndexed,   0.0,          21.0,                                        0.000000,                21, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamA86ShapeLfo2Amount,              "LFO 2 To Shape",          "Shape",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA87FmLfo2Amount,                 "LFO 2 FM",                "FM",                eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA89Cutoff2Lfo2Amount,            "LFO 2 Cutoff 2",          "Cutoff 2",          eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA90PanLfo2Amount,                "LFO 2 Pan",               "Pan",               eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB9Lfo3Mode,                      "LFO 3 Mode",              "Mode",              eSynthLibUnitIndexed,   0.0,           1.0,                                        0.000000,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamB10Lfo3Keyfollow,                "LFO 3 Key",               "Key",               eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB11Lfo3Destination,              "LFO 3 Dest",              "Dest",              eSynthLibUnitIndexed,   0.0,           6.0,                                        0.166667,                 6, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamB21Lfo3Clock,                    "LFO 3 Clock",             "Clock",             eSynthLibUnitIndexed,   0.0,          21.0,                                        0.000000,                21, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamB79Lfo1AssignDest,               "LFO Assign 1 Dest",       "1 Dest",            eSynthLibUnitIndexed,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamB80Lfo1AssignAmount,             "LFO Assign 1 Amount",     "1 Amount",          eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB81Lfo2AssignDest,               "LFO Assign 2 Dest",       "2 Dest",            eSynthLibUnitIndexed,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamB82Lfo2AssignAmount,             "LFO Assign 2 Amount",     "2 Amount",          eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB16ClockTempo,                   "Sound Tempo",             "Tempo",             eSynthLibUnitGeneric,   0.0,         127.0,                                        0.448819,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB25ControlSmoothMode,            "Control Smooth",          "Smooth",            eSynthLibUnitIndexed,   0.0,          20.0,                                        0.050000,                20, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamB26BenderRangeUp,                "Control Bend Up",         "Bend Up",           eSynthLibUnitGeneric, -64.0,          63.0,                                        0.519685,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB27BenderRangeDown,              "Control Bend Dn",         "Bend Dn",           eSynthLibUnitGeneric, -64.0,          63.0,                                        0.488189,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC37Osc1WavetableSync,            "Osc 1 Table Sync",        "Sync",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC42Osc1WavetableFormantshift,    "Osc 1 Table Formant",     "Formant",           eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC43Osc1WavetableInternalDetune,  "Osc 1 Table Detune",      "Detune",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC44Osc1WavetableInterpolation,   "Osc 1 Table Smooth",      "Smooth",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC57Osc2WavetableSync,            "Osc 2 Table Sync",        "Sync",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC62Osc2WavetableFormantshift,    "Osc 2 Table Formant",     "Formant",           eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC63Osc2WavetableInternalDetune,  "Osc 2 Table Detune",      "Detune",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC64Osc2WavetableInterpolation,   "Osc 2 Table Smooth",      "Smooth",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB100DistortionCurve,             "Distortion Curve",        "Curve",             eSynthLibUnitIndexed,   0.0,          25.0,                                        0.000000,                25, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamB101DistortionIntensity,         "Distortion Amount",       "Amount",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC70PatchDistortionTrebleBooster, "Distortion Treble",       "Treble",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC71PatchDistortionHighCut,       "Distortion High Cut",     "High Cut",          eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC72PatchDistortionMix,           "Distortion Mix",          "Mix",               eSynthLibUnitGeneric,   0.0,         127.0,                                        1.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC73PatchDistortionQuality,       "Distortion Quality",      "Quality",           eSynthLibUnitGeneric,   0.0,         127.0,                                        1.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC74PatchDistortionTone127,       "Distortion Tone",         "Tone",              eSynthLibUnitGeneric, -64.0,          63.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC26CharacterType,                "Character Type",          "Type",              eSynthLibUnitIndexed,   0.0,           8.0,                                        0.000000,                 8, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamB97BassIntensity,                "Character Amount",        "Amount",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.314961,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB98BassTune,                     "Character Tune",          "Tune",              eSynthLibUnitGeneric, -64.0,          63.0,                                        0.251969,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC19FilterBankType,               "Filterbank Type",         "Type",              eSynthLibUnitIndexed,   0.0,          11.0,                                        0.000000,                11, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamC20FilterBankMix,                "Filterbank Mix",          "Mix",               eSynthLibUnitGeneric,   0.0,         127.0,                                        1.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC21FilterBankCombFrequency,      "Filterbank Freq",         "Freq",              eSynthLibUnitGeneric,   0.0,          96.0,                                        0.000000,                96, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC22FilterBankStereoPhase,        "Filterbank Stereo",       "Stereo",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC23FilterBankFilterType,         "Filterbank Shape L",      "Shape L",           eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC24FilterBankShapeR,             "Filterbank Shape R",      "Shape R",           eSynthLibUnitGeneric, -64.0,          63.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC25FilterBankResonance,          "Filterbank Reso",         "Reso",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA103ChorusType,                  "Chorus Type",             "Type",              eSynthLibUnitIndexed,   0.0,           6.0,                                        0.166667,                 6, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamA104ChorusMix2,                  "Chorus Mix 2",            "Mix 2",             eSynthLibUnitGeneric,   0.0,         127.0,                                        1.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA105ChorusMix,                   "Chorus Mix",              "Mix",               eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA106ChorusRate,                  "Chorus Rate",             "Rate",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.543307,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA107ChorusDistance,              "Chorus Distance",         "Distance",          eSynthLibUnitGeneric,   0.0,         127.0,                                        0.125984,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA108ChorusAmount,                "Chorus Depth",            "Depth",             eSynthLibUnitGeneric, -64.0,          63.0,                                        1.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA109ChorusFeedback,              "Chorus Feedback",         "Feedback",          eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA110ChorusLfoShape,              "Chorus LFO",              "LFO",               eSynthLibUnitIndexed,   0.0,           5.0,                                        0.200000,                 5, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamA111ChorusXOver,                 "Chorus X Over",           "X Over",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB84PhaserMode,                   "Phaser Stages",           "Stages",            eSynthLibUnitIndexed,   0.0,           5.0,                                        0.600000,                 5, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamB85PhaserMix,                    "Phaser Mix",              "Mix",               eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB86PhaserRate,                   "Phaser Rate",             "Rate",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.283465,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB87PhaserDepth,                  "Phaser Depth",            "Depth",             eSynthLibUnitGeneric,   0.0,         127.0,                                        0.881890,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB88PhaserFrequency,              "Phaser Freq",             "Freq",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.377953,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB89PhaserFeedback,               "Phaser Feedback",         "Feedback",          eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB90PhaserSpread,                 "Phaser Spread",           "Spread",            eSynthLibUnitGeneric,   0.0,         127.0,                                        1.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB95LoweqGain,                    "Eq Low",                  "Low",               eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB45LoweqFrequency,               "Eq Low Hz",               "Low Hz",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.338583,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB92MideqGain,                    "Eq Mid",                  "Mid",               eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB93MideqFrequency,               "Eq Mid Hz",               "Mid Hz",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.559055,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB94MideqQFactor,                 "Eq Mid Q",                "Mid Q",             eSynthLibUnitGeneric,   0.0,         127.0,                                        0.401575,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB96HigheqGain,                   "Eq High",                 "High",              eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB46HigheqFrequency,              "Eq High Hz",              "High Hz",           eSynthLibUnitGeneric,   0.0,         127.0,                                        0.669291,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA112DelayMode,                   "Delay Mode",              "Mode",              eSynthLibUnitIndexed,   0.0,          22.0,                                        0.045455,                22, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamA113DelaySend,                   "Delay Send",              "Send",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA114DelayTapeDelayTime,          "Delay Time",              "Time",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA115DelayFeedback,               "Delay Feedback",          "Feedback",          eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA116DlyRateRevDecay,             "Delay Rate",              "Rate",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.125984,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA117DlyDepth,                    "Delay Depth",             "Depth",             eSynthLibUnitGeneric,   0.0,         127.0,                                        0.094488,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamA118DelayLfoShape,               "Delay LFO",               "LFO",               eSynthLibUnitIndexed,   0.0,           5.0,                                        0.200000,                 5, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamA119DelayColor,                  "Delay Color",             "Color",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB20DelayClock,                   "Delay Clock",             "Clock",             eSynthLibUnitIndexed,   0.0,          16.0,                                        0.000000,                16, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamC10DelayType,                    "Tape Type",               "Type",              eSynthLibUnitIndexed,   0.0,           3.0,                                        0.000000,                 3, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamC12DelayTapeDelayRatio,          "Tape Ratio",              "Ratio",             eSynthLibUnitIndexed,   0.0,           6.0,                                        0.500000,                 6, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamC13DelayTapeDelayLeftClock,      "Tape Left",               "Left",              eSynthLibUnitIndexed,   0.0,           5.0,                                        0.800000,                 5, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamC14DelayTapeDelayRightClock,     "Tape Right",              "Right",             eSynthLibUnitIndexed,   0.0,           5.0,                                        0.400000,                 5, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamC17DelayTapeDelayBandwidth,      "Tape Band",               "Band",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC1ReverbMode,                    "Reverb Mode",             "Mode",              eSynthLibUnitIndexed,   0.0,           3.0,                                        0.333333,                 3, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamC2ReverbSend,                    "Reverb Send",             "Send",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC3ReverbType,                    "Reverb Type",             "Type",              eSynthLibUnitIndexed,   0.0,           3.0,                                        0.666667,                 3, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamC4ReverbTime,                    "Reverb Time",             "Time",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.535433,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC5ReverbDamping,                 "Reverb Damping",          "Damping",           eSynthLibUnitGeneric,   0.0,         127.0,                                        0.157480,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC6ReverbColor,                   "Reverb Color",            "Color",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC7ReverbPredelay,                "Reverb Predelay",         "Predelay",          eSynthLibUnitGeneric,   0.0,          92.0,                                        0.010870,                92, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC8ReverbClock,                   "Reverb Clock",            "Clock",             eSynthLibUnitIndexed,   0.0,          16.0,                                        0.000000,                16, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamC9ReverbFeedback,                "Reverb Feedback",         "Feedback",          eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC90Assign1Destination2,          "Slot 1 Destination 2",    "Dest 2",            eSynthLibUnitIndexed,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamC91Assign1Amount2,               "Slot 1 Amount 2",         "Amt 2",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC92Assign1Destination3,          "Slot 1 Destination 3",    "Dest 3",            eSynthLibUnitIndexed,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamC93Assign1Amount3,               "Slot 1 Amount 3",         "Amt 3",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB70Assign2Destination2,          "Slot 2 Destination 2",    "Dest 2",            eSynthLibUnitIndexed,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamB71Assign2Amount2,               "Slot 2 Amount 2",         "Amt 2",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC94Assign2Destination3,          "Slot 2 Destination 3",    "Dest 3",            eSynthLibUnitIndexed,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamC95Assign2Amount3,               "Slot 2 Amount 3",         "Amt 3",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB75Assign3Destination2,          "Slot 3 Destination 2",    "Dest 2",            eSynthLibUnitIndexed,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamB76Assign3Amount2,               "Slot 3 Amount 2",         "Amt 2",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB77Assign3Destination3,          "Slot 3 Destination 3",    "Dest 3",            eSynthLibUnitIndexed,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamB78Assign3Amount3,               "Slot 3 Amount 3",         "Amt 3",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC96Assign4Destination2,          "Slot 4 Destination 2",    "Dest 2",            eSynthLibUnitIndexed,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamC97Assign4Amount2,               "Slot 4 Amount 2",         "Amt 2",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC98Assign4Destination3,          "Slot 4 Destination 3",    "Dest 3",            eSynthLibUnitIndexed,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamC99Assign4Amount3,               "Slot 4 Amount 3",         "Amt 3",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC100Assign5Destination2,         "Slot 5 Destination 2",    "Dest 2",            eSynthLibUnitIndexed,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamC101Assign5Amount2,              "Slot 5 Amount 2",         "Amt 2",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC102Assign5Destination3,         "Slot 5 Destination 3",    "Dest 3",            eSynthLibUnitIndexed,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamC103Assign5Amount3,              "Slot 5 Amount 3",         "Amt 3",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC104Assign6Destination2,         "Slot 6 Destination 2",    "Dest 2",            eSynthLibUnitIndexed,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamC105Assign6Amount2,              "Slot 6 Amount 2",         "Amt 2",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamC106Assign6Destination3,         "Slot 6 Destination 3",    "Dest 3",            eSynthLibUnitIndexed,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamC107Assign6Amount3,              "Slot 6 Amount 3",         "Amt 3",             eSynthLibUnitGeneric, -64.0,          63.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamProgram,                         "Program",                 "Program",           eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_PROGRAM | SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE},
    {kTiParamBank,                            "Bank Select",             "Bank",              eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127,                       32, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMaster,                          "Master Volume",           "Master",            eSynthLibUnitGeneric,   0.0,         127.0,                                             1.0,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB15ArpMode,                      "Arp Mode",                "Mode",              eSynthLibUnitIndexed,   0.0,           7.0,                                        0.000000,                 7, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamB2ArpPattern,                    "Arp Pattern",             "Pattern",           eSynthLibUnitGeneric,   0.0,          63.0,                                        0.000000,                63, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB3ArpOctaves,                    "Arp Octaves",             "Octaves",           eSynthLibUnitIndexed,   0.0,           3.0,                                        0.000000,                 3, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamB4ArpHold,                       "Arp Hold",                "Hold",              eSynthLibUnitIndexed,   0.0,           1.0,                                        0.000000,                 1, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamB5ArpNoteLength,                 "Arp Note Length",         "Length",            eSynthLibUnitGeneric,   0.0,         127.0,                                        0.503937,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB6ArpSwing,                      "Arp Swing",               "Swing",             eSynthLibUnitGeneric,   0.0,         127.0,                                        0.000000,               127, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamB17ArpClock,                     "Arp Clock",               "Clock",             eSynthLibUnitIndexed,   0.0,          17.0,                                        0.235294,                17, SYNTHLIB_MIDI_NONE,       LIST                                                                   },
    {kTiParamAntiAlias,                       "Anti-alias",              "AA",                eSynthLibUnitIndexed,   0.0,           1.0, ALIKE_ANTIALIAS_DEFAULT,                                         1, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamSameNote,                        "Same Note",               "Same",              eSynthLibUnitIndexed,   0.0,           1.0, ALIKE_SAME_NOTE_DEFAULT,                                         1, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamHeadroom,                        "Headroom",                "Head",              eSynthLibUnitIndexed,   0.0,           7.0, ALIKE_HEADROOM_DEFAULT,                                          7, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamTails,                           "Tails",                   "Tails",             eSynthLibUnitIndexed,   0.0,           1.0,                                             1.0,                 1, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamPressureMode,                    "Pressure",                "Pressure",          eSynthLibUnitIndexed,   0.0,           2.0,                                             0.0,                 2, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamMpePressure + 0,                 "MPE Pressure 2",          "Press 2",           eSynthLibUnitGeneric,   0.0,           1.0,                                             0.0,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpePressure + 1,                 "MPE Pressure 3",          "Press 3",           eSynthLibUnitGeneric,   0.0,           1.0,                                             0.0,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpePressure + 2,                 "MPE Pressure 4",          "Press 4",           eSynthLibUnitGeneric,   0.0,           1.0,                                             0.0,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpePressure + 3,                 "MPE Pressure 5",          "Press 5",           eSynthLibUnitGeneric,   0.0,           1.0,                                             0.0,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpePressure + 4,                 "MPE Pressure 6",          "Press 6",           eSynthLibUnitGeneric,   0.0,           1.0,                                             0.0,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpePressure + 5,                 "MPE Pressure 7",          "Press 7",           eSynthLibUnitGeneric,   0.0,           1.0,                                             0.0,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpePressure + 6,                 "MPE Pressure 8",          "Press 8",           eSynthLibUnitGeneric,   0.0,           1.0,                                             0.0,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpePressure + 7,                 "MPE Pressure 9",          "Press 9",           eSynthLibUnitGeneric,   0.0,           1.0,                                             0.0,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpePressure + 8,                 "MPE Pressure 10",         "Press 10",          eSynthLibUnitGeneric,   0.0,           1.0,                                             0.0,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpePressure + 9,                 "MPE Pressure 11",         "Press 11",          eSynthLibUnitGeneric,   0.0,           1.0,                                             0.0,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpePressure + 10,                "MPE Pressure 12",         "Press 12",          eSynthLibUnitGeneric,   0.0,           1.0,                                             0.0,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpePressure + 11,                "MPE Pressure 13",         "Press 13",          eSynthLibUnitGeneric,   0.0,           1.0,                                             0.0,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpePressure + 12,                "MPE Pressure 14",         "Press 14",          eSynthLibUnitGeneric,   0.0,           1.0,                                             0.0,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpePressure + 13,                "MPE Pressure 15",         "Press 15",          eSynthLibUnitGeneric,   0.0,           1.0,                                             0.0,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpePressure + 14,                "MPE Pressure 16",         "Press 16",          eSynthLibUnitGeneric,   0.0,           1.0,                                             0.0,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpeBend + 0,                     "MPE Bend 2",              "Bend 2",            eSynthLibUnitGeneric,   0.0,           1.0,                                             0.5,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpeBend + 1,                     "MPE Bend 3",              "Bend 3",            eSynthLibUnitGeneric,   0.0,           1.0,                                             0.5,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpeBend + 2,                     "MPE Bend 4",              "Bend 4",            eSynthLibUnitGeneric,   0.0,           1.0,                                             0.5,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpeBend + 3,                     "MPE Bend 5",              "Bend 5",            eSynthLibUnitGeneric,   0.0,           1.0,                                             0.5,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpeBend + 4,                     "MPE Bend 6",              "Bend 6",            eSynthLibUnitGeneric,   0.0,           1.0,                                             0.5,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpeBend + 5,                     "MPE Bend 7",              "Bend 7",            eSynthLibUnitGeneric,   0.0,           1.0,                                             0.5,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpeBend + 6,                     "MPE Bend 8",              "Bend 8",            eSynthLibUnitGeneric,   0.0,           1.0,                                             0.5,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpeBend + 7,                     "MPE Bend 9",              "Bend 9",            eSynthLibUnitGeneric,   0.0,           1.0,                                             0.5,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpeBend + 8,                     "MPE Bend 10",             "Bend 10",           eSynthLibUnitGeneric,   0.0,           1.0,                                             0.5,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpeBend + 9,                     "MPE Bend 11",             "Bend 11",           eSynthLibUnitGeneric,   0.0,           1.0,                                             0.5,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpeBend + 10,                    "MPE Bend 12",             "Bend 12",           eSynthLibUnitGeneric,   0.0,           1.0,                                             0.5,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpeBend + 11,                    "MPE Bend 13",             "Bend 13",           eSynthLibUnitGeneric,   0.0,           1.0,                                             0.5,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpeBend + 12,                    "MPE Bend 14",             "Bend 14",           eSynthLibUnitGeneric,   0.0,           1.0,                                             0.5,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpeBend + 13,                    "MPE Bend 15",             "Bend 15",           eSynthLibUnitGeneric,   0.0,           1.0,                                             0.5,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamMpeBend + 14,                    "MPE Bend 16",             "Bend 16",           eSynthLibUnitGeneric,   0.0,           1.0,                                             0.5,                 0, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE                         },
    {kTiParamAftertouch,                      "Aftertouch",              "Aftertouch",        eSynthLibUnitIndexed,   0.0,           1.0,                                             1.0,                 1, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamReceiveCc,                       "Receive CCs",             "CC In",             eSynthLibUnitIndexed,   0.0,           1.0,                                             0.0,                 1, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    SYNTHLIB_CC_IN_ROWS(kTiParamCcIn),   // SynthLib synthlibCcIn notes §1
    {kTiParamMasterTune,                      "Master Tune",             "Tune",              eSynthLibUnitGeneric, 420.0,         460.0,                                             0.5,                40, SYNTHLIB_MIDI_NONE,                                                                             0},
    {kTiParamInputMode,                       "Input Mode",              "In Mode",           eSynthLibUnitIndexed,   0.0,           2.0,                                             0.0,                 2, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamInputSelect,                     "Input Select",            "In Select",         eSynthLibUnitIndexed,   0.0,           2.0,                                             0.5,                 2, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamAtomizer,                        "Atomizer",                "Atomizer",          eSynthLibUnitIndexed,   0.0,          16.0,                                             0.0,                16, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamInputFollower,                   "Input Follower",          "Follower",          eSynthLibUnitIndexed,   0.0,           3.0,                                             0.0,                 3, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamVocoderMode,                     "Vocoder Mode",            "Vocoder",           eSynthLibUnitIndexed,   0.0,           6.0,                                             0.0,                 6, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamOscReset,                        "Osc Reset",               "Osc Reset",         eSynthLibUnitIndexed,   0.0,           1.0,                                             0.0,                 1, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamHwEngine,                         "Plug-in Engine",         "Engine",            eSynthLibUnitIndexed,   0.0,           1.0,                                             1.0,                 1, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamHwNotes,                          "Notes to Hardware",        "Notes",             eSynthLibUnitIndexed,   0.0,           1.0,                                             0.0,                 1, SYNTHLIB_MIDI_NONE,       SYNTHLIB_PARAM_LIST                                                    },
    {kTiParamHwChannel,                          "Hardware MIDI Channel",        "Channel",             eSynthLibUnitGeneric, 1.0, 16.0, 0.0, 15, SYNTHLIB_MIDI_NONE,       0                                                    },
};

#define COUNT(table)    (sizeof(table) / sizeof((table)[0]))   // ../Docs/panel-layout.md: never a count by hand

static const char *const kFilters[]                     = {"LP", "HP", "BP", "BS", "A1", "A2", "A3", "A4"};
static const char *const kFilters2[]                    = {"LP", "HP", "BP", "BS"};
static const char *const kRoutings[]                    = {"SER4", "SER6", "PAR4", "SPLIT"};
static const char *const kOffOn[]                       = {"OFF", "ON"};
static const char *const kArithmetic[]                  = {"FLOAT", "FIXED"};
static const char *const kSameNote[]                    = {"STACK", "PIANO"};
static const char *const kHeadroom[]                    = {"-30 DB", "-24 DB", "-18 DB", "-12 DB", "-9 DB", "-6 DB", "-3 DB", "0 DB"};   // SynthLib synthlibHeadroom.h notes §1
static const char *const kPressureModes[]               = {"CHANNEL", "POLY", "MPE"};
static const char *const kModels[]                      = {"CLASSIC", "HYPER", "WAVE", "PWM", "GRAIN", "GRAIN+", "FORMANT", "FORM+"};
static const char *const kUnison[]                      = {"OFF", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"};
static const char *const kSubShapes[]                   = {"SQUARE", "TRI"};
static const char *const kSaturations[]                 = {"OFF", "LIGHT", "SOFT", "MIDDLE", "HARD", "DIGITAL", "SHAPER", "RECT", "BITS", "RATE", "RATE+", "LOW", "LOW+", "HIGH", "HIGH+"};
static const char *const kKeyModes[]                    = {"POLY", "MONO 1", "MONO 2", "MONO 3", "MONO 4", "HOLD"};

static const char *const kListWave[128]                 = {"Sine", "Triangle", "Wave 3", "Wave 4", "Wave 5", "Wave 6", "Wave 7", "Wave 8", "Wave 9", "Wave 10", "Wave 11", "Wave 12", "Wave 13", "Wave 14", "Wave 15", "Wave 16", "Wave 17", "Wave 18", "Wave 19", "Wave 20", "Wave 21", "Wave 22", "Wave 23", "Wave 24", "Wave 25", "Wave 26", "Wave 27", "Wave 28", "Wave 29", "Wave 30", "Wave 31", "Wave 32", "Wave 33", "Wave 34", "Wave 35", "Wave 36", "Wave 37", "Wave 38", "Wave 39", "Wave 40", "Wave 41", "Wave 42", "Wave 43", "Wave 44", "Wave 45", "Wave 46", "Wave 47", "Wave 48", "Wave 49", "Wave 50", "Wave 51", "Wave 52", "Wave 53", "Wave 54", "Wave 55", "Wave 56", "Wave 57", "Wave 58", "Wave 59", "Wave 60", "Wave 61", "Wave 62", "Wave 63", "Wave 64"};
static const char *const kListWavetable[128]            = {"Sine", "HarmncSweep", "Glass Sweep", "Draw Bars", "Clusters", "Insine Out", "Landing", "Liquid Metal", "Opposition", "Overtunes 1", "Overtunes 2", "Scale Trix", "Sine Rider", "Sqr Series", "Upsine Down", "Thumbs Up", "Waterphone", "E-Chime", "Tinkabell", "Bellfizz", "Bellentine", "Robot Wars", "Alternator", "Finger Bass", "Fizzybar", "Flutes", "HP Love", "Majestix", "Hotch Potch", "Resynater", "Smooth Rough", "Sawsalito", "Bells 1", "Bells 2", "SportReport", "Metal Guru", "Bat Cave", "Acetate", "Buzzbizz", "Buzzpartout", "Vanish", "Overbones", "Pulsechecker", "Stratosfear", "Sooty Sweep", "Throaty", "Didgitalis", "Evil", "Chords", "FM Grit", "Bellsarnie", "Octavius", "Eat Pulse", "Sinzin", "Sine System", "Clip Sweep", "Roughage", "Waving", "Pling Saw", "E-Peas", "Bump Sweep", "Filter Sqr", "Fourmant", "Formantera", "Sundial 1", "Sundial 2", "Sundial 3", "Clipdial 1", "Clipdial 2", "Voxonix", "Solenoid", "KlingKlang", "Violator", "Potassium", "Pile Up", "Tincanali", "Sniper", "Squeezy", "Decomposer", "Morfants", "Pingvox", "Adenoids", "Nasal", "Partialism", "TableDance", "Cascade", "Prismism", "Friction", "Robotix", "Whizzfizz", "Spangly", "Fluxbin", "Fiboglide", "Fibonice", "Fibonasty", "Penetrator", "Blinder", "Element 5", "Bad Signs", "Domina7rix", "User"};
static const char *const kListSource[40]                = {"Off", "Pitch Bend", "Chan Pressure", "Mod Wheel", "Breath", "Controller 3", "Foot Pedal", "Data Entry", "Balance", "Controller 9", "Expression", "Controller 12", "Controller 13", "Controller 14", "Controller 15", "Controller 16", "Hold Pedal", "Portamento Sw", "Sost Pedal", "Amp Envelope", "Filter Envelope", "LFO 1 bipolar", "LFO 2 bipolar", "LFO 3 bipolar", "Velocity On", "Velocity Off", "Key Follow", "Random", "Arp Input", "LFO 1 unipolar", "LFO 2 unipolar", "LFO 3 unipolar", "1% constant", "10% constant", "AnaKey1 Fine", "AnaKey2 Fine", "AnaKey1Coarse", "AnaKey2Coarse", "Envelope 3", "Envelope 4"};
static const char *const kListDest[128]                 = {"Off", "Patch Volume", "Osc 1 Interpolation", "Panorama", "Transpose", "Portamento", "Osc 1 Shape/Index", "Osc 1 Pulse Width", "Osc 1 Wave Select", "Osc 1 Pitch", "Slot 6 Amount 3", "Osc 2 Shape/Index", "Osc 2 Pulse Width", "Osc 2 Wave Select", "Osc 2 Pitch", "Osc 2 Detune", "Osc 2 FM Amount", "FiltEnv > Osc 2 Pitch", "FiltEnv>FM/Sync", "Osc 2 Interpolation", "Osc Balance", "Sub Osc Volume", "Osc Volume", "Noise Volume", "Filter 1 Cutoff", "Filter 2 Cutoff", "Filter 1 Resonance", "Filter 2 Resonance", "Filter 1 Env Amount", "Filter 2 Env Amount", "Slot 5 Amount 2", "Slot 5 Amount 3", "Filter Balance", "Filter Env Attack", "Filter Env Decay", "Filter Env Sustain", "Filter Env Slope", "Filter Env Release", "Amp Env Attack", "Amp Env Decay", "Amp Env Sustain", "Amp Env Slope", "Amp Env Release", "LFO 1 Rate", "LFO 1 Contour", "LFO 1>Osc 1 Pitch", "LFO 1>Osc 2 Pitch", "LFO 1>Pulse Width", "LFO 1>Resonance", "LFO 1>Filter Gain", "LFO 2 Rate", "LFO 2 Contour", "LFO 2>Shape", "LFO 2>FM Amount", "LFO 2>Cutoff 1", "LFO 2>Cutoff 2", "LFO 2>Panorama", "LFO 3 Rate", "LFO 3 Assign Amt", "Unison Detune", "Pan Spread", "Unison LFO Phase", "Chorus Mix", "Chorus Mod Rate", "Chorus Mod Depth", "Chorus Delay", "Chorus Feedback", "Delay Send", "Delay Time", "Delay Feedback", "Delay Mod Rate", "Delay Mod Depth", "Reverb Send", "Osc 1 Wavetable Index", "Osc 2 Wavetable Index", "Slot 6 Amount 2", "Slot 4 Amount 2", "Slot 4 Amount 3", "Filterbank Reso", "Filterbank Poles", "Slot 2 Amount 3", "Filterbank Slope", "Slot 1 Amount 1", "Slot 2 Amount 1", "Slot 2 Amount 2", "Slot 3 Amount 1", "Slot 3 Amount 2", "Slot 3 Amount 3", "-", "Punch Intensity", "Ring Modulator", "Noise Color", "Delay Coloration", "Slot 1 Amount 2", "Slot 1 Amount 3", "Distortion Intensity", "Filterbank Freq", "Osc 3 Volume", "Osc 3 Pitch", "Osc 3 Detune", "LFO 1 Assign Amt", "LFO 2 Assign Amt", "Phaser Mix", "Phaser Mod Rate", "Phaser Mod Depth", "Phaser Frequency", "Phaser Feedback", "-", "Reverb Time", "Reverb Damping", "Reverb Color", "Reverb PreDelay", "-", "Surround Balance", "Arp Note Length", "Arp Swing Factor", "Arp Pattern", "EQ Mid Gain", "EQ Mid Frequency", "-", "Slot 4 Amount 1", "Slot 5 Amount 1", "Slot 6 Amount 1", "Osc 1 F-Shift", "Osc 2 F-Shift", "Osc 1 F-Spread", "Osc 2 F-Spread", "Distortion Mix"};
static const char *const kListLfoShape[68]              = {"Sine", "Triangle", "Saw", "Square", "S&H", "S&G", "Wave 3", "Wave 4", "Wave 5", "Wave 6", "Wave 7", "Wave 8", "Wave 9", "Wave 10", "Wave 11", "Wave 12", "Wave 13", "Wave 14", "Wave 15", "Wave 16", "Wave 17", "Wave 18", "Wave 19", "Wave 20", "Wave 21", "Wave 22", "Wave 23", "Wave 24", "Wave 25", "Wave 26", "Wave 27", "Wave 28", "Wave 29", "Wave 30", "Wave 31", "Wave 32", "Wave 33", "Wave 34", "Wave 35", "Wave 36", "Wave 37", "Wave 38", "Wave 39", "Wave 40", "Wave 41", "Wave 42", "Wave 43", "Wave 44", "Wave 45", "Wave 46", "Wave 47", "Wave 48", "Wave 49", "Wave 50", "Wave 51", "Wave 52", "Wave 53", "Wave 54", "Wave 55", "Wave 56", "Wave 57", "Wave 58", "Wave 59", "Wave 60", "Wave 61", "Wave 62", "Wave 63", "Wave 64"};
static const char *const kListNameDistortionModes[26]   = {"Off", "Light", "Soft", "Medium", "Hard", "Digital", "Wave Shaper", "Rectifier", "Bit Reducer Old", "Rate Reducer Old", "Low Pass", "High Pass", "Wide", "Soft Bounce", "Hard Bounce", "Sine Fold", "Triangle Fold", "Sawtooth Fold", "Rate Reducer", "Bit Reducer", "Mint Overdrive", "Curry Overdrive", "Saffron Overdrive", "Onion Overdrive", "Pepper Overdrive", "Chili Overdrive"};
static const char *const kListCharacters[9]             = {"Analog Boost", "Vintage 1", "Vintage 2", "Vintage 3", "Pad Opener", "Lead Enhancer", "Bass Enhancer", "Stereo Widener", "Speaker Cabinet"};
static const char *const kListChorusType[7]             = {"Off", "Classic", "Vintage", "Hyper Chorus", "Air Chorus", "Vibrato", "Rotary Speaker"};
static const char *const kListControlSmoothMode[21]     = {"Off", "On", "Auto", "Note", "Quantise 1/64", "Quantise 1/32", "Quantise 1/16", "Quantise 1/8", "Quantise 1/4", "Quantise 1/2", "Quantise 3/64", "Quantise 3/32", "Quantise 3/16", "Quantise 3/8", "Quantise 1/24", "Quantise 1/12", "Quantise 1/6", "Quantise 1/3", "Quantise 2/3", "Quantise 3/4", "Quantise 1/1"};
static const char *const kListDelayLfoShape[6]          = {"Sine", "Triangle", "Saw", "Square", "S&H", "S&G"};
static const char *const kListDelayMode[23]             = {"Off", "Simple Delay", "Ping Pong 2:1", "Ping Pong 4:3", "Ping Pong 4:1", "Ping Pong 8:7", "Pattern 1+1", "Pattern 2+1", "Pattern 3+1", "Pattern 4+1", "Pattern 5+1", "Pattern 2+3", "Pattern 2+5", "Pattern 3+2", "Pattern 3+3", "Pattern 3+4", "Pattern 3+5", "Pattern 4+3", "Pattern 4+5", "Pattern 5+2", "Pattern 5+3", "Pattern 5+4", "Pattern 5+5"};
static const char *const kListDelayRatio[7]             = {"1/4", "2/4", "3/4", "4/4", "4/3", "4/2", "4/1"};
static const char *const kListDelayType[4]              = {"Classic", "Tape Clocked", "Tape Free", "Tape Doppler"};
static const char *const kListFilterBankType[12]        = {"Off", "Ring Modulator", "Frequency Shifter", "Vowel Filter", "Comb Filter", "1 Pole XFade", "2 Pole XFade", "4 Pole XFade", "6 Pole XFade", "LP VariSlope", "HP VariSlope", "BP VariSlope"};
static const char *const kListLfoDest[7]                = {"Osc 1 Pitch", "Osc 1+2 Pitch", "Osc 2 Pitch", "Osc 1 Pulse Width", "Osc 1+2 Pulse Width", "Osc 2 Pulse Width", "Sync Phase"};
static const char *const kListLfoMode[2]                = {"Poly", "Mono"};
static const char *const kListNegPos[2]                 = {"Negative", "Positive"};
static const char *const kListNumDelayClockdividers[17] = {"Off", "1/64", "1/32", "1/16", "1/8", "1/4", "1/2", "3/64", "3/32", "3/16", "3/8", "1/24", "1/12", "1/6", "1/3", "2/3", "3/4"};
static const char *const kListNumLFOClockdividers[22]   = {"Off", "1/64", "1/32", "1/16", "1/8", "1/4", "1/2", "3/64", "3/32", "3/16", "3/8", "1/24", "1/12", "1/6", "1/3", "2/3", "3/4", "1/1", "2/1", "4/1", "8/1", "16/1"};
static const char *const kListOscFMMode[7]              = {"Pos Triangle", "Triangle", "Wave", "Noise", "In L", "In L+R", "In R"};
static const char *const kListPhaserMode[6]             = {"1 Stage", "2 Stages", "3 Stages", "4 Stages", "5 Stages", "6 Stages"};
static const char *const kListReverbMode[4]             = {"Off", "Reverb", "Feedback 1", "Feedback 2"};
static const char *const kListReverbType[4]             = {"Ambience", "Small Room", "Large Room", "Hall"};
static const char *const kListTapeDelayClock[9]         = {"1/32", "1/16", "2/16", "3/16", "4/16", "5/16", "6/16", "7/16", "8/16"};
static const tTiControl  kNewKeyAndMod[]                = {
    {kTiParamA21Osc1Keyfollow,  "Key 1",   eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,           {0, 0, 0}},
    {kTiParamA31Osc2Keyfollow,  "Key 2",   eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,           {0, 0, 0}},
    {kTiParamA29Osc2FiltEnvAmt, "2 Env",   eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,           {0, 0, 0}},
    {kTiParamA30FmFiltEnvAmt,   "FM Env",  eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,           {0, 0, 0}},
    {kTiParamB34OscFmMode,      "FM Mode", eSynthLibControlChoice,   6,   0.0, 1.0, NULL, kListOscFMMode, {0, 0, 0}},
    {kTiParamB35OscInitPhase,   "Phase",   eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,           {0, 0, 0}},
};
static const tTiControl  kNewEnvelope[]                 = {
    {kTiParamB30Filter1EnvPolarity, "Env 1",    eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kListNegPos, {0, 0, 0}},
    {kTiParamB31Filter2EnvPolarity, "Env 2",    eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kListNegPos, {0, 0, 0}},
    {kTiParamB33FilterKeytrackBase, "Key Base", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,        {0, 0, 0}},
};
static const tTiControl  kNewVelocity[]                 = {
    {kTiParamB47Osc1ShapeVelocity,  "Shape 1", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamB48Osc2ShapeVelocity,  "Shape 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamB49PulsewidthVelocity, "PW",      eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamB50FmAmountVelocity,   "FM",      eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamB54Flt1EnvamtVelocity, "Env 1",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamB55Flt2EnvamtVelocity, "Env 2",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamB56Resonance1Velocity, "Reso 1",  eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamB57Resonance2Velocity, "Reso 2",  eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamB60AmpVelocity,        "Amp",     eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamB61PanoramaVelocity,   "Pan",     eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tTiControl  kNewLfoAssign[]                = {
    {kTiParamB79Lfo1AssignDest,   "1 Dest",   eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListDest, {0, 0, 0}},
    {kTiParamB80Lfo1AssignAmount, "1 Amount", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,      {0, 0, 0}},
    {kTiParamB81Lfo2AssignDest,   "2 Dest",   eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListDest, {0, 0, 0}},
    {kTiParamB82Lfo2AssignAmount, "2 Amount", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,      {0, 0, 0}},
};
static const tTiControl  kNewControl[]                  = {
    {kTiParamB16ClockTempo,        "Tempo",   eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                   {0, 0, 0}},
    {kTiParamB25ControlSmoothMode, "Smooth",  eSynthLibControlChoice,  20,   0.0, 1.0, NULL, kListControlSmoothMode, {0, 0, 0}},
    {kTiParamB26BenderRangeUp,     "Bend Up", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,                   {0, 0, 0}},
    {kTiParamB27BenderRangeDown,   "Bend Dn", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,                   {0, 0, 0}},
};
static const tTiControl  kNewOsc1Table[]                = {
    {kTiParamC37Osc1WavetableSync,           "Sync",    eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamC42Osc1WavetableFormantshift,   "Formant", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamC43Osc1WavetableInternalDetune, "Detune",  eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamC44Osc1WavetableInterpolation,  "Smooth",  eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tTiControl  kNewOsc2Table[]                = {
    {kTiParamC57Osc2WavetableSync,           "Sync",    eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamC62Osc2WavetableFormantshift,   "Formant", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamC63Osc2WavetableInternalDetune, "Detune",  eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamC64Osc2WavetableInterpolation,  "Smooth",  eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tTiControl  kNewDistortion[]               = {
    {kTiParamB100DistortionCurve,             "Curve",    eSynthLibControlChoice,  25,   0.0, 1.0, NULL, kListNameDistortionModes, {0, 0, 0}},
    {kTiParamB101DistortionIntensity,         "Amount",   eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamC70PatchDistortionTrebleBooster, "Treble",   eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamC71PatchDistortionHighCut,       "High Cut", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamC72PatchDistortionMix,           "Mix",      eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamC73PatchDistortionQuality,       "Quality",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamC74PatchDistortionTone127,       "Tone",     eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,                     {0, 0, 0}},
};
static const tTiControl  kNewCharacter[]                = {
    {kTiParamC26CharacterType, "Type",   eSynthLibControlChoice,   8,   0.0, 1.0, NULL, kListCharacters, {0, 0, 0}},
    {kTiParamB97BassIntensity, "Amount", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,            {0, 0, 0}},
    {kTiParamB98BassTune,      "Tune",   eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,            {0, 0, 0}},
};
static const tTiControl  kNewFilterbank[]               = {
    {kTiParamC19FilterBankType,          "Type",    eSynthLibControlChoice,  11,   0.0, 1.0, NULL, kListFilterBankType, {0, 0, 0}},
    {kTiParamC20FilterBankMix,           "Mix",     eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                {0, 0, 0}},
    {kTiParamC21FilterBankCombFrequency, "Freq",    eSynthLibControlDial,    96,   0.0, 1.0, NULL, NULL,                {0, 0, 0}},
    {kTiParamC22FilterBankStereoPhase,   "Stereo",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                {0, 0, 0}},
    {kTiParamC23FilterBankFilterType,    "Shape L", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                {0, 0, 0}},
    {kTiParamC24FilterBankShapeR,        "Shape R", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,                {0, 0, 0}},
    {kTiParamC25FilterBankResonance,     "Reso",    eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                {0, 0, 0}},
};
static const tTiControl  kNewChorus[]                   = {
    {kTiParamA103ChorusType,     "Type",     eSynthLibControlChoice,   6,   0.0, 1.0, NULL, kListChorusType, {0, 0, 0}},
    {kTiParamA104ChorusMix2,     "Mix 2",    eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,            {0, 0, 0}},
    {kTiParamA105ChorusMix,      "Mix",      eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,            {0, 0, 0}},
    {kTiParamA106ChorusRate,     "Rate",     eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,            {0, 0, 0}},
    {kTiParamA107ChorusDistance, "Distance", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,            {0, 0, 0}},
    {kTiParamA108ChorusAmount,   "Depth",    eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,            {0, 0, 0}},
    {kTiParamA109ChorusFeedback, "Feedback", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,            {0, 0, 0}},
    {kTiParamA110ChorusLfoShape, "LFO",      eSynthLibControlChoice,   5,   0.0, 1.0, NULL, kListLfoShape,   {0, 0, 0}},
    {kTiParamA111ChorusXOver,    "X Over",   eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,            {0, 0, 0}},
};
static const tTiControl  kNewPhaser[]                   = {
    {kTiParamB84PhaserMode,      "Stages",   eSynthLibControlChoice,   5,   0.0, 1.0, NULL, kListPhaserMode, {0, 0, 0}},
    {kTiParamB85PhaserMix,       "Mix",      eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,            {0, 0, 0}},
    {kTiParamB86PhaserRate,      "Rate",     eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,            {0, 0, 0}},
    {kTiParamB87PhaserDepth,     "Depth",    eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,            {0, 0, 0}},
    {kTiParamB88PhaserFrequency, "Freq",     eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,            {0, 0, 0}},
    {kTiParamB89PhaserFeedback,  "Feedback", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,            {0, 0, 0}},
    {kTiParamB90PhaserSpread,    "Spread",   eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,            {0, 0, 0}},
};
static const tTiControl  kNewEq[]                       = {
    {kTiParamB95LoweqGain,       "Low",     eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamB45LoweqFrequency,  "Low Hz",  eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamB92MideqGain,       "Mid",     eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamB93MideqFrequency,  "Mid Hz",  eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamB94MideqQFactor,    "Mid Q",   eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamB96HigheqGain,      "High",    eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamB46HigheqFrequency, "High Hz", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tTiControl  kNewDelay[]                    = {
    {kTiParamA112DelayMode,          "Mode",     eSynthLibControlChoice,  22,   0.0, 1.0, NULL, kListDelayMode,             {0, 0, 0}},
    {kTiParamA113DelaySend,          "Send",     eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                       {0, 0, 0}},
    {kTiParamA114DelayTapeDelayTime, "Time",     eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                       {0, 0, 0}},
    {kTiParamA115DelayFeedback,      "Feedback", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                       {0, 0, 0}},
    {kTiParamA116DlyRateRevDecay,    "Rate",     eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                       {0, 0, 0}},
    {kTiParamA117DlyDepth,           "Depth",    eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                       {0, 0, 0}},
    {kTiParamA118DelayLfoShape,      "LFO",      eSynthLibControlChoice,   5,   0.0, 1.0, NULL, kListDelayLfoShape,         {0, 0, 0}},
    {kTiParamA119DelayColor,         "Color",    eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,                       {0, 0, 0}},
    {kTiParamB20DelayClock,          "Clock",    eSynthLibControlChoice,  16,   0.0, 1.0, NULL, kListNumDelayClockdividers, {0, 0, 0}},
};
static const tTiControl  kNewTape[]                     = {
    {kTiParamC10DelayType,                "Type",  eSynthLibControlChoice,   3, 0.0, 1.0, NULL, kListDelayType,      {0, 0, 0}},
    {kTiParamC12DelayTapeDelayRatio,      "Ratio", eSynthLibControlChoice,   6, 0.0, 1.0, NULL, kListDelayRatio,     {0, 0, 0}},
    {kTiParamC13DelayTapeDelayLeftClock,  "Left",  eSynthLibControlChoice,   5, 0.0, 1.0, NULL, kListTapeDelayClock, {0, 0, 0}},
    {kTiParamC14DelayTapeDelayRightClock, "Right", eSynthLibControlChoice,   5, 0.0, 1.0, NULL, kListTapeDelayClock, {0, 0, 0}},
    {kTiParamC17DelayTapeDelayBandwidth,  "Band",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                {0, 0, 0}},
};
static const tTiControl  kNewReverb[]                   = {
    {kTiParamC1ReverbMode,     "Mode",     eSynthLibControlChoice,   3,   0.0, 1.0, NULL, kListReverbMode,            {0, 0, 0}},
    {kTiParamC2ReverbSend,     "Send",     eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                       {0, 0, 0}},
    {kTiParamC3ReverbType,     "Type",     eSynthLibControlChoice,   3,   0.0, 1.0, NULL, kListReverbType,            {0, 0, 0}},
    {kTiParamC4ReverbTime,     "Time",     eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                       {0, 0, 0}},
    {kTiParamC5ReverbDamping,  "Damping",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                       {0, 0, 0}},
    {kTiParamC6ReverbColor,    "Color",    eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,                       {0, 0, 0}},
    {kTiParamC7ReverbPredelay, "Predelay", eSynthLibControlDial,    92,   0.0, 1.0, NULL, NULL,                       {0, 0, 0}},
    {kTiParamC8ReverbClock,    "Clock",    eSynthLibControlChoice,  16,   0.0, 1.0, NULL, kListNumDelayClockdividers, {0, 0, 0}},
    {kTiParamC9ReverbFeedback, "Feedback", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                       {0, 0, 0}},
};
static const tTiControl  kOsc[]                         = {
    {kTiParamOscShape,   "Shape", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,      {0, 0, 0}},
    {kTiParamPulseWidth, "Width", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,      {0, 0, 0}},
    {kTiParamOsc1Wave,   "Wave",  eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListWave, {0, 0, 0}},
    {kTiParamOsc1Wave,   "Table", eSynthLibControlCustom, 127,   0.0, 1.0, NULL, NULL,      {0, 0, 0}},
    {kTiParamOsc1Semi,   "Semi",  eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,      {0, 0, 0}},
};
static const tTiControl  kFilter[]                      = {
    {kTiParamCutoff,     "Cutoff", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kTiParamResonance,  "Reso",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kTiParamFilterMode, "Mode",   eSynthLibControlChoice,   7, 0.0, 1.0, NULL, kFilters,     {0, 0, 0}},
    {kTiParamSaturation, "Sat",    eSynthLibControlChoice,  14, 0.0, 1.0, NULL, kSaturations, {0, 0, 0}},   // after Filter 1, where it acts
};
static const tTiControl  kFilter2[]                     = {
    {kTiParamCutoff2,     "Cutoff", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,      {0, 0, 0}},
    {kTiParamResonance2,  "Reso",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,      {0, 0, 0}},
    {kTiParamFilter2Mode, "Mode",   eSynthLibControlChoice,   3, 0.0, 1.0, NULL, kFilters2, {0, 0, 0}},
};
static const tTiControl  kRouting[]                     = {
    {kTiParamRouting,    "Route",   eSynthLibControlChoice,   3, 0.0, 1.0, NULL, kRoutings, {0, 0, 0}},
    {kTiParamBalance,    "Balance", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,      {0, 0, 0}},
    {kTiParamFilterLink, "Link",    eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kOffOn,    {0, 0, 0}},
};
static const tTiControl  kAmpEnv[]                      = {
    {kTiParamAmpAttack,      "Attack",  eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamAmpDecay,       "Decay",   eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamAmpSustain,     "Sustain", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamAmpSustainTime, "Time",    eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamAmpRelease,     "Release", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tTiControl  kAmp[]                         = {
    {kTiParamVolume, "Volume", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamMaster, "Master", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tTiControl  kVoices[]                      = {
    {kTiParamMasterTune,   "Tune",       eSynthLibControlDial,                  40, 420.0, 1.0, NULL, NULL,           {0, 0, 0}},
    {kTiParamVoiceLimit,   "Voices",     eSynthLibControlDial,   TI_MAX_VOICES - 1,   1.0, 1.0, NULL, NULL,           {0, 0, 0}}, // ../Docs/panel-layout.md
    {kTiParamSameNote,     "Same Note",  eSynthLibControlChoice,                 1,   0.0, 1.0, NULL, kSameNote,      {0, 0, 0}},
    {kTiParamAntiAlias,    "Anti-alias", eSynthLibControlChoice,                 1,   0.0, 1.0, NULL, kOffOn,         {0, 0, 0}},
    {kTiParamArithmetic,   "Maths",      eSynthLibControlChoice,                 1,   0.0, 1.0, NULL, kArithmetic,    {0, 0, 0}},
    {kTiParamHeadroom,     "Headroom",   eSynthLibControlDial,                   7,   0.0, 1.0, NULL, kHeadroom,      {0, 0, 0}},
    {kTiParamPressureMode, "Pressure",   eSynthLibControlChoice,                 2,   0.0, 1.0, NULL, kPressureModes, {0, 0, 0}},
    {kTiParamAftertouch,   "Aftertouch", eSynthLibControlChoice,                 1,   0.0, 1.0, NULL, kOffOn,         {0, 0, 0}},
    {kTiParamOscReset,     "Osc Reset",  eSynthLibControlChoice,                 1,   0.0, 1.0, NULL, kOffOn,         {0, 0, 0}},
    {kTiParamTails,        "Tails",      eSynthLibControlChoice,                 1,   0.0, 1.0, NULL, kOffOn,         {0, 0, 0}},
    {kTiParamDelayOn,      "Delay",      eSynthLibControlChoice,                 1,   0.0, 1.0, NULL, kOffOn,         {0, 0, 0}},
    {kTiParamReverbOn,     "Reverb",     eSynthLibControlChoice,                 1,   0.0, 1.0, NULL, kOffOn,         {0, 0, 0}},
};
static const char *const kHwChannels[]                  = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"};
static const tTiControl  kHardware[]                    = {
    {kTiParamHwLink,    "Link",  eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}},
    {kTiParamHwEngine,    "Engine",eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}},
    {kTiParamHwNotes,    "Notes",eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}},
    {kTiParamHwChannel, "Channel", eSynthLibControlChoice, 15, 0.0, 1.0, NULL, kHwChannels, {0, 0, 0}},
    {kTiParamReceiveCc, "CC In", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}},   // tiPlugin notes §24
};

static const tTiControl  kOsc2[]                        = {
    {kTiParamOsc2Shape,  "Shape",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,      {0, 0, 0}},
    {kTiParamOsc2Width,  "Width",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,      {0, 0, 0}},
    {kTiParamOsc2Wave,   "Wave",   eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListWave, {0, 0, 0}},
    {kTiParamOsc2Wave,   "Table",  eSynthLibControlCustom, 127,   0.0, 1.0, NULL, NULL,      {0, 0, 0}},
    {kTiParamOsc2Semi,   "Semi",   eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,      {0, 0, 0}},
    {kTiParamOsc2Detune, "Detune", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,      {0, 0, 0}},
    {kTiParamFm,         "FM",     eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,      {0, 0, 0}},
    {kTiParamSync,       "Sync",   eSynthLibControlChoice,   1,   0.0, 1.0, NULL, kOffOn,    {0, 0, 0}},
};
static const tTiControl  kMix[]                         = {
    {kTiParamOscBalance, "Balance", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,       {0, 0, 0}},
    {kTiParamOscVolume,  "Volume",  eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,       {0, 0, 0}},
    {kTiParamSub,        "Sub",     eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,       {0, 0, 0}},
    {kTiParamSubShape,   "Shape",   eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kSubShapes, {0, 0, 0}},
    {kTiParamNoise,      "Noise",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,       {0, 0, 0}},
    {kTiParamNoiseColor, "Color",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,       {0, 0, 0}},
    {kTiParamRing,       "Ring",    eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,       {0, 0, 0}},
    {kTiParamPunch,      "Punch",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,       {0, 0, 0}},
};
static const tTiControl  kFilterMod[]                   = {
    {kTiParamEnvAmount1, "Env 1", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamEnvAmount2, "Env 2", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamKey1,       "Key 1", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamKey2,       "Key 2", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tTiControl  kFilterEnv[]                   = {
    {kTiParamFilterAttack,      "Attack",  eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamFilterDecay,       "Decay",   eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamFilterSustain,     "Sustain", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamFilterSustainTime, "Time",    eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamFilterRelease,     "Release", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamEnvAmount1,        "Filt 1",  eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},   // where it goes, also on FILTER and OSC (tiDraw notes §22)
    {kTiParamEnvAmount2,        "Filt 2",  eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamA29Osc2FiltEnvAmt, "Osc 2",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamA30FmFiltEnvAmt,   "FM",      eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tTiControl  kLfo1[]                        = {
    {kTiParamLfo1Rate,              "Rate",     eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamLfo1Shape,             "Shape",    eSynthLibControlChoice,  67,   0.0, 1.0, NULL, kListLfoShape,            {0, 0, 0}},
    {kTiParamLfo1Pitch,             "Pitch",    eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamA69Lfo1EnvMode,        "Env Mode", eSynthLibControlChoice,   1,   0.0, 1.0, NULL, kOffOn,                   {0, 0, 0}},
    {kTiParamA70Lfo1Mode,           "Mode",     eSynthLibControlChoice,   1,   0.0, 1.0, NULL, kListLfoMode,             {0, 0, 0}},
    {kTiParamA71Lfo1Symmetry,       "Symmetry", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamA72Lfo1Keyfollow,      "Key",      eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamA73Lfo1Keytrigger,     "Trigger",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamB18Lfo1Clock,          "Clock",    eSynthLibControlChoice,  21,   0.0, 1.0, NULL, kListNumLFOClockdividers, {0, 0, 0}},
    {kTiParamA75Osc2Lfo1Amount,     "Osc 2",    eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamA76PwLfo1Amount,       "PW",       eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamA77ResoLfo1Amount,     "Reso",     eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamA78FiltgainLfo1Amount, "Gain",     eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,                     {0, 0, 0}},
};
static const tTiControl  kLfo2[]                        = {
    {kTiParamLfo2Rate,             "Rate",     eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamLfo2Shape,            "Shape",    eSynthLibControlChoice,  67,   0.0, 1.0, NULL, kListLfoShape,            {0, 0, 0}},
    {kTiParamLfo2Cutoff,           "Cutoff",   eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamA81Lfo2EnvMode,       "Env Mode", eSynthLibControlChoice,   1,   0.0, 1.0, NULL, kOffOn,                   {0, 0, 0}},
    {kTiParamA82Lfo2Mode,          "Mode",     eSynthLibControlChoice,   1,   0.0, 1.0, NULL, kListLfoMode,             {0, 0, 0}},
    {kTiParamA83Lfo2Symmetry,      "Symmetry", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamA84Lfo2Keyfollow,     "Key",      eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamA85Lfo2Keytrigger,    "Trigger",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamB19Lfo2Clock,         "Clock",    eSynthLibControlChoice,  21,   0.0, 1.0, NULL, kListNumLFOClockdividers, {0, 0, 0}},
    {kTiParamA86ShapeLfo2Amount,   "Shape",    eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamA87FmLfo2Amount,      "FM",       eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamA89Cutoff2Lfo2Amount, "Cutoff 2", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamA90PanLfo2Amount,     "Pan",      eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,                     {0, 0, 0}},
};
static const tTiControl  kPlay[]                        = {
    {kTiParamKeyMode,    "Keys",  eSynthLibControlChoice,   5,   0.0, 1.0, NULL, kKeyModes, {0, 0, 0}},
    {kTiParamPortamento, "Porta", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,      {0, 0, 0}},
    {kTiParamPan,        "Pan",   eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,      {0, 0, 0}},
    {kTiParamTranspose,  "Trans", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,      {0, 0, 0}},
};

static const tTiControl  kOsc3[]                        = {
    {kTiParamOsc3Mode,   "Mode",   eSynthLibControlDial,  67,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamOsc3Volume, "Volume", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamOsc3Semi,   "Semi",   eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamOsc3Detune, "Detune", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tTiControl  kModelsCtl[]                   = {
    {kTiParamOsc1Model, "Osc 1", eSynthLibControlChoice, 7, 0.0, 1.0, NULL, kModels, {0, 0, 0}},
    {kTiParamOsc2Model, "Osc 2", eSynthLibControlChoice, 7, 0.0, 1.0, NULL, kModels, {0, 0, 0}},
};
static const tTiControl  kLfo3[]                        = {
    {kTiParamLfo3Rate,           "Rate",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamLfo3Shape,          "Shape",  eSynthLibControlChoice,  67, 0.0, 1.0, NULL, kListLfoShape,            {0, 0, 0}},
    {kTiParamLfo3Amount,         "Amount", eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamLfo3Fade,           "Fade",   eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamB9Lfo3Mode,         "Mode",   eSynthLibControlChoice,   1, 0.0, 1.0, NULL, kListLfoMode,             {0, 0, 0}},
    {kTiParamB10Lfo3Keyfollow,   "Key",    eSynthLibControlDial,   127, 0.0, 1.0, NULL, NULL,                     {0, 0, 0}},
    {kTiParamB11Lfo3Destination, "Dest",   eSynthLibControlChoice,   6, 0.0, 1.0, NULL, kListLfoDest,             {0, 0, 0}},
    {kTiParamB21Lfo3Clock,       "Clock",  eSynthLibControlChoice,  21, 0.0, 1.0, NULL, kListNumLFOClockdividers, {0, 0, 0}},
};
static const tTiControl  kEnv3[]                        = {
    {kTiParamEnv3Attack,      "Attack",  eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamEnv3Decay,       "Decay",   eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamEnv3Sustain,     "Sustain", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamEnv3SustainTime, "Time",    eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamEnv3Release,     "Release", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tTiControl  kEnv4[]                        = {
    {kTiParamEnv4Attack,      "Attack",  eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamEnv4Decay,       "Decay",   eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamEnv4Sustain,     "Sustain", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamEnv4SustainTime, "Time",    eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamEnv4Release,     "Release", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const char *const kListArpMode[8]                = {"Off", "Up", "Down", "Up&Down", "As Played", "Random", "Chord", "Arp>Matrix"};
static const char *const kListArpOctaves[4]             = {"1", "2", "3", "4"};
static const char *const kListArpHold[2]                = {"Off", "On"};
static const char *const kListArpClock[18]              = {"1/16", "1/128", "1/64", "1/32", "1/16", "1/8", "1/4", "3/128", "3/64", "3/32", "3/16", "1/48", "1/24", "1/12", "1/6", "1/3", "3/8", "1/2"};
static const tTiControl  kArpCtl[]                      = {
    {kTiParamB15ArpMode,   "Mode",    eSynthLibControlChoice,  7, 0.0, 1.0, NULL, kListArpMode,    {0, 0, 0}},
    {kTiParamB2ArpPattern, "Pattern", eSynthLibControlDial,   63, 0.0, 1.0, NULL, NULL,            {0, 0, 0}},
    {kTiParamB3ArpOctaves, "Octaves", eSynthLibControlChoice,  3, 0.0, 1.0, NULL, kListArpOctaves, {0, 0, 0}},
    {kTiParamB17ArpClock,  "Clock",   eSynthLibControlChoice, 17, 0.0, 1.0, NULL, kListArpClock,   {0, 0, 0}},
};
static const tTiControl  kArpRhythm[]                   = {
    {kTiParamB5ArpNoteLength, "Length", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kTiParamB6ArpSwing,      "Swing",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kTiParamB4ArpHold,       "Hold",   eSynthLibControlChoice,   1,   0.0, 1.0, NULL, kListArpHold, {0, 0, 0}},
};
static const char *const kListInputMode[3]              = {"Off", "Dynamic", "Static"};
static const char *const kListInputSelect[3]            = {"Left", "L+R", "Right"};
static const char *const kListInputFollower[4]          = {"Off", "In L", "In L+R", "In R"};
static const char *const kListVocoder[7]                = {"Off", "Osc", "Osc Hold", "Noise", "In L", "In L+R", "In R"};
static const char *const kListAtomizer[17]              = {"Off", "Keep", "Every 2", "Every 3", "Every 4", "Every 5", "Every 6", "Every 7", "Every 8", "Every 9", "Every 10", "Every 11", "Every 12", "Every 13", "Every 14", "Every 15", "Every 16"};
static const tTiControl  kInput[]                       = {
    {kTiParamInputMode,     "Mode",     eSynthLibControlChoice,  2, 0.0, 1.0, NULL, kListInputMode,     {0, 0, 0}},
    {kTiParamInputSelect,   "Input",    eSynthLibControlChoice,  2, 0.0, 1.0, NULL, kListInputSelect,   {0, 0, 0}},
    {kTiParamInputFollower, "Follower", eSynthLibControlChoice,  3, 0.0, 1.0, NULL, kListInputFollower, {0, 0, 0}},
    {kTiParamAtomizer,      "Atomizer", eSynthLibControlChoice, 16, 0.0, 1.0, NULL, kListAtomizer,      {0, 0, 0}},
};
static const tTiControl  kVocoder[]                     = {   // notes §5: the filters' own parameters, under the names they have here
    {kTiParamVocoderMode,       "Carrier",  eSynthLibControlChoice,   6,   0.0, 1.0, NULL, kListVocoder, {0, 0, 0}},
    {kTiParamFilterRelease,     "Bands",    eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kTiParamFilterAttack,      "Attack",   eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kTiParamFilterDecay,       "Release",  eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kTiParamFilterSustainTime, "Spectral", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,         {0, 0, 0}},
    {kTiParamBalance,           "Balance",  eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,         {0, 0, 0}},
};
static const tTiControl  kVocoderBands[]                = {
    {kTiParamCutoff,     "Centre",    eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamCutoff2,    "Offset",    eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamKey1,       "Spread C",  eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamKey2,       "Spread M",  eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamResonance,  "Q Carrier", eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kTiParamResonance2, "Q Mod",     eSynthLibControlDial, 127,   0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tTiControl  kUnisonCtl[]                   = {
    {kTiParamUnisonVoices, "Voices", eSynthLibControlChoice,  15,   0.0, 1.0, NULL, kUnison, {0, 0, 0}},
    {kTiParamUnisonDetune, "Detune", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kTiParamUnisonSpread, "Spread", eSynthLibControlDial,   127,   0.0, 1.0, NULL, NULL,    {0, 0, 0}},
    {kTiParamUnisonPhase,  "Phase",  eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,    {0, 0, 0}},
};
static const tTiControl  kMod1[]                        = {
    {kTiParamMod1Source,             "Source", eSynthLibControlChoice,  39,   0.0, 1.0, NULL, kListSource, {0, 0, 0}},
    {kTiParamMod1Dest,               "Dest",   eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListDest,   {0, 0, 0}},
    {kTiParamMod1Amount,             "Amount", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kTiParamC90Assign1Destination2, "Dest 2", eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListDest,   {0, 0, 0}},
    {kTiParamC91Assign1Amount2,      "Amt 2",  eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kTiParamC92Assign1Destination3, "Dest 3", eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListDest,   {0, 0, 0}},
    {kTiParamC93Assign1Amount3,      "Amt 3",  eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,        {0, 0, 0}},
};
static const tTiControl  kMod2[]                        = {
    {kTiParamMod2Source,             "Source", eSynthLibControlChoice,  39,   0.0, 1.0, NULL, kListSource, {0, 0, 0}},
    {kTiParamMod2Dest,               "Dest",   eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListDest,   {0, 0, 0}},
    {kTiParamMod2Amount,             "Amount", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kTiParamB70Assign2Destination2, "Dest 2", eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListDest,   {0, 0, 0}},
    {kTiParamB71Assign2Amount2,      "Amt 2",  eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kTiParamC94Assign2Destination3, "Dest 3", eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListDest,   {0, 0, 0}},
    {kTiParamC95Assign2Amount3,      "Amt 3",  eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,        {0, 0, 0}},
};
static const tTiControl  kMod3[]                        = {
    {kTiParamMod3Source,             "Source", eSynthLibControlChoice,  39,   0.0, 1.0, NULL, kListSource, {0, 0, 0}},
    {kTiParamMod3Dest,               "Dest",   eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListDest,   {0, 0, 0}},
    {kTiParamMod3Amount,             "Amount", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kTiParamB75Assign3Destination2, "Dest 2", eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListDest,   {0, 0, 0}},
    {kTiParamB76Assign3Amount2,      "Amt 2",  eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kTiParamB77Assign3Destination3, "Dest 3", eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListDest,   {0, 0, 0}},
    {kTiParamB78Assign3Amount3,      "Amt 3",  eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,        {0, 0, 0}},
};
static const tTiControl  kMod4[]                        = {
    {kTiParamMod4Source,             "Source", eSynthLibControlChoice,  39,   0.0, 1.0, NULL, kListSource, {0, 0, 0}},
    {kTiParamMod4Dest,               "Dest",   eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListDest,   {0, 0, 0}},
    {kTiParamMod4Amount,             "Amount", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kTiParamC96Assign4Destination2, "Dest 2", eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListDest,   {0, 0, 0}},
    {kTiParamC97Assign4Amount2,      "Amt 2",  eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kTiParamC98Assign4Destination3, "Dest 3", eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListDest,   {0, 0, 0}},
    {kTiParamC99Assign4Amount3,      "Amt 3",  eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,        {0, 0, 0}},
};
static const tTiControl  kMod5[]                        = {
    {kTiParamMod5Source,              "Source", eSynthLibControlChoice,  39,   0.0, 1.0, NULL, kListSource, {0, 0, 0}},
    {kTiParamMod5Dest,                "Dest",   eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListDest,   {0, 0, 0}},
    {kTiParamMod5Amount,              "Amount", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kTiParamC100Assign5Destination2, "Dest 2", eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListDest,   {0, 0, 0}},
    {kTiParamC101Assign5Amount2,      "Amt 2",  eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kTiParamC102Assign5Destination3, "Dest 3", eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListDest,   {0, 0, 0}},
    {kTiParamC103Assign5Amount3,      "Amt 3",  eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,        {0, 0, 0}},
};
static const tTiControl  kMod6[]                        = {
    {kTiParamMod6Source,              "Source", eSynthLibControlChoice,  39,   0.0, 1.0, NULL, kListSource, {0, 0, 0}},
    {kTiParamMod6Dest,                "Dest",   eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListDest,   {0, 0, 0}},
    {kTiParamMod6Amount,              "Amount", eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kTiParamC104Assign6Destination2, "Dest 2", eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListDest,   {0, 0, 0}},
    {kTiParamC105Assign6Amount2,      "Amt 2",  eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,        {0, 0, 0}},
    {kTiParamC106Assign6Destination3, "Dest 3", eSynthLibControlChoice, 127,   0.0, 1.0, NULL, kListDest,   {0, 0, 0}},
    {kTiParamC107Assign6Amount3,      "Amt 3",  eSynthLibControlDial,   127, -64.0, 1.0, NULL, NULL,        {0, 0, 0}},
};

// notes §2: Pulse2Alike's page names and section colours, a page only once something on it is built
// Draw notes §22: the envelopes as drawn - each stage's time, the level it goes to, and its curve
#define ENV_MAX_SECONDS    (30.0)
static const tEnvStage   kAmpEnvStages[]                = {
    {kTiParamAmpAttack,  SYNTHLIB_ENV_NONE,  1.0, eEnvCurveLinear,  SYNTHLIB_ENV_NONE, eEnvCurveLinear },
    {kTiParamAmpDecay,   kTiParamAmpSustain, 0.0, eEnvCurveFalling, SYNTHLIB_ENV_NONE, eEnvCurveFalling},
    {SYNTHLIB_ENV_NONE,  kTiParamAmpSustain, 0.0, eEnvCurveLinear,  SYNTHLIB_ENV_NONE, eEnvCurveLinear },
    {kTiParamAmpRelease, SYNTHLIB_ENV_NONE,  0.0, eEnvCurveFalling, SYNTHLIB_ENV_NONE, eEnvCurveFalling},
};
static const tEnvStage   kFilterEnvStages[]             = {
    {kTiParamFilterAttack,  SYNTHLIB_ENV_NONE,     1.0, eEnvCurveLinear,  SYNTHLIB_ENV_NONE, eEnvCurveLinear },
    {kTiParamFilterDecay,   kTiParamFilterSustain, 0.0, eEnvCurveFalling, SYNTHLIB_ENV_NONE, eEnvCurveFalling},
    {SYNTHLIB_ENV_NONE,     kTiParamFilterSustain, 0.0, eEnvCurveLinear,  SYNTHLIB_ENV_NONE, eEnvCurveLinear },
    {kTiParamFilterRelease, SYNTHLIB_ENV_NONE,     0.0, eEnvCurveFalling, SYNTHLIB_ENV_NONE, eEnvCurveFalling},
};
static const tEnvStage   kEnv3EnvStages[]               = {
    {kTiParamEnv3Attack,  SYNTHLIB_ENV_NONE,   1.0, eEnvCurveLinear,  SYNTHLIB_ENV_NONE, eEnvCurveLinear },
    {kTiParamEnv3Decay,   kTiParamEnv3Sustain, 0.0, eEnvCurveFalling, SYNTHLIB_ENV_NONE, eEnvCurveFalling},
    {SYNTHLIB_ENV_NONE,   kTiParamEnv3Sustain, 0.0, eEnvCurveLinear,  SYNTHLIB_ENV_NONE, eEnvCurveLinear },
    {kTiParamEnv3Release, SYNTHLIB_ENV_NONE,   0.0, eEnvCurveFalling, SYNTHLIB_ENV_NONE, eEnvCurveFalling},
};
static const tEnvStage   kEnv4EnvStages[]               = {
    {kTiParamEnv4Attack,  SYNTHLIB_ENV_NONE,   1.0, eEnvCurveLinear,  SYNTHLIB_ENV_NONE, eEnvCurveLinear },
    {kTiParamEnv4Decay,   kTiParamEnv4Sustain, 0.0, eEnvCurveFalling, SYNTHLIB_ENV_NONE, eEnvCurveFalling},
    {SYNTHLIB_ENV_NONE,   kTiParamEnv4Sustain, 0.0, eEnvCurveLinear,  SYNTHLIB_ENV_NONE, eEnvCurveLinear },
    {kTiParamEnv4Release, SYNTHLIB_ENV_NONE,   0.0, eEnvCurveFalling, SYNTHLIB_ENV_NONE, eEnvCurveFalling},
};
#define ENVELOPE(stages)    {stages, sizeof(stages) / sizeof(stages[0]), 0.0, ENV_MAX_SECONDS, SYNTHLIB_ENV_NONE}
static const tEnvelope   kAmpEnvShape                   = ENVELOPE(kAmpEnvStages);
static const tEnvelope   kFilterEnvShape                = ENVELOPE(kFilterEnvStages);
static const tEnvelope   kEnv3Shape                     = ENVELOPE(kEnv3EnvStages);
static const tEnvelope   kEnv4Shape                     = ENVELOPE(kEnv4EnvStages);

static const tTiSection  kOscillatorsPage[]             = {
    {"OSC 1",       {0.30, 0.55, 0.85}, kOsc,          COUNT(kOsc),          .envelope = NULL},
    {"OSC 2",       {0.30, 0.55, 0.85}, kOsc2,         COUNT(kOsc2),         .envelope = NULL},
    {"MIX",         {0.30, 0.55, 0.85}, kMix,          COUNT(kMix),          .envelope = NULL},
    {"OSC 3",       {0.30, 0.55, 0.85}, kOsc3,         COUNT(kOsc3),         .envelope = NULL},
    {"MODEL",       {0.30, 0.55, 0.85}, kModelsCtl,    COUNT(kModelsCtl),    .envelope = NULL},
    {"KEY AND MOD", {0.30, 0.55, 0.85}, kNewKeyAndMod, COUNT(kNewKeyAndMod), .envelope = NULL},
};
static const tTiSection  kFilterPage[]                  = {
    {"FILTER 1", {0.90, 0.55, 0.20}, kFilter,      COUNT(kFilter),      .envelope = NULL},
    {"FILTER 2", {0.90, 0.55, 0.20}, kFilter2,     COUNT(kFilter2),     .envelope = NULL},
    {"ROUTING",  {0.90, 0.55, 0.20}, kRouting,     COUNT(kRouting),     .envelope = NULL},
    {"MOD",      {0.90, 0.55, 0.20}, kFilterMod,   COUNT(kFilterMod),   .envelope = NULL},
    {"ENVELOPE", {0.90, 0.55, 0.20}, kNewEnvelope, COUNT(kNewEnvelope), .envelope = NULL},
};
static const tTiSection  kAmpPage[]                     = {
    {"OUTPUT",   RGB_SECTION_OUTPUT,  kAmp,         COUNT(kAmp),         .envelope = NULL},
    {"VELOCITY", RGB_SECTION_CONTROL, kNewVelocity, COUNT(kNewVelocity), .envelope = NULL},
};
static const tTiSection  kEnvelopesPage[]               = {
    {"AMP ENV",    {0.85, 0.75, 0.25}, kAmpEnv,    COUNT(kAmpEnv),    .envelope = &kAmpEnvShape   },
    {"FILTER ENV", {0.85, 0.75, 0.25}, kFilterEnv, COUNT(kFilterEnv), .envelope = &kFilterEnvShape},
};
static const tTiSection  kEnvelopes34Page[]             = {   // tiDraw notes §22: an envelope's drawing takes a row
    {"ENV 3", {0.85, 0.75, 0.25}, kEnv3, COUNT(kEnv3), .envelope = &kEnv3Shape},
    {"ENV 4", {0.85, 0.75, 0.25}, kEnv4, COUNT(kEnv4), .envelope = &kEnv4Shape},
};
static const tTiSection  kLfoPage[]                     = {
    {"LFO 1",      {0.45, 0.75, 0.45}, kLfo1,         COUNT(kLfo1),         .envelope = NULL},
    {"LFO 2",      {0.45, 0.75, 0.45}, kLfo2,         COUNT(kLfo2),         .envelope = NULL},
    {"LFO 3",      {0.45, 0.75, 0.45}, kLfo3,         COUNT(kLfo3),         .envelope = NULL},
    {"LFO ASSIGN", {0.45, 0.75, 0.45}, kNewLfoAssign, COUNT(kNewLfoAssign), .envelope = NULL},
};
static const tTiSection  kModPage[]                     = {
    {"SLOT 1", {0.70, 0.45, 0.80}, kMod1, COUNT(kMod1), .envelope = NULL},
    {"SLOT 2", {0.70, 0.45, 0.80}, kMod2, COUNT(kMod2), .envelope = NULL},
    {"SLOT 3", {0.70, 0.45, 0.80}, kMod3, COUNT(kMod3), .envelope = NULL},
};
static const tTiSection  kModPage2[]                    = {
    {"SLOT 4", {0.70, 0.45, 0.80}, kMod4, COUNT(kMod4), .envelope = NULL},
    {"SLOT 5", {0.70, 0.45, 0.80}, kMod5, COUNT(kMod5), .envelope = NULL},
    {"SLOT 6", {0.70, 0.45, 0.80}, kMod6, COUNT(kMod6), .envelope = NULL},
};
static const tTiSection  kGlobalPage[]                  = {
    {"PLUG-IN",  RGB_SECTION_PLUGIN,  kVoices,     COUNT(kVoices),     .envelope = NULL},
    {"HARDWARE", RGB_SECTION_PLUGIN,  kHardware,   COUNT(kHardware),   .envelope = NULL},
    {"PLAY",     RGB_SECTION_PLAY,    kPlay,       COUNT(kPlay),       .envelope = NULL},
    {"UNISON",   RGB_SECTION_PLAY,    kUnisonCtl,  COUNT(kUnisonCtl),  .envelope = NULL},
    {"CONTROL",  RGB_SECTION_CONTROL, kNewControl, COUNT(kNewControl), .envelope = NULL},
};

static const tTiSection  kArpPage[]                     = {
    {"ARPEGGIATOR", {0.55, 0.75, 0.40}, kArpCtl,    COUNT(kArpCtl),    .envelope = NULL},
    {"RHYTHM",      {0.55, 0.75, 0.40}, kArpRhythm, COUNT(kArpRhythm), .envelope = NULL},
};

static const tTiSection  kInputPage[]                   = {
    {"INPUT",         {0.30, 0.55, 0.85}, kInput,        COUNT(kInput),        .envelope = NULL},
    {"VOCODER",       {0.70, 0.45, 0.80}, kVocoder,      COUNT(kVocoder),      .envelope = NULL},
    {"VOCODER BANDS", {0.70, 0.45, 0.80}, kVocoderBands, COUNT(kVocoderBands), .envelope = NULL},
};
static const tTiSection  kTablesPage[]                  = {
    {"OSC 1 TABLE", {0.30, 0.55, 0.85}, kNewOsc1Table, COUNT(kNewOsc1Table), .envelope = NULL},
    {"OSC 2 TABLE", {0.30, 0.55, 0.85}, kNewOsc2Table, COUNT(kNewOsc2Table), .envelope = NULL},
};
static const tTiSection  kDistortionPage[]              = {
    {"DISTORTION", {0.85, 0.35, 0.30}, kNewDistortion, COUNT(kNewDistortion), .envelope = NULL},
    {"CHARACTER",  {0.85, 0.35, 0.30}, kNewCharacter,  COUNT(kNewCharacter),  .envelope = NULL},
    {"FILTERBANK", {0.85, 0.35, 0.30}, kNewFilterbank, COUNT(kNewFilterbank), .envelope = NULL},
};
static const tTiSection  kModulationPage[]              = {
    {"CHORUS", {0.35, 0.75, 0.75}, kNewChorus, COUNT(kNewChorus), .envelope = NULL},
    {"PHASER", {0.35, 0.75, 0.75}, kNewPhaser, COUNT(kNewPhaser), .envelope = NULL},
    {"EQ",     {0.35, 0.75, 0.75}, kNewEq,     COUNT(kNewEq),     .envelope = NULL},
};
static const tTiSection  kDelayPage[]                   = {
    {"DELAY",  {0.70, 0.60, 0.90}, kNewDelay,  COUNT(kNewDelay),  .envelope = NULL},
    {"TAPE",   {0.70, 0.60, 0.90}, kNewTape,   COUNT(kNewTape),   .envelope = NULL},
    {"REVERB", {0.70, 0.60, 0.90}, kNewReverb, COUNT(kNewReverb), .envelope = NULL},
};
const tTiTableNames      gTiTableNames[2]               = {
    {kTiParamOsc1Wave, kTiParamOsc1Model, kListWavetable},
    {kTiParamOsc2Wave, kTiParamOsc2Model, kListWavetable},
};
const tTiPage            gTiPages[]                     = {
    {"OSC",     kOscillatorsPage, COUNT(kOscillatorsPage)},
    {"TABLES",  kTablesPage,      COUNT(kTablesPage)     },
    {"INPUT",   kInputPage,       COUNT(kInputPage)      },
    {"FILTER",  kFilterPage,      COUNT(kFilterPage)     },
    {"AMP",     kAmpPage,         COUNT(kAmpPage)        },
    {"ENV 1-2", kEnvelopesPage,   COUNT(kEnvelopesPage)  },
    {"ENV 3-4", kEnvelopes34Page, COUNT(kEnvelopes34Page)},
    {"LFO",     kLfoPage,         COUNT(kLfoPage)        },
    {"MOD 1-3", kModPage,         COUNT(kModPage)        },
    {"MOD 4-6", kModPage2,        COUNT(kModPage2)       },
    {"DRIVE",   kDistortionPage,  COUNT(kDistortionPage) },
    {"MOD FX",  kModulationPage,  COUNT(kModulationPage) },
    {"EFFECTS", kDelayPage,       COUNT(kDelayPage)      },
    {"ARP",     kArpPage,         COUNT(kArpPage)        },
    {"PANEL",   NULL,                                   0}, // tiFrontPanel.h TI_FRONT_PAGE
    {"GLOBAL",  kGlobalPage,      COUNT(kGlobalPage)     },
};
const uint32_t           gTiPageCount                   = sizeof(gTiPages) / sizeof(gTiPages[0]);

// ---- values in their units - notes §4, from the engine's own laws ------------------------------------------------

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
    if (hz <= 0.0) {
        snprintf(out, len, "0 Hz");
    } else if (hz < 0.01) {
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

#define UNIT_RATE         (48000.0)           // only to turn a per-sample step into seconds
#define SEMIS_PER_STEP    (120.0 / 128.0)     // tiFilter notes: Cutoff's 128 steps are ten octaves

static double byte_of(const double * values, uint32_t id) {
    return round(values[id] * gTiParams[id].stepCount);
}

// A multiplier a sample as its time to half, 1 for ever
static bool half_text(double mul, char * out, size_t len) {
    if (mul >= 1.0) {
        snprintf(out, len, "Hold");
        return true;
    }
    return ms_text(1000.0 * log(0.5) / (log(mul) * UNIT_RATE), out, len);
}

static tTiEnvShape env_at(double attack, double fall, double sustainTime) {
    tTiEnvShape shape;

    ti_env_shape(attack, fall, 64.0, sustainTime, fall, UNIT_RATE, true, &shape);   // the amplifier's Attack is the only attack read here
    return shape;
}

// The filter's envelope, and 3 and 4: the fall curve at half its rate (tiEnvelope notes §7); 0 is one update
static double attack_seconds(double dial) {
    double fall = 1.0 - pow(env_at(0.0, dial, 64.0).decayMul, UNIT_RATE / TI_ENV_TICKS);

    return (dial < 1.0) ? (1.0 / TI_ENV_TICKS) : (2.0 / (fall * TI_ENV_TICKS));
}

// Draw notes §22: the times the unit text gives, a fall drawn to a sixteenth (four halves)
double ti_env_view_seconds(uint32_t paramId, double normalized, void * user) {
    double dial = round(normalized * 127.0);

    (void)user;

    if (paramId == kTiParamAmpAttack) {
        return 1.0 / (env_at(dial, 0.0, 64.0).attackStep * UNIT_RATE);
    }

    if ((paramId == kTiParamFilterAttack) || (paramId == kTiParamEnv3Attack) || (paramId == kTiParamEnv4Attack)) {
        return attack_seconds(dial);
    }
    double mul  = env_at(0.0, dial, 64.0).decayMul;

    return (mul >= 1.0) ? ENV_MAX_SECONDS : (4.0 * log(0.5) / (log(mul) * UNIT_RATE));
}

double ti_env_view_level(uint32_t paramId, double normalized, void * user) {
    tTiEnvShape shape;

    (void)user;
    ti_env_shape(0.0, 0.0, round(normalized * 127.0), 64.0, 0.0, UNIT_RATE, paramId == kTiParamAmpSustain, &shape);
    return shape.sustain;
}

// Sustain Time: below the centre a fall, its time to half; above it a rise, its whole time
static bool sustain_time_text(double dial, char * out, size_t len) {
    tTiEnvShape shape = env_at(0.0, 0.0, dial);
    char        text[32];

    if ((shape.slopeStep <= 0.0) && (shape.slopeMul >= 1.0)) {
        snprintf(out, len, "Hold");
        return true;
    }

    if (shape.slopeStep > 0.0) {
        (void)ms_text(1000.0 / (shape.slopeStep * UNIT_RATE), text, sizeof(text));
    } else {
        (void)half_text(shape.slopeMul, text, sizeof(text));
    }
    snprintf(out, len, "%c%s", (shape.slopeStep > 0.0) ? '+' : '-', text);
    return true;
}

static bool lfo_text(const double * values, uint32_t rate, uint32_t clock, char * out, size_t len) {
    int at = (int)byte_of(values, clock);

    if ((at > 0) && (at < 22)) {
        snprintf(out, len, "%s", kListNumLFOClockdividers[at]);
        return true;
    }
    return hz_text(ti_lfo_rate_hz(byte_of(values, rate)), out, len);
}

static bool delay_text(const double * values, char * out, size_t len) {
    int type  = (int)byte_of(values, kTiParamC10DelayType);
    int clock = (int)byte_of(values, kTiParamB20DelayClock);

    if (type == 1) {
        return false;   // Tape Clocked: Left and Right
    }

    if (type == 0) {
        if (byte_of(values, kTiParamA112DelayMode) >= 6.0) {
            return false;   // a Pattern runs at the tempo
        }

        if (clock > 0) {
            snprintf(out, len, "%s", kListNumDelayClockdividers[(clock > 16) ? 16 : clock]);
            return true;
        }
    }
    return ms_text(1000.0 * ti_delay_seconds(byte_of(values, kTiParamA114DelayTapeDelayTime), type != 0), out, len);
}

// notes §5: what the filters' dials are while the vocoder has them
static bool vocoder_text(uint32_t id, double dial, char * out, size_t len) {
    switch (id) {
        case kTiParamFilterRelease:
            snprintf(out, len, "%.0f", fmin(dial + 1.0, TI_VOCODER_BANDS));
            return true;

        case kTiParamCutoff2:
        case kTiParamKey1:
        case kTiParamKey2:
        case kTiParamFilterSustainTime:
            snprintf(out, len, "%+.0f", dial - 64.0);
            return true;

        case kTiParamCutoff:
            return hz_text(1000.0 * pow(2.0, ((25.0 * dial / 128.0) - 14.0) / 3.0), out, len);

        case kTiParamFilterAttack:
        case kTiParamFilterDecay:
        {
            tTiEnvShape shape;

            ti_env_shape_fixed(dial, dial, 64.0, 64.0, dial, UNIT_RATE, false, &shape);
            double      share = (id == kTiParamFilterAttack) ? (32.0 * (double)shape.attackRate) : (-16.0 * (double)shape.decayRate);

            share = fmin(share / 8388608.0, 1.0);   // a block, tiVoices notes §46
            return ms_text(1000.0 * (TI_VOCODER_BLOCK / UNIT_RATE) * ((share >= 0.5) ? 1.0 : (log(0.5) / log(1.0 - share))), out, len);
        }

        default:
            return false;
    }
}

bool ti_param_units(uint32_t id, const double * values, char * out, size_t len) {
    double dial = byte_of(values, id);   // the byte, 64 at the centre of a dial that goes both ways

    if ((byte_of(values, kTiParamVocoderMode) >= 1.0) && (byte_of(values, kTiParamAtomizer) < 1.0) && vocoder_text(id, dial, out, len)) {   // notes §5
        return true;
    }

    switch (id) {
        case kTiParamMasterTune:
            snprintf(out, len, "%.0f Hz", 420.0 + (values[id] * 40.0));
            return true;

        case kTiParamVolume:
            return db_text(ti_patch_volume(dial), out, len);

        case kTiParamMaster:
        case kTiParamOsc3Volume:
            return db_text(dial / 127.0, out, len);

        case kTiParamSub:
        case kTiParamNoise:
        case kTiParamRing:
            return db_text(ti_mix_level(dial), out, len);

        case kTiParamOscVolume:

            if (dial > 64.0) {   // past the centre it is the filter's drive
                return signed_text(dial - 64.0, 0, "Drv", out, len);
            }
            return db_text(ti_osc_volume(dial) / ti_osc_volume(64.0), out, len);

        case kTiParamOsc1Semi:
        case kTiParamOsc2Semi:
            return signed_text(fmin(fmax(dial - 64.0, -48.0), 48.0), 0, "st", out, len);   // tiVoices notes §7b

        case kTiParamOsc3Semi:
        case kTiParamTranspose:
        case kTiParamB26BenderRangeUp:
        case kTiParamB27BenderRangeDown:
            return signed_text(dial - 64.0, 0, "st", out, len);

        case kTiParamOsc2Detune:
            return signed_text(ti_osc2_detune_cents(dial), 1, "ct", out, len);

        case kTiParamOsc3Detune:
            return signed_text(-ti_osc3_detune_cents(dial), 1, "ct", out, len);

        case kTiParamUnisonDetune:

            if (byte_of(values, kTiParamUnisonVoices) < 1.0) {
                return false;   // off: the number
            }
            snprintf(out, len, "%.1f ct", 2.0 * ti_unison_cents(dial));   // from the flattest voice to the sharpest
            return true;

        case kTiParamCutoff:
            return hz_text(ti_filter_cutoff_hz(dial), out, len);

        case kTiParamCutoff2:
            return hz_text(ti_filter_cutoff_hz(fmin(ti_voices_cutoff2(byte_of(values, kTiParamCutoff), dial, byte_of(values, kTiParamFilterLink) >= 1.0), 127.0)), out, len);

        case kTiParamEnvAmount1:
        case kTiParamEnvAmount2:
        {
            uint32_t polarity = (id == kTiParamEnvAmount1) ? kTiParamB30Filter1EnvPolarity : kTiParamB31Filter2EnvPolarity;

            return signed_text(((byte_of(values, polarity) < 1.0) ? -1.0 : 1.0) * ti_env_amount(dial) * SEMIS_PER_STEP, 0, "st", out, len);
        }

        case kTiParamAmpAttack:
            return ms_text(1000.0 / (env_at(dial, 0.0, 64.0).attackStep * UNIT_RATE), out, len);

        case kTiParamFilterAttack:
        case kTiParamEnv3Attack:
        case kTiParamEnv4Attack:
            return ms_text(1000.0 * attack_seconds(dial), out, len);

        case kTiParamAmpDecay:
        case kTiParamAmpRelease:
        case kTiParamFilterDecay:
        case kTiParamFilterRelease:
        case kTiParamEnv3Decay:
        case kTiParamEnv3Release:
        case kTiParamEnv4Decay:
        case kTiParamEnv4Release:
            return half_text(env_at(0.0, dial, 64.0).decayMul, out, len);

        case kTiParamAmpSustain:
            return db_text(ti_env_sustain_level(dial) / ti_env_sustain_level(127.0), out, len);

        case kTiParamAmpSustainTime:
        case kTiParamFilterSustainTime:
        case kTiParamEnv3SustainTime:
        case kTiParamEnv4SustainTime:
            return sustain_time_text(dial, out, len);

        case kTiParamLfo1Rate:
            return lfo_text(values, id, kTiParamB18Lfo1Clock, out, len);

        case kTiParamLfo2Rate:
            return lfo_text(values, id, kTiParamB19Lfo2Clock, out, len);

        case kTiParamLfo3Rate:
            return lfo_text(values, id, kTiParamB21Lfo3Clock, out, len);

        case kTiParamPortamento:

            if (dial < 1.0) {
                snprintf(out, len, "Off");
                return true;
            }
            return ms_text(1000.0 * ti_glide_seconds(dial), out, len);

        case kTiParamB95LoweqGain:
        case kTiParamB92MideqGain:
        case kTiParamB96HigheqGain:
            return signed_text(ti_eq_db((uint8_t)dial), 2, "dB", out, len);

        case kTiParamB45LoweqFrequency:
            return hz_text(ti_eq_low_hz(dial), out, len);

        case kTiParamB93MideqFrequency:
            return hz_text(ti_eq_mid_hz(dial), out, len);

        case kTiParamB46HigheqFrequency:
            return hz_text(ti_eq_high_hz(dial), out, len);

        case kTiParamA106ChorusRate:
        {
            uint8_t type = (uint8_t)byte_of(values, kTiParamA103ChorusType);

            if ((type == eTiChorusVintage) || (type == eTiChorusVibrato) || (type == eTiChorusRotary)) {
                return hz_text(ti_chorus_type_rate(type, dial), out, len);
            }
            return hz_text(ti_chorus_rate(dial), out, len);
        }
        case kTiParamA111ChorusXOver:
            return hz_text(ti_chorus_split_hz(dial), out, len);

        case kTiParamB86PhaserRate:
            return hz_text(ti_chorus_rate(dial), out, len);

        case kTiParamA114DelayTapeDelayTime:
            return delay_text(values, out, len);

        case kTiParamA116DlyRateRevDecay:
            return hz_text(ti_lfo_rate_hz(dial) / 2.0, out, len);   // tiEffects notes §8a

        case kTiParamC7ReverbPredelay:
        {
            int clock = (int)byte_of(values, kTiParamC8ReverbClock);

            if (clock > 0) {
                snprintf(out, len, "%s", kListNumDelayClockdividers[(clock > 16) ? 16 : clock]);
                return true;
            }
            return ms_text(1000.0 * ti_reverb_predelay_seconds(dial), out, len);
        }

        default:
            return false;
    }
}
