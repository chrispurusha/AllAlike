// Notes: Docs/code-notes/uaParams.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "synthlibHeadroom.h"
#include "samplerEnvelope.h"
#include "synthlibDefs.h"
#include "uaParams.h"
#include "uaModDials.h"
#include "uaEosEnv.h"
#include "uaEosFx.h"
#include "uaFilter.h"

#define LIST            SYNTHLIB_PARAM_LIST
#define NONE            SYNTHLIB_MIDI_NONE
#define GEN             eSynthLibUnitGeneric
#define START_KNEE_S    (0.001)
#define START_MAX_S     (2.0)
#define IDX             eSynthLibUnitIndexed

// id, title, short title, unit, plain min, plain max, default (normalized), steps, MIDI, flags
// the MPC build's Headroom is 0 dB (AllAlike do-mpc)
#ifndef ALIKE_HEADROOM_DEFAULT
#define ALIKE_HEADROOM_DEFAULT    (5.0 / 7.0)
#endif
#define HEAD_DEF                  ALIKE_HEADROOM_DEFAULT

const tSynthLibParam gUaParams[kUaParamCount] = {
    {kUaParamVolume,        "Volume",                     "Volume",  GEN,                      -96.0,   10.0,   96.0 / 106.0,   106, NONE,                                                                  0},
    {kUaParamPan,           "Pan",                        "Pan",     GEN,                        0.0,  127.0,   64.0 / 127.0,   127, NONE,                                                                  0},
    {kUaParamTune,          "Coarse",                     "Coarse",  eSynthLibUnitSemitones,   -36.0,   36.0,            0.5,    72, NONE,                                                                  0},
    {kUaParamFine,          "Fine",                       "Fine",    GEN,                      -64.0,   64.0,            0.5,   128, NONE,                                                                  0},
    {kUaParamVelocity,      "Velocity",                   "Vel",     GEN,                        0.0,  127.0,  100.0 / 127.0,   127, NONE,                                                                  0},
    {kUaParamKeyTrack,      "Non-Transpose",              "NonTr",   IDX,                        0.0,    1.0,            0.0,     1, NONE,                     LIST                                          },
    {kUaParamRootKey,       "Root Key",                   "Root",    GEN,                        0.0,  127.0,   60.0 / 127.0,   127, NONE,                                                                  0},
    {kUaParamMode,          "Mode",                       "Mode",    IDX,                        0.0,    1.0,            0.0,     1, NONE,                     LIST | SYNTHLIB_PARAM_HIDDEN                  },
    {kUaParamVoices,        "Voices",                     "Voices",  IDX,                        0.0,    1.0,            1.0,     1, NONE,                     LIST | SYNTHLIB_PARAM_HIDDEN                  },
    // notes §3: the envelope; its defaults leave a sample as it is
    {kUaParamEnvMode,       "Envelope",                   "Env",     IDX,                        0.0,    1.0,            0.0,     1, NONE,                     LIST | SYNTHLIB_PARAM_HIDDEN                  },
    {kUaParamAttack,        "Attack",                     "Attack",  GEN,                        0.0, 1000.0,            0.0,  1000, NONE,                     SYNTHLIB_PARAM_HIDDEN                         },
    {kUaParamHold,          "Hold",                       "Hold",    GEN,                        0.0,  127.0,            1.0,   127, NONE,                     SYNTHLIB_PARAM_HIDDEN                         },
    {kUaParamDecay,         "Decay",                      "Decay",   GEN,                        0.0,  127.0,   64.0 / 127.0,   127, NONE,                     SYNTHLIB_PARAM_HIDDEN                         },
    {kUaParamSustain,       "Sustain",                    "Sustain", GEN,                        0.0,  127.0,            1.0,   127, NONE,                     SYNTHLIB_PARAM_HIDDEN                         },
    {kUaParamRelease,       "Release",                    "Release", GEN,                        0.0,  127.0,   35.0 / 127.0,   127, NONE,                     SYNTHLIB_PARAM_HIDDEN                         },
    {kUaParamAttackCurve,   "Attack Curve",               "A Curve", GEN,                     -100.0,  100.0,  100.0 / 200.0,   200, NONE,                     SYNTHLIB_PARAM_HIDDEN                         },
    {kUaParamDecayCurve,    "Decay Curve",                "D Curve", GEN,                     -100.0,  100.0,  150.0 / 200.0,   200, NONE,                     SYNTHLIB_PARAM_HIDDEN                         },
    {kUaParamReleaseCurve,  "Release Curve",              "R Curve", GEN,                     -100.0,  100.0,  150.0 / 200.0,   200, NONE,                     SYNTHLIB_PARAM_HIDDEN                         },
    {kUaParamStart,         "Start",                      "Start",   GEN,                        0.0, 1000.0,            0.0,  1000, NONE,                     SYNTHLIB_PARAM_HIDDEN                         },
    {kUaParamSnap,          "Snap to Zero",               "Snap",    IDX,                        0.0,    1.0,            1.0,     1, NONE,                     LIST | SYNTHLIB_PARAM_HIDDEN                  },
    {kUaParamReverse,       "Reverse",                    "Rev",     IDX,                        0.0,    1.0,            0.0,     1, NONE,                     LIST | SYNTHLIB_PARAM_HIDDEN                  },
    // notes §6: time-stretching
    {kUaParamStretch,       "Stretch",                    "Stretch", GEN,                     -200.0,  200.0,            0.5,   400, NONE,                     SYNTHLIB_PARAM_HIDDEN                         },
    {kUaParamSync,          "Tempo Sync",                 "Sync",    IDX,                        0.0,    1.0,            0.0,     1, NONE,                     LIST | SYNTHLIB_PARAM_HIDDEN                  },
    {kUaParamBaseTempo,     "Base Tempo",                 "Base",    GEN,                       40.0,  240.0,            0.4,   400, NONE,                     SYNTHLIB_PARAM_HIDDEN                         },
    {kUaParamProtect,       "Protect",                    "Protect", GEN,                        0.0, 1000.0, 236.0 / 1000.0,  1000, NONE,                     SYNTHLIB_PARAM_HIDDEN                         },
    {kUaParamEnd,           "End",                        "End",     GEN,                        0.0,  100.0,            1.0,  1000, NONE,                     SYNTHLIB_PARAM_HIDDEN                         },
    {kUaParamDelay,         "Delay",                      "Delay",   GEN,                        0.0, 1000.0,            0.0,  1000, NONE,                     SYNTHLIB_PARAM_HIDDEN                         },
    {kUaParamProtectSnap,   "Protect Snap",               "PSnap",   IDX,                        0.0,    1.0,            1.0,     1, NONE,                     LIST | SYNTHLIB_PARAM_HIDDEN                  },
    {kUaParamLowKey,        "Low Key",                    "Low",     GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamHighKey,       "High Key",                   "High",    GEN,                        0.0,  127.0,            1.0,   127, NONE,                                                                  0},
    {kUaParamMute,          "Mute",                       "Mute",    IDX,                        0.0,    1.0,            0.0,     1, NONE,                     LIST | SYNTHLIB_PARAM_HIDDEN                  },
    // notes §11: the layer's filter and saturation
    {kUaParamFilter,        "Filter",                     "Filter",  IDX,                        0.0,    1.0,            0.0,     1, NONE,                     LIST | SYNTHLIB_PARAM_HIDDEN                  },
    {kUaParamLowCut,        "Low Cut",                    "LoCut",   GEN,                        0.0, 1000.0,            0.0,  1000, NONE,                     SYNTHLIB_PARAM_HIDDEN                         },
    {kUaParamHighCut,       "High Cut",                   "HiCut",   GEN,                        0.0, 1000.0,            1.0,  1000, NONE,                     SYNTHLIB_PARAM_HIDDEN                         },
    {kUaParamSlope,         "Filter Slope",               "Slope",   IDX,                        0.0,    2.0,            0.5,     2, NONE,                     LIST | SYNTHLIB_PARAM_HIDDEN                  },
    {kUaParamSaturate,      "Saturation",                 "Sat",     IDX,                        0.0,    1.0,            0.0,     1, NONE,                     LIST | SYNTHLIB_PARAM_HIDDEN                  },
    {kUaParamSatMode,       "Sat Mode",                   "Mode",    IDX,                        0.0,    2.0,            0.0,     2, NONE,                     LIST | SYNTHLIB_PARAM_HIDDEN                  },
    {kUaParamSatGain,       "Sat Gain",                   "Gain",    GEN,                        0.0,   30.0,            0.0,    60, NONE,                     SYNTHLIB_PARAM_HIDDEN                         },
    {kUaParamSatOutput,     "Sat Output",                 "Output",  GEN,                      -30.0,    6.0,    60.0 / 72.0,    72, NONE,                     SYNTHLIB_PARAM_HIDDEN                         },
    {kUaParamSatWarmth,     "Sat Warmth",                 "Warmth",  GEN,                      -12.0,   12.0,            0.5,    48, NONE,                     SYNTHLIB_PARAM_HIDDEN                         },
    {kUaParamSatHf,         "Sat HF",                     "HF",      GEN,                        0.0, 1000.0,            1.0,  1000, NONE,                     SYNTHLIB_PARAM_HIDDEN                         },
    // notes §13: global
    {kUaParamAntiAlias,     "Anti-alias",                 "AA",      IDX,                        0.0,    1.0,            1.0,     1, NONE,                     LIST                                          },
    {kUaParamPolarity,      "Polarity",                   "Pol",     IDX,                        0.0,    1.0,            0.0,     1, NONE,                     LIST                                          },
    // notes §14: the E5000's own controls
    {kUaParamTranspose,     "Transpose",                  "Transp",  eSynthLibUnitSemitones,   -24.0,   24.0,            0.5,    48, NONE,                                                                  0},
    {kUaParamSolo,          "Solo",                       "Solo",    IDX,                        0.0,    8.0,            0.0,     8, NONE,                     LIST                                          },
    {kUaParamEnvDepth,      "Env Depth",                  "Depth",   IDX,                        0.0,   16.0,            0.0,    16, NONE,                                                                  0},
    {kUaParamAtk1Rate,      "Attack 1 Rate",              "Atk1",    IDX,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamAtk2Rate,      "Attack 2 Rate",              "Atk2",    IDX,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamDcy1Rate,      "Decay 1 Rate",               "Dcy1",    IDX,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamDcy2Rate,      "Decay 2 Rate",               "Dcy2",    IDX,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamRls1Rate,      "Release 1 Rate",             "Rls1",    IDX,                        0.0,  127.0,   30.0 / 127.0,   127, NONE,                                                                  0},
    {kUaParamRls2Rate,      "Release 2 Rate",             "Rls2",    IDX,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamAtk1Level,     "Attack 1 Level",             "A1 Lvl",  IDX,                        0.0,  100.0,            1.0,   100, NONE,                                                                  0},
    {kUaParamAtk2Level,     "Attack 2 Level",             "A2 Lvl",  IDX,                        0.0,  100.0,            1.0,   100, NONE,                                                                  0},
    {kUaParamDcy1Level,     "Decay 1 Level",              "D1 Lvl",  IDX,                        0.0,  100.0,            1.0,   100, NONE,                                                                  0},
    {kUaParamDcy2Level,     "Decay 2 Level",              "D2 Lvl",  IDX,                        0.0,  100.0,            1.0,   100, NONE,                                                                  0},
    {kUaParamRls1Level,     "Release 1 Level",            "R1 Lvl",  IDX,                        0.0,  100.0,            0.0,   100, NONE,                                                                  0},
    {kUaParamRls2Level,     "Release 2 Level",            "R2 Lvl",  IDX,                        0.0,  100.0,            0.0,   100, NONE,                                                                  0},
    {kUaParamSustainPedal,  "Sustain Pedal",              "Pedal",   GEN,                        0.0,  127.0,            0.0,   127, SYNTHLIB_MIDI_SUSTAIN,    SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE},
    {kUaParamPitchBend,     "Pitch Bend",                 "Bend",    GEN,                    -8192.0, 8191.0,            0.5, 16383, SYNTHLIB_MIDI_PITCH_BEND, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE},
    {kUaParamModWheel,      "Mod Wheel",                  "Mod",     GEN,                        0.0,  127.0,            0.0,   127, SYNTHLIB_MIDI_MOD_WHEEL,  SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_PICKUP },
    {kUaParamBendRange,     "Bend Range",                 "Bend",    eSynthLibUnitSemitones,     0.0,   12.0,     2.0 / 12.0,    12, NONE,                                                                  0},
    {kUaParamVoiceLimit,    "Voice Limit",                "Voices",  IDX,                        1.0,   64.0,            1.0,    63, NONE,                                                                  0},
    {kUaParamSteal,         "Steal",                      "Steal",   IDX,                        0.0,    1.0,            0.0,     1, NONE,                     LIST                                          },
    {kUaParamSameNote,      "Same Note",                  "Same",    IDX,                        0.0,    1.0,            1.0,     1, NONE,                     LIST                                          },
    {kUaParamHeadroom,      "Headroom",                   "Head",    IDX,                        0.0,    7.0, HEAD_DEF,           7, NONE,                                                                  0},
    {kUaParamPressure,      "Channel Pressure",           "Press",   GEN,                        0.0,  127.0,            0.0,   127, SYNTHLIB_MIDI_AFTERTOUCH, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE},
    {kUaParamPanBug,        "Pan Bug",                    "PanBug",  IDX,                        0.0,    1.0,            0.0,     1, NONE,                     LIST                                          },
    {kUaParamFilterType,    "Filter Type",                "Filter",  IDX,                        0.0,   22.0,            0.0,    22, NONE,                     LIST                                          },
    {kUaParamFilterFreq,    "Filter Frequency",           "Freq",    GEN,                        0.0,  255.0,            1.0,   255, NONE,                                                                  0},
    {kUaParamFilterQ,       "Filter Q",                   "Q",       GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamFEnvRateAtk1,  "Filter Env Attack 1 Rate",   "Atk1 R",  GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamFEnvRateAtk2,  "Filter Env Attack 2 Rate",   "Atk2 R",  GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamFEnvRateDcy1,  "Filter Env Decay 1 Rate",    "Dcy1 R",  GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamFEnvRateDcy2,  "Filter Env Decay 2 Rate",    "Dcy2 R",  GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamFEnvRateRls1,  "Filter Env Release 1 Rate",  "Rls1 R",  GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamFEnvRateRls2,  "Filter Env Release 2 Rate",  "Rls2 R",  GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamFEnvLevelAtk1, "Filter Env Attack 1 Level",  "Atk1 L",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamFEnvLevelAtk2, "Filter Env Attack 2 Level",  "Atk2 L",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamFEnvLevelDcy1, "Filter Env Decay 1 Level",   "Dcy1 L",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamFEnvLevelDcy2, "Filter Env Decay 2 Level",   "Dcy2 L",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamFEnvLevelRls1, "Filter Env Release 1 Level", "Rls1 L",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamFEnvLevelRls2, "Filter Env Release 2 Level", "Rls2 L",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamAEnvRateAtk1,  "Aux Env Attack 1 Rate",      "Atk1 R",  GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamAEnvRateAtk2,  "Aux Env Attack 2 Rate",      "Atk2 R",  GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamAEnvRateDcy1,  "Aux Env Decay 1 Rate",       "Dcy1 R",  GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamAEnvRateDcy2,  "Aux Env Decay 2 Rate",       "Dcy2 R",  GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamAEnvRateRls1,  "Aux Env Release 1 Rate",     "Rls1 R",  GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamAEnvRateRls2,  "Aux Env Release 2 Rate",     "Rls2 R",  GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamAEnvLevelAtk1, "Aux Env Attack 1 Level",     "Atk1 L",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamAEnvLevelAtk2, "Aux Env Attack 2 Level",     "Atk2 L",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamAEnvLevelDcy1, "Aux Env Decay 1 Level",      "Dcy1 L",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamAEnvLevelDcy2, "Aux Env Decay 2 Level",      "Dcy2 L",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamAEnvLevelRls1, "Aux Env Release 1 Level",    "Rls1 L",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamAEnvLevelRls2, "Aux Env Release 2 Level",    "Rls2 L",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamLfo1Rate,      "LFO 1 Rate",                 "Rate",    GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamLfo1Shape,     "LFO 1 Shape",                "Shape",   IDX,                        0.0,   17.0,     1.0 / 17.0,    17, NONE,                     LIST                                          },
    {kUaParamLfo1Delay,     "LFO 1 Delay",                "Delay",   GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamLfo1Variation, "LFO 1 Variation",            "Var",     GEN,                        0.0,  100.0,            0.0,   100, NONE,                                                                  0},
    {kUaParamLfo1Sync,      "LFO 1 Sync",                 "Sync",    IDX,                        0.0,    1.0,            0.0,     1, NONE,                     LIST                                          },
    {kUaParamLfo2Rate,      "LFO 2 Rate",                 "Rate",    GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamLfo2Shape,     "LFO 2 Shape",                "Shape",   IDX,                        0.0,   17.0,     1.0 / 17.0,    17, NONE,                     LIST                                          },
    {kUaParamLfo2Delay,     "LFO 2 Delay",                "Delay",   GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamLfo2Variation, "LFO 2 Variation",            "Var",     GEN,                        0.0,  100.0,            0.0,   100, NONE,                                                                  0},
    {kUaParamLfo2Sync,      "LFO 2 Sync",                 "Sync",    IDX,                        0.0,    1.0,            0.0,     1, NONE,                     LIST                                          },
    {kUaParamLag0,          "Lag 0",                      "Lag 0",   GEN,                        0.0,   15.0,            0.0,    15, NONE,                                                                  0},
    {kUaParamLag1,          "Lag 1",                      "Lag 1",   GEN,                        0.0,   15.0,            0.0,    15, NONE,                                                                  0},
    {kUaParamCord00Source,  "Cord 00 Source",             "Source",  IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord00Dest,    "Cord 00 Destination",        "Dest",    IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord00Amount,  "Cord 00 Amount",             "Amount",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamCord01Source,  "Cord 01 Source",             "Source",  IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord01Dest,    "Cord 01 Destination",        "Dest",    IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord01Amount,  "Cord 01 Amount",             "Amount",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamCord02Source,  "Cord 02 Source",             "Source",  IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord02Dest,    "Cord 02 Destination",        "Dest",    IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord02Amount,  "Cord 02 Amount",             "Amount",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamCord03Source,  "Cord 03 Source",             "Source",  IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord03Dest,    "Cord 03 Destination",        "Dest",    IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord03Amount,  "Cord 03 Amount",             "Amount",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamCord04Source,  "Cord 04 Source",             "Source",  IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord04Dest,    "Cord 04 Destination",        "Dest",    IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord04Amount,  "Cord 04 Amount",             "Amount",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamCord05Source,  "Cord 05 Source",             "Source",  IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord05Dest,    "Cord 05 Destination",        "Dest",    IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord05Amount,  "Cord 05 Amount",             "Amount",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamCord06Source,  "Cord 06 Source",             "Source",  IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord06Dest,    "Cord 06 Destination",        "Dest",    IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord06Amount,  "Cord 06 Amount",             "Amount",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamCord07Source,  "Cord 07 Source",             "Source",  IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord07Dest,    "Cord 07 Destination",        "Dest",    IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord07Amount,  "Cord 07 Amount",             "Amount",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamCord08Source,  "Cord 08 Source",             "Source",  IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord08Dest,    "Cord 08 Destination",        "Dest",    IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord08Amount,  "Cord 08 Amount",             "Amount",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamCord09Source,  "Cord 09 Source",             "Source",  IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord09Dest,    "Cord 09 Destination",        "Dest",    IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord09Amount,  "Cord 09 Amount",             "Amount",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamCord10Source,  "Cord 10 Source",             "Source",  IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord10Dest,    "Cord 10 Destination",        "Dest",    IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord10Amount,  "Cord 10 Amount",             "Amount",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamCord11Source,  "Cord 11 Source",             "Source",  IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord11Dest,    "Cord 11 Destination",        "Dest",    IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord11Amount,  "Cord 11 Amount",             "Amount",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamCord12Source,  "Cord 12 Source",             "Source",  IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord12Dest,    "Cord 12 Destination",        "Dest",    IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord12Amount,  "Cord 12 Amount",             "Amount",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamCord13Source,  "Cord 13 Source",             "Source",  IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord13Dest,    "Cord 13 Destination",        "Dest",    IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord13Amount,  "Cord 13 Amount",             "Amount",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamCord14Source,  "Cord 14 Source",             "Source",  IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord14Dest,    "Cord 14 Destination",        "Dest",    IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord14Amount,  "Cord 14 Amount",             "Amount",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamCord15Source,  "Cord 15 Source",             "Source",  IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord15Dest,    "Cord 15 Destination",        "Dest",    IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord15Amount,  "Cord 15 Amount",             "Amount",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamCord16Source,  "Cord 16 Source",             "Source",  IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord16Dest,    "Cord 16 Destination",        "Dest",    IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord16Amount,  "Cord 16 Amount",             "Amount",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamCord17Source,  "Cord 17 Source",             "Source",  IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord17Dest,    "Cord 17 Destination",        "Dest",    IDX,                        0.0,   57.0,            0.0,    57, NONE,                     LIST                                          },
    {kUaParamCord17Amount,  "Cord 17 Amount",             "Amount",  GEN,                     -100.0,  100.0,            0.5,   200, NONE,                                                                  0},
    {kUaParamOldDialsSet,   "Old Mod Dials Set",          "OldSet",  IDX,                        0.0,    1.0,            0.0,     1, NONE,                     LIST | SYNTHLIB_PARAM_HIDDEN                  },
    {kUaParamMasterTune,    "Master Tune",                "Tune",    GEN,                      420.0,  460.0,            0.5,    40, NONE,                                                                  0},
    {kUaParamMorph1,        "Filter Morph 1",             "Morph1",  GEN,                        0.0,  127.0,   64.0 / 127.0,   127, NONE,                                                                  0},
    {kUaParamMorph2,        "Filter Morph 2",             "Morph2",  GEN,                        0.0,  127.0,   64.0 / 127.0,   127, NONE,                                                                  0},
    {kUaParamMorph3,        "Filter Morph 3",             "Morph3",  GEN,                        0.0,  127.0,   64.0 / 127.0,   127, NONE,                                                                  0},
    {kUaParamMorph4,        "Filter Morph 4",             "Morph4",  GEN,                        0.0,  127.0,   64.0 / 127.0,   127, NONE,                                                                  0},
    {kUaParamMorph5,        "Filter Morph 5",             "Morph5",  GEN,                        0.0,  127.0,   64.0 / 127.0,   127, NONE,                                                                  0},
    {kUaParamMorph6,        "Filter Morph 6",             "Morph6",  GEN,                        0.0,  127.0,   64.0 / 127.0,   127, NONE,                                                                  0},
    {kUaParamChorus,        "Voice Chorus",               "Chorus",  GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamChorusWidth,   "Voice Chorus Width",         "Width",   GEN,                        0.0,  100.0,            1.0,   128, NONE,                                                                  0},
    {kUaParamChorusDelay,   "Voice Chorus Delay",         "ChDly",   GEN,                      -32.0,   32.0,            0.5,    64, NONE,                                                                  0},
    {kUaParamStartOffset,   "Sample Start",               "SStart",  GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamGlide,         "Glide Rate",                 "Glide",   GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamFxAType,       "FX A Algorithm",             "FX A",    IDX,                        0.0,   44.0,            0.0,    44, NONE,                     LIST                                          },
    {kUaParamFxADecay,      "FX A Decay",                 "Decay",   GEN,                        0.0,   90.0,    48.0 / 90.0,    90, NONE,                                                                  0},
    {kUaParamFxADamp,       "FX A HF Damping",            "HF Damp", GEN,                        0.0,  127.0,   64.0 / 127.0,   127, NONE,                                                                  0},
    {kUaParamFxBIntoA,      "FX B into A",                "B>A",     GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamFxASend,       "FX A Send",                  "Send A",  GEN,                        0.0,  100.0,            0.1,   100, NONE,                                                                  0},
    {kUaParamFxBType,       "FX B Algorithm",             "FX B",    IDX,                        0.0,   32.0,            0.0,    32, NONE,                     LIST                                          },
    {kUaParamFxBFeedback,   "FX B Feedback",              "Feedbk",  GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamFxBRate,       "FX B LFO Rate",              "Rate",    GEN,                        0.0,  127.0,    3.0 / 127.0,   127, NONE,                                                                  0},
    {kUaParamFxBDelay,      "FX B Delay",                 "Delay",   GEN,                        0.0,  127.0,            0.0,   127, NONE,                                                                  0},
    {kUaParamFxBSend,       "FX B Send",                  "Send B",  GEN,                        0.0,  100.0,           0.15,   100, NONE,                                                                  0},
    {kUaParamModDialsSet,   "Mod Dials Set",              "ModSet",  IDX,                        0.0,    1.0,            0.0,     1, NONE,                     LIST | SYNTHLIB_PARAM_HIDDEN                  },
};

static const char *const kOffOn[]    = {"Off", "On"};
static const char *const kModes[]    = {"One Shot", "Gate"};
static const char *const kVoices[]   = {"Poly", "Mono"};
static const char *const kEnvModes[] = {"AHR", "AHDSR"};
static const char *const kSlopes[]   = {"Soft", "12 dB", "24 dB"};
static const char *const kSatModes[] = {"Classic", "Drums", "Tape"};
static const char *const kPolarity[] = {"Normal", "Inverted"};
static const char *const kSteal[]    = {"Released", "Oldest"};
static const char *const kSameNote[] = {"Stack", "Piano"};
static const char *const kSolo[]     = {"Off", "Multi Trig", "Melody Last", "Melody Low", "Melody High", "Synth Last", "Synth Low", "Synth High", "Fingered"};

static long step_of(uint32_t id, double normalized) {
    return lround(normalized * gUaParams[id].stepCount);
}

bool ua_hold_is_infinite(double normalized) {
    return step_of(kUaParamHold, normalized) >= 127;
}

bool ua_is_gate(const double values[kUaParamCount]) {
    return step_of(kUaParamMode, values[kUaParamMode]) > 0;
}

static double stepped(const double values[kUaParamCount], uint32_t id) {
    return (double)step_of(id, values[id]) / gUaParams[id].stepCount;
}

// notes §4: Decay and Sustain are AHDSR's; in AHDSR the Release needs a note off, which only Gate acts on, while
// AHR's Release follows its Hold and always acts
bool ua_param_active(uint32_t id, const double values[kUaParamCount]) {
    bool adsr = step_of(kUaParamEnvMode, values[kUaParamEnvMode]) > 0;

    switch (id) {
        case kUaParamDecay:
        case kUaParamDecayCurve:
        case kUaParamSustain:
            return adsr;

        case kUaParamRelease:
        case kUaParamReleaseCurve:
            return !adsr || ua_is_gate(values);

        case kUaParamRootKey:   // notes §14: the root matters while keys transpose
            return step_of(kUaParamKeyTrack, values[kUaParamKeyTrack]) == 0;

        case kUaParamBaseTempo:
            return step_of(kUaParamSync, values[kUaParamSync]) > 0;

        case kUaParamLowCut:
        case kUaParamHighCut:
        case kUaParamSlope:
            return step_of(kUaParamFilter, values[kUaParamFilter]) > 0;

        case kUaParamSatMode:
        case kUaParamSatGain:
        case kUaParamSatOutput:
            return step_of(kUaParamSaturate, values[kUaParamSaturate]) > 0;

        case kUaParamSatWarmth:
        case kUaParamSatHf:
            return (step_of(kUaParamSaturate, values[kUaParamSaturate]) > 0) && (step_of(kUaParamSatMode, values[kUaParamSatMode]) == 2);

        case kUaParamChorusWidth:   // notes §22: also moved by a cord, so left lit for a delay
            return (step_of(kUaParamChorus, values[kUaParamChorus]) > 0) || (step_of(kUaParamChorusDelay, values[kUaParamChorusDelay]) != 32);

        case kUaParamFilterFreq:
        case kUaParamFilterQ:
            return step_of(kUaParamFilterType, values[kUaParamFilterType]) < (UA_FILTER_TYPES - 2);

        case kUaParamFxADecay:      // notes §23
        case kUaParamFxADamp:
        case kUaParamFxASend:
            return step_of(kUaParamFxAType, values[kUaParamFxAType]) > 0;

        case kUaParamFxBIntoA:
            return (step_of(kUaParamFxAType, values[kUaParamFxAType]) > 0) && (step_of(kUaParamFxBType, values[kUaParamFxBType]) > 0);

        case kUaParamFxBFeedback:
        case kUaParamFxBSend:
            return step_of(kUaParamFxBType, values[kUaParamFxBType]) > 0;

        case kUaParamFxBRate:
            return ua_eos_fx_b_has_lfo((int)step_of(kUaParamFxBType, values[kUaParamFxBType]));

        case kUaParamFxBDelay:
            return ua_eos_fx_b_has_delay((int)step_of(kUaParamFxBType, values[kUaParamFxBType]));

        case kUaParamProtect:
        case kUaParamProtectSnap:
            return (step_of(kUaParamStretch, values[kUaParamStretch]) != 200) || (step_of(kUaParamSync, values[kUaParamSync]) > 0);

        default:
            return true;
    }
}

tSamplerEnvShape ua_env_shape(const double values[kUaParamCount]) {
    return (tSamplerEnvShape){
        .adsr         = step_of(kUaParamEnvMode, values[kUaParamEnvMode]) > 0,
        .attack       = sampler_env_attack_time(stepped(values, kUaParamAttack)),
        .hold         = ua_hold_is_infinite(values[kUaParamHold]) ? -1.0 : sampler_env_time(stepped(values, kUaParamHold)),
        .decay        = sampler_env_time(stepped(values, kUaParamDecay)),
        .sustain      = stepped(values, kUaParamSustain),
        .release      = sampler_env_time(stepped(values, kUaParamRelease)),
        .attackCurve  = sampler_env_curve(stepped(values, kUaParamAttackCurve)),
        .decayCurve   = sampler_env_curve(stepped(values, kUaParamDecayCurve)),
        .releaseCurve = sampler_env_curve(stepped(values, kUaParamReleaseCurve)),
    };
}

static void time_text(double seconds, char * out, size_t len) {
    if (seconds < 0.000005) {
        snprintf(out, len, "0 ms");
    } else if (seconds < 0.001) {
        snprintf(out, len, "%.2f ms", seconds * 1000.0);
    } else if (seconds < 0.01) {
        snprintf(out, len, "%.1f ms", seconds * 1000.0);
    } else if (seconds < 1.0) {
        snprintf(out, len, "%.0f ms", seconds * 1000.0);
    } else {
        snprintf(out, len, "%.2f s", seconds);
    }
}

// notes §5: as Attack's law - exponential above 1 ms, to 2 s; the first 5 ms about a quarter of the dial
double ua_start_time(double normalized) {
    double v = fmin(1.0, fmax(0.0, normalized));

    return START_KNEE_S * (pow((START_MAX_S / START_KNEE_S) + 1.0, v) - 1.0);
}

// notes §6: 2^(k/100) - a hundred steps an octave, x1 in the middle
double ua_stretch_multiple(double normalized) {
    return pow(2.0, (double)(step_of(kUaParamStretch, normalized) - 200) / 100.0);
}

double ua_base_tempo(double normalized) {
    return 40.0 + ((double)step_of(kUaParamBaseTempo, normalized) * 0.5);
}

// notes §7: a tenth of a percent a step; the panel shows it as a time, which needs the sample
double ua_end_fraction(double normalized) {
    return (double)step_of(kUaParamEnd, normalized) / 1000.0;
}

// notes §8: as Start's - 0 to 2 s, exponential above 1 ms, so the first steps are microseconds for lining up layers
double ua_delay_time(double normalized) {
    return ua_start_time((double)step_of(kUaParamDelay, normalized) / 1000.0);
}

// notes §11: three decades, a thousand steps - about 0.7% each
double ua_cut_hz(double normalized) {
    return 20.0 * pow(1000.0, (double)step_of(kUaParamLowCut, normalized) / 1000.0);
}

double ua_hf_hz(double normalized) {
    return 1000.0 * pow(20.0, (double)step_of(kUaParamSatHf, normalized) / 1000.0);
}

double ua_param_db(uint32_t id, double normalized) {
    return gUaParams[id].plainMin + ((gUaParams[id].plainMax - gUaParams[id].plainMin) * (double)step_of(id, normalized) / gUaParams[id].stepCount);
}

static void hz_text(double hz, char * out, size_t len) {
    if (hz >= 10000.0) {
        snprintf(out, len, "%.1f kHz", hz / 1000.0);
    } else if (hz >= 1000.0) {
        snprintf(out, len, "%.2f kHz", hz / 1000.0);
    } else {
        snprintf(out, len, "%.0f Hz", hz);
    }
}

void ua_time_text(double seconds, char * out, size_t len) {
    time_text(seconds, out, len);
}

// notes §6: as Start's - 0 to 2 s of the original, the default 5 ms
double ua_protect_time(double normalized) {
    return ua_start_time((double)step_of(kUaParamProtect, normalized) / 1000.0);
}

// notes §1: -96 to +10 dB in 1 dB steps, as the E5000's Volume; -96 is silence
double ua_volume_gain(double normalized) {
    long db = step_of(kUaParamVolume, normalized) - 96;

    return (db <= -96) ? 0.0 : pow(10.0, (double)db / 20.0);
}

double ua_fine_semitones(double normalized) {
    return (double)(step_of(kUaParamFine, normalized) - 64) / 64.0;
}

// notes §18: an envelope stage as the drawing sizes it - an attack's whole time, a fall's 60 dB
double ua_env_view_seconds(uint32_t id, double normalized) {
    long rate   = step_of(id, normalized);
    bool attack = (id == kUaParamAtk1Rate) || (id == kUaParamAtk2Rate) || (id == kUaParamFEnvRateAtk1) || (id == kUaParamFEnvRateAtk2)
                  || (id == kUaParamAEnvRateAtk1) || (id == kUaParamAEnvRateAtk2);

    return attack ? ua_eos_attack_time((int)rate, 16) : 60.0 / ua_eos_speed_db((int)rate, 16);
}

// notes §18: the modulation pages' values, as the E5000 shows them
static const char * list_name(const char *const * names, int count, long step) {
    return names[(step < 0) ? 0 : ((step >= count) ? count - 1 : step)];
}

static bool ua_mod_param_text(uint32_t id, long step, char * out, size_t len) {
    bool level = ((id >= kUaParamFEnvLevelAtk1) && (id <= kUaParamFEnvLevelRls2)) || ((id >= kUaParamAEnvLevelAtk1) && (id <= kUaParamAEnvLevelRls2));

    if (id == kUaParamFilterType) {
        snprintf(out, len, "%s", list_name(gUaFilterTypeNames, UA_FILTER_TYPES, step));
    } else if ((id == kUaParamLfo1Shape) || (id == kUaParamLfo2Shape)) {
        snprintf(out, len, "%s", list_name(gUaLfoShapeNames, UA_LFO_SHAPES, step));
    } else if ((id == kUaParamLfo1Sync) || (id == kUaParamLfo2Sync)) {
        snprintf(out, len, "%s", list_name(gUaLfoSyncNames, 2, step));
    } else if ((id >= kUaParamCord00Source) && (id <= kUaParamCord17Amount)) {
        switch ((id - kUaParamCord00Source) % 3) {
            case 0:  snprintf(out, len, "%s", list_name(gUaCordSourceNames, UA_CORD_SOURCES, step));
                break;

            case 1:  snprintf(out, len, "%s", list_name(gUaCordDestNames, UA_CORD_DESTS, step));
                break;

            default: snprintf(out, len, "%+ld%%", step - 100);
                break;
        }
    } else if (level) {
        snprintf(out, len, "%+ld%%", step - 100);
    } else if ((id == kUaParamLfo1Variation) || (id == kUaParamLfo2Variation)) {
        snprintf(out, len, "%ld%%", step);
    } else {
        return false;
    }
    return true;
}

void ua_param_text(uint32_t id, double normalized, char * out, size_t len) {
    static const char *const kNotes[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    long                     step     = step_of(id, normalized);

    if (ua_mod_param_text(id, step, out, len)) {
        return;
    }

    switch (id) {
        case kUaParamVolume:
        {
            double gain = ua_volume_gain(normalized);

            if (gain <= 0.0) {
                snprintf(out, len, "-inf");
            } else {
                snprintf(out, len, "%+.0f dB", 20.0 * log10(gain));
            }
            break;
        }

        case kUaParamPan:
            snprintf(out, len, (step == 64) ? "C" : ((step < 64) ? "L%ld" : "R%ld"), labs(step - 64));
            break;

        case kUaParamTune:
            snprintf(out, len, "%+ld st", step - 36);
            break;

        case kUaParamTranspose:
            snprintf(out, len, "%+ld st", step - 24);
            break;

        case kUaParamBendRange:
            snprintf(out, len, "%ld st", step);
            break;

        case kUaParamFine:
            snprintf(out, len, "%+ld", step - 64);
            break;

        case kUaParamSolo:
            snprintf(out, len, "%s", kSolo[(step < 0) ? 0 : ((step > 8) ? 8 : step)]);
            break;

        case kUaParamEnvDepth:
            snprintf(out, len, "-%ld dB", 96 - (3 * step));
            break;

        case kUaParamAtk1Level:
        case kUaParamAtk2Level:
        case kUaParamDcy1Level:
        case kUaParamDcy2Level:
        case kUaParamRls1Level:
        case kUaParamRls2Level:
            snprintf(out, len, "%ld%%", step);
            break;

        case kUaParamRootKey:   // notes §2: middle C (60) is C3, as Ableton names it
        case kUaParamLowKey:
        case kUaParamHighKey:
            snprintf(out, len, "%s%ld", kNotes[step % 12], (step / 12) - 2);
            break;

        case kUaParamKeyTrack:
            snprintf(out, len, "%s", kOffOn[step > 0]);
            break;

        case kUaParamMode:
            snprintf(out, len, "%s", kModes[step > 0]);
            break;

        case kUaParamVoices:
            snprintf(out, len, "%s", kVoices[step > 0]);
            break;

        case kUaParamEnvMode:
            snprintf(out, len, "%s", kEnvModes[step > 0]);
            break;

        case kUaParamHold:

            if (ua_hold_is_infinite(normalized)) {
                snprintf(out, len, "Inf");
                break;
            }
        // fall through

        case kUaParamDecay:
        case kUaParamRelease:
            time_text(sampler_env_time((double)step / 127.0), out, len);
            break;

        case kUaParamAttack:
            time_text(sampler_env_attack_time((double)step / 1000.0), out, len);
            break;

        case kUaParamStart:
            time_text(ua_start_time((double)step / 1000.0), out, len);
            break;

        case kUaParamSnap:
        case kUaParamReverse:
        case kUaParamSync:
        case kUaParamProtectSnap:
        case kUaParamMute:
        case kUaParamFilter:
        case kUaParamSaturate:
        case kUaParamAntiAlias:
        case kUaParamPanBug:
            snprintf(out, len, "%s", kOffOn[step > 0]);
            break;

        case kUaParamPolarity:
            snprintf(out, len, "%s", kPolarity[step > 0]);
            break;

        case kUaParamSteal:
            snprintf(out, len, "%s", kSteal[step > 0]);
            break;

        case kUaParamSameNote:
            snprintf(out, len, "%s", kSameNote[step > 0]);
            break;

        case kUaParamHeadroom:
            snprintf(out, len, "%d dB", -synthlib_headroom_db(step));   // notes §19
            break;

        case kUaParamChorus:
            snprintf(out, len, (step == 0) ? "Off" : "%ld%%", lround(step * 100.0 / 127.0));
            break;

        case kUaParamChorusWidth:
            snprintf(out, len, "%ld%%", lround(step * 100.0 / 128.0));
            break;

        case kUaParamChorusDelay:   // notes §22: two samples of 44.1 kHz a step
            snprintf(out, len, "%+.2f ms", (double)(step - 32) * 2.0 / 44.1);
            break;

        case kUaParamStartOffset:
            snprintf(out, len, "%.0f%%", (double)step * 100.0 / 128.0);
            break;

        case kUaParamGlide:
            snprintf(out, len, (step == 0) ? "Off" : "%ld", step);
            break;

        case kUaParamFxAType:
            snprintf(out, len, "%s", list_name(gUaEosFxANames, UA_EOS_FX_A_TYPES, step));
            break;

        case kUaParamFxBType:
            snprintf(out, len, "%s", list_name(gUaEosFxBNames, UA_EOS_FX_B_TYPES, step));
            break;

        case kUaParamFxASend:
        case kUaParamFxBSend:
            snprintf(out, len, "%ld%%", step);
            break;

        case kUaParamFxADecay:
        case kUaParamFxADamp:
        case kUaParamFxBIntoA:
        case kUaParamFxBFeedback:   // notes §23: of 128, as they act
            snprintf(out, len, "%ld%%", lround(step * 100.0 / ((id == kUaParamFxADamp) || (id == kUaParamFxBIntoA) ? 127.0 : 128.0)));
            break;

        case kUaParamFxBRate:
            snprintf(out, len, "%.2f Hz", ua_eos_fx_b_hz((int)step));
            break;

        case kUaParamFxBDelay:
            snprintf(out, len, "%ld ms", step * 5);
            break;

        case kUaParamMasterTune:
            snprintf(out, len, "%ld Hz", 420 + step);
            break;

        case kUaParamVoiceLimit:
            snprintf(out, len, "%ld", 1 + step);
            break;

        case kUaParamStretch:
            snprintf(out, len, "x%.2f", ua_stretch_multiple(normalized));
            break;

        case kUaParamBaseTempo:
            snprintf(out, len, "%.1f", ua_base_tempo(normalized));
            break;

        case kUaParamEnd:
            snprintf(out, len, "%.1f%%", ua_end_fraction(normalized) * 100.0);
            break;

        case kUaParamDelay:
            time_text(ua_delay_time(normalized), out, len);
            break;

        case kUaParamLowCut:
        case kUaParamHighCut:
            hz_text(ua_cut_hz(normalized), out, len);
            break;

        case kUaParamSatHf:
            hz_text(ua_hf_hz(normalized), out, len);
            break;

        case kUaParamSlope:
            snprintf(out, len, "%s", kSlopes[(step < 0) ? 0 : ((step > 2) ? 2 : step)]);
            break;

        case kUaParamSatMode:
            snprintf(out, len, "%s", kSatModes[(step < 0) ? 0 : ((step > 2) ? 2 : step)]);
            break;

        case kUaParamSatGain:
        case kUaParamSatOutput:
        case kUaParamSatWarmth:
            snprintf(out, len, "%+.1f dB", ua_param_db(id, normalized));
            break;

        case kUaParamProtect:
            time_text(ua_protect_time(normalized), out, len);
            break;

        case kUaParamSustain:
            snprintf(out, len, "%.0f%%", (double)step * 100.0 / 127.0);
            break;

        case kUaParamAttackCurve:
        case kUaParamDecayCurve:
        case kUaParamReleaseCurve:
            snprintf(out, len, "%+ld", step - 100);
            break;

        default:
            snprintf(out, len, "%ld", step);
            break;
    }
}

// notes §21: a band's frequency as the instrument shows it, base x (root / 1024)^(steps from the top)
static double shown_hz(double top, double root, double steps) {
    return top * pow(root / 1024.0, steps);
}

#define PEAK_SHELF    (0x68)

bool ua_param_text_with(uint32_t id, const double values[kUaParamCount], char * out, size_t len) {
    int  type = ua_filter_type_of_step((int)step_of(kUaParamFilterType, values[kUaParamFilterType]));
    long step = step_of(id, values[id]);

    if ((id == kUaParamFilterFreq) && ((type == 0x08) || (type == 0x09))) {
        hz_text(shown_hz(18000.0, 1003.0, 255.0 - (double)step), out, len);
    } else if ((id == kUaParamFilterFreq) && ((type >= 0x10) && (type <= 0x12))) {
        hz_text(shown_hz(10000.0, 1005.0, 255.0 - (double)step), out, len);
    } else if ((id == kUaParamFilterFreq) && ua_filter_morphs((uint8_t)type)) {
        snprintf(out, len, "%.0f%%", (double)step * 100.0 / 255.0);
    } else if ((id >= kUaParamMorph1) && (id <= kUaParamMorph6)) {
        uint32_t k     = (id - kUaParamMorph1) % 3u;
        bool     shelf = type == PEAK_SHELF;

        if (k == 2u) {
            snprintf(out, len, "%+.1f dB", (double)((step - 64) >> 1) * 0.75);
        } else if (shelf && (k == 1u)) {
            snprintf(out, len, "%+ld", step - 64);
        } else {
            hz_text(shown_hz(10000.0, 1006.0, 255.0 - (2.0 * (double)step)), out, len);
        }
    } else {
        return false;
    }
    return true;
}

// the steps come from the parameter table (synthlib_panel_ui_set_steps), the text from ua_param_text
#define DIAL(id, label)             {id, label, eSynthLibControlDial, 0, 0.0, 1.0, NULL, NULL, {0, 0, 0}}
#define CHOICE(id, label, names)    {id, label, eSynthLibControlChoice, 0, 0.0, 1.0, NULL, names, {0, 0, 0}}
#define TOGGLE(id, label)           {id, label, eSynthLibControlToggle, 0, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}}
#define COUNT(a)                    (sizeof(a) / sizeof((a)[0]))

// notes §18: the envelopes drawn beside their rates - a stage's rate, then the level it goes to; the sustain held at Decay 2's
static const tEnvStage        kAmpEnvStages[]    = {
    {kUaParamAtk1Rate,  kUaParamAtk1Level, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kUaParamAtk2Rate,  kUaParamAtk2Level, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kUaParamDcy1Rate,  kUaParamDcy1Level, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kUaParamDcy2Rate,  kUaParamDcy2Level, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {SYNTHLIB_ENV_NONE, kUaParamDcy2Level, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kUaParamRls1Rate,  kUaParamRls1Level, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kUaParamRls2Rate,  kUaParamRls2Level, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
};
static const tEnvStage        kFilterEnvStages[] = {
    {kUaParamFEnvRateAtk1, kUaParamFEnvLevelAtk1, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kUaParamFEnvRateAtk2, kUaParamFEnvLevelAtk2, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kUaParamFEnvRateDcy1, kUaParamFEnvLevelDcy1, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kUaParamFEnvRateDcy2, kUaParamFEnvLevelDcy2, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {SYNTHLIB_ENV_NONE,    kUaParamFEnvLevelDcy2, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kUaParamFEnvRateRls1, kUaParamFEnvLevelRls1, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kUaParamFEnvRateRls2, kUaParamFEnvLevelRls2, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
};
static const tEnvStage        kAuxEnvStages[]    = {
    {kUaParamAEnvRateAtk1, kUaParamAEnvLevelAtk1, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kUaParamAEnvRateAtk2, kUaParamAEnvLevelAtk2, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kUaParamAEnvRateDcy1, kUaParamAEnvLevelDcy1, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kUaParamAEnvRateDcy2, kUaParamAEnvLevelDcy2, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {SYNTHLIB_ENV_NONE,    kUaParamAEnvLevelDcy2, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kUaParamAEnvRateRls1, kUaParamAEnvLevelRls1, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
    {kUaParamAEnvRateRls2, kUaParamAEnvLevelRls2, 0.0, eEnvCurveLinear, SYNTHLIB_ENV_NONE, eEnvCurveLinear},
};
static const tEnvelope        kAmpEnvShape       = {kAmpEnvStages, COUNT(kAmpEnvStages), 0.0, UA_ENV_VIEW_SECONDS, SYNTHLIB_ENV_NONE};
static const tEnvelope        kFilterEnvShape    = {kFilterEnvStages, COUNT(kFilterEnvStages), 0.5, UA_ENV_VIEW_SECONDS, SYNTHLIB_ENV_NONE}; // levels -100..100: 0 halfway
static const tEnvelope        kAuxEnvShape       = {kAuxEnvStages, COUNT(kAuxEnvStages), 0.5, UA_ENV_VIEW_SECONDS, SYNTHLIB_ENV_NONE};
static const tSynthLibControl kPitch[]           = { // notes §14
    DIAL(kUaParamTranspose, "Transp"), DIAL(kUaParamTune,   "Coarse"), DIAL(kUaParamFine,    "Fine"), TOGGLE(kUaParamKeyTrack, "NonTr"),
    DIAL(kUaParamRootKey,   "Root"),   DIAL(kUaParamLowKey, "Low"),    DIAL(kUaParamHighKey, "High"),
};
static const tSynthLibControl kPlay[]            = {
    CHOICE(kUaParamSolo, "Solo", kSolo), DIAL(kUaParamGlide, "Glide"), DIAL(kUaParamBendRange, "Bend"),
};
static const tSynthLibControl kSample[]          = { // notes §22
    DIAL(kUaParamStartOffset, "Start"),
};
static const tSynthLibControl kChorus[]          = {
    DIAL(kUaParamChorus, "Amount"), DIAL(kUaParamChorusWidth, "Width"), DIAL(kUaParamChorusDelay, "Delay"),
};
static const tSynthLibControl kOutput[]          = {
    DIAL(kUaParamVolume, "Volume"), DIAL(kUaParamPan, "Pan"), DIAL(kUaParamVelocity, "Velocity"),
};
static const tSynthLibControl kEnvRate[]         = {
    DIAL(kUaParamAtk1Rate, "Atk1"), DIAL(kUaParamAtk2Rate, "Atk2"), DIAL(kUaParamDcy1Rate, "Dcy1"),
    DIAL(kUaParamDcy2Rate, "Dcy2"), DIAL(kUaParamRls1Rate, "Rls1"), DIAL(kUaParamRls2Rate, "Rls2"),
};
static const tSynthLibControl kEnvLevel[]        = {
    DIAL(kUaParamAtk1Level, "Atk1"), DIAL(kUaParamAtk2Level, "Atk2"), DIAL(kUaParamDcy1Level, "Dcy1"),
    DIAL(kUaParamDcy2Level, "Dcy2"), DIAL(kUaParamRls1Level, "Rls1"), DIAL(kUaParamRls2Level, "Rls2"),DIAL(kUaParamEnvDepth,  "Depth"),
};
static const tSynthLibControl kGlobal[]          = { // notes §13
    TOGGLE(kUaParamAntiAlias, "Anti-alias"), DIAL(kUaParamHeadroom,   "Headroom"), CHOICE(kUaParamPolarity, "Polarity",              kPolarity),
    DIAL(kUaParamVoiceLimit,  "Voices"),     CHOICE(kUaParamSteal,    "Steal",     kSteal),                 CHOICE(kUaParamSameNote, "Same Note",kSameNote),
    TOGGLE(kUaParamPanBug,    "Pan Bug"),    DIAL(kUaParamMasterTune, "Tune"),
};
#define COLOUR_PITCH     {0.90, 0.70, 0.30}
#define COLOUR_SAMPLE    {0.95, 0.80, 0.25}
#define COLOUR_CHORUS    {0.45, 0.75, 0.80}
static const tSynthLibSection kOscPage[]         = { // notes §12: the pages in the Alikes' common order (uaDraw notes §22)
    {"PITCH",  COLOUR_PITCH,     kPitch,  COUNT(kPitch),  false, {0, 0, 0}, NULL},
    {"PLAY",   RGB_SECTION_PLAY, kPlay,   COUNT(kPlay),   false, {0, 0, 0}, NULL},
    {"SAMPLE", COLOUR_SAMPLE,    kSample, COUNT(kSample), false, {0, 0, 0}, NULL},
    {"CHORUS", COLOUR_CHORUS,    kChorus, COUNT(kChorus), false, {0, 0, 0}, NULL},
};
#define COLOUR_AMP_ENV_RATE     {0.55, 0.80, 0.40}
#define COLOUR_AMP_ENV_LEVEL    {0.55, 0.80, 0.40}
static const tSynthLibSection kAmpPage[]         = {
    {"OUTPUT",        RGB_SECTION_OUTPUT,   kOutput,   COUNT(kOutput),   false, {0, 0, 0}, NULL         },
    {"AMP ENV RATE",  COLOUR_AMP_ENV_RATE,  kEnvRate,  COUNT(kEnvRate),  false, {0, 0, 0}, &kAmpEnvShape},
    {"AMP ENV LEVEL", COLOUR_AMP_ENV_LEVEL, kEnvLevel, COUNT(kEnvLevel), false, {0, 0, 0}, NULL         },
};
// notes §18: a bank voice's modulation, on pages after the other Alikes' order
static const tSynthLibControl kFilter[]          = {
    CHOICE(kUaParamFilterType, "Type", gUaFilterTypeNames), DIAL(kUaParamFilterFreq, "Freq"), DIAL(kUaParamFilterQ, "Q"),
};
static const tSynthLibControl kMorphEqs[]        = { // notes §21
    DIAL(kUaParamMorph1, "EQ1 Low"), DIAL(kUaParamMorph2, "EQ1 High"), DIAL(kUaParamMorph3, "EQ1 Gain"),
    DIAL(kUaParamMorph4, "EQ2 Low"), DIAL(kUaParamMorph5, "EQ2 High"), DIAL(kUaParamMorph6, "EQ2 Gain"),
};
static const tSynthLibControl kMorphShelf[]      = {
    DIAL(kUaParamMorph1, "Low Freq"),  DIAL(kUaParamMorph2, "Low Shelf"),  DIAL(kUaParamMorph3, "Low Peak"),
    DIAL(kUaParamMorph4, "High Freq"), DIAL(kUaParamMorph5, "High Shelf"), DIAL(kUaParamMorph6, "High Peak"),
};
static const tSynthLibControl kFxB[]             = { // notes §23: B first, as it can feed A
    CHOICE(kUaParamFxBType,   "Algorithm", gUaEosFxBNames),       DIAL(kUaParamFxBSend, "Send"), DIAL(kUaParamFxBRate, "LFO Rate"), DIAL(kUaParamFxBDelay, "Delay"),
    DIAL(kUaParamFxBFeedback, "Feedback"), DIAL(kUaParamFxBIntoA, "Into A"),
};
static const tSynthLibControl kFxA[]             = {
    CHOICE(kUaParamFxAType, "Algorithm", gUaEosFxANames), DIAL(kUaParamFxASend, "Send"), DIAL(kUaParamFxADecay, "Decay"), DIAL(kUaParamFxADamp, "HF Damp"),
};
static const tSynthLibControl kFEnvRate[]        = {
    DIAL(kUaParamFEnvRateAtk1, "Atk1"), DIAL(kUaParamFEnvRateAtk2, "Atk2"), DIAL(kUaParamFEnvRateDcy1, "Dcy1"), DIAL(kUaParamFEnvRateDcy2, "Dcy2"), DIAL(kUaParamFEnvRateRls1, "Rls1"), DIAL(kUaParamFEnvRateRls2, "Rls2"),
};
static const tSynthLibControl kFEnvLevel[]       = {
    DIAL(kUaParamFEnvLevelAtk1, "Atk1"), DIAL(kUaParamFEnvLevelAtk2, "Atk2"), DIAL(kUaParamFEnvLevelDcy1, "Dcy1"), DIAL(kUaParamFEnvLevelDcy2, "Dcy2"), DIAL(kUaParamFEnvLevelRls1, "Rls1"), DIAL(kUaParamFEnvLevelRls2, "Rls2"),
};
static const tSynthLibControl kAEnvRate[]        = {
    DIAL(kUaParamAEnvRateAtk1, "Atk1"), DIAL(kUaParamAEnvRateAtk2, "Atk2"), DIAL(kUaParamAEnvRateDcy1, "Dcy1"), DIAL(kUaParamAEnvRateDcy2, "Dcy2"), DIAL(kUaParamAEnvRateRls1, "Rls1"), DIAL(kUaParamAEnvRateRls2, "Rls2"),
};
static const tSynthLibControl kAEnvLevel[]       = {
    DIAL(kUaParamAEnvLevelAtk1, "Atk1"), DIAL(kUaParamAEnvLevelAtk2, "Atk2"), DIAL(kUaParamAEnvLevelDcy1, "Dcy1"), DIAL(kUaParamAEnvLevelDcy2, "Dcy2"), DIAL(kUaParamAEnvLevelRls1, "Rls1"), DIAL(kUaParamAEnvLevelRls2, "Rls2"),
};
static const tSynthLibControl kLfo1[]            = {
    DIAL(kUaParamLfo1Rate,      "Rate"), CHOICE(kUaParamLfo1Shape, "Shape", gUaLfoShapeNames), DIAL(kUaParamLfo1Delay, "Delay"),
    DIAL(kUaParamLfo1Variation, "Var"),  CHOICE(kUaParamLfo1Sync,  "Sync",  gUaLfoSyncNames),
};
static const tSynthLibControl kLfo2[]            = {
    DIAL(kUaParamLfo2Rate,      "Rate"), CHOICE(kUaParamLfo2Shape, "Shape", gUaLfoShapeNames), DIAL(kUaParamLfo2Delay, "Delay"),
    DIAL(kUaParamLfo2Variation, "Var"),  CHOICE(kUaParamLfo2Sync,  "Sync",  gUaLfoSyncNames),
};
static const tSynthLibControl kLag[]             = {
    DIAL(kUaParamLag0, "Lag 0"), DIAL(kUaParamLag1, "Lag 1"),
};
static const tSynthLibControl kCord00[]          = {
    CHOICE(kUaParamCord00Source, "Source", gUaCordSourceNames), CHOICE(kUaParamCord00Dest, "Dest", gUaCordDestNames), DIAL(kUaParamCord00Amount, "Amount"),
};
static const tSynthLibControl kCord01[]          = {
    CHOICE(kUaParamCord01Source, "Source", gUaCordSourceNames), CHOICE(kUaParamCord01Dest, "Dest", gUaCordDestNames), DIAL(kUaParamCord01Amount, "Amount"),
};
static const tSynthLibControl kCord02[]          = {
    CHOICE(kUaParamCord02Source, "Source", gUaCordSourceNames), CHOICE(kUaParamCord02Dest, "Dest", gUaCordDestNames), DIAL(kUaParamCord02Amount, "Amount"),
};
static const tSynthLibControl kCord03[]          = {
    CHOICE(kUaParamCord03Source, "Source", gUaCordSourceNames), CHOICE(kUaParamCord03Dest, "Dest", gUaCordDestNames), DIAL(kUaParamCord03Amount, "Amount"),
};
static const tSynthLibControl kCord04[]          = {
    CHOICE(kUaParamCord04Source, "Source", gUaCordSourceNames), CHOICE(kUaParamCord04Dest, "Dest", gUaCordDestNames), DIAL(kUaParamCord04Amount, "Amount"),
};
static const tSynthLibControl kCord05[]          = {
    CHOICE(kUaParamCord05Source, "Source", gUaCordSourceNames), CHOICE(kUaParamCord05Dest, "Dest", gUaCordDestNames), DIAL(kUaParamCord05Amount, "Amount"),
};
static const tSynthLibControl kCord06[]          = {
    CHOICE(kUaParamCord06Source, "Source", gUaCordSourceNames), CHOICE(kUaParamCord06Dest, "Dest", gUaCordDestNames), DIAL(kUaParamCord06Amount, "Amount"),
};
static const tSynthLibControl kCord07[]          = {
    CHOICE(kUaParamCord07Source, "Source", gUaCordSourceNames), CHOICE(kUaParamCord07Dest, "Dest", gUaCordDestNames), DIAL(kUaParamCord07Amount, "Amount"),
};
static const tSynthLibControl kCord08[]          = {
    CHOICE(kUaParamCord08Source, "Source", gUaCordSourceNames), CHOICE(kUaParamCord08Dest, "Dest", gUaCordDestNames), DIAL(kUaParamCord08Amount, "Amount"),
};
static const tSynthLibControl kCord09[]          = {
    CHOICE(kUaParamCord09Source, "Source", gUaCordSourceNames), CHOICE(kUaParamCord09Dest, "Dest", gUaCordDestNames), DIAL(kUaParamCord09Amount, "Amount"),
};
static const tSynthLibControl kCord10[]          = {
    CHOICE(kUaParamCord10Source, "Source", gUaCordSourceNames), CHOICE(kUaParamCord10Dest, "Dest", gUaCordDestNames), DIAL(kUaParamCord10Amount, "Amount"),
};
static const tSynthLibControl kCord11[]          = {
    CHOICE(kUaParamCord11Source, "Source", gUaCordSourceNames), CHOICE(kUaParamCord11Dest, "Dest", gUaCordDestNames), DIAL(kUaParamCord11Amount, "Amount"),
};
static const tSynthLibControl kCord12[]          = {
    CHOICE(kUaParamCord12Source, "Source", gUaCordSourceNames), CHOICE(kUaParamCord12Dest, "Dest", gUaCordDestNames), DIAL(kUaParamCord12Amount, "Amount"),
};
static const tSynthLibControl kCord13[]          = {
    CHOICE(kUaParamCord13Source, "Source", gUaCordSourceNames), CHOICE(kUaParamCord13Dest, "Dest", gUaCordDestNames), DIAL(kUaParamCord13Amount, "Amount"),
};
static const tSynthLibControl kCord14[]          = {
    CHOICE(kUaParamCord14Source, "Source", gUaCordSourceNames), CHOICE(kUaParamCord14Dest, "Dest", gUaCordDestNames), DIAL(kUaParamCord14Amount, "Amount"),
};
static const tSynthLibControl kCord15[]          = {
    CHOICE(kUaParamCord15Source, "Source", gUaCordSourceNames), CHOICE(kUaParamCord15Dest, "Dest", gUaCordDestNames), DIAL(kUaParamCord15Amount, "Amount"),
};
static const tSynthLibControl kCord16[]          = {
    CHOICE(kUaParamCord16Source, "Source", gUaCordSourceNames), CHOICE(kUaParamCord16Dest, "Dest", gUaCordDestNames), DIAL(kUaParamCord16Amount, "Amount"),
};
static const tSynthLibControl kCord17[]          = {
    CHOICE(kUaParamCord17Source, "Source", gUaCordSourceNames), CHOICE(kUaParamCord17Dest, "Dest", gUaCordDestNames), DIAL(kUaParamCord17Amount, "Amount"),
};
#define COLOUR_FILTER     {0.90, 0.55, 0.20}
#define COLOUR_AUX_ENV    {0.70, 0.45, 0.80}
#define COLOUR_LFO        {0.80, 0.55, 0.85}
#define COLOUR_LAG        {0.55, 0.70, 0.90}
#define COLOUR_CORD       {0.70, 0.45, 0.80}
static const tSynthLibSection kFilterPage[]      = {
    {"FILTER", COLOUR_FILTER, kFilter,     COUNT(kFilter),     false, {0, 0, 0}, NULL},
    {"MORPH",  COLOUR_FILTER, kMorphEqs,   COUNT(kMorphEqs),   false, {0, 0, 0}, NULL},
    {"MORPH",  COLOUR_FILTER, kMorphShelf, COUNT(kMorphShelf), false, {0, 0, 0}, NULL},
};
#define COLOUR_FX_B    {0.45, 0.75, 0.80}
#define COLOUR_FX_A    {0.50, 0.65, 0.95}
static const tSynthLibSection kEffectsPage[]     = {
    {"FX B: CHORUS, DELAY, DISTORTION", COLOUR_FX_B, kFxB, COUNT(kFxB), false, {0, 0, 0}, NULL},
    {"FX A: REVERB, MULTITAP",          COLOUR_FX_A, kFxA, COUNT(kFxA), false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kEnvPage[]         = {
    {"FILTER ENV RATE",  COLOUR_FILTER,  kFEnvRate,  COUNT(kFEnvRate),  false, {0, 0, 0}, &kFilterEnvShape},
    {"FILTER ENV LEVEL", COLOUR_FILTER,  kFEnvLevel, COUNT(kFEnvLevel), false, {0, 0, 0}, NULL            },
    {"AUX ENV RATE",     COLOUR_AUX_ENV, kAEnvRate,  COUNT(kAEnvRate),  true,  {0, 0, 0}, &kAuxEnvShape   },
    {"AUX ENV LEVEL",    COLOUR_AUX_ENV, kAEnvLevel, COUNT(kAEnvLevel), false, {0, 0, 0}, NULL            },
};
static const tSynthLibSection kLfoPage[]         = {
    {"LFO 1", COLOUR_LFO, kLfo1, COUNT(kLfo1), false, {0, 0, 0}, NULL},
    {"LFO 2", COLOUR_LFO, kLfo2, COUNT(kLfo2), false, {0, 0, 0}, NULL},
    {"LAG",   COLOUR_LAG, kLag,  COUNT(kLag),  false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kCordPage1[]       = {
    {"CORD 00", COLOUR_CORD, kCord00, COUNT(kCord00), false, {0, 0, 0}, NULL},
    {"CORD 01", COLOUR_CORD, kCord01, COUNT(kCord01), false, {0, 0, 0}, NULL},
    {"CORD 02", COLOUR_CORD, kCord02, COUNT(kCord02), false, {0, 0, 0}, NULL},
    {"CORD 03", COLOUR_CORD, kCord03, COUNT(kCord03), false, {0, 0, 0}, NULL},
    {"CORD 04", COLOUR_CORD, kCord04, COUNT(kCord04), false, {0, 0, 0}, NULL},
    {"CORD 05", COLOUR_CORD, kCord05, COUNT(kCord05), false, {0, 0, 0}, NULL},
    {"CORD 06", COLOUR_CORD, kCord06, COUNT(kCord06), false, {0, 0, 0}, NULL},
    {"CORD 07", COLOUR_CORD, kCord07, COUNT(kCord07), false, {0, 0, 0}, NULL},
    {"CORD 08", COLOUR_CORD, kCord08, COUNT(kCord08), false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kCordPage2[]       = {
    {"CORD 09", COLOUR_CORD, kCord09, COUNT(kCord09), false, {0, 0, 0}, NULL},
    {"CORD 10", COLOUR_CORD, kCord10, COUNT(kCord10), false, {0, 0, 0}, NULL},
    {"CORD 11", COLOUR_CORD, kCord11, COUNT(kCord11), false, {0, 0, 0}, NULL},
    {"CORD 12", COLOUR_CORD, kCord12, COUNT(kCord12), false, {0, 0, 0}, NULL},
    {"CORD 13", COLOUR_CORD, kCord13, COUNT(kCord13), false, {0, 0, 0}, NULL},
    {"CORD 14", COLOUR_CORD, kCord14, COUNT(kCord14), false, {0, 0, 0}, NULL},
    {"CORD 15", COLOUR_CORD, kCord15, COUNT(kCord15), false, {0, 0, 0}, NULL},
    {"CORD 16", COLOUR_CORD, kCord16, COUNT(kCord16), false, {0, 0, 0}, NULL},
    {"CORD 17", COLOUR_CORD, kCord17, COUNT(kCord17), false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kGlobalPage[]      = {
    {"GLOBAL", RGB_SECTION_PLUGIN, kGlobal, COUNT(kGlobal), false, {0, 0, 0}, NULL},
};

const tUaPage                 gUaPages[]         = {
    {"OSC",     kOscPage,     COUNT(kOscPage)    },
    {"FILTER",  kFilterPage,  COUNT(kFilterPage) },
    {"AMP",     kAmpPage,     COUNT(kAmpPage)    },
    {"ENV",     kEnvPage,     COUNT(kEnvPage)    },
    {"LFO",     kLfoPage,     COUNT(kLfoPage)    },
    {"EFFECTS", kEffectsPage, COUNT(kEffectsPage)},
    {"CORDS 1", kCordPage1,   COUNT(kCordPage1)  },
    {"CORDS 2", kCordPage2,   COUNT(kCordPage2)  },
    {"GLOBAL",  kGlobalPage,  COUNT(kGlobalPage) },
};
const uint32_t                gUaPageCount       = COUNT(gUaPages);

// notes §21: only the settings the filter type has
bool ua_section_shown(const tSynthLibSection * section, const double values[kUaParamCount]) {
    int type = ua_filter_type_of_step((int)step_of(kUaParamFilterType, values[kUaParamFilterType]));

    if (section->controls == kMorphShelf) {
        return type == PEAK_SHELF;
    }
    return (section->controls != kMorphEqs) || (ua_filter_morphs((uint8_t)type) && (type != PEAK_SHELF));
}
