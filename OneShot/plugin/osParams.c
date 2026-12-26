// Notes: Docs/code-notes/osParams.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "samplerEnvelope.h"
#include "synthlibDefs.h"
#include "osParams.h"
#include "fxVoiceDrive.h"

#define LIST            SYNTHLIB_PARAM_LIST
#define NONE            SYNTHLIB_MIDI_NONE
#define GEN             eSynthLibUnitGeneric
#define START_KNEE_S    (0.001)
#define START_MAX_S     (2.0)
#define IDX             eSynthLibUnitIndexed
#define FINE            (100000)   // notes §14: a continuous dial's steps

// id, title, short title, unit, plain min, plain max, default (normalized), steps, MIDI, flags
const tSynthLibParam gOsParams[kOsParamCount] = {
    {kOsParamVolume,          "Volume",            "Volume",  GEN,                          0.0,   127.0,  103.0 / 127.0,  127, NONE,    0},
    {kOsParamPan,             "Pan",               "Pan",     GEN,                          0.0,   127.0,   64.0 / 127.0,  127, NONE,    0},
    {kOsParamTune,            "Tune",              "Tune",    eSynthLibUnitSemitones,     -24.0,    24.0,            0.5,   48, NONE,    0},
    {kOsParamFine,            "Fine Tune",         "Fine",    GEN,                        -50.0,    50.0,            0.5,  100, NONE,    0},
    {kOsParamVelocity,        "Velocity",          "Vel",     GEN,                          0.0,   127.0,  100.0 / 127.0,  127, NONE,    0},
    {kOsParamKeyTrack,        "Key Track",         "Keys",    IDX,                          0.0,     1.0,            0.0,    1, NONE, LIST},
    {kOsParamRootKey,         "Root Key",          "Root",    GEN,                          0.0,   127.0,   60.0 / 127.0,  127, NONE,    0},
    {kOsParamMode,            "Mode",              "Mode",    IDX,                          0.0,     1.0,            0.0,    1, NONE, LIST},
    {kOsParamVoices,          "Voices",            "Voices",  IDX,                          0.0,     1.0,            1.0,    1, NONE, LIST},
    // notes §3: the envelope; its defaults leave a sample as it is
    {kOsParamEnvMode,         "Envelope",          "Env",     IDX,                          0.0,     1.0,            0.0,    1, NONE, LIST},
    {kOsParamAttack,          "Attack",            "Attack",  GEN,                          0.0,  1000.0,            0.0, 1000, NONE,    0},
    {kOsParamHold,            "Hold",              "Hold",    GEN,                          0.0,   127.0,            1.0,  127, NONE,    0},
    {kOsParamDecay,           "Decay",             "Decay",   GEN,                          0.0,   127.0,   64.0 / 127.0,  127, NONE,    0},
    {kOsParamSustain,         "Sustain",           "Sustain", GEN,                          0.0,   127.0,            1.0,  127, NONE,    0},
    {kOsParamRelease,         "Release",           "Release", GEN,                          0.0,   127.0,   35.0 / 127.0,  127, NONE,    0},
    {kOsParamAttackCurve,     "Attack Curve",      "A Curve", GEN,                       -100.0,   100.0,  100.0 / 200.0,  200, NONE,    0},
    {kOsParamDecayCurve,      "Decay Curve",       "D Curve", GEN,                       -100.0,   100.0,  150.0 / 200.0,  200, NONE,    0},
    {kOsParamReleaseCurve,    "Release Curve",     "R Curve", GEN,                       -100.0,   100.0,  150.0 / 200.0,  200, NONE,    0},
    {kOsParamStart,           "Start",             "Start",   GEN,                          0.0,  1000.0,            0.0, 1000, NONE,    0},
    {kOsParamSnap,            "Snap to Zero",      "Snap",    IDX,                          0.0,     1.0,            1.0,    1, NONE, LIST},
    {kOsParamReverse,         "Reverse",           "Rev",     IDX,                          0.0,     1.0,            0.0,    1, NONE, LIST},
    // notes §6: time-stretching
    {kOsParamStretch,         "Stretch",           "Stretch", GEN,                       -200.0,   200.0,            0.5,  400, NONE,    0},
    {kOsParamSync,            "Tempo Sync",        "Sync",    IDX,                          0.0,     1.0,            0.0,    1, NONE, LIST},
    {kOsParamBaseTempo,       "Base Tempo",        "Base",    GEN,                         40.0,   240.0,            0.4,  400, NONE,    0},
    {kOsParamProtect,         "Protect",           "Protect", GEN,                          0.0,  1000.0, 236.0 / 1000.0, 1000, NONE,    0},
    {kOsParamEnd,             "End",               "End",     GEN,                          0.0,   100.0,            1.0, 1000, NONE,    0},
    {kOsParamDelay,           "Delay",             "Delay",   GEN,                          0.0,  1000.0,            0.0, 1000, NONE,    0},
    {kOsParamProtectSnap,     "Protect Snap",      "PSnap",   IDX,                          0.0,     1.0,            1.0,    1, NONE, LIST},
    {kOsParamLowKey,          "Low Key",           "Low",     GEN,                          0.0,   127.0,            0.0,  127, NONE,    0},
    {kOsParamHighKey,         "High Key",          "High",    GEN,                          0.0,   127.0,            1.0,  127, NONE,    0},
    {kOsParamMute,            "Mute",              "Mute",    IDX,                          0.0,     1.0,            0.0,    1, NONE, LIST},
    // notes §11: the layer's filter and saturation
    {kOsParamFilter,          "Filter",            "Filter",  IDX,                          0.0,     1.0,            0.0,    1, NONE, LIST},
    {kOsParamLowCut,          "Low Cut",           "LoCut",   GEN,                          0.0,  1000.0,            0.0, 1000, NONE,    0},
    {kOsParamHighCut,         "High Cut",          "HiCut",   GEN,                          0.0,  1000.0,            1.0, 1000, NONE,    0},
    {kOsParamSlope,           "Filter Slope",      "Slope",   IDX,                          0.0,     2.0,            0.5,    2, NONE, LIST},
    {kOsParamSaturate,        "Saturation",        "Sat",     IDX,                          0.0,     1.0,            0.0,    1, NONE, LIST},
    {kOsParamSatMode,         "Sat Mode",          "Mode",    IDX,                          0.0,     2.0,            0.0,    2, NONE, LIST},
    {kOsParamSatGain,         "Sat Gain",          "Gain",    GEN,                          0.0,    30.0,            0.0,   60, NONE,    0},
    {kOsParamSatOutput,       "Sat Output",        "Output",  GEN,                        -30.0,     6.0,    60.0 / 72.0,   72, NONE,    0},
    {kOsParamSatWarmth,       "Sat Warmth",        "Warmth",  GEN,                        -12.0,    12.0,            0.5,   48, NONE,    0},
    {kOsParamSatHf,           "Sat HF",            "HF",      GEN,                          0.0,  1000.0,            1.0, 1000, NONE,    0},
    {kOsParamNormalise,       "Normalise",         "Normal",  eSynthLibUnitPercent,         0.0,   100.0,            0.0,  100, NONE,    0},
    // notes §12: Source, then the body's own controls - continuous, so a value written by a script is kept exactly
    {kOsParamSource,          "Source",            "Source",  IDX,                          0.0,     3.0,            0.0,    3, NONE, LIST},
    {kOsParamBodyStart,       "Body Start",        "Start",   eSynthLibUnitHertz,          20.0, 16000.0,        0.89631, FINE, NONE,    0},
    {kOsParamBodyEnd,         "Body End",          "End",     eSynthLibUnitHertz,          10.0,   200.0,        0.53724, FINE, NONE,    0},
    {kOsParamBodySweep,       "Body Sweep",        "Sweep",   eSynthLibUnitMilliseconds,    1.0,   200.0,        0.69624, FINE, NONE,    0},
    {kOsParamBodyCurve,       "Body Curve",        "Curve",   GEN,                         0.01,     1.0,        0.02071, FINE, NONE,    0},
    {kOsParamBodyShape,       "Body Shape",        "Shape",   IDX,                          0.0,     1.0,            0.0,    1, NONE, LIST},
    {kOsParamBodyChirp,       "Body Chirp",        "Chirp",   GEN,                          0.1,     1.4,      0.9 / 1.3, FINE, NONE,    0},
    {kOsParamBodyDeep,        "Body Deep",         "Deep",    eSynthLibUnitHertz,           0.0,    50.0,            0.0, FINE, NONE,    0},
    {kOsParamBodyAttack,      "Body Attack",       "Attack",  eSynthLibUnitMilliseconds,    0.0,    40.0,          0.025, FINE, NONE,    0},
    {kOsParamBodyHold,        "Body Hold",         "Hold",    eSynthLibUnitMilliseconds,    0.0,  1500.0, 100.0 / 1500.0, FINE, NONE,    0},
    {kOsParamBodyDecay,       "Body Decay",        "Decay",   eSynthLibUnitMilliseconds,   15.0,  5000.0,        0.42776, FINE, NONE,    0},
    {kOsParamBodyPhase,       "Body Phase",        "Phase",   GEN,                          0.0,   360.0,            0.0, FINE, NONE,    0},
    {kOsParamBodyDrive,       "Body Drive",        "Drive",   GEN,                          0.0,     6.0,            0.0, FINE, NONE,    0},
    {kOsParamBodyDriveMode,   "Body Drive Mode",   "DMode",   IDX,                          0.0,     5.0,            0.0,    5, NONE, LIST},
    {kOsParamBodyLowCut,      "Body Low Cut",      "LoCut",   IDX,                          0.0,     3.0,      2.0 / 3.0,    3, NONE, LIST},
    {kOsParamBodyFadeTime,    "Fade Time",         "Time",    eSynthLibUnitMilliseconds,    0.0,   100.0,           0.15, FINE, NONE,    0},
    {kOsParamBodyFadeWidth,   "Fade Width",        "Width",   eSynthLibUnitMilliseconds,    2.5,    30.0,     7.5 / 27.5, FINE, NONE,    0},
    {kOsParamBodyFadeCut,     "Fade Cut",          "Cut",     eSynthLibUnitPercent,         0.0,   100.0,            0.0, FINE, NONE,    0},
    {kOsParamBodyLevel,       "Body Level",        "Level",   eSynthLibUnitDecibels,      -60.0,     6.0,    60.0 / 66.0, FINE, NONE,    0},
    // notes §17: a Drum layer's
    {kOsParamDrumModel,       "Drum Model",        "Model",   IDX,                          0.0,     1.0,            0.0,    1, NONE, LIST},
    {kOsParamDrumTune,        "Drum Tune",         "Tune",    eSynthLibUnitHertz,          32.0,    63.0,        0.64230, FINE, NONE,    0},
    {kOsParamDrumTone,        "Drum Tone",         "Tone",    eSynthLibUnitPercent,         0.0,   100.0,            0.5, FINE, NONE,    0},
    {kOsParamDrumDecay,       "Drum Decay",        "Decay",   eSynthLibUnitPercent,         0.0,   100.0,            0.5, FINE, NONE,    0},
    {kOsParamDrumAccent,      "Drum Accent",       "Accent",  eSynthLibUnitPercent,         0.0,   100.0,            1.0, FINE, NONE,    0},
    {kOsParamDrumLevel,       "Drum Level",        "Level",   eSynthLibUnitDecibels,      -60.0,     6.0,    60.0 / 66.0, FINE, NONE,    0},
    {kOsParamDrumSweep,       "Drum Sweep",        "Sweep",   eSynthLibUnitPercent,         0.0,   663.8,  30.13 / 200.0, FINE, NONE,    0},
    {kOsParamDrumSweepTime,   "Drum Sweep Time",   "SwTime",  eSynthLibUnitPercent,         5.0,  2217.0,        0.49157, FINE, NONE,    0},
    // notes §19: a Perc layer's own controls
    {kOsParamPercMix,         "Perc Mix",          "Mix",     eSynthLibUnitPercent,         0.0,   100.0,            0.7, FINE, NONE,    0},
    {kOsParamPercFreq,        "Perc Freq",         "Freq",    eSynthLibUnitHertz,          60.0,  6000.0,          0.258, FINE, NONE,    0},
    {kOsParamPercPartials,    "Perc Partials",     "Parts",   GEN,                          1.0,     8.0,      2.0 / 7.0,    7, NONE,    0},
    {kOsParamPercStretch,     "Perc Stretch",      "Strtch",  GEN,                          0.3,     1.7,           0.28, FINE, NONE,    0},
    {kOsParamPercBright,      "Perc Bright",       "Bright",  eSynthLibUnitDecibels,      -18.0,     6.0,            0.5, FINE, NONE,    0},
    {kOsParamPercSweep,       "Perc Sweep",        "Sweep",   eSynthLibUnitSemitones,       0.0,    24.0,            0.2, FINE, NONE,    0},
    {kOsParamPercSweepTime,   "Perc Sweep Time",   "SwTime",  eSynthLibUnitMilliseconds,    2.0,   120.0,           0.45, FINE, NONE,    0},
    {kOsParamPercToneDecay,   "Perc Tone Decay",   "TDecay",  eSynthLibUnitMilliseconds,   10.0,   900.0,            0.7, FINE, NONE,    0},
    {kOsParamPercDamping,     "Perc Damping",      "Damp",    eSynthLibUnitPercent,         0.0,   100.0,            0.3, FINE, NONE,    0},
    {kOsParamPercLow,         "Perc Low",          "Low",     eSynthLibUnitHertz,          60.0,  9000.0,           0.55, FINE, NONE,    0},
    {kOsParamPercHigh,        "Perc High",         "High",    eSynthLibUnitHertz,         600.0, 20000.0,            0.8, FINE, NONE,    0},
    {kOsParamPercRing,        "Perc Ring",         "Ring",    eSynthLibUnitPercent,         0.0,   100.0,            0.1, FINE, NONE,    0},
    {kOsParamPercDarken,      "Perc Darken",       "Darken",  GEN,                          0.0,     3.0,            0.2, FINE, NONE,    0},
    {kOsParamPercAttack,      "Perc Attack",       "Attack",  eSynthLibUnitMilliseconds,   0.05,    40.0,            0.0, FINE, NONE,    0},
    {kOsParamPercDecay,       "Perc Decay",        "Decay",   eSynthLibUnitMilliseconds,    4.0,   700.0,           0.78, FINE, NONE,    0},
    {kOsParamPercTail,        "Perc Tail",         "Tail",    eSynthLibUnitPercent,         0.0,    80.0,            0.0, FINE, NONE,    0},
    {kOsParamPercTailTime,    "Perc Tail Time",    "TlTime",  eSynthLibUnitMilliseconds,   30.0,  1200.0,            0.7, FINE, NONE,    0},
    {kOsParamPercBursts,      "Perc Bursts",       "Bursts",  GEN,                          1.0,     5.0,            0.0,    4, NONE,    0},
    {kOsParamPercBurstTime,   "Perc Burst Time",   "BsTime",  eSynthLibUnitMilliseconds,    4.0,    22.0,           0.35, FINE, NONE,    0},
    {kOsParamPercSeed,        "Perc Seed",         "Seed",    GEN,                          1.0,   100.0,            0.0,   99, NONE,    0},
    {kOsParamPercLevel,       "Perc Level",        "Level",   eSynthLibUnitDecibels,      -60.0,     6.0,    60.0 / 66.0, FINE, NONE,    0},
    {kOsParamDrumGain,        "Drum Gain",         "Gain",    IDX,                          0.0,   255.0,  128.0 / 255.0,  255, NONE,    0},
    {kOsParamDrumC41,         "Drum C41",          "C41",     IDX,                         -1.0,     1.0,            0.5, FINE, NONE,    0},
    {kOsParamDrumC42,         "Drum C42",          "C42",     IDX,                         -1.0,     1.0,            0.5, FINE, NONE,    0},
    {kOsParamDrumR167,        "Drum R167",         "R167",    IDX,                         -1.0,     1.0,            0.5, FINE, NONE,    0},
    {kOsParamDrumR166,        "Drum R166",         "R166",    IDX,                         -1.0,     1.0,            0.5, FINE, NONE,    0},
    {kOsParamDrum909Tune,     "Drum 909 Tune",     "Tune",    eSynthLibUnitPercent,         0.0,   100.0,            0.5, FINE, NONE,    0},
    {kOsParamDrumAttack,      "Drum Attack",       "Attack",  eSynthLibUnitPercent,         0.0,   100.0,            0.5, FINE, NONE,    0},
    {kOsParamDrumC14,         "Drum C14",          "C14",     IDX,                         -1.0,     1.0,            0.5, FINE, NONE,    0},
    {kOsParamDrumR59,         "Drum R59",          "R59",     IDX,                         -1.0,     1.0,            0.5, FINE, NONE,    0},
    {kOsParamDrumC9,          "Drum C9",           "C9",      IDX,                         -1.0,     1.0,            0.5, FINE, NONE,    0},
    {kOsParamDrumC8,          "Drum C8",           "C8",      IDX,                         -1.0,     1.0,            0.5, FINE, NONE,    0},
    {kOsParamLowCutVelocity,  "Low Cut Velocity",  "LC Vel",  GEN,                         -8.0,     8.0,            0.5,  320, NONE,    0}, // notes §20
    {kOsParamHighCutVelocity, "High Cut Velocity", "HC Vel",  GEN,                         -8.0,     8.0,            0.5,  320, NONE,    0},
    {kOsParamMaterial,        "Stretch Material",  "Matrl",   IDX,                          0.0,     4.0,            0.0,    4, NONE, LIST}, // notes §5
};

// notes §13: the Global tab's
const tSynthLibParam     gOsGlobals[kOsGlobalCount] = {
    {OS_GLOBAL_BASE + kOsGlobalPunch,     "Punch",             "Punch",  GEN,                    -1.0,    1.0,         0.5, FINE, NONE,    0},
    {OS_GLOBAL_BASE + kOsGlobalClip,      "Clip",              "Clip",   GEN,                     0.0,    6.0,         0.0, FINE, NONE,    0},
    {OS_GLOBAL_BASE + kOsGlobalShelf,     "High Shelf",        "Shelf",  eSynthLibUnitDecibels, -12.0,   12.0,         0.5, FINE, NONE,    0},
    {OS_GLOBAL_BASE + kOsGlobalEqGain,    "EQ Gain",           "EQ",     eSynthLibUnitDecibels, -20.0,   20.0,         0.5, FINE, NONE,    0},
    {OS_GLOBAL_BASE + kOsGlobalEqFreq,    "EQ Freq",           "Freq",   eSynthLibUnitHertz,     50.0, 6000.0,     0.48096, FINE, NONE,    0},
    {OS_GLOBAL_BASE + kOsGlobalLevel,     "Level",             "Level",  eSynthLibUnitDecibels, -60.0,    6.0, 60.0 / 66.0, FINE, NONE,    0},
    {OS_GLOBAL_BASE + kOsGlobalAntiAlias, "Anti-alias",        "AA",     IDX,                     0.0,    1.0,         1.0,    1, NONE, LIST},
    {OS_GLOBAL_BASE + kOsGlobalPrecision, "Precision",         "Prec",   IDX,                     0.0,    1.0,         1.0,    1, NONE, LIST},
    {OS_GLOBAL_BASE + kOsGlobalSaturate,  "Global Saturation", "Sat",    IDX,                     0.0,    1.0,         0.0,    1, NONE, LIST},
    {OS_GLOBAL_BASE + kOsGlobalSatMode,   "Global Sat Mode",   "Mode",   IDX,                     0.0,    2.0,         0.0,    2, NONE, LIST},
    {OS_GLOBAL_BASE + kOsGlobalSatGain,   "Global Sat Gain",   "Gain",   GEN,                     0.0,   30.0,         0.0,   60, NONE,    0},
    {OS_GLOBAL_BASE + kOsGlobalSatOutput, "Global Sat Output", "Output", GEN,                   -30.0,    6.0, 60.0 / 72.0,   72, NONE,    0},
    {OS_GLOBAL_BASE + kOsGlobalSatWarmth, "Global Sat Warmth", "Warmth", GEN,                   -12.0,   12.0,         0.5,   48, NONE,    0},
    {OS_GLOBAL_BASE + kOsGlobalSatHf,     "Global Sat HF",     "HF",     GEN,                     0.0, 1000.0,         1.0, 1000, NONE,    0},
};

static const char *const kOffOn[]                   = {"Off", "On"};
static const char *const kModes[]                   = {"One Shot", "Gate"};
static const char *const kVoices[]                  = {"Poly", "Mono"};
static const char *const kEnvModes[]                = {"AHR", "AHDSR"};
static const char *const kMaterials[]               = {"Auto", "Drums", "Solo", "Tonal", "Pad"};
static const char *const kSlopes[]                  = {"Soft", "12 dB", "24 dB"};
static const char *const kSatModes[]                = {"Classic", "Drums", "Tape"};
const char *const        gOsSources[OS_SOURCES]     = {"Sample", "Perc", "Drum", "Body"};   // notes §19: the order keeps saves right
static const char *const kDrumModels[]              = {"808 Kick", "909 Kick"};
static const char *const kShapes[]                  = {"Classic", "Hard"};
static const char *const kDrives[]                  = {"Soft", "Crush", "Saw", "Hum", "Third", "Wave"};   // notes §16
static const char *const kLowCuts[]                 = {"Off", "25 Hz", "30 Hz", "40 Hz"};
static const char *const kPrecision[]               = {"32-bit", "64-bit"};
static const double      kLowCutHz[]                = {0.0, 25.0, 30.0, 40.0};

// notes §14: which continuous dials go exponentially (frequencies and long times), and which straight
static bool exponential(const tSynthLibParam * p) {
    return (p->unit == eSynthLibUnitHertz) ? (p->plainMin > 0.0)
           : (  (p->id == kOsParamBodySweep) || (p->id == kOsParamBodyDecay) || (p->id == kOsParamBodyCurve) || (p->id == kOsParamDrumSweepTime)
             || (p->id == kOsParamPercSweepTime) || (p->id == kOsParamPercToneDecay) || (p->id == kOsParamPercAttack) || (p->id == kOsParamPercDecay)
             || (p->id == kOsParamPercTailTime));
}

static double plain_of(const tSynthLibParam * p, double normalized) {
    double n = fmin(1.0, fmax(0.0, normalized));

    return exponential(p) ? p->plainMin * pow(p->plainMax / p->plainMin, n) : p->plainMin + ((p->plainMax - p->plainMin) * n);
}

static double normalized_of(const tSynthLibParam * p, double plain) {
    double n = exponential(p) ? log(plain / p->plainMin) / log(p->plainMax / p->plainMin) : (plain - p->plainMin) / (p->plainMax - p->plainMin);

    return fmin(1.0, fmax(0.0, n));
}

double os_param_plain(uint32_t id, double normalized) {
    return plain_of(&gOsParams[id], normalized);
}

double os_param_normalized(uint32_t id, double plain) {
    return normalized_of(&gOsParams[id], plain);
}

double os_global_plain(uint32_t index, double normalized) {
    return plain_of(&gOsGlobals[index], normalized);
}

double os_global_normalized(uint32_t index, double plain) {
    return normalized_of(&gOsGlobals[index], plain);
}

// notes §12: a level dial's bottom is silence
static double level_gain(double db, double normalized) {
    return (normalized <= 0.0) ? 0.0 : pow(10.0, db / 20.0);
}

double os_body_level(double normalized) {
    return level_gain(os_param_plain(kOsParamBodyLevel, normalized), normalized);
}

double os_cut_velocity_hz(uint32_t cut, const double values[kOsParamCount], double velocity) {
    uint32_t by = (cut == kOsParamLowCut) ? kOsParamLowCutVelocity : kOsParamHighCutVelocity;
    double   hz = os_cut_hz(values[cut]) * exp2(os_param_plain(by, values[by]) * (velocity - 1.0));

    return fmin(os_cut_hz(1.0), fmax(os_cut_hz(0.0), hz));
}

double os_drum_level(double normalized) {
    return level_gain(os_param_plain(kOsParamDrumLevel, normalized), normalized);
}

double os_perc_level(double normalized) {
    return level_gain(os_param_plain(kOsParamPercLevel, normalized), normalized);
}

bool os_is_body(const double values[kOsParamCount]) {
    return lround(values[kOsParamSource] * gOsParams[kOsParamSource].stepCount) == 3;
}

bool os_is_drum(const double values[kOsParamCount]) {
    return lround(values[kOsParamSource] * gOsParams[kOsParamSource].stepCount) == 2;
}

bool os_is_perc(const double values[kOsParamCount]) {
    return lround(values[kOsParamSource] * gOsParams[kOsParamSource].stepCount) == 1;
}

bool os_is_made(const double values[kOsParamCount]) {
    return lround(values[kOsParamSource] * gOsParams[kOsParamSource].stepCount) > 0;
}

static long list_step(const tSynthLibParam * p, double normalized) {
    long k = lround(normalized * p->stepCount);

    return (k < 0) ? 0 : ((k > p->stepCount) ? p->stepCount : k);
}

void os_body_settings(const double values[kOsParamCount], tOsBody * body) {
    *body = (tOsBody){
        .startHz     = os_param_plain(kOsParamBodyStart, values[kOsParamBodyStart]),
        .endHz       = os_param_plain(kOsParamBodyEnd, values[kOsParamBodyEnd]),
        .sweepMs     = os_param_plain(kOsParamBodySweep, values[kOsParamBodySweep]),
        .curve       = os_param_plain(kOsParamBodyCurve, values[kOsParamBodyCurve]),
        .hard        = list_step(&gOsParams[kOsParamBodyShape], values[kOsParamBodyShape]) > 0,
        .chirp       = os_param_plain(kOsParamBodyChirp, values[kOsParamBodyChirp]),
        .deepHz      = os_param_plain(kOsParamBodyDeep, values[kOsParamBodyDeep]),
        .attackMs    = os_param_plain(kOsParamBodyAttack, values[kOsParamBodyAttack]),
        .holdMs      = os_param_plain(kOsParamBodyHold, values[kOsParamBodyHold]),
        .decayMs     = os_param_plain(kOsParamBodyDecay, values[kOsParamBodyDecay]),
        .phase       = os_param_plain(kOsParamBodyPhase, values[kOsParamBodyPhase]) / 360.0,
        .drive       = os_param_plain(kOsParamBodyDrive, values[kOsParamBodyDrive]),
        .driveMode   = (tOsBodyDrive)list_step(&gOsParams[kOsParamBodyDriveMode], values[kOsParamBodyDriveMode]),
        .lowCutHz    = kLowCutHz[list_step(&gOsParams[kOsParamBodyLowCut], values[kOsParamBodyLowCut])],
        .fadeMs      = os_param_plain(kOsParamBodyFadeTime, values[kOsParamBodyFadeTime]),
        .fadeWidthMs = os_param_plain(kOsParamBodyFadeWidth, values[kOsParamBodyFadeWidth]),
        .fadeCut     = os_param_plain(kOsParamBodyFadeCut, values[kOsParamBodyFadeCut]) / 100.0,
    };
}

double os_kick_part(double normalized) {   // osDrum notes §8: a quarter to four times the board's value
    return pow(4.0, (2.0 * normalized) - 1.0);
}

void os_drum_settings(const double values[kOsParamCount], tOsDrum * drum) {
    *drum = (tOsDrum){
        .model     = (tOsDrumModel)list_step(&gOsParams[kOsParamDrumModel], values[kOsParamDrumModel]),
        .tuneHz    = os_param_plain(kOsParamDrumTune, values[kOsParamDrumTune]),
        .tone      = os_param_plain(kOsParamDrumTone, values[kOsParamDrumTone]) / 100.0,
        .decay     = os_param_plain(kOsParamDrumDecay, values[kOsParamDrumDecay]) / 100.0,
        .accent    = os_param_plain(kOsParamDrumAccent, values[kOsParamDrumAccent]) / 100.0,
        .velocity  = 127.0,
        .sweep     = os_param_plain(kOsParamDrumSweep, values[kOsParamDrumSweep]) / 100.0,
        .sweepTime = os_param_plain(kOsParamDrumSweepTime, values[kOsParamDrumSweepTime]) / 100.0,
        .gain      = (int)lround(os_param_plain(kOsParamDrumGain, values[kOsParamDrumGain])),
        .tune      = os_param_plain(kOsParamDrum909Tune, values[kOsParamDrum909Tune]) / 100.0,
        .attack    = os_param_plain(kOsParamDrumAttack, values[kOsParamDrumAttack]) / 100.0,
    };

    for (uint32_t i = 0; i < eOsKickParts; i++) {
        drum->part[i] = os_kick_part(values[((drum->model == eOsDrum909Kick) ? kOsParamDrumC14 : kOsParamDrumC41) + i]);
    }
}

bool os_drum_is_909(const double values[kOsParamCount]) {
    return list_step(&gOsParams[kOsParamDrumModel], values[kOsParamDrumModel]) == eOsDrum909Kick;
}

bool os_drum_same(const double a[kOsParamCount], const double b[kOsParamCount]) {
    for (uint32_t id = kOsParamDrumModel; id <= kOsParamDrumC8; id++) {
        if ((a[id] != b[id]) && ((id <= kOsParamDrumSweepTime) || (id >= kOsParamDrumGain))) {
            return false;
        }
    }

    return true;
}

void os_perc_settings(const double values[kOsParamCount], tOsPerc * perc) {
    *perc = (tOsPerc){
        .mix         = os_param_plain(kOsParamPercMix, values[kOsParamPercMix]) / 100.0,
        .toneHz      = os_param_plain(kOsParamPercFreq, values[kOsParamPercFreq]),
        .partials    = (uint32_t)lround(os_param_plain(kOsParamPercPartials, values[kOsParamPercPartials])),
        .stretch     = os_param_plain(kOsParamPercStretch, values[kOsParamPercStretch]),
        .brightness  = os_param_plain(kOsParamPercBright, values[kOsParamPercBright]),
        .sweep       = os_param_plain(kOsParamPercSweep, values[kOsParamPercSweep]),
        .sweepMs     = os_param_plain(kOsParamPercSweepTime, values[kOsParamPercSweepTime]),
        .toneDecayMs = os_param_plain(kOsParamPercToneDecay, values[kOsParamPercToneDecay]),
        .damping     = os_param_plain(kOsParamPercDamping, values[kOsParamPercDamping]) / 100.0,
        .lowHz       = os_param_plain(kOsParamPercLow, values[kOsParamPercLow]),
        .highHz      = os_param_plain(kOsParamPercHigh, values[kOsParamPercHigh]),
        .ring        = os_param_plain(kOsParamPercRing, values[kOsParamPercRing]) / 100.0,
        .darken      = os_param_plain(kOsParamPercDarken, values[kOsParamPercDarken]),
        .attackMs    = os_param_plain(kOsParamPercAttack, values[kOsParamPercAttack]),
        .decayMs     = os_param_plain(kOsParamPercDecay, values[kOsParamPercDecay]),
        .tail        = os_param_plain(kOsParamPercTail, values[kOsParamPercTail]) / 100.0,
        .tailMs      = os_param_plain(kOsParamPercTailTime, values[kOsParamPercTailTime]),
        .bursts      = (uint32_t)lround(os_param_plain(kOsParamPercBursts, values[kOsParamPercBursts])),
        .burstMs     = os_param_plain(kOsParamPercBurstTime, values[kOsParamPercBurstTime]),
        .seed        = (uint32_t)lround(os_param_plain(kOsParamPercSeed, values[kOsParamPercSeed])),
    };
}

bool os_perc_same(const double a[kOsParamCount], const double b[kOsParamCount]) {
    for (uint32_t id = kOsParamPercMix; id <= kOsParamPercLevel; id++) {
        if (a[id] != b[id]) {
            return false;
        }
    }

    return true;
}

bool os_body_same(const double a[kOsParamCount], const double b[kOsParamCount]) {
    for (uint32_t id = kOsParamBodyStart; id <= kOsParamBodyLevel; id++) {
        if (a[id] != b[id]) {
            return false;
        }
    }

    return true;
}

void os_master_settings(const double global[kOsGlobalCount], tOsMaster * master) {
    *master = (tOsMaster){
        .punch   = os_global_plain(kOsGlobalPunch, global[kOsGlobalPunch]),
        .clip    = os_global_plain(kOsGlobalClip, global[kOsGlobalClip]),
        .shelfDb = os_global_plain(kOsGlobalShelf, global[kOsGlobalShelf]),
        .eqDb    = os_global_plain(kOsGlobalEqGain, global[kOsGlobalEqGain]),
        .eqHz    = os_global_plain(kOsGlobalEqFreq, global[kOsGlobalEqFreq]),
        .level   = level_gain(os_global_plain(kOsGlobalLevel, global[kOsGlobalLevel]), global[kOsGlobalLevel]),
    };
}

// notes §14: a continuous dial's value as text, in its unit
static void plain_text(const tSynthLibParam * p, double v, char * out, size_t len) {
    switch (p->unit) {
        case eSynthLibUnitHertz:

            if (v >= 1000.0) {
                snprintf(out, len, "%.2f kHz", v / 1000.0);
            } else {
                snprintf(out, len, (v < 100.0) ? "%.1f Hz" : "%.0f Hz", v);
            }
            break;

        case eSynthLibUnitMilliseconds:
            snprintf(out, len, (v < 10.0) ? "%.2f ms" : ((v < 100.0) ? "%.1f ms" : "%.0f ms"), v);
            break;

        case eSynthLibUnitDecibels:
            snprintf(out, len, "%+.1f dB", v);
            break;

        case eSynthLibUnitPercent:
            snprintf(out, len, "%.0f%%", v);
            break;

        case eSynthLibUnitSemitones:
            snprintf(out, len, "%+.2f st", v);
            break;

        default:
            snprintf(out, len, (fabs(v) < 1.0) ? "%.3f" : "%.2f", v);
            break;
    }
}

// notes §15: the Global saturation's controls are the layer's, so they share its laws and text
uint32_t os_global_layer_id(uint32_t index) {
    switch (index) {
        case kOsGlobalSaturate:  return kOsParamSaturate;

        case kOsGlobalSatMode:   return kOsParamSatMode;

        case kOsGlobalSatGain:   return kOsParamSatGain;

        case kOsGlobalSatOutput: return kOsParamSatOutput;

        case kOsGlobalSatWarmth: return kOsParamSatWarmth;

        case kOsGlobalSatHf:     return kOsParamSatHf;

        default:                 return kOsParamCount;
    }
}

bool os_global_active(uint32_t index, const double global[kOsGlobalCount]) {
    uint32_t id                    = os_global_layer_id(index);
    double   values[kOsParamCount] = {0};

    if (id == kOsParamCount) {
        return true;
    }
    values[kOsParamSaturate] = global[kOsGlobalSaturate];
    values[kOsParamSatMode]  = global[kOsGlobalSatMode];
    return os_param_active(id, values);
}

void os_global_text(uint32_t index, double normalized, char * out, size_t len) {
    const tSynthLibParam * p = &gOsGlobals[index];

    if (os_global_layer_id(index) != kOsParamCount) {
        os_param_text(os_global_layer_id(index), normalized, out, len);
        return;
    }

    switch (index) {
        case kOsGlobalAntiAlias:
            snprintf(out, len, "%s", kOffOn[list_step(p, normalized) > 0]);
            break;

        case kOsGlobalPrecision:
            snprintf(out, len, "%s", kPrecision[list_step(p, normalized) > 0]);
            break;

        case kOsGlobalClip:

            if (normalized <= 0.0) {
                snprintf(out, len, "Off");
                break;
            }
            plain_text(p, plain_of(p, normalized), out, len);
            break;

        case kOsGlobalLevel:

            if (normalized <= 0.0) {
                snprintf(out, len, "-inf");
                break;
            }
        // fall through

        default:
            plain_text(p, plain_of(p, normalized), out, len);
            break;
    }
}

static long step_of(uint32_t id, double normalized) {
    return lround(normalized * gOsParams[id].stepCount);
}

bool os_hold_is_infinite(double normalized) {
    return step_of(kOsParamHold, normalized) >= 127;
}

bool os_is_gate(const double values[kOsParamCount]) {
    return step_of(kOsParamMode, values[kOsParamMode]) > 0;
}

static double stepped(const double values[kOsParamCount], uint32_t id) {
    return (double)step_of(id, values[id]) / gOsParams[id].stepCount;
}

// notes §4: Decay and Sustain are AHDSR's; in AHDSR the Release needs a note off, which only Gate acts on, while
// AHR's Release follows its Hold and always acts
bool os_param_active(uint32_t id, const double values[kOsParamCount]) {
    bool adsr = step_of(kOsParamEnvMode, values[kOsParamEnvMode]) > 0;

    switch (id) {
        case kOsParamDecay:
        case kOsParamDecayCurve:
        case kOsParamSustain:
            return adsr;

        case kOsParamRelease:
        case kOsParamReleaseCurve:
            return !adsr || os_is_gate(values);

        case kOsParamRootKey:
            return step_of(kOsParamKeyTrack, values[kOsParamKeyTrack]) > 0;

        case kOsParamBaseTempo:
            return step_of(kOsParamSync, values[kOsParamSync]) > 0;

        case kOsParamLowCut:
        case kOsParamHighCut:
        case kOsParamLowCutVelocity:
        case kOsParamHighCutVelocity:
        case kOsParamSlope:
            return step_of(kOsParamFilter, values[kOsParamFilter]) > 0;

        case kOsParamSatMode:
        case kOsParamSatGain:
        case kOsParamSatOutput:
            return step_of(kOsParamSaturate, values[kOsParamSaturate]) > 0;

        case kOsParamSatWarmth:
        case kOsParamSatHf:
            return (step_of(kOsParamSaturate, values[kOsParamSaturate]) > 0) && (step_of(kOsParamSatMode, values[kOsParamSatMode]) == 2);

        case kOsParamBodyChirp:
            return step_of(kOsParamBodyShape, values[kOsParamBodyShape]) > 0;

        case kOsParamBodyFadeTime:
        case kOsParamBodyFadeWidth:
            return values[kOsParamBodyFadeCut] > 0.0;

        case kOsParamPercFreq:   // notes §19: the tone's are dead at all noise, the noise's at all tone
        case kOsParamPercPartials:
        case kOsParamPercToneDecay:
        case kOsParamPercSweep:
            return values[kOsParamPercMix] < 1.0;

        case kOsParamPercSweepTime:
            return (values[kOsParamPercMix] < 1.0) && (values[kOsParamPercSweep] > 0.0);

        case kOsParamPercStretch:
        case kOsParamPercBright:
        case kOsParamPercDamping:
            return (values[kOsParamPercMix] < 1.0) && (step_of(kOsParamPercPartials, values[kOsParamPercPartials]) > 0);

        case kOsParamPercLow:
        case kOsParamPercHigh:
        case kOsParamPercRing:
        case kOsParamPercDarken:
        case kOsParamPercAttack:
        case kOsParamPercDecay:
        case kOsParamPercTail:
        case kOsParamPercBursts:
        case kOsParamPercSeed:
            return values[kOsParamPercMix] > 0.0;

        case kOsParamPercTailTime:
            return (values[kOsParamPercMix] > 0.0) && (values[kOsParamPercTail] > 0.0);

        case kOsParamPercBurstTime:
            return (values[kOsParamPercMix] > 0.0) && (step_of(kOsParamPercBursts, values[kOsParamPercBursts]) > 0);

        case kOsParamProtect:
        case kOsParamProtectSnap:
        case kOsParamMaterial:
            return (step_of(kOsParamStretch, values[kOsParamStretch]) != 200) || (step_of(kOsParamSync, values[kOsParamSync]) > 0);

        default:
            return true;
    }
}

tSamplerEnvShape os_env_shape(const double values[kOsParamCount]) {
    return (tSamplerEnvShape){
        .adsr         = step_of(kOsParamEnvMode, values[kOsParamEnvMode]) > 0,
        .attack       = sampler_env_attack_time(stepped(values, kOsParamAttack)),
        .hold         = os_hold_is_infinite(values[kOsParamHold]) ? -1.0 : sampler_env_time(stepped(values, kOsParamHold)),
        .decay        = sampler_env_time(stepped(values, kOsParamDecay)),
        .sustain      = stepped(values, kOsParamSustain),
        .release      = sampler_env_time(stepped(values, kOsParamRelease)),
        .attackCurve  = sampler_env_curve(stepped(values, kOsParamAttackCurve)),
        .decayCurve   = sampler_env_curve(stepped(values, kOsParamDecayCurve)),
        .releaseCurve = sampler_env_curve(stepped(values, kOsParamReleaseCurve)),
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
double os_start_time(double normalized) {
    double v = fmin(1.0, fmax(0.0, normalized));

    return START_KNEE_S * (pow((START_MAX_S / START_KNEE_S) + 1.0, v) - 1.0);
}

// notes §6: 2^(k/100) - a hundred steps an octave, x1 in the middle
double os_stretch_multiple(double normalized) {
    return pow(2.0, (double)(step_of(kOsParamStretch, normalized) - 200) / 100.0);
}

double os_base_tempo(double normalized) {
    return 40.0 + ((double)step_of(kOsParamBaseTempo, normalized) * 0.5);
}

// notes §7: a tenth of a percent a step; the panel shows it as a time, which needs the sample
double os_end_fraction(double normalized) {
    return (double)step_of(kOsParamEnd, normalized) / 1000.0;
}

// notes §8: as Start's - 0 to 2 s, exponential above 1 ms, so the first steps are microseconds for lining up layers
double os_delay_time(double normalized) {
    return os_start_time((double)step_of(kOsParamDelay, normalized) / 1000.0);
}

// notes §11: three decades, a thousand steps - about 0.7% each
double os_cut_hz(double normalized) {
    return 20.0 * pow(1000.0, (double)step_of(kOsParamLowCut, normalized) / 1000.0);
}

double os_hf_hz(double normalized) {
    return 1000.0 * pow(20.0, (double)step_of(kOsParamSatHf, normalized) / 1000.0);
}

double os_param_db(uint32_t id, double normalized) {
    return gOsParams[id].plainMin + ((gOsParams[id].plainMax - gOsParams[id].plainMin) * (double)step_of(id, normalized) / gOsParams[id].stepCount);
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

void os_time_text(double seconds, char * out, size_t len) {
    time_text(seconds, out, len);
}

// notes §6: as Start's - 0 to 2 s of the original, the default 5 ms
double os_protect_time(double normalized) {
    return os_start_time((double)step_of(kOsParamProtect, normalized) / 1000.0);
}

// notes §1: 0 is silence, then -57 to +6 dB in 0.5 dB steps - 0 dB at 115, the default -6 dB at 103
double os_volume_gain(double normalized) {
    long step = step_of(kOsParamVolume, normalized);

    return (step <= 0) ? 0.0 : pow(10.0, (-57.0 + ((double)(step - 1) * 0.5)) / 20.0);
}

void os_param_text(uint32_t id, double normalized, char * out, size_t len) {
    static const char *const kNotes[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    long                     step     = step_of(id, normalized);

    switch (id) {
        case kOsParamNormalise:   // samplerSample notes §7: a share of the gain to full scale
            snprintf(out, len, "%ld%%", lround(normalized * 100.0));
            break;

        case kOsParamVolume:
        {
            double gain = os_volume_gain(normalized);

            if (gain <= 0.0) {
                snprintf(out, len, "-inf");
            } else {
                snprintf(out, len, "%.1f dB", 20.0 * log10(gain));
            }
            break;
        }

        case kOsParamPan:
            snprintf(out, len, (step == 64) ? "C" : ((step < 64) ? "L%ld" : "R%ld"), labs(step - 64));
            break;

        case kOsParamTune:
            snprintf(out, len, "%+ld st", step - 24);
            break;

        case kOsParamFine:
            snprintf(out, len, "%+ld ct", step - 50);
            break;

        case kOsParamRootKey:   // notes §2: middle C (60) is C3, as Ableton names it
        case kOsParamLowKey:
        case kOsParamHighKey:
            snprintf(out, len, "%s%ld", kNotes[step % 12], (step / 12) - 2);
            break;

        case kOsParamKeyTrack:
            snprintf(out, len, "%s", kOffOn[step > 0]);
            break;

        case kOsParamMode:
            snprintf(out, len, "%s", kModes[step > 0]);
            break;

        case kOsParamVoices:
            snprintf(out, len, "%s", kVoices[step > 0]);
            break;

        case kOsParamEnvMode:
            snprintf(out, len, "%s", kEnvModes[step > 0]);
            break;

        case kOsParamHold:

            if (os_hold_is_infinite(normalized)) {
                snprintf(out, len, "Inf");
                break;
            }
        // fall through

        case kOsParamDecay:
        case kOsParamRelease:
            time_text(sampler_env_time((double)step / 127.0), out, len);
            break;

        case kOsParamAttack:
            time_text(sampler_env_attack_time((double)step / 1000.0), out, len);
            break;

        case kOsParamStart:
            time_text(os_start_time((double)step / 1000.0), out, len);
            break;

        case kOsParamSnap:
        case kOsParamReverse:
        case kOsParamSync:
        case kOsParamProtectSnap:
        case kOsParamMute:
        case kOsParamFilter:
        case kOsParamSaturate:
            snprintf(out, len, "%s", kOffOn[step > 0]);
            break;

        case kOsParamStretch:
            snprintf(out, len, "x%.2f", os_stretch_multiple(normalized));
            break;

        case kOsParamBaseTempo:
            snprintf(out, len, "%.1f", os_base_tempo(normalized));
            break;

        case kOsParamEnd:
            snprintf(out, len, "%.1f%%", os_end_fraction(normalized) * 100.0);
            break;

        case kOsParamDelay:
            time_text(os_delay_time(normalized), out, len);
            break;

        case kOsParamLowCut:
        case kOsParamHighCut:
            hz_text(os_cut_hz(normalized), out, len);
            break;

        case kOsParamLowCutVelocity:
        case kOsParamHighCutVelocity:
            snprintf(out, len, "%+.2f oct", os_param_plain(id, normalized));
            break;

        case kOsParamSatHf:
            hz_text(os_hf_hz(normalized), out, len);
            break;

        case kOsParamSlope:
            snprintf(out, len, "%s", kSlopes[(step < 0) ? 0 : ((step > 2) ? 2 : step)]);
            break;

        case kOsParamMaterial:
            snprintf(out, len, "%s", kMaterials[list_step(&gOsParams[id], normalized)]);
            break;

        case kOsParamSatMode:
            snprintf(out, len, "%s", kSatModes[(step < 0) ? 0 : ((step > 2) ? 2 : step)]);
            break;

        case kOsParamSatGain:
        case kOsParamSatOutput:
        case kOsParamSatWarmth:
            snprintf(out, len, "%+.1f dB", os_param_db(id, normalized));
            break;

        case kOsParamProtect:
            time_text(os_protect_time(normalized), out, len);
            break;

        case kOsParamSustain:
            snprintf(out, len, "%.0f%%", (double)step * 100.0 / 127.0);
            break;

        case kOsParamAttackCurve:
        case kOsParamDecayCurve:
        case kOsParamReleaseCurve:
            snprintf(out, len, "%+ld", step - 100);
            break;

        case kOsParamSource:
            snprintf(out, len, "%s", gOsSources[list_step(&gOsParams[id], normalized)]);
            break;

        case kOsParamDrumModel:
            snprintf(out, len, "%s", kDrumModels[list_step(&gOsParams[id], normalized)]);
            break;

        case kOsParamBodyShape:
            snprintf(out, len, "%s", kShapes[step > 0]);
            break;

        case kOsParamBodyDriveMode:
            snprintf(out, len, "%s", kDrives[list_step(&gOsParams[id], normalized)]);
            break;

        case kOsParamBodyLowCut:
            snprintf(out, len, "%s", kLowCuts[list_step(&gOsParams[id], normalized)]);
            break;

        case kOsParamBodyPhase:
            snprintf(out, len, "%.0f deg", os_param_plain(id, normalized));
            break;

        case kOsParamDrumGain:   // osDrum notes §8

            if (step <= 0) {
                snprintf(out, len, "-inf dB");
            } else {
                snprintf(out, len, (step == 128) ? "%.1f dB" : "%+.1f dB", fx_voice_drive_display_db((int)step));
            }
            break;

        case kOsParamDrumC41:
        case kOsParamDrumC42:
            snprintf(out, len, "%.3g uF", 0.015 * os_kick_part(normalized));
            break;

        case kOsParamDrumC14:
            snprintf(out, len, "%.3g uF", 0.033 * os_kick_part(normalized));
            break;

        case kOsParamDrumC9:
        case kOsParamDrumC8:
            snprintf(out, len, "%.3g uF", 0.33 * os_kick_part(normalized));
            break;

        case kOsParamDrum909Tune:
        case kOsParamDrumAttack:
            plain_text(&gOsParams[id], os_param_plain(id, normalized), out, len);
            break;

        case kOsParamDrumR167:
        case kOsParamDrumR166:
        case kOsParamDrumR59:
        {
            double k = ((id == kOsParamDrumR167) ? 1000.0 : ((id == kOsParamDrumR59) ? 47.0 : 6.8)) * os_kick_part(normalized);

            snprintf(out, len, (k >= 1000.0) ? "%.3g M" : "%.3g k", (k >= 1000.0) ? k / 1000.0 : k);
            break;
        }

        case kOsParamBodyLevel:
        case kOsParamDrumLevel:
        case kOsParamPercLevel:

            if (normalized <= 0.0) {
                snprintf(out, len, "-inf");
                break;
            }
            plain_text(&gOsParams[id], os_param_plain(id, normalized), out, len);
            break;

        case kOsParamVelocity:   // notes §18: how far velocity reaches, of all of it
            snprintf(out, len, "%.0f%%", (double)step * 100.0 / 127.0);
            break;

        case kOsParamBodyDrive:
            snprintf(out, len, "%.0f%%", os_param_plain(id, normalized) * 100.0 / 6.0);
            break;

        case kOsParamPercPartials:
        case kOsParamPercBursts:
        case kOsParamPercSeed:
            snprintf(out, len, "%ld", step + 1);
            break;

        case kOsParamPercDarken:
            snprintf(out, len, "%.2f oct", os_param_plain(id, normalized));
            break;

        case kOsParamBodyCurve:   // osBody: the sweep's power; 1 is a straight line
            snprintf(out, len, "pow %.3f", os_param_plain(id, normalized));
            break;

        default:

            if ((id >= kOsParamBodyStart) && (id <= kOsParamPercLevel)) {
                plain_text(&gOsParams[id], os_param_plain(id, normalized), out, len);
            } else {
                snprintf(out, len, "%ld", step);
            }
            break;
    }

    if ((strncmp(out, "-0.0", 4) == 0) && ((out[4] == '\0') || (out[4] == ' ')) && (len > 4)) {   // notes §18: a rounded zero has no sign
        memmove(out, out + 1, strlen(out));
    }
}

// the steps come from the parameter table (synthlib_panel_ui_set_steps), the text from os_param_text
#define DIAL(id, label)             {id, label, eSynthLibControlDial, 0, 0.0, 1.0, NULL, NULL, {0, 0, 0}}
#define CHOICE(id, label, names)    {id, label, eSynthLibControlChoice, 0, 0.0, 1.0, NULL, names, {0, 0, 0}}
#define TOGGLE(id, label)           {id, label, eSynthLibControlToggle, 0, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}}
#define COUNT(a)                    (sizeof(a) / sizeof((a)[0]))

static const tSynthLibControl kPitch[]               = {
    DIAL(kOsParamTune,   "Tune"), DIAL(kOsParamFine,    "Fine"), TOGGLE(kOsParamKeyTrack, "Keys"), DIAL(kOsParamRootKey, "Root"),
    DIAL(kOsParamLowKey, "Low"),  DIAL(kOsParamHighKey, "High"),
};
static const tSynthLibControl kPlay[]                = {
    CHOICE(kOsParamMode, "Mode", kModes), CHOICE(kOsParamVoices, "Voices", kVoices), TOGGLE(kOsParamReverse, "Reverse"),
};
static const tSynthLibControl kTrim[]                = {
    DIAL(kOsParamDelay, "Delay"), DIAL(kOsParamStart, "Start"), DIAL(kOsParamEnd, "End"), TOGGLE(kOsParamSnap, "Snap"),
};
static const tSynthLibControl kOutput[]              = {
    DIAL(kOsParamNormalise, "Normal"), DIAL(kOsParamVelocity, "Velocity"), DIAL(kOsParamPan, "Pan"), DIAL(kOsParamVolume, "Volume"),   // the signal's order
};

static const tSynthLibControl kEnvelope[]            = {
    CHOICE(kOsParamEnvMode, "Type",   kEnvModes),           DIAL(kOsParamAttack, "Attack"),            DIAL(kOsParamHold, "Hold"),
    DIAL(kOsParamDecay,     "Decay"), DIAL(kOsParamSustain, "Sustain"),          DIAL(kOsParamRelease, "Release"),
};
static const tSynthLibControl kCurves[]              = {
    DIAL(kOsParamAttackCurve, "Attack"), DIAL(kOsParamDecayCurve, "Decay"), DIAL(kOsParamReleaseCurve, "Release"),
};
static const tSynthLibControl kStretch[]             = {
    DIAL(kOsParamStretch, "Stretch"), TOGGLE(kOsParamSync,        "Sync"), DIAL(kOsParamBaseTempo,  "BPM"),
    DIAL(kOsParamProtect, "Protect"), TOGGLE(kOsParamProtectSnap, "Snap"), CHOICE(kOsParamMaterial, "Material",kMaterials),
};

static const tSynthLibControl kFilter[]              = {
    TOGGLE(kOsParamFilter, "On"),       DIAL(kOsParamLowCut,          "Low Cut"), DIAL(kOsParamLowCutVelocity, "LC Vel"),
    DIAL(kOsParamHighCut,  "High Cut"), DIAL(kOsParamHighCutVelocity, "HC Vel"),  CHOICE(kOsParamSlope,        "Slope",  kSlopes),
};
static const tSynthLibControl kSaturate[]            = {
    TOGGLE(kOsParamSaturate, "On"),     CHOICE(kOsParamSatMode, "Mode", kSatModes),             DIAL(kOsParamSatGain, "Gain"),
    DIAL(kOsParamSatWarmth,  "Warmth"), DIAL(kOsParamSatHf,     "HF"),  DIAL(kOsParamSatOutput, "Output"),
};

#define COLOUR_PITCH         {0.90, 0.70, 0.30}
#define COLOUR_TRIM          {0.95, 0.80, 0.25}
#define COLOUR_ENVELOPE      {0.55, 0.80, 0.40}
#define COLOUR_CURVE         {0.55, 0.80, 0.40}
#define COLOUR_STRETCH       {0.80, 0.55, 0.85}
#define COLOUR_FILTER        {0.45, 0.80, 0.75}
#define COLOUR_SATURATION    {0.90, 0.45, 0.40}
// osDraw notes §29: every page in four rows - its own above, then Pitch and the envelope, then Filter to Output
const tSynthLibSection        gOsSections[]          = {
    {"PLAY",         RGB_SECTION_PLAY,   kPlay,     COUNT(kPlay),     false, {0, 0, 0}, NULL},
    {"TRIM",         COLOUR_TRIM,        kTrim,     COUNT(kTrim),     false, {0, 0, 0}, NULL},
    {"STRETCH",      COLOUR_STRETCH,     kStretch,  COUNT(kStretch),  true,  {0, 0, 0}, NULL},
    {"PITCH",        COLOUR_PITCH,       kPitch,    COUNT(kPitch),    true,  {0, 0, 0}, NULL},
    {"AMP ENVELOPE", COLOUR_ENVELOPE,    kEnvelope, COUNT(kEnvelope), false, {0, 0, 0}, NULL},
    {"CURVE",        COLOUR_CURVE,       kCurves,   COUNT(kCurves),   false, {0, 0, 0}, NULL},
    {"FILTER",       COLOUR_FILTER,      kFilter,   COUNT(kFilter),   true,  {0, 0, 0}, NULL},
    {"SATURATION",   COLOUR_SATURATION,  kSaturate, COUNT(kSaturate), false, {0, 0, 0}, NULL},
    {"OUTPUT",       RGB_SECTION_OUTPUT, kOutput,   COUNT(kOutput),   false, {0, 0, 0}, NULL},
};

const uint32_t                gOsSectionCount        = COUNT(gOsSections);

// notes §12: a Body layer's page - the body's controls where Trim and Stretch were, in the signal's order
static const tSynthLibControl kSweep[]               = {
    DIAL(kOsParamBodyStart,   "Start"), DIAL(kOsParamBodyEnd, "End"),                 DIAL(kOsParamBodySweep, "Sweep"),              DIAL(kOsParamBodyCurve, "Curve"),
    CHOICE(kOsParamBodyShape, "Shape",  kShapes),             DIAL(kOsParamBodyChirp, "Chirp"),               DIAL(kOsParamBodyDeep, "Deep"),
};
static const tSynthLibControl kWave[]                = {
    DIAL(kOsParamBodyPhase, "Phase"), CHOICE(kOsParamBodyLowCut, "Low Cut", kLowCuts), CHOICE(kOsParamBodyDriveMode, "Mode", kDrives),
    DIAL(kOsParamBodyDrive, "Drive"),
};
static const tSynthLibControl kBodyAmp[]             = {
    DIAL(kOsParamBodyAttack, "Attack"), DIAL(kOsParamBodyHold, "Hold"), DIAL(kOsParamBodyDecay, "Decay"),
};
static const tSynthLibControl kFade[]                = {
    DIAL(kOsParamBodyFadeCut, "Cut"),   DIAL(kOsParamBodyFadeTime, "Time"), DIAL(kOsParamBodyFadeWidth, "Width"),
    DIAL(kOsParamBodyLevel,   "Level"),
};

#define COLOUR_SWEEP    {0.95, 0.65, 0.35}
#define COLOUR_WAVE     {0.90, 0.45, 0.40}
#define COLOUR_BODY     {0.55, 0.80, 0.40}
#define COLOUR_FADE     {0.45, 0.70, 0.90}
const tSynthLibSection        gOsBodySections[]      = {
    {"PLAY",         RGB_SECTION_PLAY,   kPlay,     COUNT(kPlay),     false, {0, 0, 0}, NULL},
    {"SWEEP",        COLOUR_SWEEP,       kSweep,    COUNT(kSweep),    false, {0, 0, 0}, NULL},
    {"WAVE",         COLOUR_WAVE,        kWave,     COUNT(kWave),     false, {0, 0, 0}, NULL},
    {"BODY",         COLOUR_BODY,        kBodyAmp,  COUNT(kBodyAmp),  true,  {0, 0, 0}, NULL},
    {"FADE",         COLOUR_FADE,        kFade,     COUNT(kFade),     false, {0, 0, 0}, NULL},
    {"PITCH",        COLOUR_PITCH,       kPitch,    COUNT(kPitch),    true,  {0, 0, 0}, NULL},
    {"AMP ENVELOPE", COLOUR_ENVELOPE,    kEnvelope, COUNT(kEnvelope), false, {0, 0, 0}, NULL},
    {"FILTER",       COLOUR_FILTER,      kFilter,   COUNT(kFilter),   true,  {0, 0, 0}, NULL},
    {"SATURATION",   COLOUR_SATURATION,  kSaturate, COUNT(kSaturate), false, {0, 0, 0}, NULL},
    {"OUTPUT",       RGB_SECTION_OUTPUT, kOutput,   COUNT(kOutput),   false, {0, 0, 0}, NULL},
};
const uint32_t                gOsBodySectionCount    = COUNT(gOsBodySections);

// notes §17: a Drum layer's page, by its model - what the reproduction adds, what the original had, then its circuit's parts
#define BOARD(first)    {OS_DRUM_BOARD + (first), "Reset", eSynthLibControlCustom, 0, 0.0, 1.0, NULL, NULL, {0, 0, 0}} // osDrum notes §8

static const tSynthLibControl k808Drum[]             = {
    CHOICE(kOsParamDrumModel, "Model", kDrumModels), DIAL(kOsParamDrumTune, "Freq"), DIAL(kOsParamDrumSweep, "Sweep"), DIAL(kOsParamDrumSweepTime, "Time"),
    DIAL(kOsParamDrumGain,    "Gain"),
};
static const tSynthLibControl k808Original[]         = {
    DIAL(kOsParamDrumAccent, "Accent"), DIAL(kOsParamDrumDecay, "Decay"), DIAL(kOsParamDrumTone, "Tone"), DIAL(kOsParamDrumLevel, "Level"),
};
static const tSynthLibControl k808Circuit[]          = {
    BOARD(kOsParamDrumC41), DIAL(kOsParamDrumC41, "C41"), DIAL(kOsParamDrumC42, "C42"), DIAL(kOsParamDrumR167, "R167"), DIAL(kOsParamDrumR166, "R166"),
};
static const tSynthLibControl k909Drum[]             = {
    CHOICE(kOsParamDrumModel, "Model", kDrumModels), DIAL(kOsParamDrumGain, "Gain"),
};
static const tSynthLibControl k909Original[]         = {
    DIAL(kOsParamDrumAccent, "Accent"), DIAL(kOsParamDrum909Tune, "Tune"), DIAL(kOsParamDrumAttack, "Attack"), DIAL(kOsParamDrumDecay, "Decay"),
    DIAL(kOsParamDrumLevel,  "Level"),
};
static const tSynthLibControl k909Circuit[]          = {
    BOARD(kOsParamDrumC14), DIAL(kOsParamDrumC14, "C14"), DIAL(kOsParamDrumR59, "R59"), DIAL(kOsParamDrumC9, "C9"), DIAL(kOsParamDrumC8, "C8"),
};

#define COLOUR_DRUM             {0.85, 0.55, 0.85}
#define COLOUR_DRUM_ORIGINAL    {0.98, 0.60, 0.20}
const tSynthLibSection        gOsDrum808Sections[]   = {
    {"PLAY",         RGB_SECTION_PLAY,     kPlay,        COUNT(kPlay),        false, {0, 0, 0}, NULL},
    {"DRUM",         COLOUR_DRUM,          k808Drum,     COUNT(k808Drum),     false, {0, 0, 0}, NULL},
    {"ORIGINAL 808", COLOUR_DRUM_ORIGINAL, k808Original, COUNT(k808Original), true,  {0, 0, 0}, NULL},
    {"CIRCUIT",      COLOUR_DRUM_ORIGINAL, k808Circuit,  COUNT(k808Circuit),  false, {0, 0, 0}, NULL},
    {"PITCH",        COLOUR_PITCH,         kPitch,       COUNT(kPitch),       true,  {0, 0, 0}, NULL},
    {"AMP ENVELOPE", COLOUR_ENVELOPE,      kEnvelope,    COUNT(kEnvelope),    false, {0, 0, 0}, NULL},
    {"FILTER",       COLOUR_FILTER,        kFilter,      COUNT(kFilter),      true,  {0, 0, 0}, NULL},
    {"SATURATION",   COLOUR_SATURATION,    kSaturate,    COUNT(kSaturate),    false, {0, 0, 0}, NULL},
    {"OUTPUT",       RGB_SECTION_OUTPUT,   kOutput,      COUNT(kOutput),      false, {0, 0, 0}, NULL},
};
const uint32_t                gOsDrum808SectionCount = COUNT(gOsDrum808Sections);

const tSynthLibSection        gOsDrum909Sections[]   = {
    {"PLAY",         RGB_SECTION_PLAY,     kPlay,        COUNT(kPlay),        false, {0, 0, 0}, NULL},
    {"DRUM",         COLOUR_DRUM,          k909Drum,     COUNT(k909Drum),     false, {0, 0, 0}, NULL},
    {"ORIGINAL 909", COLOUR_DRUM_ORIGINAL, k909Original, COUNT(k909Original), true,  {0, 0, 0}, NULL},
    {"CIRCUIT",      COLOUR_DRUM_ORIGINAL, k909Circuit,  COUNT(k909Circuit),  false, {0, 0, 0}, NULL},
    {"PITCH",        COLOUR_PITCH,         kPitch,       COUNT(kPitch),       true,  {0, 0, 0}, NULL},
    {"AMP ENVELOPE", COLOUR_ENVELOPE,      kEnvelope,    COUNT(kEnvelope),    false, {0, 0, 0}, NULL},
    {"FILTER",       COLOUR_FILTER,        kFilter,      COUNT(kFilter),      true,  {0, 0, 0}, NULL},
    {"SATURATION",   COLOUR_SATURATION,    kSaturate,    COUNT(kSaturate),    false, {0, 0, 0}, NULL},
    {"OUTPUT",       RGB_SECTION_OUTPUT,   kOutput,      COUNT(kOutput),      false, {0, 0, 0}, NULL},
};
const uint32_t                gOsDrum909SectionCount = COUNT(gOsDrum909Sections);

// notes §19: a Perc layer's page - the tone, the noise, then how they are mixed
static const tSynthLibControl kPercTone[]            = {
    DIAL(kOsParamPercFreq, "Freq"), DIAL(kOsParamPercSweep, "Sweep"), DIAL(kOsParamPercSweepTime, "Time"), DIAL(kOsParamPercPartials, "Partials"), DIAL(kOsParamPercStretch, "Stretch"), DIAL(kOsParamPercBright, "Bright"), DIAL(kOsParamPercToneDecay, "Decay"), DIAL(kOsParamPercDamping, "Damping"),
};
static const tSynthLibControl kPercNoise[]           = {
    DIAL(kOsParamPercSeed, "Seed"), DIAL(kOsParamPercLow, "Low"), DIAL(kOsParamPercHigh, "High"), DIAL(kOsParamPercRing, "Ring"), DIAL(kOsParamPercDarken, "Darken"),
};
static const tSynthLibControl kPercShape[]           = {
    DIAL(kOsParamPercBursts, "Bursts"), DIAL(kOsParamPercBurstTime, "Spacing"), DIAL(kOsParamPercAttack, "Attack"), DIAL(kOsParamPercDecay, "Decay"), DIAL(kOsParamPercTail, "Tail"), DIAL(kOsParamPercTailTime, "Tail Time"),
};
static const tSynthLibControl kPercMix[]             = {
    DIAL(kOsParamPercMix, "Mix"), DIAL(kOsParamPercLevel, "Level"),
};

const tSynthLibSection        gOsPercSections[]      = {
    {"PLAY",         RGB_SECTION_PLAY,   kPlay,      COUNT(kPlay),      false, {0, 0, 0}, NULL},
    {"TONE",         COLOUR_SWEEP,       kPercTone,  COUNT(kPercTone),  false, {0, 0, 0}, NULL},
    {"NOISE",        COLOUR_WAVE,        kPercNoise, COUNT(kPercNoise), true,  {0, 0, 0}, NULL},
    {"NOISE SHAPE",  COLOUR_BODY,        kPercShape, COUNT(kPercShape), false, {0, 0, 0}, NULL},
    {"MIX",          COLOUR_FADE,        kPercMix,   COUNT(kPercMix),   false, {0, 0, 0}, NULL},
    {"PITCH",        COLOUR_PITCH,       kPitch,     COUNT(kPitch),     true,  {0, 0, 0}, NULL},
    {"AMP ENVELOPE", COLOUR_ENVELOPE,    kEnvelope,  COUNT(kEnvelope),  false, {0, 0, 0}, NULL},
    {"FILTER",       COLOUR_FILTER,      kFilter,    COUNT(kFilter),    true,  {0, 0, 0}, NULL},
    {"SATURATION",   COLOUR_SATURATION,  kSaturate,  COUNT(kSaturate),  false, {0, 0, 0}, NULL},
    {"OUTPUT",       RGB_SECTION_OUTPUT, kOutput,    COUNT(kOutput),    false, {0, 0, 0}, NULL},
};
const uint32_t                gOsPercSectionCount    = COUNT(gOsPercSections);

// notes §13: the Global tab - absolute ids, shown with the panel's base at 0
#define GDIAL(i, label)    DIAL(OS_GLOBAL_BASE + (i), label)
static const tSynthLibControl kShape[]               = {GDIAL(kOsGlobalPunch, "Punch"), GDIAL(kOsGlobalClip, "Clip")};
static const tSynthLibControl kTone[]                = {GDIAL(kOsGlobalShelf, "Shelf"), GDIAL(kOsGlobalEqGain, "EQ Gain"), GDIAL(kOsGlobalEqFreq, "EQ Freq")};
static const tSynthLibControl kLevel[]               = {GDIAL(kOsGlobalLevel, "Level")};
static const tSynthLibControl kGlobalSat[]           = {
    TOGGLE(OS_GLOBAL_BASE + kOsGlobalSaturate, "On"),     CHOICE(OS_GLOBAL_BASE + kOsGlobalSatMode, "Mode", kSatModes),               GDIAL(kOsGlobalSatGain, "Gain"),
    GDIAL(kOsGlobalSatWarmth,                  "Warmth"), GDIAL(kOsGlobalSatHf,                     "HF"),  GDIAL(kOsGlobalSatOutput, "Output"),
};
static const tSynthLibControl kQuality[]             = {
    CHOICE(OS_GLOBAL_BASE + kOsGlobalAntiAlias, "Anti-alias", kOffOn), CHOICE(OS_GLOBAL_BASE + kOsGlobalPrecision, "Precision", kPrecision),
};
const tSynthLibSection        gOsGlobalSections[]    = {
    {"SHAPE",      COLOUR_SATURATION,  kShape,     COUNT(kShape),     false, {0, 0, 0}, NULL},
    {"TONE",       COLOUR_FILTER,      kTone,      COUNT(kTone),      false, {0, 0, 0}, NULL},
    {"SATURATION", COLOUR_SATURATION,  kGlobalSat, COUNT(kGlobalSat), false, {0, 0, 0}, NULL},
    {"OUTPUT",     RGB_SECTION_OUTPUT, kLevel,     COUNT(kLevel),     false, {0, 0, 0}, NULL},
    {"QUALITY",    COLOUR_STRETCH,     kQuality,   COUNT(kQuality),   true,  {0, 0, 0}, NULL},
};
const uint32_t                gOsGlobalSectionCount  = COUNT(gOsGlobalSections);
