// Notes: Docs/code-notes/osParams.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "osEnvelope.h"
#include "synthlibDefs.h"
#include "osParams.h"

#define LIST            SYNTHLIB_PARAM_LIST
#define NONE            SYNTHLIB_MIDI_NONE
#define GEN             eSynthLibUnitGeneric
#define START_KNEE_S    (0.001)
#define START_MAX_S     (2.0)
#define IDX             eSynthLibUnitIndexed

// id, title, short title, unit, plain min, plain max, default (normalized), steps, MIDI, flags
const tSynthLibParam gOsParams[kOsParamCount] = {
    {kOsParamVolume,       "Volume",        "Volume",  GEN,                       0.0,  127.0,  103.0 / 127.0,  127, NONE,    0},
    {kOsParamPan,          "Pan",           "Pan",     GEN,                       0.0,  127.0,   64.0 / 127.0,  127, NONE,    0},
    {kOsParamTune,         "Tune",          "Tune",    eSynthLibUnitSemitones,  -24.0,   24.0,            0.5,   48, NONE,    0},
    {kOsParamFine,         "Fine Tune",     "Fine",    GEN,                     -50.0,   50.0,            0.5,  100, NONE,    0},
    {kOsParamVelocity,     "Velocity",      "Vel",     GEN,                       0.0,  127.0,  100.0 / 127.0,  127, NONE,    0},
    {kOsParamKeyTrack,     "Key Track",     "Keys",    IDX,                       0.0,    1.0,            0.0,    1, NONE, LIST},
    {kOsParamRootKey,      "Root Key",      "Root",    GEN,                       0.0,  127.0,   60.0 / 127.0,  127, NONE,    0},
    {kOsParamMode,         "Mode",          "Mode",    IDX,                       0.0,    1.0,            0.0,    1, NONE, LIST},
    {kOsParamVoices,       "Voices",        "Voices",  IDX,                       0.0,    1.0,            1.0,    1, NONE, LIST},
    // notes §3: the envelope; its defaults leave a sample as it is
    {kOsParamEnvMode,      "Envelope",      "Env",     IDX,                       0.0,    1.0,            0.0,    1, NONE, LIST},
    {kOsParamAttack,       "Attack",        "Attack",  GEN,                       0.0, 1000.0,            0.0, 1000, NONE,    0},
    {kOsParamHold,         "Hold",          "Hold",    GEN,                       0.0,  127.0,            1.0,  127, NONE,    0},
    {kOsParamDecay,        "Decay",         "Decay",   GEN,                       0.0,  127.0,   64.0 / 127.0,  127, NONE,    0},
    {kOsParamSustain,      "Sustain",       "Sustain", GEN,                       0.0,  127.0,            1.0,  127, NONE,    0},
    {kOsParamRelease,      "Release",       "Release", GEN,                       0.0,  127.0,   35.0 / 127.0,  127, NONE,    0},
    {kOsParamAttackCurve,  "Attack Curve",  "A Curve", GEN,                    -100.0,  100.0,  100.0 / 200.0,  200, NONE,    0},
    {kOsParamDecayCurve,   "Decay Curve",   "D Curve", GEN,                    -100.0,  100.0,  150.0 / 200.0,  200, NONE,    0},
    {kOsParamReleaseCurve, "Release Curve", "R Curve", GEN,                    -100.0,  100.0,  150.0 / 200.0,  200, NONE,    0},
    {kOsParamStart,        "Start",         "Start",   GEN,                       0.0, 1000.0,            0.0, 1000, NONE,    0},
    {kOsParamSnap,         "Snap to Zero",  "Snap",    IDX,                       0.0,    1.0,            1.0,    1, NONE, LIST},
    {kOsParamReverse,      "Reverse",       "Rev",     IDX,                       0.0,    1.0,            0.0,    1, NONE, LIST},
    // notes §6: time-stretching
    {kOsParamStretch,      "Stretch",       "Stretch", GEN,                    -200.0,  200.0,            0.5,  400, NONE,    0},
    {kOsParamSync,         "Tempo Sync",    "Sync",    IDX,                       0.0,    1.0,            0.0,    1, NONE, LIST},
    {kOsParamBaseTempo,    "Base Tempo",    "Base",    GEN,                      40.0,  240.0,            0.4,  400, NONE,    0},
    {kOsParamProtect,      "Protect",       "Protect", GEN,                       0.0, 1000.0, 236.0 / 1000.0, 1000, NONE,    0},
    {kOsParamEnd,          "End",           "End",     GEN,                       0.0,  100.0,            1.0, 1000, NONE,    0},
    {kOsParamDelay,        "Delay",         "Delay",   GEN,                       0.0, 1000.0,            0.0, 1000, NONE,    0},
    {kOsParamProtectSnap,  "Protect Snap",  "PSnap",   IDX,                       0.0,    1.0,            1.0,    1, NONE, LIST},
    {kOsParamLowKey,       "Low Key",       "Low",     GEN,                       0.0,  127.0,            0.0,  127, NONE,    0},
    {kOsParamHighKey,      "High Key",      "High",    GEN,                       0.0,  127.0,            1.0,  127, NONE,    0},
    {kOsParamMute,         "Mute",          "Mute",    IDX,                       0.0,    1.0,            0.0,    1, NONE, LIST},
    // notes §11: the layer's filter and saturation
    {kOsParamFilter,       "Filter",        "Filter",  IDX,                       0.0,    1.0,            0.0,    1, NONE, LIST},
    {kOsParamLowCut,       "Low Cut",       "LoCut",   GEN,                       0.0, 1000.0,            0.0, 1000, NONE,    0},
    {kOsParamHighCut,      "High Cut",      "HiCut",   GEN,                       0.0, 1000.0,            1.0, 1000, NONE,    0},
    {kOsParamSlope,        "Filter Slope",  "Slope",   IDX,                       0.0,    2.0,            0.5,    2, NONE, LIST},
    {kOsParamSaturate,     "Saturation",    "Sat",     IDX,                       0.0,    1.0,            0.0,    1, NONE, LIST},
    {kOsParamSatMode,      "Sat Mode",      "Mode",    IDX,                       0.0,    2.0,            0.0,    2, NONE, LIST},
    {kOsParamSatGain,      "Sat Gain",      "Gain",    GEN,                       0.0,   30.0,            0.0,   60, NONE,    0},
    {kOsParamSatOutput,    "Sat Output",    "Output",  GEN,                     -30.0,    6.0,    60.0 / 72.0,   72, NONE,    0},
    {kOsParamSatWarmth,    "Sat Warmth",    "Warmth",  GEN,                     -12.0,   12.0,            0.5,   48, NONE,    0},
    {kOsParamSatHf,        "Sat HF",        "HF",      GEN,                       0.0, 1000.0,            1.0, 1000, NONE,    0},
    {kOsParamNormalise,    "Normalise",     "Normal",  eSynthLibUnitPercent,      0.0,  100.0,            0.0,  100, NONE,    0},
};

static const char *const kOffOn[]    = {"Off", "On"};
static const char *const kModes[]    = {"One Shot", "Gate"};
static const char *const kVoices[]   = {"Poly", "Mono"};
static const char *const kEnvModes[] = {"AHR", "AHDSR"};
static const char *const kSlopes[]   = {"Soft", "12 dB", "24 dB"};
static const char *const kSatModes[] = {"Classic", "Drums", "Tape"};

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
        case kOsParamSlope:
            return step_of(kOsParamFilter, values[kOsParamFilter]) > 0;

        case kOsParamSatMode:
        case kOsParamSatGain:
        case kOsParamSatOutput:
            return step_of(kOsParamSaturate, values[kOsParamSaturate]) > 0;

        case kOsParamSatWarmth:
        case kOsParamSatHf:
            return (step_of(kOsParamSaturate, values[kOsParamSaturate]) > 0) && (step_of(kOsParamSatMode, values[kOsParamSatMode]) == 2);

        case kOsParamProtect:
        case kOsParamProtectSnap:
            return (step_of(kOsParamStretch, values[kOsParamStretch]) != 200) || (step_of(kOsParamSync, values[kOsParamSync]) > 0);

        default:
            return true;
    }
}

tOsEnvShape os_env_shape(const double values[kOsParamCount]) {
    return (tOsEnvShape){
        .adsr         = step_of(kOsParamEnvMode, values[kOsParamEnvMode]) > 0,
        .attack       = os_env_attack_time(stepped(values, kOsParamAttack)),
        .hold         = os_hold_is_infinite(values[kOsParamHold]) ? -1.0 : os_env_time(stepped(values, kOsParamHold)),
        .decay        = os_env_time(stepped(values, kOsParamDecay)),
        .sustain      = stepped(values, kOsParamSustain),
        .release      = os_env_time(stepped(values, kOsParamRelease)),
        .attackCurve  = os_env_curve(stepped(values, kOsParamAttackCurve)),
        .decayCurve   = os_env_curve(stepped(values, kOsParamDecayCurve)),
        .releaseCurve = os_env_curve(stepped(values, kOsParamReleaseCurve)),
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
        case kOsParamNormalise:   // osSample notes §7: a share of the gain to full scale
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
            time_text(os_env_time((double)step / 127.0), out, len);
            break;

        case kOsParamAttack:
            time_text(os_env_attack_time((double)step / 1000.0), out, len);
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

        case kOsParamSatHf:
            hz_text(os_hf_hz(normalized), out, len);
            break;

        case kOsParamSlope:
            snprintf(out, len, "%s", kSlopes[(step < 0) ? 0 : ((step > 2) ? 2 : step)]);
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

        default:
            snprintf(out, len, "%ld", step);
            break;
    }
}

// the steps come from the parameter table (synthlib_panel_ui_set_steps), the text from os_param_text
#define DIAL(id, label)             {id, label, eSynthLibControlDial, 0, 0.0, 1.0, NULL, NULL, {0, 0, 0}}
#define CHOICE(id, label, names)    {id, label, eSynthLibControlChoice, 0, 0.0, 1.0, NULL, names, {0, 0, 0}}
#define TOGGLE(id, label)           {id, label, eSynthLibControlToggle, 0, 0.0, 1.0, NULL, kOffOn, {0, 0, 0}}
#define COUNT(a)                    (sizeof(a) / sizeof((a)[0]))

static const tSynthLibControl kPitch[]        = {
    DIAL(kOsParamTune,   "Tune"), DIAL(kOsParamFine,    "Fine"), TOGGLE(kOsParamKeyTrack, "Keys"), DIAL(kOsParamRootKey, "Root"),
    DIAL(kOsParamLowKey, "Low"),  DIAL(kOsParamHighKey, "High"),
};
static const tSynthLibControl kPlay[]         = {
    CHOICE(kOsParamMode, "Mode", kModes), CHOICE(kOsParamVoices, "Voices", kVoices), TOGGLE(kOsParamReverse, "Reverse"),
};
static const tSynthLibControl kTrim[]         = {
    DIAL(kOsParamDelay, "Delay"), DIAL(kOsParamStart, "Start"), DIAL(kOsParamEnd, "End"), TOGGLE(kOsParamSnap, "Snap"),
};
static const tSynthLibControl kOutput[]       = {
    DIAL(kOsParamNormalise, "Normalise"), DIAL(kOsParamVelocity, "Velocity"), DIAL(kOsParamPan, "Pan"), DIAL(kOsParamVolume, "Volume"),   // the signal's order
};

static const tSynthLibControl kEnvelope[]     = {
    CHOICE(kOsParamEnvMode, "Type",   kEnvModes),           DIAL(kOsParamAttack, "Attack"),            DIAL(kOsParamHold, "Hold"),
    DIAL(kOsParamDecay,     "Decay"), DIAL(kOsParamSustain, "Sustain"),          DIAL(kOsParamRelease, "Release"),
};
static const tSynthLibControl kCurves[]       = {
    DIAL(kOsParamAttackCurve, "Attack"), DIAL(kOsParamDecayCurve, "Decay"), DIAL(kOsParamReleaseCurve, "Release"),
};
static const tSynthLibControl kStretch[]      = {
    DIAL(kOsParamStretch, "Stretch"), TOGGLE(kOsParamSync,        "Sync"), DIAL(kOsParamBaseTempo, "BPM"),
    DIAL(kOsParamProtect, "Protect"), TOGGLE(kOsParamProtectSnap, "Snap"),
};

static const tSynthLibControl kFilter[]       = {
    TOGGLE(kOsParamFilter, "On"), DIAL(kOsParamLowCut, "Low Cut"), DIAL(kOsParamHighCut, "High Cut"), CHOICE(kOsParamSlope, "Slope", kSlopes),
};
static const tSynthLibControl kSaturate[]     = {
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
const tSynthLibSection        gOsSections[]   = {
    {"PITCH",      COLOUR_PITCH,       kPitch,    COUNT(kPitch),    false, {0, 0, 0}, NULL},
    {"PLAY",       RGB_SECTION_PLAY,   kPlay,     COUNT(kPlay),     false, {0, 0, 0}, NULL},
    {"TRIM",       COLOUR_TRIM,        kTrim,     COUNT(kTrim),     false, {0, 0, 0}, NULL},
    {"OUTPUT",     RGB_SECTION_OUTPUT, kOutput,   COUNT(kOutput),   false, {0, 0, 0}, NULL},
    {"ENVELOPE",   COLOUR_ENVELOPE,    kEnvelope, COUNT(kEnvelope), false, {0, 0, 0}, NULL},
    {"CURVE",      COLOUR_CURVE,       kCurves,   COUNT(kCurves),   false, {0, 0, 0}, NULL},
    {"STRETCH",    COLOUR_STRETCH,     kStretch,  COUNT(kStretch),  false, {0, 0, 0}, NULL},
    {"FILTER",     COLOUR_FILTER,      kFilter,   COUNT(kFilter),   false, {0, 0, 0}, NULL},
    {"SATURATION", COLOUR_SATURATION,  kSaturate, COUNT(kSaturate), false, {0, 0, 0}, NULL},
};

const uint32_t                gOsSectionCount = COUNT(gOsSections);
