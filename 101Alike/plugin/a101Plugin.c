/*
 * 101Alike - a monophonic synthesizer: the circuit voice of sh101Circuit.c as an instrument plug-in.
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
// Notes: Docs/code-notes/a101Plugin.md - "// notes §k" refers there.

#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "synthlibPlugin.h"
#include "halfband.h"
#include "synthlibDefs.h"
#include "synthlibHeadroom.h"
#include "synthlibPanelView.h"
#include "synthlibPanelUi.h"
#include "synthlibUpdate.h"
#include "a101Menu.h"
#include "sh101Circuit.h"

#ifndef A101_VERSION_STRING
#define A101_VERSION_STRING     "0.0.0"
#endif
#ifndef A101_AU_VERSION
#define A101_AU_VERSION         (0)
#endif
#define A101_AU_TYPE            ('aumu')
#define A101_AU_SUBTYPE         ('A101')
#define A101_AU_MANUFACTURER    ('CPur')
#define A101_AU_BUNDLE_ID       "com.chrispurusha.allalike.101alike.au"

#define EVENTS_MAX              (512)
#define KEYS_HELD               (16)
#define OUT_SCALE               (0.8f)   // notes §4

static const uint8_t gProcessorUid[16]  = {0xE3, 0x0A, 0x83, 0x09, 0x9B, 0xF1, 0x46, 0x1E, 0x9A, 0x99, 0xFD, 0xD7, 0x38, 0x2C, 0x02, 0x60};
static const uint8_t gControllerUid[16] = {0xB7, 0x53, 0xB6, 0x85, 0x8D, 0x74, 0x48, 0x75, 0xAE, 0x99, 0xE8, 0x76, 0xB8, 0x67, 0xB4, 0x18};

// ---- Parameters - ids are saved in projects; a new one goes at the end ----------------------------------------

enum {
    kModRate = 0,   // MODULATOR
    kModWave,
    kVcoMod,        // VCO
    kRange,
    kPulseWidth,
    kPwmSource,
    kMixPulse,      // SOURCE MIXER
    kMixSaw,
    kMixSub,
    kSubMode,
    kMixNoise,
    kVcfFreq,       // VCF
    kVcfRes,
    kVcfEnv,
    kVcfMod,
    kVcfKybd,
    kVcaMode,       // VCA
    kEnvTrig,       // ENV
    kAttack,
    kDecay,
    kSustain,
    kRelease,
    kTune,          // the controller
    kPortamento,
    kPortaMode,
    kTranspose,
    kBendVco,
    kBendVcf,
    kLfoMod,
    kVolume,
    kHeadroom,      // the plug-in's
    kBend,
    kModWheel,
    kParamCount
};

enum {   // notes §2: the PORTAMENTO switch
    ePortaOn,
    ePortaOff,
    ePortaAuto
};

#define LIST    SYNTHLIB_PARAM_LIST
#define NONE    SYNTHLIB_MIDI_NONE

static const tSynthLibParam gParams[kParamCount] = {   // defaults: the voice's resting panel, Porta Mode Auto
    {kModRate,    "LFO Rate",        "Rate",       eSynthLibUnitGeneric,   0.0, 10.0,                             0.5, 100, NONE,                                                                  0},
    {kModWave,    "LFO Waveform",    "LFO Wave",   eSynthLibUnitIndexed,   0.0,  3.0,                             0.0,   3, NONE,                     LIST                                          },
    {kVcoMod,     "VCO Mod",         "VCO Mod",    eSynthLibUnitGeneric,   0.0, 10.0,                             0.0, 100, NONE,                                                                  0},
    {kRange,      "VCO Range",       "Range",      eSynthLibUnitIndexed,   0.0,  3.0,                       1.0 / 3.0,   3, NONE,                     LIST                                          },
    {kPulseWidth, "Pulse Width",     "PW",         eSynthLibUnitGeneric,   0.0, 10.0,                             0.0, 100, NONE,                                                                  0},
    {kPwmSource,  "PW Source",       "PW Src",     eSynthLibUnitIndexed,   0.0,  2.0,                             0.5,   2, NONE,                     LIST                                          },
    {kMixPulse,   "Pulse Level",     "Pulse",      eSynthLibUnitGeneric,   0.0, 10.0,                             0.0, 100, NONE,                                                                  0},
    {kMixSaw,     "Saw Level",       "Saw",        eSynthLibUnitGeneric,   0.0, 10.0,                             1.0, 100, NONE,                                                                  0},
    {kMixSub,     "Sub Level",       "Sub",        eSynthLibUnitGeneric,   0.0, 10.0,                             0.0, 100, NONE,                                                                  0},
    {kSubMode,    "Sub Mode",        "Sub Mode",   eSynthLibUnitIndexed,   0.0,  2.0,                             0.0,   2, NONE,                     LIST                                          },
    {kMixNoise,   "Noise Level",     "Noise",      eSynthLibUnitGeneric,   0.0, 10.0,                             0.0, 100, NONE,                                                                  0},
    {kVcfFreq,    "VCF Freq",        "Freq",       eSynthLibUnitGeneric,   0.0, 10.0,                             0.6, 100, NONE,                                                                  0},
    {kVcfRes,     "VCF Res",         "Res",        eSynthLibUnitGeneric,   0.0, 10.0,                             0.0, 100, NONE,                                                                  0},
    {kVcfEnv,     "VCF Env",         "Env",        eSynthLibUnitGeneric,   0.0, 10.0,                             0.0, 100, NONE,                                                                  0},
    {kVcfMod,     "VCF Mod",         "Mod",        eSynthLibUnitGeneric,   0.0, 10.0,                             0.0, 100, NONE,                                                                  0},
    {kVcfKybd,    "VCF Kybd",        "Kybd",       eSynthLibUnitGeneric,   0.0, 10.0,                             0.5, 100, NONE,                                                                  0},
    {kVcaMode,    "VCA Mode",        "VCA",        eSynthLibUnitIndexed,   0.0,  1.0,                             1.0,   1, NONE,                     LIST                                          },
    {kEnvTrig,    "Env Trigger",     "Trigger",    eSynthLibUnitIndexed,   0.0,  2.0,                             0.0,   2, NONE,                     LIST                                          },
    {kAttack,     "Attack",          "A",          eSynthLibUnitGeneric,   0.0, 10.0,                             0.0, 100, NONE,                                                                  0},
    {kDecay,      "Decay",           "D",          eSynthLibUnitGeneric,   0.0, 10.0,                             0.4, 100, NONE,                                                                  0},
    {kSustain,    "Sustain",         "S",          eSynthLibUnitGeneric,   0.0, 10.0,                             0.6, 100, NONE,                                                                  0},
    {kRelease,    "Release",         "R",          eSynthLibUnitGeneric,   0.0, 10.0,                             0.2, 100, NONE,                                                                  0},
    {kTune,       "Tune",            "Tune",       eSynthLibUnitGeneric, -64.0, 64.0,                             0.5, 128, NONE,                                                                  0},
    {kPortamento, "Portamento",      "Porta",      eSynthLibUnitGeneric,   0.0, 10.0,                             0.0, 100, NONE,                                                                  0},
    {kPortaMode,  "Portamento Mode", "Porta Mode", eSynthLibUnitIndexed,   0.0,  2.0,                             1.0,   2, NONE,                     LIST                                          },
    {kTranspose,  "Transpose",       "Transpose",  eSynthLibUnitIndexed,   0.0,  2.0,                             0.5,   2, NONE,                     LIST                                          },
    {kBendVco,    "Bender VCO",      "Bend VCO",   eSynthLibUnitGeneric,   0.0, 10.0,                             1.0, 100, NONE,                                                                  0},
    {kBendVcf,    "Bender VCF",      "Bend VCF",   eSynthLibUnitGeneric,   0.0, 10.0,                             0.0, 100, NONE,                                                                  0},
    {kLfoMod,     "Bender LFO Mod",  "LFO Mod",    eSynthLibUnitGeneric,   0.0, 10.0,                             0.5, 100, NONE,                                                                  0},
    {kVolume,     "Volume",          "Volume",     eSynthLibUnitGeneric,   0.0, 10.0,                             0.9, 100, NONE,                                                                  0},
    {kHeadroom,   "Headroom",        "Head",       eSynthLibUnitIndexed,   0.0,  7.0, SYNTHLIB_HEADROOM_DEFAULT / 7.0,   7, NONE,                     LIST                                          },
    {kBend,       "Pitch Bend",      "Bend",       eSynthLibUnitGeneric,   0.0,  1.0,                             0.5,   0, SYNTHLIB_MIDI_PITCH_BEND, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE},
    {kModWheel,   "Mod Wheel",       "Wheel",      eSynthLibUnitGeneric,   0.0,  1.0,                             0.0,   0, SYNTHLIB_MIDI_MOD_WHEEL,  SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_PICKUP },
};

static const char *const kModWaveNames[4]   = {"Tri", "Square", "Random", "Noise"};
static const char *const kRangeNames[4]     = {"16'", "8'", "4'", "2'"};
static const char *const kPwmNames[3]       = {"LFO", "Manual", "Env"};
static const char *const kSubNames[3]       = {"1 Oct", "2 Oct", "2 Oct Pls"};
static const char *const kVcaNames[2]       = {"Gate", "Env"};
static const char *const kTrigNames[3]      = {"Gate+Trig", "Gate", "LFO"};
static const char *const kPortaNames[3]     = {"On", "Off", "Auto"};
static const char *const kTransposeNames[3] = {"L", "M", "H"};
static const char *const kHeadroomNames[8]  = {"0 DB", "-3 DB", "-6 DB", "-9 DB", "-12 DB", "-18 DB", "-24 DB", "-30 DB"};

// ---- The voice - notes §1, §2 ----------------------------------------------------------------------------------

typedef struct {
    uint32_t offset;
    uint8_t  note;
    bool     on;
} tEvent;

typedef struct {
    _Atomic double value[kParamCount];
    tSh101Voice    voice;
    double         hostRate;
    int            oversample;   // notes §3
    tHalfband      hb;
    tEvent         event[EVENTS_MAX];
    int            eventCount;
    uint8_t        held[KEYS_HELD];
    int            heldCount;
    float          gainNow;
} t101;

static double norm(const t101 * s, int id) {
    return atomic_load(&s->value[id]);
}

static int pick(const t101 * s, int id) {   // a list's entry
    int  count = (int)gParams[id].stepCount + 1;
    long v     = lround(norm(s, id) * (count - 1));

    return (v < 0) ? 0 : ((v >= count) ? count - 1 : (int)v);
}

static void read_panel(t101 * s) {   // notes §1
    tSh101Panel p = {
        .rate       = (float)norm(s, kModRate),
        .wave       = pick(s,        kModWave),
        .vcoMod     = (float)norm(s, kVcoMod),
        .range      = pick(s,        kRange),
        .pulseWidth = (float)norm(s, kPulseWidth),
        .pwmSource  = pick(s,        kPwmSource),
        .pulse      = (float)norm(s, kMixPulse),
        .saw        = (float)norm(s, kMixSaw),
        .sub        = (float)norm(s, kMixSub),
        .subMode    = pick(s,        kSubMode),
        .noise      = (float)norm(s, kMixNoise),
        .freq       = (float)norm(s, kVcfFreq),
        .res        = (float)norm(s, kVcfRes),
        .env        = (float)norm(s, kVcfEnv),
        .mod        = (float)norm(s, kVcfMod),
        .kybd       = (float)norm(s, kVcfKybd),
        .vcaMode    = pick(s,        kVcaMode),
        .envTrig    = pick(s,        kEnvTrig),
        .attack     = (float)norm(s, kAttack),
        .decay      = (float)norm(s, kDecay),
        .sustain    = (float)norm(s, kSustain),
        .release    = (float)norm(s, kRelease),
        .tune       = (float)norm(s, kTune),
        .portamento = (float)norm(s, kPortamento),
        .bendVco    = (float)norm(s, kBendVco),
        .bendVcf    = (float)norm(s, kBendVcf),
        .lfoMod     = (float)norm(s, kLfoMod),
        .transpose  = pick(s,        kTranspose),
    };

    sh101v_panel(&s->voice, &p);
    sh101v_bend(&s->voice, (float)(norm(s, kBend) * 2.0 - 1.0));
    sh101v_mod_wheel(&s->voice, (float)norm(s, kModWheel));
}

static void set_rate(t101 * s, double rate) {
    s->hostRate   = rate;
    s->oversample = (rate < 80000.0) ? 2 : 1;
    sh101v_init(&s->voice, rate * s->oversample);
    hb_reset(&s->hb);
    s->heldCount  = 0;
}

static bool glides(const t101 * s, bool legato) {   // notes §2
    int mode = pick(s, kPortaMode);

    return (mode == ePortaOn) || ((mode == ePortaAuto) && legato);
}

static void key_on(t101 * s, uint8_t note) {
    bool legato = (s->heldCount > 0);

    for (int i = 0; i < s->heldCount; i++) {
        if (s->held[i] == note) {
            memmove(&s->held[i], &s->held[i + 1], (size_t)(s->heldCount - i - 1));
            s->heldCount--;
            break;
        }
    }

    if (s->heldCount == KEYS_HELD) {
        memmove(&s->held[0], &s->held[1], KEYS_HELD - 1);
        s->heldCount--;
    }
    s->held[s->heldCount++] = note;
    sh101v_note_on(&s->voice, note, legato, glides(s, legato));
}

static void key_off(t101 * s, uint8_t note) {
    for (int i = 0; i < s->heldCount; i++) {
        if (s->held[i] == note) {
            bool last = (i == s->heldCount - 1);

            memmove(&s->held[i], &s->held[i + 1], (size_t)(s->heldCount - i - 1));
            s->heldCount--;

            if (s->heldCount == 0) {
                sh101v_note_off(&s->voice);
            } else if (last) {   // back to the key still held, as a legato note
                sh101v_note_on(&s->voice, s->held[s->heldCount - 1], true, glides(s, true));
            }
            return;
        }
    }
}

// ---- Lifecycle -------------------------------------------------------------------------------------------------

static void * a101_create(const tSynthLibPluginDesc * desc) {
    t101 * s = (t101 *)calloc(1, sizeof(t101));

    (void)desc;

    if (s == NULL) {
        return NULL;
    }
    synthlib_panel_ui_prefs_init("101Alike");

    for (int id = 0; id < kParamCount; id++) {
        atomic_store(&s->value[id], gParams[id].defaultNormalized);
    }

    set_rate(s, 44100.0);
    read_panel(s);
    return s;
}

static void a101_destroy(void * inst) {
    free(inst);
}

static uint32_t a101_latency(void * inst) {   // notes §3
    return (((t101 *)inst)->oversample == 2) ? HALFBAND_LATENCY : 0u;
}

static void a101_prepare(void * inst, const tSynthLibSetup * setup) {
    t101 *   s      = (t101 *)inst;
    uint32_t before = a101_latency(inst);

    set_rate(s, setup->sampleRate);
    read_panel(s);

    if (a101_latency(inst) != before) {
        synthlib_plugin_latency_changed(inst);
    }
}

static void a101_reset(void * inst) {
    t101 * s = (t101 *)inst;

    s->heldCount  = 0;
    s->eventCount = 0;
    sh101v_note_off(&s->voice);
}

// ---- Notes and audio -------------------------------------------------------------------------------------------

static void queue(t101 * s, uint8_t note, uint32_t offset, bool on) {
    if (s->eventCount < EVENTS_MAX) {
        s->event[s->eventCount++] = (tEvent){
            offset, note, on
        };
    }
}

static void a101_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t offset) {
    (void)channel;
    queue((t101 *)inst, note, offset, velocity > 0.0f);   // the keyboard has no velocity
}

static void a101_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t offset) {
    (void)channel;
    (void)velocity;
    queue((t101 *)inst, note, offset, false);
}

static void run_event(t101 * s, const tEvent * e) {
    if (e->on) {
        key_on(s, e->note);
    } else {
        key_off(s, e->note);
    }
}

static void a101_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                         uint32_t frames, const tSynthLibTransport * transport) {
    t101 * s      = (t101 *)inst;
    int    ev     = 0;

    (void)in;
    (void)numIn;
    (void)transport;

    if ((out == NULL) || (numOut == 0u)) {
        s->eventCount = 0;
        return;
    }
    read_panel(s);
    double vol    = norm(s, kVolume);
    float  target = OUT_SCALE * (float)((pow(100.0, vol) - 1.0) / 99.0) * synthlib_headroom_gain(synthlib_headroom_step(norm(s, kHeadroom)));

    for (uint32_t i = 0; i < frames; i++) {
        while ((ev < s->eventCount) && (s->event[ev].offset <= i)) {
            run_event(s, &s->event[ev++]);
        }
        float y;

        if (s->oversample == 2) {
            float a = sh101v_sample(&s->voice);
            y = hb_decimate(&s->hb, a, sh101v_sample(&s->voice));
        } else {
            y = sh101v_sample(&s->voice);
        }
        s->gainNow += 0.001f * (target - s->gainNow);   // notes §4
        y          *= s->gainNow;
        y           = isfinite(y) ? y : 0.0f;
        out[0][i]   = y;

        if (numOut > 1u) {
            out[1][i] = y;
        }
    }

    while (ev < s->eventCount) {
        run_event(s, &s->event[ev++]);
    }
    s->eventCount = 0;
}

// ---- Parameters ------------------------------------------------------------------------------------------------

static void a101_set_param(void * inst, uint32_t id, double normalized) {
    if (id < kParamCount) {
        atomic_store(&((t101 *)inst)->value[id], (normalized < 0.0) ? 0.0 : ((normalized > 1.0) ? 1.0 : normalized));
    }
}

static double a101_get_param(void * inst, uint32_t id) {
    return (id < kParamCount) ? atomic_load(&((t101 *)inst)->value[id]) : 0.0;
}

static const char * const * list_names(uint32_t id) {
    switch (id) {
        case kModWave:    return kModWaveNames;

        case kRange:      return kRangeNames;

        case kPwmSource:  return kPwmNames;

        case kSubMode:    return kSubNames;

        case kVcaMode:    return kVcaNames;

        case kEnvTrig:    return kTrigNames;

        case kPortaMode:  return kPortaNames;

        case kTranspose:  return kTransposeNames;

        case kHeadroom:   return kHeadroomNames;

        default:          return NULL;
    }
}

static bool param_text(uint32_t id, double n, char * out, size_t len) {
    const char *const * names = list_names(id);

    if (id >= kParamCount) {
        return false;
    }

    if (names != NULL) {
        long v = lround(n * gParams[id].stepCount);

        snprintf(out, len, "%s", names[(v < 0) ? 0 : ((v > (long)gParams[id].stepCount) ? (long)gParams[id].stepCount : v)]);
        return true;
    }

    switch (id) {
        case kModRate:
            snprintf(out, len, "%.2f Hz", sh101c_lfo_hz(n, false));
            return true;

        case kTune:
            snprintf(out, len, "%+.0f ct", (n - 0.5) * 128.0);
            return true;

        case kVolume:

            if (n <= 0.0) {
                snprintf(out, len, "-inf dB");
            } else {
                snprintf(out, len, "%.1f dB", 20.0 * log10((pow(100.0, n) - 1.0) / 99.0));
            }
            return true;

        case kBend:
        case kModWheel:
            return false;

        default: // the sliders' 0-10 scale, as printed beside them
            snprintf(out, len, "%.1f", n * 10.0);
            return true;
    }
}

static bool a101_param_text(const tSynthLibPluginDesc * desc, void * inst, uint32_t id, double normalized, char * out, size_t len) {
    (void)desc;
    (void)inst;
    return param_text(id, normalized, out, len);
}

static bool a101_panel_units(uint32_t id, const double * values, char * out, size_t len) {
    return param_text(id, values[id], out, len);
}

#define A101_STATE_MAGIC    "A1S1"   // the parameters are the whole state; the wrapper saves them

static size_t a101_get_state(void * inst, void * out, size_t len) {
    (void)inst;

    if ((out != NULL) && (len >= 4)) {
        memcpy(out, A101_STATE_MAGIC, 4);
    }
    return 4;
}

static void a101_set_state(void * inst, const void * data, size_t len) {
    (void)inst;
    (void)data;
    (void)len;
}

// ---- The editor - notes §5 -------------------------------------------------------------------------------------

#define COUNT(a)                    ((uint32_t)(sizeof(a) / sizeof((a)[0])))
#define SLIDE(id, label)            {id, label, eSynthLibControlDial, 100, 0.0, 0.1, "%.1f", NULL, {0, 0, 0}}
#define CHOICE(id, label, names)    {id, label, eSynthLibControlChoice, (uint32_t)(COUNT(names) - 1), 0.0, 1.0, NULL, names, {0, 0, 0}}

static const tSynthLibControl    kModControls[]    = {
    SLIDE(kModRate, "Rate"), CHOICE(kModWave, "Wave", kModWaveNames),
};
static const tSynthLibControl    kVcoControls[]    = {
    SLIDE(kVcoMod, "Mod"), CHOICE(kRange, "Range", kRangeNames), SLIDE(kPulseWidth, "PW"), CHOICE(kPwmSource, "PW Src", kPwmNames),
};
static const tSynthLibControl    kMixControls[]    = {
    SLIDE(kMixPulse, "Pulse"), SLIDE(kMixSaw, "Saw"), SLIDE(kMixSub, "Sub"), CHOICE(kSubMode, "Sub Mode", kSubNames), SLIDE(kMixNoise, "Noise"),
};
static const tSynthLibControl    kVcfControls[]    = {
    SLIDE(kVcfFreq, "Freq"), SLIDE(kVcfRes, "Res"), SLIDE(kVcfEnv, "Env"), SLIDE(kVcfMod, "Mod"), SLIDE(kVcfKybd, "Kybd"),
};
static const tSynthLibControl    kVcaControls[]    = {
    CHOICE(kVcaMode, "Mode", kVcaNames),
};
static const tSynthLibControl    kEnvControls[]    = {
    CHOICE(kEnvTrig, "Trigger", kTrigNames), SLIDE(kAttack, "A"), SLIDE(kDecay, "D"), SLIDE(kSustain, "S"), SLIDE(kRelease, "R"),
};
static const tSynthLibControl    kCtrlControls[]   = {
    {kTune, "Tune", eSynthLibControlDial, 128, -64.0, 1.0, "%+.0f ct", NULL, {0, 0, 0}},
    SLIDE(kPortamento, "Porta"), CHOICE(kPortaMode, "Porta Mode", kPortaNames), CHOICE(kTranspose, "Transpose", kTransposeNames),
    SLIDE(kBendVco, "Bend VCO"), SLIDE(kBendVcf, "Bend VCF"), SLIDE(kLfoMod, "LFO Mod"),
};
static const tSynthLibControl    kPluginControls[] = {
    {kHeadroom, "Headroom", eSynthLibControlDial, 7, 0.0, 1.0, NULL, kHeadroomNames, {0, 0, 0}},
};
static const tSynthLibControl    kOutputControls[] = {
    SLIDE(kVolume, "Volume"),
};

#define COLOUR_MOD     {0.75, 0.55, 0.90}
#define COLOUR_VCO     {0.95, 0.80, 0.35}
#define COLOUR_MIX     {0.60, 0.85, 0.40}
#define COLOUR_VCF     {0.90, 0.60, 0.30}
#define COLOUR_VCA     {0.40, 0.70, 0.90}
#define COLOUR_ENV     {0.40, 0.70, 0.90}
#define COLOUR_CTRL    {0.85, 0.85, 0.85}

static const tSynthLibSection    kSections[]       = { // notes §5: the panel's order, Volume last
    {"MODULATOR",    COLOUR_MOD,         kModControls,    COUNT(kModControls),    false, {0, 0, 0}, NULL},
    {"VCO",          COLOUR_VCO,         kVcoControls,    COUNT(kVcoControls),    false, {0, 0, 0}, NULL},
    {"SOURCE MIXER", COLOUR_MIX,         kMixControls,    COUNT(kMixControls),    false, {0, 0, 0}, NULL},
    {"VCF",          COLOUR_VCF,         kVcfControls,    COUNT(kVcfControls),    true,  {0, 0, 0}, NULL},
    {"VCA",          COLOUR_VCA,         kVcaControls,    COUNT(kVcaControls),    false, {0, 0, 0}, NULL},
    {"ENV",          COLOUR_ENV,         kEnvControls,    COUNT(kEnvControls),    false, {0, 0, 0}, NULL},
    {"CONTROLLER",   COLOUR_CTRL,        kCtrlControls,   COUNT(kCtrlControls),   true,  {0, 0, 0}, NULL},
    {"PLUG-IN",      RGB_SECTION_PLUGIN, kPluginControls, COUNT(kPluginControls), false, {0, 0, 0}, NULL},
    {"OUTPUT",       RGB_SECTION_OUTPUT, kOutputControls, COUNT(kOutputControls), false, {0, 0, 0}, NULL},
};

#define A101_CANVAS_W    (720.0)
#define A101_CANVAS_H    (420.0)

#if defined (_WIN32)
#define FONT_PATH        alike_font_path()
#elif defined (__linux__)
#define FONT_PATH        alike_font_path()
#else
#define FONT_PATH        "/System/Library/Fonts/Supplemental/Arial.ttf"
#endif

static void a101_update_tick(void) {
    SYNTHLIB_UPDATE_TICK("101Alike", "chrispurusha/AllAlike");
}

static const tSynthLibPanelUi    gPanelUi = {
    .product      = "101Alike",
    .canvasWidth  = A101_CANVAS_W,
    .sections     = kSections,
    .sectionCount = COUNT(kSections),
    .paramCount   = kParamCount,
    .menuBar      = gA101MenuBar,
    .tick         = a101_update_tick,
    .hooks        = {.units = a101_panel_units},
};

static void a101_panel_init(void) {
    synthlib_panel_ui_init(&gPanelUi, FONT_PATH);

    for (uint32_t i = 0; i < kParamCount; i++) {
        synthlib_panel_ui_set_default(gParams[i].id, gParams[i].defaultNormalized);
    }
}

static const tSynthLibPanel      gPanel   = {
    .canvasWidth  = A101_CANVAS_W,
    .init         = a101_panel_init,
    .sync         = synthlib_panel_ui_sync,
    .frame        = synthlib_panel_ui_frame,
    .press        = synthlib_panel_ui_press,
    .dragBy       = synthlib_panel_ui_drag_by,
    .keepsPointer = synthlib_panel_ui_keeps_pointer,
    .dragTo       = synthlib_panel_ui_drag_to,
    .release      = synthlib_panel_ui_release,
    .scroll       = synthlib_panel_ui_scroll,
    .key          = synthlib_panel_ui_key,
    .pointer      = synthlib_panel_ui_pointer,
    .menuActive   = synthlib_panel_ui_menu_active,
};

static void * a101_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height) {
    (void)desc;
    return synthlib_panel_view_create(&gPanel, inst, width, height);
}

// ---- The plug-in ------------------------------------------------------------------------------------------------

static const tSynthLibBus        gOutputs[1] = {{"Out", 2, false, true}};

static const tSynthLibPluginDesc gDescriptor = {
    .name               = "101Alike",
    .vendor             = "Chris Purusha",
    .url                = "",
    .email              = "",
    .version            = A101_VERSION_STRING,

    .isInstrument       = true,
    .vst3SubCategory    = "Instrument|Synth",
    .inputs             = NULL,
    .numInputs          =                             0,
    .outputs            = gOutputs,
    .numOutputs         =                             1,

    .vst3ProcessorUid   = gProcessorUid,
    .vst3ControllerUid  = gControllerUid,
    .auType             = A101_AU_TYPE,
    .auSubType          = A101_AU_SUBTYPE,
    .auManufacturer     = A101_AU_MANUFACTURER,
    .auVersion          = A101_AU_VERSION,
    .auBundleId         = A101_AU_BUNDLE_ID,

    .params             = gParams,
    .numParams          = kParamCount,

    .editorDefaultWidth = A101_CANVAS_W,
    .editorMinWidth     = A101_CANVAS_W * 0.75,
    .editorMaxWidth     = A101_CANVAS_W * 2.0,
    .editorAspect       = A101_CANVAS_W / A101_CANVAS_H,

    .cb                 = {
        .create         = a101_create,
        .destroy        = a101_destroy,
        .prepare        = a101_prepare,
        .reset          = a101_reset,
        .latencySamples = a101_latency,
        .process        = a101_process,
        .noteOn         = a101_note_on,
        .noteOff        = a101_note_off,
        .setParam       = a101_set_param,
        .getParam       = a101_get_param,
        .paramText      = a101_param_text,
        .getState       = a101_get_state,
        .setState       = a101_set_state,
        .createView     = a101_create_view,
    }
};

static const tSynthLibPluginSet  gSet = {
    .variants = &gDescriptor,
    .count    = 1
};

static const tSynthLibPluginSet * plugin_variants(void) {
    return &gSet;
}

#ifndef A101_NO_REGISTER
SYNTHLIB_PLUGIN_REGISTER(plugin_variants, "x101alike")
#endif
