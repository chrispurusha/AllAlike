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
#include "synthlibTails.h"
#include "synthlibSynthParts.h"
#include "synthlibPresets.h"
#include "synthlibPresetBar.h"
#include "synthlibPanelView.h"
#include "synthlibPanelUi.h"
#include "synthlibUpdate.h"
#include "synthlibKeyRing.h"
#include "a303FrontPanel.h"
#include "a303Help.h"
#include "a303Menu.h"
#include "a303Params.h"
#include "monoSeq.h"
#include "monoRand.h"
#include "monoSeqTab.h"
#include "tb303Circuit.h"
#include "fxDrive.h"
#include "fxDelay.h"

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

#define EVENTS_MAX              (512)           // notes in one block
#define KEYS_HELD               (16)
#define ACCENT_VELOCITY         (100)           // notes §2: a note this hard or harder is accented
#define RETRIGGER_S             (0.0005)        // notes §2: the gate's drop between notes that only touch
#define OUT_SCALE               (1.8f)          // notes §4
#define A303_STATE_MAGIC        "A3S2"          // notes §8: the pattern; the wrapper saves the parameters
#define A303_UNIT_MAGIC         "A3U1"          // notes §8, §14: the unit's seed, before the pattern
#define TM3_TRIM_K              (63.0)          // notes §12: TM3 as trimmed, kohm, on a 100k track
#define SMOOTH_CUTOFF_S         (0.03)          // notes §13
#define COND_CV_OCT             (25.0 / 1200.0) // notes §14: each at full Condition and a deviation of 1
#define COND_DRIFT_OCT          (8.0 / 1200.0)
#define COND_DRIFT_S            (8.0)
#define COND_FC_OCT             (0.25)
#define COND_RESO               (0.06)
#define COND_WIDTH              (0.08)
#define COND_NOISE              (1e-3)

static const uint8_t        gProcessorUid[16]    = {0x29, 0x77, 0x3B, 0xCC, 0x9A, 0x27, 0x43, 0x25, 0x98, 0xF4, 0xA9, 0xE3, 0x68, 0x0B, 0x77, 0x09};
static const uint8_t        gControllerUid[16]   = {0xEE, 0x2B, 0xC9, 0xC0, 0xB8, 0xF2, 0x43, 0x1C, 0x8E, 0x22, 0x41, 0x8E, 0x15, 0xE5, 0xDE, 0x50};

// ---- Parameters - ids are saved in projects; a new one goes at the end ----------------------------------------

#define LIST    SYNTHLIB_PARAM_LIST
#define SEQ(k)        (kSeqFirst + (k))
#define RAND(k)       (kRandFirst + (k))
#define PART(i, t)    {kPart0 + (i), "Part " t, t, eSynthLibUnitGeneric, 0.0, 1.0, 0.5, 200, SYNTHLIB_MIDI_NONE, 0}

static const tSynthLibParam gParams[kParamCount] = {
    {kTuning,     "Tuning",        "Tuning",   eSynthLibUnitSemitones,    -12.0,  12.0,                             0.5, 240, SYNTHLIB_MIDI_NONE,                                                    0},
    {kWaveform,   "Waveform",      "Wave",     eSynthLibUnitIndexed,        0.0,   1.0,                             0.0,   1, SYNTHLIB_MIDI_NONE,       LIST                                          },
    {kCutoff,     "Cutoff",        "Cutoff",   eSynthLibUnitGeneric,        0.0,  10.0,                             0.5,   0, SYNTHLIB_MIDI_NONE,                                                    0},
    {kResonance,  "Resonance",     "Reso",     eSynthLibUnitGeneric,        0.0,  10.0,                             0.5, 100, SYNTHLIB_MIDI_NONE,                                                    0},
    {kEnvMod,     "Env Mod",       "Env Mod",  eSynthLibUnitGeneric,        0.0,  10.0,                             0.5, 100, SYNTHLIB_MIDI_NONE,                                                    0},
    {kDecay,      "Decay",         "Decay",    eSynthLibUnitGeneric,        0.0,  10.0,                             0.5, 100, SYNTHLIB_MIDI_NONE,                                                    0},
    {kAccent,     "Accent",        "Accent",   eSynthLibUnitGeneric,        0.0,  10.0,                             0.5, 100, SYNTHLIB_MIDI_NONE,                                                    0},
    {kVolume,     "Volume",        "Volume",   eSynthLibUnitGeneric,        0.0,  10.0,                             0.9, 100, SYNTHLIB_MIDI_NONE,                                                    0},
    {kSoftAttack, "Soft Attack",   "Soft Atk", eSynthLibUnitMilliseconds,   0.0,  20.0,                             0.0, 200, SYNTHLIB_MIDI_NONE,                                                    0},
    {kBendRange,  "Bend Range",    "Bend",     eSynthLibUnitSemitones,      0.0,  12.0,                      2.0 / 12.0,  12, SYNTHLIB_MIDI_NONE,                                                    0},
    {kHeadroom,   "Headroom",      "Head",     eSynthLibUnitIndexed,        0.0,   7.0, SYNTHLIB_HEADROOM_DEFAULT / 7.0,   7, SYNTHLIB_MIDI_NONE,       LIST                                          },
    {kBend,       "Pitch Bend",    "Bend",     eSynthLibUnitGeneric,        0.0,   1.0,                             0.5,   0, SYNTHLIB_MIDI_PITCH_BEND, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE},
    {
        kProgram, "Program", "Program", eSynthLibUnitGeneric, 0.0, 127.0, 0.0, 127, SYNTHLIB_MIDI_NONE,
        SYNTHLIB_PARAM_PROGRAM | SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE
    },
    MSEQ_PARAM_ROWS(kSeqFirst),
    MRAND_PARAM_ROWS(kRandFirst),
    PART(eTbcC35, "C35"), PART(eTbcR93, "R93"), PART(eTbcC18, "C18"), PART(eTbcC19, "C19"), PART(eTbcC24, "C24"),
    PART(eTbcC26, "C26"), PART(eTbcC25, "C25"), PART(eTbcVr4, "VR4"), PART(eTbcC62, "C62"), PART(eTbcR138, "R138"),
    PART(eTbcVr6, "VR6"), PART(eTbcC13, "C13"), PART(eTbcR46, "R46"), PART(eTbcC42, "C42"), PART(eTbcR123, "R123"),
    {kMasterTune, "Master Tune",   "Master",   eSynthLibUnitHertz,        420.0, 460.0,                             0.5, 400, SYNTHLIB_MIDI_NONE,                                                    0},
    {kVcfTrim,    "VCF Trim",      "Trim",     eSynthLibUnitGeneric,        0.0, 100.0, TM3_TRIM_K / 100.0,              200, SYNTHLIB_MIDI_NONE,                                                    0},
    {kSmooth,     "Smooth Cutoff", "Smooth",   eSynthLibUnitIndexed,        0.0,   1.0,                             1.0,   1, SYNTHLIB_MIDI_NONE,       LIST                                          },
    {kCondition,  "Condition",     "Cond",     eSynthLibUnitPercent,        0.0, 100.0,                             0.0, 100, SYNTHLIB_MIDI_NONE,                                                    0},
    {kDriveType,  "Drive Type",    "Drv Type", eSynthLibUnitIndexed,        0.0,   5.0,                             0.0,   5, SYNTHLIB_MIDI_NONE,       LIST                                          },
    {kDriveTone,  "Drive Tone",    "Drv Tone", eSynthLibUnitGeneric,        0.0, 255.0,                   128.0 / 255.0, 255, SYNTHLIB_MIDI_NONE,                                                    0},
    {kDriveDepth, "Drive Depth",   "Drv Dep",  eSynthLibUnitGeneric,        0.0, 255.0,                             0.0, 255, SYNTHLIB_MIDI_NONE,                                                    0},
    {kDelayType,  "Delay Type",    "Dly Type", eSynthLibUnitIndexed,        0.0,   5.0,                             0.0,   5, SYNTHLIB_MIDI_NONE,       LIST                                          },
    {kDelayTime,  "Delay Time",    "Dly Time", eSynthLibUnitGeneric,        0.0, 255.0,                   128.0 / 255.0, 255, SYNTHLIB_MIDI_NONE,                                                    0},
    {kDelayLevel, "Delay Level",   "Dly Lev",  eSynthLibUnitGeneric,        0.0, 255.0,                             0.0, 255, SYNTHLIB_MIDI_NONE,                                                    0},
    {kDelaySync,  "Delay Sync",    "Dly Sync", eSynthLibUnitIndexed,        0.0,   1.0,                             0.0,   1, SYNTHLIB_MIDI_NONE,       LIST                                          },
    {kEffects,    "Effects",       "Effects",  eSynthLibUnitIndexed,        0.0,   1.0,                             1.0,   1, SYNTHLIB_MIDI_NONE,       LIST                                          },
    {kTails,      "Tails",         "Tails",    eSynthLibUnitIndexed,        0.0,   1.0,                             0.0,   1, SYNTHLIB_MIDI_NONE,       LIST                                          },
};

_Static_assert(eTbcParts == 15, "a parameter for each of the circuit's parts");

static const char *const    kWaveNames[2]     = {"Saw", "Square"};
static const char *const    kHeadroomNames[8] = {"-30 DB", "-24 DB", "-18 DB", "-12 DB", "-9 DB", "-6 DB", "-3 DB", "0 DB"};
static const char *const    kOffOnNames[2]    = {"Off", "On"};
static const char *const    kDriveNames[6]    = {"Overdrive", "Distortion", "Metal", "Fuzz", "Drive", "Compressor"};
static const char *const    kDelayNames[6]    = {"Delay", "Pan Delay", "Chorus", "Stereo Chorus", "Flanger", "Delay+Chorus"};

enum {   // notes §14: the unit's deviations past its parts'
    eDevCv = eTbcParts,
    eDevFc,
    eDevReso,
    eDevWidth,
    eDevs
};

#define FX_CHUNK          (256)   // notes §15: the effects run on blocks of this many samples at most
#define QUIET_FLOOR       (1e-5f) // notes §19
#define TAIL_SILENCE      (4.1)   // notes §17: seconds, longer than the longest echo
#define FULL_PEAK         (0.627) // notes §15: our note-36 saw, filter open, at full Volume
#define DRIVE_IN_SCALE    (FX_DRIVE_INPUT_SCALE * 0.49 / FULL_PEAK)

// ---- The voice - notes §1, §2 ----------------------------------------------------------------------------------

typedef struct {
    uint32_t offset;
    uint8_t  note, velocity;
    bool     on;
} tEvent;

typedef struct {   // notes §17: a voice with what follows it, one playing and one its tail
    tTb303Circuit circuit;
    tTbcIn        in;
    tHalfband     hb;
    int           lowLeft; // internal samples the gate is held low before rising again
    bool          fresh;   // notes §2: struck and not yet sounded
    float         gainNow;
    tFxDrive      drive;   // notes §15
    tFxDelay      delay;
    bool          delayOk; // its lines were allocated
    float         dry[FX_CHUNK];
    float         target;  // the gain it glides to
    bool          fx;      // its Effects
    bool          unheard; // no note since it took over: its values jump, not glide
    uint32_t      quiet;   // notes §19: samples under the floor
} tLine;

typedef struct {
    _Atomic double   value[kParamCount];
    double           hostRate;
    int              oversample; // notes §3: internal samples a host sample, 1 or 2
    tEvent           event[EVENTS_MAX];
    int              eventCount;
    uint8_t          held[KEYS_HELD];
    int              heldCount;
    tSynthLibKeyRing panelKeys;          // notes §18
    double           partNow[eTbcParts]; // notes §9: the values the circuit has, -1 not yet given
    tSlLevels        levels;             // notes §10
    atomic_int       presetSlot;         // notes §7: 1-based, 0 none
    atomic_int       patternSlot;
    atomic_int       recall;             // a program change's slot + 1, 0 none
    tMseqPlug        sp;                 // notes §6
    tMrand           rand;               // the editor's
    _Atomic uint64_t seed;               // notes §14: the unit, saved with the state
    uint64_t         seedNow;            // the audio thread's: dev[] was drawn from it
    double           dev[eDevs];         // -1..1, mostly
    double           condNow;            // the Condition the parts have, -1 not yet given
    double           drift;              // notes §14: the slow tuning drift, unit variance
    uint64_t         driftRng;
    double           cutNow;             // notes §13: the cutoff the voice is given
    bool             fxNow;              // the Effects switch the latency was reported for
    double           tempo;              // the host's, kept when it stops
    tLine            line[2];            // notes §17
    tLine *          v;                  // the one the keys play
    tLine *          tail;
    tSynthLibTails   tails;
    bool             tailTaken; // by this program change
    int              tailNote;  // the key its note waits for, -1 none
    tTb303Circuit    rest;      // as the circuit starts
    uint8_t          noteNow;
    bool             hostPlays; // for synthlib_transport_stopped()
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

// ---- The unit's condition - notes §14 --------------------------------------------------------------------------

static uint64_t splitmix(uint64_t * x) {
    uint64_t z = (*x += 0x9E3779B97F4A7C15ull);

    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

static double gauss(uint64_t * x) {   // sigma 1
    double u1 = ((double)(splitmix(x) >> 11) + 0.5) / 9007199254740992.0, u2 = (double)(splitmix(x) >> 11) / 9007199254740992.0;

    return sqrt(-2.0 * log(u1)) * cos(2.0 * M_PI * u2);
}

static void unit_draw(t303 * s, uint64_t seed) {   // the same seed, the same unit
    uint64_t x = seed;

    for (int i = 0; i < eDevs; i++) {
        double d = gauss(&x) / 2.0;

        s->dev[i] = (d < -1.0) ? -1.0 : ((d > 1.0) ? 1.0 : d);
    }

    s->seedNow = seed;
    s->condNow = -1.0;
}

static double tolerance(int i) {   // notes §14: pots 20 %, resistors 5 %, caps 10 %, electrolytics (1 uF and over) 20 %
    const char * name = tb303c_part_name((eTbcPart)i);

    if (name[0] == 'V') {
        return 0.20;
    }
    return (name[0] == 'R') ? 0.05 : ((tb303c_board((eTbcPart)i) >= 1e-6) ? 0.20 : 0.10);
}

static void apply_parts(t303 * s) {
    double cond = norm(s, kCondition);
    bool   all  = (cond != s->condNow);

    s->condNow = cond;

    for (int i = 0; i < eTbcParts; i++) {
        double n = norm(s, kPart0 + i);

        if (all || (n != s->partNow[i])) {
            s->partNow[i] = n;
            tb303c_part(&s->v->circuit, (eTbcPart)i, part_value(i, n) * (1.0 + cond * tolerance(i) * s->dev[i]));
        }
    }
}

static void condition(t303 * s, uint32_t frames) {   // notes §14: the tolerances and the drift, once a block
    double cond = norm(s, kCondition);
    double a    = exp(-(double)frames / (s->hostRate * COND_DRIFT_S));

    if (atomic_load(&s->seed) != s->seedNow) {
        unit_draw(s, atomic_load(&s->seed));
    }
    s->drift          = a * s->drift + sqrt(1.0 - a * a) * gauss(&s->driftRng);
    s->v->in.cvTune   = (float)(cond * (COND_CV_OCT * s->dev[eDevCv] + COND_DRIFT_OCT * s->drift));
    s->v->in.fcTune   = (float)(cond * COND_FC_OCT * s->dev[eDevFc]);
    s->v->in.resoTune = (float)(cond * COND_RESO * s->dev[eDevReso]);
    s->v->in.width    = (float)(1.0 + cond * COND_WIDTH * fabs(s->dev[eDevWidth]));
    s->v->in.noise    = (float)(cond * COND_NOISE);
}

static void line_rate(t303 * s, double rate) {   // s->v's
    s->hostRate   = rate;
    s->oversample = (rate < 80000.0) ? 2 : 1;
    tb303c_init(&s->v->circuit, rate * s->oversample);
    hb_reset(&s->v->hb);
    s->heldCount  = 0;
    s->v->in.gate = 0.0f;
    s->v->lowLeft = 0;

    for (int i = 0; i < eTbcParts; i++) {   // the circuit starts at the board's: give it the dials' again
        s->partNow[i] = -1.0;
    }

    s->condNow    = -1.0;
    s->rest       = s->v->circuit;

    apply_parts(s);
    fx_drive_set_rate(&s->v->drive, rate);   // notes §15: at the host's rate, after the voice's decimation

    if (s->v->delayOk) {
        s->v->delayOk = fx_delay_set_rate(&s->v->delay, rate);
    }
}

static void set_rate(t303 * s, double rate) {   // not on the audio thread
    for (int k = 1; k >= 0; k--) {
        s->v = &s->line[k];
        line_rate(s, rate);
    }

    s->tail     = &s->line[1];
    s->tailNote = -1;
    synthlib_tails_init(&s->tails);
    sllv_init(&s->levels, rate);
}

static int knob255(const t303 * s, int id) {
    return (int)lround(norm(s, id) * 255.0);
}

static void read_effects(t303 * s, const tSynthLibTransport * transport) {   // notes §15
    if ((transport != NULL) && transport->tempoValid && (transport->tempo > 0.0)) {
        s->tempo = transport->tempo;
    }
    fx_drive_set(&s->v->drive, (eFxDriveType)lround(plain(s, kDriveType)), knob255(s, kDriveTone), knob255(s, kDriveDepth));

    if (s->v->delayOk) {
        fx_delay_set_tempo(&s->v->delay, s->tempo);
        fx_delay_set(&s->v->delay, (eFxDelayType)lround(plain(s, kDelayType)), knob255(s, kDelayTime), knob255(s, kDelayLevel),
                     norm(s, kDelaySync) >= 0.5);
    }
}

static float a_law(double x) {   // notes §1: an "A" pot, 10 % of its track at mid-travel
    return (float)((pow(100.0, x) - 1.0) / 99.0);
}

static double cutoff_now(t303 * s, uint32_t frames) {   // notes §13: 0 frames: at once
    double n = norm(s, kCutoff);

    if (norm(s, kSmooth) < 0.5) {
        s->cutNow = round(n * 100.0) / 100.0;
    } else if (frames == 0u) {
        s->cutNow = n;
    } else {
        s->cutNow += (n - s->cutNow) * (1.0 - exp(-(double)frames / (s->hostRate * SMOOTH_CUTOFF_S)));
    }
    return s->cutNow;
}

static void read_knobs(t303 * s, uint32_t frames) {   // notes §1
    s->v->in.cutoff    = (float)cutoff_now(s, frames);
    s->v->in.resonance = (float)norm(s, kResonance);
    s->v->in.envMod    = a_law(norm(s, kEnvMod));
    s->v->in.decay     = (float)norm(s, kDecay);
    s->v->in.accent    = (float)norm(s, kAccent);
    s->v->in.wave      = (norm(s, kWaveform) >= 0.5) ? 1 : 0;
    s->v->in.tune      = (float)(plain(s, kTuning) / 12.0);
    s->v->in.bend      = (float)((norm(s, kBend) * 2.0 - 1.0) * plain(s, kBendRange) / 12.0);
    s->v->in.master    = (float)log2(plain(s, kMasterTune) / 440.0);
    tb303c_soft(&s->v->circuit, plain(s, kSoftAttack) / 1000.0);
    tb303c_tm3(&s->v->circuit, plain(s, kVcfTrim) * 1000.0);   // notes §12
    condition(s, frames);
    apply_parts(s);
}

static void tail_release(t303 * s);

static void play_note(t303 * s, uint8_t note, bool accent, bool slide) { // notes §2
    tail_release(s);                                                     // notes §17: one note at a time, as ever
    slide             = slide && !s->v->fresh;                           // nothing to slide from: a chord's keys arrive together
    s->noteNow        = note;
    s->v->unheard     = false;
    s->v->in.cv       = (float)(4.75 + (note - 69) / 12.0);
    s->v->in.accentOn = accent ? 1.0f : 0.0f;
    s->v->in.slide    = slide ? 1.0f : 0.0f;

    if (!slide && (s->v->in.gate > 0.5f) && !s->v->fresh) {
        s->v->lowLeft = (int)ceil(RETRIGGER_S * s->hostRate * s->oversample);
    }
    s->v->in.gate     = 1.0f;
    s->v->fresh       = !slide;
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
    if (note == s->tailNote) {
        tail_release(s);
        sllv_note(&s->levels, note, false);
    }

    for (int i = 0; i < s->heldCount; i++) {
        if (s->held[i] == note) {
            bool last = (i == s->heldCount - 1);

            memmove(&s->held[i], &s->held[i + 1], (size_t)(s->heldCount - i - 1));
            s->heldCount--;
            sllv_note(&s->levels, note, false);

            if (s->heldCount == 0) {
                s->v->in.gate = 0.0f;
            } else if (last) {   // back to the key still held, sliding as a held note does
                s->noteNow     = s->held[s->heldCount - 1];
                s->v->in.cv    = (float)(4.75 + (s->held[s->heldCount - 1] - 69) / 12.0);
                s->v->in.slide = 1.0f;
            }
            return;
        }
    }
}

static void seq_event(t303 * s, const tMseqEvent * e) {   // notes §6: a step, through the voice's own accent and slide
    if (e->on) {
        play_note(s, e->note, e->accent != 0, e->slide != 0);
    } else {
        tail_release(s);
        s->v->in.gate = 0.0f;
        sllv_note(&s->levels, e->note, false);
    }
}

static float internal_sample(tLine * v) {
    tTbcIn in = v->in;

    v->fresh = false;

    if (v->lowLeft > 0) {
        in.gate = 0.0f;
        v->lowLeft--;
    }
    return tb303c_sample(&v->circuit, &in);
}

// ---- Presets - notes §7 ----------------------------------------------------------------------------------------

static const uint32_t kSoundIds[]   = {
    kTuning,     kWaveform,   kCutoff,     kResonance,  kEnvMod,     kDecay,      kAccent,    kVolume,    kSoftAttack, kBendRange,
    kPart0,      kPart0 + 1,  kPart0 + 2,  kPart0 + 3,  kPart0 + 4,  kPart0 + 5,  kPart0 + 6, kPart0 + 7, kPart0 + 8,  kPart0 + 9,
    kPart0 + 10, kPart0 + 11, kPart0 + 12, kPart0 + 13, kPart0 + 14, kVcfTrim,    kCondition,
    kDriveType,  kDriveTone,  kDriveDepth, kDelayType,  kDelayTime,  kDelayLevel, kDelaySync,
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

static tSynthLibParam gOpening[kParamCount];   // notes §16: gParams, opening on the first presets
static bool           gOpenSound;

__attribute__((constructor)) static void opening_defaults(void) {
    memcpy(gOpening, gParams, sizeof(gParams));
    gOpenSound = slp_opening(&gSounds, gOpening, NULL);
    slp_opening(&gPatterns, gOpening, NULL);
}

// ---- Lifecycle -------------------------------------------------------------------------------------------------

static void * a303_create(const tSynthLibPluginDesc * desc) {
    t303 * s = (t303 *)calloc(1, sizeof(t303));

    (void)desc;

    if (s == NULL) {
        return NULL;
    }
#ifndef SYNTHLIB_NO_EDITOR
    synthlib_panel_ui_prefs_init("303Alike");
#endif

    for (int id = 0; id < kParamCount; id++) {
        atomic_store(&s->value[id], gOpening[id].defaultNormalized);
    }

    atomic_store(&s->seed, (uint64_t)(uintptr_t)s ^ ((uint64_t)time(NULL) << 20) ^ (uint64_t)clock());   // notes §14: a unit of its own
    s->driftRng = atomic_load(&s->seed) ^ 0xD1B54A32D192ED03ull;
    unit_draw(s, atomic_load(&s->seed));
    s->tempo    = 120.0;

    for (int k = 0; k < 2; k++) {
        s->v          = &s->line[k];
        s->v->in.cv   = 4.75f;
        s->v->gainNow = 0.0f;
        fx_drive_init(&s->v->drive, 44100.0);
        fx_drive_set_input_scale(&s->v->drive, DRIVE_IN_SCALE);
        s->v->delayOk = fx_delay_init(&s->v->delay, 44100.0, 4.0);   // notes §15: off the audio thread
    }

    s->fxNow    = true;
    set_rate(s, 44100.0);
    read_knobs(s, 0u);
    mseqp_init(&s->sp);
    mrand_init(&s->rand, (uint64_t)(uintptr_t)s ^ (uint64_t)time(NULL));
    slp_join(&gSounds);
    slp_join(&gPatterns);
    atomic_store(&s->presetSlot, gOpenSound ? 1 : 0);   // notes §16
    atomic_store(&s->patternSlot, slp_opening(&gPatterns, NULL, mseqp_lock(&s->sp)) ? 1 : 0);
    mseqp_unlock(&s->sp, true);
    return s;
}

static void a303_destroy(void * inst) {
    t303 * s = (t303 *)inst;

    slp_leave(&gSounds);
    slp_leave(&gPatterns);
    mseqp_free(&s->sp);
    fx_delay_free(&s->line[0].delay);
    fx_delay_free(&s->line[1].delay);
    free(inst);
}

static uint32_t a303_latency(void * inst) {   // notes §3, §15
    t303 * s = (t303 *)inst;

    return ((s->oversample == 2) ? HALFBAND_LATENCY : 0u) + (s->fxNow ? (uint32_t)fx_drive_latency(&s->v->drive) : 0u);
}

static void a303_prepare(void * inst, const tSynthLibSetup * setup) {
    t303 *   s      = (t303 *)inst;
    uint32_t before = a303_latency(inst);

    set_rate(s, setup->sampleRate);
    read_knobs(s, 0u);

    if (a303_latency(inst) != before) {
        synthlib_plugin_latency_changed(inst);
    }
}

static void a303_reset(void * inst) {
    t303 * s = (t303 *)inst;

    s->heldCount  = 0;
    s->v->in.gate = 0.0f;
    s->eventCount = 0;
    s->tails.on   = false;
    s->tailNote   = -1;
    mseqp_reset(&s->sp);
    fx_drive_reset(&s->v->drive);

    if (s->v->delayOk) {
        fx_delay_reset(&s->v->delay);
    }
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

// ---- A change of preset - notes §17 ---------------------------------------------------------------------------------

static bool tails(const t303 * s) {
    return norm(s, kTails) >= 0.5;
}

static void tail_release(t303 * s) {   // its note ends as it would have
    if (s->tailNote >= 0) {
        s->tail->in.gate = 0.0f;
        s->tailNote      = -1;
    }
}

static void tail_take(t303 * s) {   // on the audio thread, before the first value moves
    tLine *  old = s->v, * next = s->tail;
    tFxDelay spare   = next->delay;
    bool     spareOk = next->delayOk;

    if (!synthlib_tails_ready(&s->tails)) {
        return;
    }
    *next          = *old;
    next->delay    = spare;
    next->circuit  = s->rest;
    next->in.gate  = 0.0f;
    next->in.slide = 0.0f;
    next->lowLeft  = 0;
    hb_reset(&next->hb);
    fx_drive_reset(&next->drive);
    next->delayOk  = spareOk;

    if (next->delayOk) {
        fx_delay_reset(&next->delay);
    }
    s->condNow     = -1.0;     // the parts, given to it afresh
    next->unheard  = true;
    s->v           = next;
    s->tail        = old;
    s->tailNote    = (old->in.gate > 0.5f) ? s->noteNow : -1;
    s->heldCount   = 0;
    synthlib_tails_start(&s->tails);
}

static void a303_before_load(void * inst, const tSlpDesc * list) {   // the main thread, before a preset's values
    t303 * s = (t303 *)inst;

    if (tails(s) && (list == &gSounds)) {
        synthlib_tails_begin(&s->tails);
    }
}

static void recall_param(void * inst, uint32_t id, double normalized) {   // the first value that differs takes the tail
    t303 * s = (t303 *)inst;

    if (tails(s) && !s->tailTaken) {
        tail_take(s);
        s->tailTaken = true;
    }
    a303_set_param(inst, id, normalized);
}

static void recall_program(t303 * s) {   // notes §7: on the audio thread, the lock only tried
    int recall = atomic_load(&s->recall);

    if ((recall > 0) && (!tails(s) || synthlib_tails_ready(&s->tails))) {   // notes §17: the last tail fades first
        double now[kParamCount];

        for (int i = 0; i < kParamCount; i++) {
            now[i] = norm(s, i);
        }

        s->tailTaken = false;

        if (slp_recall(&gSounds, recall - 1, s, recall_param, now)) {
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

static void effects(tLine * v, float ** out, uint32_t numOut, uint32_t at, uint32_t n) {   // notes §15: out[0] holds each sample's gain
    float * l = out[0] + at;
    float * r = (numOut > 1u) ? out[1] + at : NULL;
    float   right[FX_CHUNK];

    fx_drive_process(&v->drive, v->dry, (int)n);

    for (uint32_t k = 0; k < n; k++) {
        v->dry[k] *= l[k];
    }

    if (v->delayOk) {
        fx_delay_process(&v->delay, v->dry, l, right, (int)n);
    } else {
        memcpy(l, v->dry, n * sizeof(float));
        memcpy(right, v->dry, n * sizeof(float));
    }

    for (uint32_t k = 0; k < n; k++) {
        l[k] = isfinite(l[k]) ? l[k] : 0.0f;

        if (r != NULL) {
            r[k] = isfinite(right[k]) ? right[k] : 0.0f;
        }
    }
}

static void line_sample(const t303 * s, tLine * v, float ** out, uint32_t numOut, uint32_t i, uint32_t frames, uint32_t * start) {   // start: the first sample the effects have not yet had
    float y;

    if (s->oversample == 2) {
        float a = internal_sample(v);
        y = hb_decimate(&v->hb, a, internal_sample(v));
    } else {
        y = internal_sample(v);
    }
    v->gainNow += 0.001f * (v->target - v->gainNow);   // notes §4: Volume without zipper noise

    if (v->fx) {   // notes §15: the drive hears the voice at full Volume; the Volume follows it
        v->dry[i - *start] = isfinite(y) ? y * OUT_SCALE : 0.0f;
        out[0][i]          = v->gainNow / OUT_SCALE;

        if ((i + 1u - *start == FX_CHUNK) || (i + 1u == frames)) {
            effects(v, out, numOut, *start, i + 1u - *start);
            *start = i + 1u;
        }
        return;
    }
    y          *= v->gainNow;
    y           = isfinite(y) ? y : 0.0f;
    out[0][i]   = y;

    if (numOut > 1u) {
        out[1][i] = y;
    }
}

static void tail_render(t303 * s, float ** out, uint32_t numOut, uint32_t frames) {   // notes §17
    for (uint32_t at = 0; s->tails.on && (at < frames); at += FX_CHUNK) {
        uint32_t n = (frames - at < FX_CHUNK) ? frames - at : FX_CHUNK, start = 0u, channels = (numOut > 1u) ? 2u : 1u;
        float    part[2][FX_CHUNK];
        float *  buf[2] = {part[0], part[1]}, * to[2] = {out[0] + at, (numOut > 1u) ? out[1] + at : NULL};

        for (uint32_t i = 0; i < n; i++) {
            line_sample(s, s->tail, buf, channels, i, n, &start);
        }

        if (!synthlib_tails_add(&s->tails, to, (const float *const *)buf, channels, n, s->hostRate, TAIL_SILENCE)) {
            s->tailNote = -1;
        }
    }
}

// notes §18: what the drawn panel's buttons do past its parameters

void a303_panel_key(void * inst, int note, double velocity) {
    synthlib_key_ring_put(&((t303 *)inst)->panelKeys, note, velocity);
}

int a303_pattern(void * inst) {
    return atomic_load(&((t303 *)inst)->patternSlot);
}

bool a303_running(void * inst) {
    bool running;
    int  step, variation;

    mseqp_now(&((t303 *)inst)->sp, &running, &step, &variation);
    return running;
}

void a303_run(void * inst, bool start) {
    mseqp_play(&((t303 *)inst)->sp, start);
}

static void panel_keys(t303 * s) {
    uint8_t note;
    float   velocity;

    while (synthlib_key_ring_take(&s->panelKeys, &note, &velocity)) {
        queue(s, note, velocity, 0u, velocity > 0.0f);
    }
}

static bool asleep(const t303 * s, const tLine * v) {   // notes §19: nothing left to hear, and no note in this block
    return (v->quiet >= (uint32_t)(TAIL_SILENCE * s->hostRate)) && (v->in.gate < 0.5f) && (v->lowLeft == 0) && !v->fresh
           && (s->eventCount == 0) && (s->sp.seq.evCount == 0);
}

static void a303_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                         uint32_t frames, const tSynthLibTransport * transport) {
    t303 *             s = (t303 *)inst;
    int                ev = 0, sv = 0;
    const tMseqEvent * seq;

    (void)in;
    (void)numIn;

    if ((out == NULL) || (numOut == 0u) || (frames == 0u)) {
        s->eventCount = 0;
        return;
    }

    if (synthlib_tails_wanted(&s->tails)) {   // notes §17
        tail_take(s);
    }
    recall_program(s);
    panel_keys(s);
    read_knobs(s, s->v->unheard ? 0u : frames);

    if (synthlib_transport_stopped(&s->hostPlays, transport)) {   // notes §6: nothing is held after a stop
        while (s->heldCount > 0) {
            key_off(s, s->held[s->heldCount - 1]);
        }
    }
    run_sequencer(s, frames, transport);
    seq          = s->sp.seq.ev;
    float    target = OUT_SCALE * a_law(norm(s, kVolume)) * synthlib_headroom_gain(synthlib_headroom_step(norm(s, kHeadroom)));
    bool     fx     = (norm(s, kEffects) >= 0.5);
    uint32_t start  = 0u;             // notes §15: the first sample of the chunk the effects have not yet had

    if (fx != s->fxNow) {   // notes §15: the drive's latency comes and goes with the switch
        s->fxNow = fx;
        fx_drive_reset(&s->v->drive);

        if (fx && s->v->delayOk) {
            fx_delay_reset(&s->v->delay);
        }
        synthlib_plugin_latency_changed(inst);
    }

    if (fx) {
        read_effects(s, transport);
    }
    s->v->target = target;
    s->v->fx     = fx;

    if (s->v->unheard) {
        s->v->gainNow = target;

        if (fx && s->v->delayOk) {
            fx_delay_settle(&s->v->delay);
        }
    }

    if (asleep(s, s->v)) {
        s->v->gainNow = target;

        for (uint32_t c = 0; c < numOut; c++) {
            memset(out[c], 0, frames * sizeof(float));
        }

        tail_render(s, out, numOut, frames);
        sllv_write(&s->levels, out[0], (numOut > 1u) ? out[1] : out[0], frames);
        return;
    }

    for (uint32_t i = 0; i < frames; i++) {
        while ((sv < s->sp.seq.evCount) && (seq[sv].offset <= i)) {
            seq_event(s, &seq[sv++]);
        }

        while ((ev < s->eventCount) && (s->event[ev].offset <= i)) {
            key_event(s, &s->event[ev++]);
        }
        line_sample(s, s->v, out, numOut, i, frames, &start);
    }

    while (sv < s->sp.seq.evCount) {
        seq_event(s, &seq[sv++]);
    }

    while (ev < s->eventCount) {   // past the block's end: at its last sample
        key_event(s, &s->event[ev++]);
    }
    s->eventCount = 0;
    s->v->quiet   = synthlib_count_quiet(s->v->quiet, QUIET_FLOOR, out[0], (numOut > 1u) ? out[1] : NULL, frames); // notes §19
    tail_render(s, out, numOut, frames);
    sllv_write(&s->levels, out[0], (numOut > 1u) ? out[1] : out[0], frames);                                       // notes §10: the main output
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

    if ((id >= kPart0) && (id < kPart0 + eTbcParts)) {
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

        case kMasterTune:
            snprintf(out, len, "%.1f Hz", p);
            return true;

        case kVcfTrim:
            snprintf(out, len, "%.1f kohm", p);
            return true;

        case kSmooth:
            snprintf(out, len, "%s", kOffOnNames[(n >= 0.5) ? 1 : 0]);
            return true;

        case kDriveType:
            snprintf(out, len, "%s", kDriveNames[(int)lround(n * 5.0)]);
            return true;

        case kDelayType:
            snprintf(out, len, "%s", kDelayNames[(int)lround(n * 5.0)]);
            return true;

        case kDriveTone:
        case kDriveDepth:
        case kDelayLevel:
        case kDelayTime:
            snprintf(out, len, "%ld", lround(n * 255.0));
            return true;

        case kDelaySync:
        case kEffects:
        case kTails:
            snprintf(out, len, "%s", kOffOnNames[(n >= 0.5) ? 1 : 0]);
            return true;

        case kCondition:

            if (n <= 0.0) {
                snprintf(out, len, "New");
            } else {
                snprintf(out, len, "%.0f %%", p);
            }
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

static bool delay_time_text(int type, bool sync, double n, char * out, size_t len) {   // notes §15: as fxDelay reads Time
    int t = (int)lround(n * 255.0);

    if ((type == eFxDelayChorus) || (type == eFxDelayStereoChorus)) {
        snprintf(out, len, "%.2f Hz", fx_delay_chorus_hz(t));
    } else if (type == eFxDelayFlanger) {
        snprintf(out, len, "%.3f Hz", fx_delay_flanger_hz(t));
    } else if (sync) {
        snprintf(out, len, "%s", fx_delay_sync_name(t));
    } else {
        snprintf(out, len, "%.0f ms", fx_delay_time_ms(t));
    }
    return true;
}

static bool a303_param_text(const tSynthLibPluginDesc * desc, void * inst, uint32_t id, double normalized, char * out, size_t len) {
    (void)desc;

    if ((id == kDelayTime) && (inst != NULL)) {
        const t303 * s = (const t303 *)inst;

        return delay_time_text((int)lround(norm(s, kDelayType) * 5.0), norm(s, kDelaySync) >= 0.5, normalized, out, len);
    }
    return param_text(id, normalized, out, len);
}

static bool a303_panel_units(uint32_t id, const double * values, char * out, size_t len) {
    if (id == kDelayTime) {
        return delay_time_text((int)lround(values[kDelayType] * 5.0), values[kDelaySync] >= 0.5, values[id], out, len);
    }
    return param_text(id, values[id], out, len);
}

#define UNIT_BYTES    (12)                                          // notes §8: the magic and the seed, little-endian

static size_t a303_get_state(void * inst, void * out, size_t len) { // notes §8
    t303 *    s    = (t303 *)inst;
    uint8_t * b    = (uint8_t *)out;
    uint64_t  seed = atomic_load(&s->seed);
    size_t    n;

    if ((out == NULL) || (len < UNIT_BYTES)) {
        n = mseqp_get_state(&s->sp, A303_STATE_MAGIC, NULL, 0);
        return (n == 0) ? 0 : n + UNIT_BYTES;
    }
    memcpy(b, A303_UNIT_MAGIC, 4);

    for (int i = 0; i < 8; i++) {
        b[4 + i] = (uint8_t)(seed >> (8 * i));
    }

    n = mseqp_get_state(&s->sp, A303_STATE_MAGIC, b + UNIT_BYTES, len - UNIT_BYTES);
    return (n == 0) ? 0 : n + UNIT_BYTES;
}

static void find_presets(t303 * s) {    // notes §7: the presets a restored state is, if any; its parameters are in already
    double now[kParamCount];

    for (int i = 0; i < kParamCount; i++) {
        now[i] = atomic_load(&s->value[i]);
    }

    atomic_store(&s->presetSlot, slp_find(&gSounds, now, NULL, atomic_load(&s->presetSlot) - 1) + 1);
    int    slot = slp_find(&gPatterns, now, mseqp_lock(&s->sp), atomic_load(&s->patternSlot) - 1);

    mseqp_unlock(&s->sp, false);
    atomic_store(&s->patternSlot, slot + 1);
}

static void a303_set_state(void * inst, const void * data, size_t len) {
    t303 *          s = (t303 *)inst;
    const uint8_t * b = (const uint8_t *)data;

    if ((b != NULL) && (len >= UNIT_BYTES) && (memcmp(b, A303_UNIT_MAGIC, 4) == 0)) {   // notes §14: the same unit again
        uint64_t seed = 0;

        for (int i = 0; i < 8; i++) {
            seed |= (uint64_t)b[4 + i] << (8 * i);
        }

        atomic_store(&s->seed, seed);
        b   += UNIT_BYTES;
        len -= UNIT_BYTES;
    }
    atomic_store(&s->recall, 0);   // a program change still waiting would land on this sound
    mseqp_set_state(&s->sp, A303_STATE_MAGIC, b, len);
    find_presets(s);
}

// ---- The editor - notes §5 -------------------------------------------------------------------------------------

#define KNOB(id, label)             {id, label, eSynthLibControlDial, 100, 0.0, 0.1, "%.1f", NULL, {0, 0, 0}}
#define CHOICE(id, label, names)    {id, label, eSynthLibControlChoice, (int32_t)(COUNT(names) - 1), 0.0, 1.0, NULL, names, {0, 0, 0}}
#define TOGGLE(id, label)           {id, label, eSynthLibControlToggle, 1, 0.0, 1.0, NULL, kOffOnNames, {0, 0, 0}}
#define AMOUNT(id, label)           {id, label, eSynthLibControlDial, 100, 0.0, 1.0, "%.0f %%", NULL, {0, 0, 0}}
#define NOTE(id, label)             {id, label, eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}}
#define PART_DIAL(i, label)         {kPart0 + (i), label, eSynthLibControlDial, 200, 0.0, 1.0, NULL, NULL, {0, 0, 0}}
#define GAP    {0, "", eSynthLibControlGap, 0, 0.0, 1.0, NULL, NULL, {0, 0, 0}}

static const tSynthLibControl kVcoControls[]    = {
    {kWaveform, "Wave",   eSynthLibControlChoice,   1,   0.0, 1.0, NULL,       kWaveNames, {0, 0, 0}},
    {kTuning,   "Tuning", eSynthLibControlDial,   240, -12.0, 0.1, "%+.1f st", NULL,       {0, 0, 0}},
};
static const tSynthLibControl kVcfControls[]    = {
    KNOB(kCutoff, "Cutoff"), KNOB(kResonance, "Reso"), KNOB(kEnvMod, "Env Mod"), KNOB(kDecay, "Decay"), KNOB(kAccent, "Accent"),
};
static const tSynthLibControl kCondControls[]   = {    // notes §12, §14: the unit's, ours
    {kCondition,  "Condition", eSynthLibControlDial, 100, 0.0, 1.0, "%.0f %%", NULL, {0, 0, 0}},
    {kVcfTrim,    "VCF Trim",  eSynthLibControlDial, 200, 0.0, 0.5, "%.1f k",  NULL, {0, 0, 0}},
    {kSoftAttack, "Soft Atk",  eSynthLibControlDial, 200, 0.0, 0.1, "%.1f ms", NULL, {0, 0, 0}},
};
static const tSynthLibControl kPluginControls[] = {    // notes §11: GLOBAL
    {kHeadroom, "Headroom", eSynthLibControlDial, 7, 0.0, 1.0, NULL, kHeadroomNames, {0, 0, 0}},
    TOGGLE(kTails, "Tails"),
    TOGGLE(kSmooth, "Smooth"),
    TOGGLE(kEffects, "Effects"),
};
#define FX255(id, label)    {id, label, eSynthLibControlDial, 255, 0.0, 1.0, "%.0f", NULL, {kEffects, 1, 1}}
static const tSynthLibControl kDriveControls[]  = {    // notes §15
    {kDriveType, "Type", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kDriveNames, {kEffects, 1, 1}},
    FX255(kDriveTone, "Tone"), FX255(kDriveDepth, "Depth"),
};
static const tSynthLibControl kDelayControls[]  = {
    {kDelayType, "Type", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kDelayNames, {kEffects, 1, 1}},
    FX255(kDelayTime, "Time"), FX255(kDelayLevel, "Level"),
    {kDelaySync, "Sync", eSynthLibControlToggle, 1, 0.0, 1.0, NULL, kOffOnNames, {kEffects, 1, 1}},
};
static const tSynthLibControl kPlayControls[]   = {
    {kBendRange, "Bend", eSynthLibControlDial, 12, 0.0, 1.0, "%.0f st", NULL, {0, 0, 0}},
    TOGGLE(SEQ(eMseqPControl), "Ctrl Keys"),   // notes §11: keys that steer the sequencer
};
static const tSynthLibControl kTuneControls[]   = {
    {kMasterTune, "Master", eSynthLibControlDial, 400, 420.0, 0.1, "%.1f Hz", NULL, {0, 0, 0}},
};
static const tSynthLibControl kOutputControls[] = {
    KNOB(kVolume, "Volume"),
};

static const tSynthLibControl kSeqControls[]    = {      // notes §6
    CHOICE(SEQ(eMseqPSync), "Sync",      kMseqOffOn),
    CHOICE(SEQ(eMseqPStep), "Scale",     kMseqStepNames),
    {SEQ(eMseqPSwing),      "Shuffle",   eSynthLibControlDial,   25,  50.0, 1.0, "%.0f %%",  NULL, {0, 0, 0}},
    CHOICE(SEQ(eMseqPMode), "Mode",      kMseqModeNames),
    CHOICE(SEQ(eMseqPKeys), "Keys",      kMseqKeysNames),
    {SEQ(eMseqPTranspose),  "Transpose", eSynthLibControlDial,   48, -24.0, 1.0, "%+.0f st", NULL, {0, 0, 0}},
    {SEQ(eMseqPTranspose),  "",          eSynthLibControlCustom, 48, -24.0, 1.0, NULL,       NULL, {0, 0, 0}},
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
#define COLOUR_VCA      {0.85, 0.70, 0.45}
#define COLOUR_DRIVE    {0.90, 0.45, 0.35}
#define COLOUR_DELAY    {0.45, 0.70, 0.95}
#define COLOUR_SEQ      {0.55, 0.85, 0.55}
#define COLOUR_RAND     {0.90, 0.45, 0.35}
#define COLOUR_KEYS     {0.95, 0.80, 0.35}
#define DIM_VCO         {0.57, 0.48, 0.21}   // notes §9: the panel's colours x 0.6
#define DIM_VCF         {0.54, 0.36, 0.18}
#define DIM_VCA         {0.51, 0.42, 0.27}
#define DIM_EXTRA       {0.45, 0.33, 0.54}

static const tSynthLibSection kMainPage[]       = {    // notes §5: the panel's order, Volume last
    {"VCO",       COLOUR_VCO,   kVcoControls,    COUNT(kVcoControls),    false, {0, 0, 0}, NULL},
    {"VCF",       COLOUR_VCF,   kVcfControls,    COUNT(kVcfControls),    false, {0, 0, 0}, NULL},
    {"VCA",       COLOUR_VCA,   kOutputControls, COUNT(kOutputControls), false, {0, 0, 0}, NULL},
    {"CONDITION", COLOUR_EXTRA, kCondControls,   COUNT(kCondControls),   true,  {0, 0, 0}, NULL},
    {"DRIVE",     COLOUR_DRIVE, kDriveControls,  COUNT(kDriveControls),  false, {0, 0, 0}, NULL},   // notes §15
    {"DELAY",     COLOUR_DELAY, kDelayControls,  COUNT(kDelayControls),  false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kGlobalPage[]     = {    // notes §11
    {"PLUG-IN", RGB_SECTION_PLUGIN, kPluginControls, COUNT(kPluginControls), false, {0, 0, 0}, NULL},
    {"PLAY",    COLOUR_SEQ,         kPlayControls,   COUNT(kPlayControls),   false, {0, 0, 0}, NULL},
    {"TUNING",  COLOUR_VCO,         kTuneControls,   COUNT(kTuneControls),   false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kSeqPage[]        = {    // notes §6
    {"SEQUENCER",   COLOUR_SEQ,  kSeqControls,   COUNT(kSeqControls),   false, {0, 0, 0}, NULL},
    {"RANDOMIZE",   COLOUR_RAND, kRandControls,  COUNT(kRandControls),  false, {0, 0, 0}, NULL},
    {"RANDOMIZES",  COLOUR_RAND, kPartsControls, COUNT(kPartsControls), true,  {0, 0, 0}, NULL},
    {"SCALE",       COLOUR_KEYS, kScaleControls, COUNT(kScaleControls), false, {0, 0, 0}, NULL},
    {"SCALE NOTES", COLOUR_KEYS, kKeysControls,  COUNT(kKeysControls),  false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kCircuitPage[]    = {    // notes §9: the signal's order
    {"VOICE",               DIM_EXTRA, kBoardControls, COUNT(kBoardControls), false, {0, 0, 0}, NULL},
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
    {"PANEL",   NULL,                           0},   // a303FrontPanel.h A303_FRONT_PAGE
    {"GLOBAL",  kGlobalPage,  COUNT(kGlobalPage) },
};

#define SEQ_PAGE         (1)     // kPages' SEQ
#define A303_CANVAS_W    (900.0)
#define A303_CANVAS_H    (532.0) // the title, the preset rows, the tabs, two rows of controls and SEQ's pattern
#define TAB_Y            (58.0)
#define PAGE_Y           (90.0)

#ifndef SYNTHLIB_NO_EDITOR   // the MPC has its own screen
#if defined (_WIN32)
#define FONT_PATH    alike_font_path()
#elif defined (__linux__)
#define FONT_PATH    alike_font_path()
#else
#define FONT_PATH    "/System/Library/Fonts/Supplemental/Arial.ttf"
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

#define BAR_X    (376.0)   // clear of the fifth tab

static const tSlpBarHost kBar = {bar_list, bar_current, bar_set_current, bar_read_extra, bar_write_extra, bar_second, BAR_X};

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

    if (synthlib_panel_ui_page() == SEQ_PAGE) {   // under the pattern
        synthlib_panel_ui_draw_card((tRectangle){{16.0, 302.0}, {A303_CANVAS_W - 32.0, 222.0}}, NULL, (tRgb)RGB_WHITE);
    }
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

    for (uint32_t id = kPart0; id < kPart0 + eTbcParts; id++) {   // every part to the board's
        synthlib_panel_ui_edit(user, id, 0.5);
    }

    return true;
}

static const tSynthLibPanelUi gPanelUi = {
    .product      = "303Alike",
    .canvasWidth  = A303_CANVAS_W,
    .tabsTop      = TAB_Y,
    .sectionsTop  = PAGE_Y,
    .cards        = true,
    .tabsAsTitled = true,
    .paramCount   = kParamCount,
    .pages        = kPages,
    .pageCount    = COUNT(kPages),
    .menuBar      = gA303MenuBar,
    .tick         = a303_update_tick,
    .front        = &gA303FrontPanel,
    .frontPage    = A303_FRONT_PAGE,
    .help         = kA303Help,
    .helpCount    = sizeof(kA303Help) / sizeof(kA303Help[0]),
    .hooks        = {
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
    slpb_set_around(a303_before_load, NULL);
    mseqt_init(&kTab);

    for (uint32_t i = 0; i < kParamCount; i++) {
        synthlib_panel_ui_set_default(gOpening[i].id, gOpening[i].defaultNormalized);
    }
}

static void a303_panel_sync(void * user) {   // notes §13: Smooth Cutoff's dial turns finely
    synthlib_panel_ui_sync(user);
    synthlib_panel_ui_set_steps(kCutoff, (synthlib_plugin_param_value(user, kSmooth) >= 0.5) ? 1000 : 100);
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
    .sync         = a303_panel_sync,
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
#endif // SYNTHLIB_NO_EDITOR

// ---- The plug-in ------------------------------------------------------------------------------------------------

static const tSynthLibBus        gOutputs[1] = {{"Out", 2, false, true}};

static const tSynthLibPluginDesc gDescriptor = {
    .name               = "303Alike",
    .vendor             = "Chris Purusha",
    .url                = "https://github.com/chrispurusha/AllAlike",
    .email              = "",
    .version            = A303_VERSION_STRING,

    .isInstrument       = true,
    .wantsMidiIn        = true,   // without it Live refuses an instrument: "no valid event input bus"
    .wantsTransport     = true,   // notes §6: the sequencer follows the host's tempo and position
    .wantsBypass        = true,
    .vst3SubCategory    = "Instrument|Synth",
    .inputs             = NULL,
    .numInputs          =                                          0,
    .outputs            = gOutputs,
    .numOutputs         =                                          1,

    .vst3ProcessorUid   = gProcessorUid,
    .vst3ControllerUid  = gControllerUid,
    .auType             = A303_AU_TYPE,
    .auSubType          = A303_AU_SUBTYPE,
    .auManufacturer     = A303_AU_MANUFACTURER,
    .auVersion          = A303_AU_VERSION,
    .auBundleId         = A303_AU_BUNDLE_ID,

    .params             = gOpening,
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
#ifndef SYNTHLIB_NO_EDITOR   // the MPC
        .createView     = a303_create_view,
#endif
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
