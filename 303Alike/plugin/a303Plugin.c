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
#include <time.h>

#include "synthlibPlugin.h"
#include "halfband.h"
#include "synthlibDefs.h"
#include "synthlibHeadroom.h"
#include "synthlibLevels.h"
#include "synthlibPresets.h"
#include "synthlibPresetBar.h"
#include "synthlibPanelView.h"
#include "synthlibPanelUi.h"
#include "synthlibUpdate.h"
#include "a303Menu.h"
#include "monoSeq.h"
#include "monoRand.h"
#include "monoSeqTab.h"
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
#define A303_STATE_MAGIC        "A3S2"     // notes §8: the pattern; the wrapper saves the parameters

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
    kProgram,                                   // notes §7: a host's program change
    kSeqFirst,                                  // notes §6: monoSeq.h's eMseqP*, in its order
    kRandFirst  = kSeqFirst + eMseqParams,      // monoRand.h's eMrand*
    kPart0      = kRandFirst + eMrandParams,    // notes §9: tb303Circuit.h's parts
    kParamCount = kPart0 + eTbcParts
};

#define LIST    SYNTHLIB_PARAM_LIST
#define SEQ(k)        (kSeqFirst + (k))
#define RAND(k)       (kRandFirst + (k))
#define PART(i, t)    {kPart0 + (i), "Part " t, t, eSynthLibUnitGeneric, 0.0, 1.0, 0.5, 200, SYNTHLIB_MIDI_NONE, 0}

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
    {
        kProgram, "Program", "Program", eSynthLibUnitGeneric, 0.0, 127.0, 0.0, 127, SYNTHLIB_MIDI_NONE,
        SYNTHLIB_PARAM_PROGRAM | SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE
    },
    MSEQ_PARAM_ROWS(kSeqFirst),
    MRAND_PARAM_ROWS(kRandFirst),
    PART(eTbcC35, "C35"), PART(eTbcR93, "R93"), PART(eTbcC18, "C18"), PART(eTbcC19, "C19"), PART(eTbcC24, "C24"),
    PART(eTbcC26, "C26"), PART(eTbcC25, "C25"), PART(eTbcVr4, "VR4"), PART(eTbcC62, "C62"), PART(eTbcR138, "R138"),
    PART(eTbcVr6, "VR6"), PART(eTbcC13, "C13"), PART(eTbcR46, "R46"), PART(eTbcC42, "C42"), PART(eTbcR123, "R123"),
};

_Static_assert(eTbcParts == 15, "a parameter for each of the circuit's parts");

static const char *const    kWaveNames[2]     = {"Saw", "Square"};
static const char *const    kHeadroomNames[8] = {"0 DB", "-3 DB", "-6 DB", "-9 DB", "-12 DB", "-18 DB", "-24 DB", "-30 DB"};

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
    int            lowLeft;            // internal samples the gate is held low before rising again
    float          gainNow;
    double         partNow[eTbcParts]; // notes §9: the values the circuit has, -1 not yet given
    tSlLevels      levels;             // notes §10
    atomic_int     presetSlot;         // notes §7: 1-based, 0 none
    atomic_int     patternSlot;
    atomic_int     recall;             // a program change's slot + 1, 0 none
    tMseqPlug      sp;                 // notes §6
    tMrand         rand;               // the editor's
} t303;

static double plain(const t303 * s, int id) {
    return gParams[id].plainMin + atomic_load(&s->value[id]) * (gParams[id].plainMax - gParams[id].plainMin);
}

static double norm(const t303 * s, int id) {
    return atomic_load(&s->value[id]);
}

static double part_value(int i, double n) {   // notes §9: the board's value, x1/4 to x4 across the dial
    return tb303c_board((eTbcPart)i) * pow(4.0, 2.0 * n - 1.0);
}

static void apply_parts(t303 * s) {
    for (int i = 0; i < eTbcParts; i++) {
        double n = norm(s, kPart0 + i);

        if (n != s->partNow[i]) {
            s->partNow[i] = n;
            tb303c_part(&s->circuit, (eTbcPart)i, part_value(i, n));
        }
    }
}

static void set_rate(t303 * s, double rate) {
    s->hostRate   = rate;
    s->oversample = (rate < 80000.0) ? 2 : 1;
    tb303c_init(&s->circuit, rate * s->oversample);
    hb_reset(&s->hb);
    s->heldCount  = 0;
    s->in.gate    = 0.0f;
    s->lowLeft    = 0;

    for (int i = 0; i < eTbcParts; i++) {   // the circuit starts at the board's: give it the dials' again
        s->partNow[i] = -1.0;
    }

    apply_parts(s);
    sllv_init(&s->levels, rate);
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
    apply_parts(s);
}

static void play_note(t303 * s, uint8_t note, bool accent, bool slide) {   // notes §2
    s->in.cv       = (float)(4.75 + (note - 69) / 12.0);
    s->in.accentOn = accent ? 1.0f : 0.0f;
    s->in.slide    = slide ? 1.0f : 0.0f;

    if (!slide && (s->in.gate > 0.5f)) {
        s->lowLeft = (int)ceil(RETRIGGER_S * s->hostRate * s->oversample);
    }
    s->in.gate     = 1.0f;
    sllv_note(&s->levels, note, true);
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
    play_note(s, note, velocity >= ACCENT_VELOCITY, legato);
}

static void key_off(t303 * s, uint8_t note) {
    for (int i = 0; i < s->heldCount; i++) {
        if (s->held[i] == note) {
            bool last = (i == s->heldCount - 1);

            memmove(&s->held[i], &s->held[i + 1], (size_t)(s->heldCount - i - 1));
            s->heldCount--;
            sllv_note(&s->levels, note, false);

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

static void seq_event(t303 * s, const tMseqEvent * e) {   // notes §6: a step, through the voice's own accent and slide
    if (e->on) {
        play_note(s, e->note, e->accent != 0, e->slide != 0);
    } else {
        s->in.gate = 0.0f;
        sllv_note(&s->levels, e->note, false);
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

// ---- Presets - notes §7 ----------------------------------------------------------------------------------------

static const uint32_t kSoundIds[]   = {
    kTuning,     kWaveform,   kCutoff,     kResonance,  kEnvMod,     kDecay,     kAccent,    kVolume,    kSoftAttack, kBendRange,
    kPart0,      kPart0 + 1,  kPart0 + 2,  kPart0 + 3,  kPart0 + 4,  kPart0 + 5, kPart0 + 6, kPart0 + 7, kPart0 + 8,  kPart0 + 9,
    kPart0 + 10, kPart0 + 11, kPart0 + 12, kPart0 + 13, kPart0 + 14,
};
static const uint32_t kPatternIds[] = {
    SEQ(eMseqPStep),        SEQ(eMseqPSwing),       SEQ(eMseqPMode),         SEQ(eMseqPTranspose),    RAND(eMrandRoot),
    RAND(eMrandLow),        RAND(eMrandHigh),       RAND(eMrandScale0),      RAND(eMrandScale0 + 1),  RAND(eMrandScale0 + 2),
    RAND(eMrandScale0 + 3), RAND(eMrandScale0 + 4), RAND(eMrandScale0 + 5),  RAND(eMrandScale0 + 6),  RAND(eMrandScale0 + 7),
    RAND(eMrandScale0 + 8), RAND(eMrandScale0 + 9), RAND(eMrandScale0 + 10), RAND(eMrandScale0 + 11),
};

static void pattern_clear(void * extra) {
    mseq_pattern_clear(extra);
}

static bool pattern_read(void * extra, const char * line) {
    return mseq_pattern_read_line(extra, line);
}

static void pattern_write(const void * extra, FILE * f) {
    mseq_pattern_write(extra, f);
}

#define COUNT(a)    ((uint32_t)(sizeof(a) / sizeof((a)[0])))

static const tSlpDesc gSounds   = {
    "303Alike", "Presets.txt", "Preset", gParams, kParamCount, kSoundIds, COUNT(kSoundIds), NULL, 0, 0, NULL, NULL, NULL
};
static const tSlpDesc gPatterns = {
    "303Alike",    "Pattern Presets.txt", "Pattern", gParams, kParamCount, kPatternIds, COUNT(kPatternIds), NULL, 0, sizeof(tMseqPattern),
    pattern_clear, pattern_read,          pattern_write
};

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
    mseqp_init(&s->sp);
    mrand_init(&s->rand, (uint64_t)(uintptr_t)s ^ (uint64_t)time(NULL));
    slp_join(&gSounds);
    slp_join(&gPatterns);
    return s;
}

static void a303_destroy(void * inst) {
    t303 * s = (t303 *)inst;

    slp_leave(&gSounds);
    slp_leave(&gPatterns);
    mseqp_free(&s->sp);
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
    mseqp_reset(&s->sp);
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

static void a303_set_param(void * inst, uint32_t id, double normalized);

static void recall_program(t303 * s) {   // notes §7: on the audio thread, the lock only tried
    int recall = atomic_load(&s->recall);

    if (recall > 0) {
        double now[kParamCount];

        for (int i = 0; i < kParamCount; i++) {
            now[i] = norm(s, i);
        }

        if (slp_recall(&gSounds, recall - 1, s, a303_set_param, now)) {
            atomic_store(&s->recall, 0);
            atomic_store(&s->presetSlot, recall);
        }
    }
}

static void run_sequencer(t303 * s, uint32_t frames, const tSynthLibTransport * transport) {   // notes §6
    tMseqKnobs k;
    int        keys = (norm(s, SEQ(eMseqPKeys)) >= 0.5) ? eMseqKeysTranspose : eMseqKeysPlay;
    bool       ctrl = norm(s, SEQ(eMseqPControl)) >= 0.5;
    int        root = (int)lround(norm(s, RAND(eMrandRoot)) * 127.0);

    mseq_knobs_from(&k, norm(s, SEQ(eMseqPStep)), norm(s, SEQ(eMseqPSwing)), norm(s, SEQ(eMseqPMode)), norm(s, SEQ(eMseqPTranspose)));
    mseqp_begin(&s->sp, &k, transport, s->hostRate, frames, norm(s, SEQ(eMseqPSync)) >= 0.5, keys);

    for (int e = 0; e < s->eventCount; e++) {   // a key the sequencer takes plays nothing
        tEvent * ev = &s->event[e];

        if (mseqp_key(&s->sp, ev->note, ev->on, (ev->offset < frames) ? ev->offset : frames - 1, keys, ctrl, root)) {
            ev->note = 0xFF;
        }
    }

    mseqp_end(&s->sp, frames);
}

static void key_event(t303 * s, const tEvent * e) {
    if (e->note == 0xFF) {
        return;
    }

    if (e->on) {
        key_on(s, e->note, e->velocity);
    } else {
        key_off(s, e->note);
    }
}

static void a303_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                         uint32_t frames, const tSynthLibTransport * transport) {
    t303 *             s      = (t303 *)inst;
    int                ev = 0, sv = 0;
    const tMseqEvent * seq;

    (void)in;
    (void)numIn;

    if ((out == NULL) || (numOut == 0u) || (frames == 0u)) {
        s->eventCount = 0;
        return;
    }
    recall_program(s);
    read_knobs(s);
    run_sequencer(s, frames, transport);
    seq = s->sp.seq.ev;
    float              target = OUT_SCALE * a_law(norm(s, kVolume)) * synthlib_headroom_gain(synthlib_headroom_step(norm(s, kHeadroom)));

    for (uint32_t i = 0; i < frames; i++) {
        while ((sv < s->sp.seq.evCount) && (seq[sv].offset <= i)) {
            seq_event(s, &seq[sv++]);
        }

        while ((ev < s->eventCount) && (s->event[ev].offset <= i)) {
            key_event(s, &s->event[ev++]);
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

    while (sv < s->sp.seq.evCount) {
        seq_event(s, &seq[sv++]);
    }

    while (ev < s->eventCount) {   // past the block's end: at its last sample
        key_event(s, &s->event[ev++]);
    }
    s->eventCount = 0;
    sllv_write(&s->levels, out[0], (numOut > 1u) ? out[1] : out[0], frames);   // notes §10: the main output
}

// ---- Parameters ------------------------------------------------------------------------------------------------

static void a303_set_param(void * inst, uint32_t id, double normalized) {
    t303 * s = (t303 *)inst;

    if (id >= kParamCount) {
        return;
    }
    normalized = (normalized < 0.0) ? 0.0 : ((normalized > 1.0) ? 1.0 : normalized);

    if ((id == kProgram) && (normalized != atomic_load(&s->value[kProgram]))) {   // notes §7: a change, not a re-send
        atomic_store(&s->recall, (int)lround(normalized * 127.0) + 1);
    }
    atomic_store(&s->value[id], normalized);
}

static double a303_get_param(void * inst, uint32_t id) {
    return (id < kParamCount) ? atomic_load(&((t303 *)inst)->value[id]) : 0.0;
}

static bool part_text(uint32_t id, double n, char * out, size_t len) {   // notes §9: in farads or ohms
    int          i    = (int)(id - kPart0);
    double       x    = part_value(i, n);
    const char * name = tb303c_part_name((eTbcPart)i);

    if (name[0] == 'C') {
        if (x < 1e-6) {
            snprintf(out, len, "%.3g nF", x * 1e9);
        } else {
            snprintf(out, len, "%.3g uF", x * 1e6);
        }
    } else if (x >= 1e6) {
        snprintf(out, len, "%.3g Mohm", x * 1e-6);
    } else {
        snprintf(out, len, "%.3g kohm", x * 1e-3);
    }
    return true;
}

static bool param_text(uint32_t id, double n, char * out, size_t len) {
    double p;

    if (id >= kParamCount) {
        return false;
    }

    if ((id >= kSeqFirst) && (id < kRandFirst)) {
        return mseq_param_text((int)(id - kSeqFirst), n, out, len);
    }

    if ((id >= kRandFirst) && (id < kPart0)) {
        return mrand_param_text((int)(id - kRandFirst), n, out, len);
    }

    if (id >= kPart0) {
        return part_text(id, n, out, len);
    }
    p = gParams[id].plainMin + n * (gParams[id].plainMax - gParams[id].plainMin);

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

        case kProgram:
            snprintf(out, len, "%.0f", p + 1.0);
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

static size_t a303_get_state(void * inst, void * out, size_t len) {   // notes §8
    return mseqp_get_state(&((t303 *)inst)->sp, A303_STATE_MAGIC, out, len);
}

static void a303_set_state(void * inst, const void * data, size_t len) {
    t303 * s = (t303 *)inst;

    atomic_store(&s->presetSlot, 0);   // notes §7: a saved state may be anything
    atomic_store(&s->patternSlot, 0);
    mseqp_set_state(&s->sp, A303_STATE_MAGIC, data, len);
}

// ---- The editor - notes §5 -------------------------------------------------------------------------------------

#define KNOB(id, label)             {id, label, eSynthLibControlDial, 100, 0.0, 0.1, "%.1f", NULL, {0, 0, 0}}
#define CHOICE(id, label, names)    {id, label, eSynthLibControlChoice, (int32_t)(COUNT(names) - 1), 0.0, 1.0, NULL, names, {0, 0, 0}}
#define AMOUNT(id, label)           {id, label, eSynthLibControlDial, 100, 0.0, 1.0, "%.0f %%", NULL, {0, 0, 0}}
#define NOTE(id, label)             {id, label, eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}}
#define PART_DIAL(i, label)         {kPart0 + (i), label, eSynthLibControlDial, 200, 0.0, 1.0, NULL, NULL, {0, 0, 0}}
#define GAP    {0, "", eSynthLibControlGap, 0, 0.0, 1.0, NULL, NULL, {0, 0, 0}}

static const tSynthLibControl kVcoControls[]    = {
    {kTuning,   "Tuning", eSynthLibControlDial,   240, -12.0, 0.1, "%+.1f st", NULL,       {0, 0, 0}},
    {kWaveform, "Wave",   eSynthLibControlChoice,   1,   0.0, 1.0, NULL,       kWaveNames, {0, 0, 0}},
};
static const tSynthLibControl kVcfControls[]    = {
    KNOB(kCutoff, "Cutoff"), KNOB(kResonance, "Reso"), KNOB(kEnvMod, "Env Mod"), KNOB(kDecay, "Decay"), KNOB(kAccent, "Accent"),
};
static const tSynthLibControl kExtraControls[]  = {    // ours, not the panel's
    {kSoftAttack, "Soft Atk", eSynthLibControlDial, 200, 0.0, 0.1, "%.1f ms", NULL, {0, 0, 0}},
    {kBendRange,  "Bend",     eSynthLibControlDial,  12, 0.0, 1.0, "%.0f st", NULL, {0, 0, 0}},
};
static const tSynthLibControl kPluginControls[] = {
    {kHeadroom, "Headroom", eSynthLibControlDial, 7, 0.0, 1.0, NULL, kHeadroomNames, {0, 0, 0}},
};
static const tSynthLibControl kOutputControls[] = {
    KNOB(kVolume, "Volume"),
};

static const tSynthLibControl kSeqControls[]    = {      // notes §6
    CHOICE(SEQ(eMseqPSync),    "Sync",      kMseqOffOn),
    CHOICE(SEQ(eMseqPStep),    "Step",      kMseqStepNames),
    {SEQ(eMseqPSwing),         "Swing",     eSynthLibControlDial,   25,  50.0, 1.0, "%.0f %%",  NULL, {0, 0, 0}},
    CHOICE(SEQ(eMseqPMode),    "Mode",      kMseqModeNames),
    CHOICE(SEQ(eMseqPKeys),    "Keys",      kMseqKeysNames),
    CHOICE(SEQ(eMseqPControl), "Ctrl Keys", kMseqOffOn),
    {SEQ(eMseqPTranspose),     "Transpose", eSynthLibControlDial,   48, -24.0, 1.0, "%+.0f st", NULL, {0, 0, 0}},
    {SEQ(eMseqPTranspose),     "",          eSynthLibControlCustom, 48, -24.0, 1.0, NULL,       NULL, {0, 0, 0}},
};
static const tSynthLibControl kScaleControls[]  = {
    NOTE(RAND(eMrandRoot), "Root"),  NOTE(RAND(eMrandLow),   "Low Key"), NOTE(RAND(eMrandHigh), "High Key"),
    {RAND(eMrandScale0),   "Preset", eSynthLibControlCustom,          1,                   0.0,         1.0,NULL,NULL, {0, 0, 0}},
};
static const tSynthLibControl kRandControls[]   = {
    AMOUNT(RAND(eMrandDensity), "Density"), AMOUNT(RAND(eMrandAccent), "Accent"), AMOUNT(RAND(eMrandSlide),  "Slide"),
    AMOUNT(RAND(eMrandTie),     "Ties"),    AMOUNT(RAND(eMrandOctave), "Octave"), AMOUNT(RAND(eMrandSpread), "Spread"),
};
static const tSynthLibControl kPartsControls[]  = {
    CHOICE(RAND(eMrandUsePitch),  "Pitch",  kMseqOffOn), CHOICE(RAND(eMrandUseGate),  "Gate",  kMseqOffOn),
    CHOICE(RAND(eMrandUseAccent), "Accent", kMseqOffOn), CHOICE(RAND(eMrandUseSlide), "Slide", kMseqOffOn),
};
static const tSynthLibControl kKeysControls[]   = {GAP, GAP, GAP, GAP};      // the scale's keyboard, drawn by monoSeqTab

static const tSynthLibControl kBoardControls[]  = {
    {kPart0, "Parts", eSynthLibControlCustom, 1, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tSynthLibControl kSlideParts[]     = {PART_DIAL(eTbcC35, "C35"), PART_DIAL(eTbcR93, "R93")};
static const tSynthLibControl kLadderParts[]    = {
    PART_DIAL(eTbcC18, "C18"), PART_DIAL(eTbcC19, "C19"), PART_DIAL(eTbcC24, "C24"), PART_DIAL(eTbcC26, "C26"),
    PART_DIAL(eTbcC25, "C25"), PART_DIAL(eTbcVr4, "VR4"),
};
static const tSynthLibControl kMegParts[]       = {PART_DIAL(eTbcC62, "C62"), PART_DIAL(eTbcR138, "R138"), PART_DIAL(eTbcVr6, "VR6")};
static const tSynthLibControl kAccentParts[]    = {PART_DIAL(eTbcC13, "C13"), PART_DIAL(eTbcR46, "R46")};
static const tSynthLibControl kVcaParts[]       = {PART_DIAL(eTbcC42, "C42"), PART_DIAL(eTbcR123, "R123")};

#define COLOUR_VCO      {0.95, 0.80, 0.35}
#define COLOUR_VCF      {0.90, 0.60, 0.30}
#define COLOUR_EXTRA    {0.75, 0.55, 0.90}
#define COLOUR_SEQ      {0.55, 0.85, 0.55}
#define COLOUR_RAND     {0.90, 0.45, 0.35}
#define COLOUR_KEYS     {0.95, 0.80, 0.35}
#define DIM_VCO         {0.57, 0.48, 0.21}   // notes §9: the panel's colours x 0.6
#define DIM_VCF         {0.54, 0.36, 0.18}
#define DIM_VCA         {0.51, 0.42, 0.27}
#define DIM_EXTRA       {0.45, 0.33, 0.54}

static const tSynthLibSection kMainPage[]       = {    // notes §5: the panel's order, Volume last
    {"VCO",     COLOUR_VCO,         kVcoControls,    COUNT(kVcoControls),    false, {0, 0, 0}, NULL},
    {"VCF",     COLOUR_VCF,         kVcfControls,    COUNT(kVcfControls),    false, {0, 0, 0}, NULL},
    {"EXTRAS",  COLOUR_EXTRA,       kExtraControls,  COUNT(kExtraControls),  false, {0, 0, 0}, NULL},
    {"PLUG-IN", RGB_SECTION_PLUGIN, kPluginControls, COUNT(kPluginControls), true,  {0, 0, 0}, NULL},
    {"OUTPUT",  RGB_SECTION_OUTPUT, kOutputControls, COUNT(kOutputControls), false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kSeqPage[]        = {    // notes §6
    {"SEQUENCER",   COLOUR_SEQ,  kSeqControls,   COUNT(kSeqControls),   false, {0, 0, 0}, NULL},
    {"SCALE",       COLOUR_KEYS, kScaleControls, COUNT(kScaleControls), false, {0, 0, 0}, NULL},
    {"RANDOMIZER",  COLOUR_RAND, kRandControls,  COUNT(kRandControls),  true,  {0, 0, 0}, NULL},
    {"RANDOMIZES",  COLOUR_RAND, kPartsControls, COUNT(kPartsControls), false, {0, 0, 0}, NULL},
    {"SCALE NOTES", COLOUR_KEYS, kKeysControls,  COUNT(kKeysControls),  false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kCircuitPage[]    = {    // notes §9: the signal's order
    {"BOARD",               DIM_EXTRA, kBoardControls, COUNT(kBoardControls), false, {0, 0, 0}, NULL},
    {"SLIDE",               DIM_VCO,   kSlideParts,    COUNT(kSlideParts),    false, {0, 0, 0}, NULL},
    {"VCF: LADDER",         DIM_VCF,   kLadderParts,   COUNT(kLadderParts),   false, {0, 0, 0}, NULL},
    {"VCF: ENVELOPE (MEG)", DIM_VCF,   kMegParts,      COUNT(kMegParts),      true,  {0, 0, 0}, NULL},
    {"ACCENT SWEEP",        DIM_VCF,   kAccentParts,   COUNT(kAccentParts),   false, {0, 0, 0}, NULL},
    {"VCA: ENVELOPE",       DIM_VCA,   kVcaParts,      COUNT(kVcaParts),      false, {0, 0, 0}, NULL},
};
static const tSynthLibPage    kPages[]          = {
    {"303",     kMainPage,    COUNT(kMainPage)   },
    {"SEQ",     kSeqPage,     COUNT(kSeqPage)    },
    {"CIRCUIT", kCircuitPage, COUNT(kCircuitPage)},
};

#define SEQ_PAGE         (1)     // kPages' SEQ
#define A303_CANVAS_W    (900.0)
#define A303_CANVAS_H    (532.0) // the title, the preset rows, the tabs, two rows of controls and SEQ's pattern
#define TAB_Y            (58.0)
#define PAGE_Y           (90.0)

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

// The preset bar - notes §7

static const tSlpDesc * bar_list(void * user) {   // the first row: the sounds
    (void)user;
    return &gSounds;
}

static const tSlpDesc * bar_second(void * user) {   // the second: the patterns
    (void)user;
    return &gPatterns;
}

static int bar_current(void * user, const tSlpDesc * d) {
    t303 * s = (t303 *)user;

    return atomic_load((d == &gPatterns) ? &s->patternSlot : &s->presetSlot);
}

static void bar_set_current(void * user, const tSlpDesc * d, int slot) {
    t303 * s = (t303 *)user;

    atomic_store((d == &gPatterns) ? &s->patternSlot : &s->presetSlot, slot);
}

static void bar_read_extra(void * user, const tSlpDesc * d, void * extra) {
    (void)d;
    memcpy(extra, mseqp_lock(&((t303 *)user)->sp), sizeof(tMseqPattern));
    mseqp_unlock(&((t303 *)user)->sp, false);
}

static void bar_write_extra(void * user, const tSlpDesc * d, const void * extra) {
    (void)d;
    memcpy(mseqp_lock(&((t303 *)user)->sp), extra, sizeof(tMseqPattern));
    mseqp_unlock(&((t303 *)user)->sp, true);
}

static const tSlpBarHost kBar = {bar_list, bar_current, bar_set_current, bar_read_extra, bar_write_extra, bar_second, 0.0};

// The sequencer's tab - notes §6

static tMseqPlug * tab_seq(void * user) {
    return &((t303 *)user)->sp;
}

static tMrand * tab_rand(void * user) {
    return &((t303 *)user)->rand;
}

static void tab_knobs(void * user, tMseqKnobs * k) {
    const double * v = synthlib_panel_ui_values();

    (void)user;
    mseq_knobs_from(k, v[SEQ(eMseqPStep)], v[SEQ(eMseqPSwing)], v[SEQ(eMseqPMode)], v[SEQ(eMseqPTranspose)]);
}

static const tMseqTab    kTab = {
    SEQ_PAGE, A303_CANVAS_W, "303Alike", kRandFirst, SEQ(eMseqPTranspose), kKeysControls, tab_seq, tab_rand, tab_knobs
};

static void draw_before(void * user) {   // notes §10
    sllv_draw(&((t303 *)user)->levels, "303Alike", A303_CANVAS_W);
    slpb_draw(user);
}

static bool press_top(void * user, tCoord at) {
    return slpb_press(user, at) || mseqt_press(user, at);
}

static bool release_top(void * user, const void * held, tCoord at) {
    return slpb_release(user, held, at) || mseqt_release(user, held, at);
}

#define RESET_H    (14.0)

static tRectangle reset_rect(double x, double w, tRectangle dial) {
    return (tRectangle){{
                            x, dial.coord.y + (dial.size.h / 2.0) - (RESET_H / 2.0)
                        }, {
                            w - 12.0, RESET_H
                        }
    };
}

static void draw_control(void * user, const tSynthLibControl * c, double x, double w, tRectangle dial, tRgb colour) {
    if (!mseqt_draw_control(user, c, x, w, dial, colour) && (c->paramId == kPart0) && (c->kind == eSynthLibControlCustom)) {   // notes §9: BOARD
        synthlib_panel_ui_fitted_button(reset_rect(x, w, dial), "BOARD", colour, (tRgb){0.0, 0.0, 0.0});
    }
}

static bool release_control(void * user, const tSynthLibControl * c, double x, double w, tRectangle dial, tCoord at) {
    tRectangle r = reset_rect(x, w, dial);

    if (mseqt_release_control(user, c, x, w, dial, at)) {
        return true;
    }

    if (  (c->paramId != kPart0) || (c->kind != eSynthLibControlCustom) || (at.x < r.coord.x) || (at.x > r.coord.x + r.size.w)
       || (at.y < r.coord.y) || (at.y > r.coord.y + r.size.h)) {
        return false;
    }

    for (uint32_t id = kPart0; id < kParamCount; id++) {   // every part to the board's
        synthlib_panel_ui_edit(user, id, 0.5);
    }

    return true;
}

static const tSynthLibPanelUi gPanelUi = {
    .product     = "303Alike",
    .canvasWidth = A303_CANVAS_W,
    .tabsTop     = TAB_Y,
    .sectionsTop = PAGE_Y,
    .paramCount  = kParamCount,
    .pages       = kPages,
    .pageCount   = COUNT(kPages),
    .menuBar     = gA303MenuBar,
    .tick        = a303_update_tick,
    .hooks       = {
        .units          = a303_panel_units,
        .drawBefore     = draw_before,
        .drawHeading    = mseqt_heading,
        .drawAfter      = mseqt_draw,
        .press          = press_top,
        .release        = release_top,
        .key            = slpb_key,
        .drawControl    = draw_control,
        .pressControl   = mseqt_press_control,
        .releaseControl = release_control,
    },
};

static void a303_panel_init(void) {
    synthlib_panel_ui_init(&gPanelUi, FONT_PATH);
    slpb_init(&kBar);
    mseqt_init(&kTab);

    for (uint32_t i = 0; i < kParamCount; i++) {
        synthlib_panel_ui_set_default(gParams[i].id, gParams[i].defaultNormalized);
    }
}

static bool context_seq(void * user, double x, double y) {
    return mseqt_context(user, (tCoord){x, y});
}

static bool drag_seq(void * user, double x, double y, char * path, size_t len) {   // notes §6: the pattern as a clip
    int        slot = atomic_load(&((t303 *)user)->patternSlot);
    tSlpPreset p;

    if ((slot < 1) || (slp_get(&gPatterns, slot - 1, true, &p, NULL) == eSlpEmpty) || (p.name[0] == 0)) {
        snprintf(p.name, sizeof(p.name), "Pattern");
    }
    return mseqt_drag(user, (tCoord){x, y}, p.name, path, len);
}

static const tSynthLibPanel      gPanel = {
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
    .dragOut      = drag_seq,
    .contextPress = context_seq,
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
    .wantsMidiIn        = true,   // without it Live refuses an instrument: "no valid event input bus"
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
