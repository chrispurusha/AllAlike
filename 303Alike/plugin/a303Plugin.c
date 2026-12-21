/*
 * 303Alike - a bass line synthesizer: the circuit voice of tb303Circuit.c as an instrument plug-in.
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
// Notes: Docs/code-notes/a303Plugin.md - "// notes §k" refers there.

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
#include "a303Menu.h"
#include "tb303Circuit.h"

#ifndef A303_VERSION_STRING
#define A303_VERSION_STRING     "0.0.0"
#endif
#ifndef A303_AU_VERSION
#define A303_AU_VERSION         (0)
#endif
#define A303_AU_TYPE            ('aumu')
#define A303_AU_SUBTYPE         ('A303')
#define A303_AU_MANUFACTURER    ('CPur')
#define A303_AU_BUNDLE_ID       "com.chrispurusha.allalike.303alike.au"

#define EVENTS_MAX              (512)      // notes in one block
#define KEYS_HELD               (16)
#define ACCENT_VELOCITY         (100)      // notes §2: a note this hard or harder is accented
#define RETRIGGER_S             (0.0005)   // notes §2: the gate's drop between notes that only touch
#define OUT_SCALE               (1.8f)     // notes §4

static const uint8_t gProcessorUid[16]  = {0x29, 0x77, 0x3B, 0xCC, 0x9A, 0x27, 0x43, 0x25, 0x98, 0xF4, 0xA9, 0xE3, 0x68, 0x0B, 0x77, 0x09};
static const uint8_t gControllerUid[16] = {0xEE, 0x2B, 0xC9, 0xC0, 0xB8, 0xF2, 0x43, 0x1C, 0x8E, 0x22, 0x41, 0x8E, 0x15, 0xE5, 0xDE, 0x50};

// ---- Parameters - ids are saved in projects; a new one goes at the end ----------------------------------------

enum {
    kTuning = 0,
    kWaveform,
    kCutoff,
    kResonance,
    kEnvMod,
    kDecay,
    kAccent,
    kVolume,
    kSoftAttack,
    kBendRange,
    kHeadroom,
    kBend,
    kParamCount
};

#define LIST    SYNTHLIB_PARAM_LIST

static const tSynthLibParam gParams[kParamCount] = {
    {kTuning,     "Tuning",      "Tuning",   eSynthLibUnitSemitones,    -12.0, 12.0,                             0.5, 240, SYNTHLIB_MIDI_NONE,                                                    0},
    {kWaveform,   "Waveform",    "Wave",     eSynthLibUnitIndexed,        0.0,  1.0,                             0.0,   1, SYNTHLIB_MIDI_NONE,       LIST                                          },
    {kCutoff,     "Cutoff",      "Cutoff",   eSynthLibUnitGeneric,        0.0, 10.0,                             0.5, 100, SYNTHLIB_MIDI_NONE,                                                    0},
    {kResonance,  "Resonance",   "Reso",     eSynthLibUnitGeneric,        0.0, 10.0,                             0.5, 100, SYNTHLIB_MIDI_NONE,                                                    0},
    {kEnvMod,     "Env Mod",     "Env Mod",  eSynthLibUnitGeneric,        0.0, 10.0,                             0.5, 100, SYNTHLIB_MIDI_NONE,                                                    0},
    {kDecay,      "Decay",       "Decay",    eSynthLibUnitGeneric,        0.0, 10.0,                             0.5, 100, SYNTHLIB_MIDI_NONE,                                                    0},
    {kAccent,     "Accent",      "Accent",   eSynthLibUnitGeneric,        0.0, 10.0,                             0.5, 100, SYNTHLIB_MIDI_NONE,                                                    0},
    {kVolume,     "Volume",      "Volume",   eSynthLibUnitGeneric,        0.0, 10.0,                             0.9, 100, SYNTHLIB_MIDI_NONE,                                                    0},
    {kSoftAttack, "Soft Attack", "Soft Atk", eSynthLibUnitMilliseconds,   0.0, 20.0,                             0.0, 200, SYNTHLIB_MIDI_NONE,                                                    0},
    {kBendRange,  "Bend Range",  "Bend",     eSynthLibUnitSemitones,      0.0, 12.0,                      2.0 / 12.0,  12, SYNTHLIB_MIDI_NONE,                                                    0},
    {kHeadroom,   "Headroom",    "Head",     eSynthLibUnitIndexed,        0.0,  7.0, SYNTHLIB_HEADROOM_DEFAULT / 7.0,   7, SYNTHLIB_MIDI_NONE,       LIST                                          },
    {kBend,       "Pitch Bend",  "Bend",     eSynthLibUnitGeneric,        0.0,  1.0,                             0.5,   0, SYNTHLIB_MIDI_PITCH_BEND, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE},
};

static const char *const    kWaveNames[2]        = {"Saw", "Square"};
static const char *const    kHeadroomNames[8]    = {"0 DB", "-3 DB", "-6 DB", "-9 DB", "-12 DB", "-18 DB", "-24 DB", "-30 DB"};

// ---- The voice - notes §1, §2 ----------------------------------------------------------------------------------

typedef struct {
    uint32_t offset;
    uint8_t  note, velocity;
    bool     on;
} tEvent;

typedef struct {
    _Atomic double value[kParamCount];
    tTb303Circuit  circuit;
    tTbcIn         in;
    double         hostRate;
    int            oversample;   // notes §3: internal samples a host sample, 1 or 2
    tHalfband      hb;
    tEvent         event[EVENTS_MAX];
    int            eventCount;
    uint8_t        held[KEYS_HELD];
    int            heldCount;
    int            lowLeft;      // internal samples the gate is held low before rising again
    float          gainNow;
} t303;

static double plain(const t303 * s, int id) {
    return gParams[id].plainMin + atomic_load(&s->value[id]) * (gParams[id].plainMax - gParams[id].plainMin);
}

static double norm(const t303 * s, int id) {
    return atomic_load(&s->value[id]);
}

static void set_rate(t303 * s, double rate) {
    s->hostRate   = rate;
    s->oversample = (rate < 80000.0) ? 2 : 1;
    tb303c_init(&s->circuit, rate * s->oversample);
    hb_reset(&s->hb);
    s->heldCount  = 0;
    s->in.gate    = 0.0f;
    s->lowLeft    = 0;
}

static float a_law(double x) {   // notes §1: an "A" pot, 10 % of its track at mid-travel
    return (float)((pow(100.0, x) - 1.0) / 99.0);
}

static void read_knobs(t303 * s) {   // notes §1
    s->in.cutoff    = (float)norm(s, kCutoff);
    s->in.resonance = (float)norm(s, kResonance);
    s->in.envMod    = a_law(norm(s, kEnvMod));
    s->in.decay     = (float)norm(s, kDecay);
    s->in.accent    = (float)norm(s, kAccent);
    s->in.wave      = (norm(s, kWaveform) >= 0.5) ? 1 : 0;
    s->in.tune      = (float)(plain(s, kTuning) / 12.0);
    s->in.bend      = (float)((norm(s, kBend) * 2.0 - 1.0) * plain(s, kBendRange) / 12.0);
    s->in.width     = 1.0f;
    tb303c_soft(&s->circuit, plain(s, kSoftAttack) / 1000.0);
}

static void play_note(t303 * s, uint8_t note, uint8_t velocity, bool slide) {   // notes §2
    s->in.cv       = (float)(4.75 + (note - 69) / 12.0);
    s->in.accentOn = (velocity >= ACCENT_VELOCITY) ? 1.0f : 0.0f;
    s->in.slide    = slide ? 1.0f : 0.0f;

    if (!slide && (s->in.gate > 0.5f)) {
        s->lowLeft = (int)ceil(RETRIGGER_S * s->hostRate * s->oversample);
    }
    s->in.gate     = 1.0f;
}

static void key_on(t303 * s, uint8_t note, uint8_t velocity) {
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
    play_note(s, note, velocity, legato);
}

static void key_off(t303 * s, uint8_t note) {
    for (int i = 0; i < s->heldCount; i++) {
        if (s->held[i] == note) {
            bool last = (i == s->heldCount - 1);

            memmove(&s->held[i], &s->held[i + 1], (size_t)(s->heldCount - i - 1));
            s->heldCount--;

            if (s->heldCount == 0) {
                s->in.gate = 0.0f;
            } else if (last) {   // back to the key still held, sliding as a held note does
                s->in.cv    = (float)(4.75 + (s->held[s->heldCount - 1] - 69) / 12.0);
                s->in.slide = 1.0f;
            }
            return;
        }
    }
}

static float internal_sample(t303 * s) {
    tTbcIn in = s->in;

    if (s->lowLeft > 0) {
        in.gate = 0.0f;
        s->lowLeft--;
    }
    return tb303c_sample(&s->circuit, &in);
}

// ---- Lifecycle -------------------------------------------------------------------------------------------------

static void * a303_create(const tSynthLibPluginDesc * desc) {
    t303 * s = (t303 *)calloc(1, sizeof(t303));

    (void)desc;

    if (s == NULL) {
        return NULL;
    }
    synthlib_panel_ui_prefs_init("303Alike");

    for (int id = 0; id < kParamCount; id++) {
        atomic_store(&s->value[id], gParams[id].defaultNormalized);
    }

    s->in.cv = 4.75f;
    set_rate(s, 44100.0);
    read_knobs(s);
    return s;
}

static void a303_destroy(void * inst) {
    free(inst);
}

static uint32_t a303_latency(void * inst) {   // notes §3
    return (((t303 *)inst)->oversample == 2) ? HALFBAND_LATENCY : 0u;
}

static void a303_prepare(void * inst, const tSynthLibSetup * setup) {
    t303 *   s      = (t303 *)inst;
    uint32_t before = a303_latency(inst);

    set_rate(s, setup->sampleRate);
    read_knobs(s);

    if (a303_latency(inst) != before) {
        synthlib_plugin_latency_changed(inst);
    }
}

static void a303_reset(void * inst) {
    t303 * s = (t303 *)inst;

    s->heldCount  = 0;
    s->in.gate    = 0.0f;
    s->eventCount = 0;
}

// ---- Notes and audio -------------------------------------------------------------------------------------------

static void queue(t303 * s, uint8_t note, float velocity, uint32_t offset, bool on) {
    if (s->eventCount < EVENTS_MAX) {
        int v = (int)lroundf(velocity * 127.0f);

        s->event[s->eventCount++] = (tEvent){
            offset, note, (uint8_t)((v < 1) ? 1 : ((v > 127) ? 127 : v)), on
        };
    }
}

static void a303_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t offset) {
    (void)channel;
    queue((t303 *)inst, note, velocity, offset, velocity > 0.0f);
}

static void a303_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t offset) {
    (void)channel;
    (void)velocity;
    queue((t303 *)inst, note, 0.0f, offset, false);
}

static void a303_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                         uint32_t frames, const tSynthLibTransport * transport) {
    t303 * s      = (t303 *)inst;
    int    ev     = 0;

    (void)in;
    (void)numIn;
    (void)transport;

    if ((out == NULL) || (numOut == 0u)) {
        s->eventCount = 0;
        return;
    }
    read_knobs(s);
    float  target = OUT_SCALE * a_law(norm(s, kVolume)) * synthlib_headroom_gain(synthlib_headroom_step(norm(s, kHeadroom)));

    for (uint32_t i = 0; i < frames; i++) {
        while ((ev < s->eventCount) && (s->event[ev].offset <= i)) {
            if (s->event[ev].on) {
                key_on(s, s->event[ev].note, s->event[ev].velocity);
            } else {
                key_off(s, s->event[ev].note);
            }
            ev++;
        }
        float y;

        if (s->oversample == 2) {
            float a = internal_sample(s);
            y = hb_decimate(&s->hb, a, internal_sample(s));
        } else {
            y = internal_sample(s);
        }
        s->gainNow += 0.001f * (target - s->gainNow);   // notes §4: Volume without zipper noise
        y          *= s->gainNow;
        y           = isfinite(y) ? y : 0.0f;
        out[0][i]   = y;

        if (numOut > 1u) {
            out[1][i] = y;
        }
    }

    while (ev < s->eventCount) {   // past the block's end: at its last sample
        if (s->event[ev].on) {
            key_on(s, s->event[ev].note, s->event[ev].velocity);
        } else {
            key_off(s, s->event[ev].note);
        }
        ev++;
    }
    s->eventCount = 0;
}

// ---- Parameters ------------------------------------------------------------------------------------------------

static void a303_set_param(void * inst, uint32_t id, double normalized) {
    if (id < kParamCount) {
        atomic_store(&((t303 *)inst)->value[id], (normalized < 0.0) ? 0.0 : ((normalized > 1.0) ? 1.0 : normalized));
    }
}

static double a303_get_param(void * inst, uint32_t id) {
    return (id < kParamCount) ? atomic_load(&((t303 *)inst)->value[id]) : 0.0;
}

static bool param_text(uint32_t id, double n, char * out, size_t len) {
    double p = gParams[(id < kParamCount) ? id : 0].plainMin + n * (gParams[(id < kParamCount) ? id : 0].plainMax - gParams[(id < kParamCount) ? id : 0].plainMin);

    switch (id) {
        case kWaveform:
            snprintf(out, len, "%s", kWaveNames[(n >= 0.5) ? 1 : 0]);
            return true;

        case kHeadroom:
            snprintf(out, len, "%s", kHeadroomNames[synthlib_headroom_step(n)]);
            return true;

        case kTuning:
            snprintf(out, len, "%+.1f st", p);
            return true;

        case kBendRange:
            snprintf(out, len, "%.0f st", p);
            return true;

        case kSoftAttack:

            if (p < 0.05) {
                snprintf(out, len, "Off");
            } else {
                snprintf(out, len, "%.1f ms", p);
            }
            return true;

        case kVolume:

            if (n <= 0.0) {
                snprintf(out, len, "-inf dB");
            } else {
                snprintf(out, len, "%.1f dB", 20.0 * log10(a_law(n)));
            }
            return true;

        case kCutoff:
        case kResonance:
        case kEnvMod:
        case kDecay:
        case kAccent:
            snprintf(out, len, "%.1f", p);
            return true;

        default:
            return false;
    }
}

static bool a303_param_text(const tSynthLibPluginDesc * desc, void * inst, uint32_t id, double normalized, char * out, size_t len) {
    (void)desc;
    (void)inst;
    return param_text(id, normalized, out, len);
}

static bool a303_panel_units(uint32_t id, const double * values, char * out, size_t len) {
    return param_text(id, values[id], out, len);
}

#define A303_STATE_MAGIC    "A3S1"   // the parameters are the whole state; the wrapper saves them

static size_t a303_get_state(void * inst, void * out, size_t len) {
    (void)inst;

    if ((out != NULL) && (len >= 4)) {
        memcpy(out, A303_STATE_MAGIC, 4);
    }
    return 4;
}

static void a303_set_state(void * inst, const void * data, size_t len) {
    (void)inst;
    (void)data;
    (void)len;
}

// ---- The editor - notes §5 -------------------------------------------------------------------------------------

#define COUNT(a)           ((uint32_t)(sizeof(a) / sizeof((a)[0])))
#define KNOB(id, label)    {id, label, eSynthLibControlDial, 100, 0.0, 0.1, "%.1f", NULL, {0, 0, 0}}

static const tSynthLibControl    kVcoControls[]    = {
    {kTuning,   "Tuning", eSynthLibControlDial,   240, -12.0, 0.1, "%+.1f st", NULL,       {0, 0, 0}},
    {kWaveform, "Wave",   eSynthLibControlChoice,   1,   0.0, 1.0, NULL,       kWaveNames, {0, 0, 0}},
};
static const tSynthLibControl    kVcfControls[]    = {
    KNOB(kCutoff, "Cutoff"), KNOB(kResonance, "Reso"), KNOB(kEnvMod, "Env Mod"), KNOB(kDecay, "Decay"), KNOB(kAccent, "Accent"),
};
static const tSynthLibControl    kExtraControls[]  = { // ours, not the panel's
    {kSoftAttack, "Soft Atk", eSynthLibControlDial, 200, 0.0, 0.1, "%.1f ms", NULL, {0, 0, 0}},
    {kBendRange,  "Bend",     eSynthLibControlDial,  12, 0.0, 1.0, "%.0f st", NULL, {0, 0, 0}},
};
static const tSynthLibControl    kPluginControls[] = {
    {kHeadroom, "Headroom", eSynthLibControlDial, 7, 0.0, 1.0, NULL, kHeadroomNames, {0, 0, 0}},
};
static const tSynthLibControl    kOutputControls[] = {
    KNOB(kVolume, "Volume"),
};

#define COLOUR_VCO      {0.95, 0.80, 0.35}
#define COLOUR_VCF      {0.90, 0.60, 0.30}
#define COLOUR_EXTRA    {0.75, 0.55, 0.90}

static const tSynthLibSection    kSections[]       = { // notes §5: the panel's order, Volume last
    {"VCO",     COLOUR_VCO,         kVcoControls,    COUNT(kVcoControls),    false, {0, 0, 0}, NULL},
    {"VCF",     COLOUR_VCF,         kVcfControls,    COUNT(kVcfControls),    false, {0, 0, 0}, NULL},
    {"EXTRAS",  COLOUR_EXTRA,       kExtraControls,  COUNT(kExtraControls),  true,  {0, 0, 0}, NULL},
    {"PLUG-IN", RGB_SECTION_PLUGIN, kPluginControls, COUNT(kPluginControls), false, {0, 0, 0}, NULL},
    {"OUTPUT",  RGB_SECTION_OUTPUT, kOutputControls, COUNT(kOutputControls), false, {0, 0, 0}, NULL},
};

#define A303_CANVAS_W    (460.0)
#define A303_CANVAS_H    (330.0)

#if defined (_WIN32)
#define FONT_PATH        alike_font_path()
#elif defined (__linux__)
#define FONT_PATH        alike_font_path()
#else
#define FONT_PATH        "/System/Library/Fonts/Supplemental/Arial.ttf"
#endif

static void a303_update_tick(void) {
    SYNTHLIB_UPDATE_TICK("303Alike", "chrispurusha/AllAlike");
}

static const tSynthLibPanelUi    gPanelUi = {
    .product      = "303Alike",
    .canvasWidth  = A303_CANVAS_W,
    .sections     = kSections,
    .sectionCount = COUNT(kSections),
    .paramCount   = kParamCount,
    .menuBar      = gA303MenuBar,
    .tick         = a303_update_tick,
    .hooks        = {.units = a303_panel_units},
};

static void a303_panel_init(void) {
    synthlib_panel_ui_init(&gPanelUi, FONT_PATH);

    for (uint32_t i = 0; i < kParamCount; i++) {
        synthlib_panel_ui_set_default(gParams[i].id, gParams[i].defaultNormalized);
    }
}

static const tSynthLibPanel      gPanel   = {
    .canvasWidth  = A303_CANVAS_W,
    .init         = a303_panel_init,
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

static void * a303_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height) {
    (void)desc;
    return synthlib_panel_view_create(&gPanel, inst, width, height);
}

// ---- The plug-in ------------------------------------------------------------------------------------------------

static const tSynthLibBus        gOutputs[1] = {{"Out", 2, false, true}};

static const tSynthLibPluginDesc gDescriptor = {
    .name               = "303Alike",
    .vendor             = "Chris Purusha",
    .url                = "",
    .email              = "",
    .version            = A303_VERSION_STRING,

    .isInstrument       = true,
    .vst3SubCategory    = "Instrument|Synth",
    .inputs             = NULL,
    .numInputs          =                             0,
    .outputs            = gOutputs,
    .numOutputs         =                             1,

    .vst3ProcessorUid   = gProcessorUid,
    .vst3ControllerUid  = gControllerUid,
    .auType             = A303_AU_TYPE,
    .auSubType          = A303_AU_SUBTYPE,
    .auManufacturer     = A303_AU_MANUFACTURER,
    .auVersion          = A303_AU_VERSION,
    .auBundleId         = A303_AU_BUNDLE_ID,

    .params             = gParams,
    .numParams          = kParamCount,

    .editorDefaultWidth = A303_CANVAS_W,
    .editorMinWidth     = A303_CANVAS_W * 0.75,
    .editorMaxWidth     = A303_CANVAS_W * 2.0,
    .editorAspect       = A303_CANVAS_W / A303_CANVAS_H,

    .cb                 = {
        .create         = a303_create,
        .destroy        = a303_destroy,
        .prepare        = a303_prepare,
        .reset          = a303_reset,
        .latencySamples = a303_latency,
        .process        = a303_process,
        .noteOn         = a303_note_on,
        .noteOff        = a303_note_off,
        .setParam       = a303_set_param,
        .getParam       = a303_get_param,
        .paramText      = a303_param_text,
        .getState       = a303_get_state,
        .setState       = a303_set_state,
        .createView     = a303_create_view,
    }
};

static const tSynthLibPluginSet  gSet = {
    .variants = &gDescriptor,
    .count    = 1
};

static const tSynthLibPluginSet * plugin_variants(void) {
    return &gSet;
}

#ifndef A303_NO_REGISTER
SYNTHLIB_PLUGIN_REGISTER(plugin_variants, "x303alike")
#endif
