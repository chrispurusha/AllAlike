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
#include "a101Menu.h"
#include "a101Arp.h"
#include "monoSeq.h"
#include "monoRand.h"
#include "monoSeqTab.h"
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
#define VEL_VCF_RANGE           (0.2)    // notes §12: the VCF's slider at most this far down, at the softest note
#define VEL_VCA_DB              (30.0)   // notes §12: and the level this far down
#define A101_STATE_MAGIC        "A1S2"   // notes §8: the pattern; the wrapper saves the parameters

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
    kProgram,                                   // notes §7: a host's program change
    kSeqFirst,                                  // notes §6: monoSeq.h's eMseqP*, in its order
    kRandFirst = kSeqFirst + eMseqParams,       // monoRand.h's eMrand*
    kPart0     = kRandFirst + eMrandParams,     // notes §9: sh101Circuit.h's parts
    kArpMode   = kPart0 + eShcParts,            // notes §10: the ARPEGGIO switch
    kArpRate,
    kHold,
    kPedal,                                     // the sustain pedal, holding as HOLD does
    kVelVcf,                                    // notes §12: ours, Off as the instrument has none
    kVelVca,
    kParamCount
};

enum {   // notes §2: the PORTAMENTO switch
    ePortaOn,
    ePortaOff,
    ePortaAuto
};

#define LIST    SYNTHLIB_PARAM_LIST
#define NONE    SYNTHLIB_MIDI_NONE
#define SEQ(k)        (kSeqFirst + (k))
#define RAND(k)       (kRandFirst + (k))
#define PART(i, t)    {kPart0 + (i), "Part " t, t, eSynthLibUnitGeneric, 0.0, 1.0, 0.5, 200, NONE, 0}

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
    {
        kProgram, "Program", "Program", eSynthLibUnitGeneric, 0.0, 127.0, 0.0, 127, NONE,
        SYNTHLIB_PARAM_PROGRAM | SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE
    },
    MSEQ_PARAM_ROWS(kSeqFirst),
    MRAND_PARAM_ROWS(kRandFirst),
    PART(eShcC48, "C48"), PART(eShcC47, "C47"), PART(eShcC50, "C50"), PART(eShcC51, "C51"), PART(eShcR130, "R130"),
    PART(eShcC59, "C59"), PART(eShcR148, "R148"), PART(eShcR141, "R141"), PART(eShcR164, "R164"), PART(eShcVr22, "VR22"),
    PART(eShcVr23, "VR23"), PART(eShcVr25, "VR25"),
    {kArpMode,    "Arpeggio",        "Arp",        eSynthLibUnitIndexed,   0.0,  3.0,                             0.0,   3, NONE,                     LIST                                          },
    {kArpRate,    "Arpeggio Rate",   "Arp Rate",   eSynthLibUnitIndexed,   0.0,  5.0,                             0.6,   5, NONE,                     LIST                                          },
    {kHold,       "Hold",            "Hold",       eSynthLibUnitIndexed,   0.0,  1.0,                             0.0,   1, NONE,                     LIST                                          },
    {kPedal,      "Sustain Pedal",   "Pedal",      eSynthLibUnitGeneric,   0.0,  1.0,                             0.0,   0, SYNTHLIB_MIDI_SUSTAIN,    SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE},
    {kVelVcf,     "Velocity VCF",    "Vel VCF",    eSynthLibUnitGeneric,   0.0, 10.0,                             0.0, 100, NONE,                                                                  0},
    {kVelVca,     "Velocity VCA",    "Vel VCA",    eSynthLibUnitGeneric,   0.0, 10.0,                             0.0, 100, NONE,                                                                  0},
};

_Static_assert(eShcParts == 12, "a parameter for each of the circuit's parts");

static const char *const    kModWaveNames[4]   = {"Tri", "Square", "Random", "Noise"};
static const char *const    kRangeNames[4]     = {"16'", "8'", "4'", "2'"};
static const char *const    kPwmNames[3]       = {"LFO", "Manual", "Env"};
static const char *const    kSubNames[3]       = {"1 Oct", "2 Oct", "2 Oct Pls"};
static const char *const    kVcaNames[2]       = {"Gate", "Env"};
static const char *const    kTrigNames[3]      = {"Gate+Trig", "Gate", "LFO"};
static const char *const    kPortaNames[3]     = {"On", "Off", "Auto"};
static const char *const    kTransposeNames[3] = {"L", "M", "H"};
static const char *const    kHeadroomNames[8]  = {"0 DB", "-3 DB", "-6 DB", "-9 DB", "-12 DB", "-18 DB", "-24 DB", "-30 DB"};
static const char *const    kOffOnNames[2]     = {"Off", "On"};

// ---- The voice - notes §1, §2 ----------------------------------------------------------------------------------

typedef struct {
    uint32_t offset;
    uint8_t  note, velocity;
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
    uint8_t        sustained[KEYS_HELD];   // keys let go while HOLD held them
    int            sustainedCount;
    bool           holding;
    float          gainNow;
    double         velocity;               // notes §12: the last note's, 0..1
    double         partNow[eShcParts];     // notes §9: the values the circuit has, -1 not yet given
    tSlLevels      levels;                 // notes §11
    atomic_int     presetSlot;             // notes §7: 1-based, 0 none
    atomic_int     patternSlot;
    atomic_int     recall;                 // a program change's slot + 1, 0 none
    tMseqPlug      sp;                     // notes §6
    tMrand         rand;                   // the editor's
    tArp           arp;                    // notes §10
} t101;

static double norm(const t101 * s, int id) {
    return atomic_load(&s->value[id]);
}

static int pick(const t101 * s, int id) {   // a list's entry
    int  count = (int)gParams[id].stepCount + 1;
    long v     = lround(norm(s, id) * (count - 1));

    return (v < 0) ? 0 : ((v >= count) ? count - 1 : (int)v);
}

static double part_value(int i, double n) {   // notes §9: the board's value, x1/4 to x4 across the dial
    return sh101c_board((eShcPart)i) * pow(4.0, 2.0 * n - 1.0);
}

static void apply_parts(t101 * s) {
    for (int i = 0; i < eShcParts; i++) {
        double n = norm(s, kPart0 + i);

        if (n != s->partNow[i]) {
            s->partNow[i] = n;
            sh101c_part(&s->voice.c, (eShcPart)i, part_value(i, n));
        }
    }
}

static void read_panel(t101 * s) {                                                                 // notes §1
    double      freq = norm(s, kVcfFreq) - norm(s, kVelVcf) * VEL_VCF_RANGE * (1.0 - s->velocity); // notes §12
    tSh101Panel p    = {
        .rate       = (float)norm(s,                      kModRate),
        .wave       = pick(s,                             kModWave),
        .vcoMod     = (float)norm(s,                      kVcoMod),
        .range      = pick(s,                             kRange),
        .pulseWidth = (float)norm(s,                      kPulseWidth),
        .pwmSource  = pick(s,                             kPwmSource),
        .pulse      = (float)norm(s,                      kMixPulse),
        .saw        = (float)norm(s,                      kMixSaw),
        .sub        = (float)norm(s,                      kMixSub),
        .subMode    = pick(s,                             kSubMode),
        .noise      = (float)norm(s,                      kMixNoise),
        .freq       = (float)((freq < 0.0) ? 0.0 : freq),
        .res        = (float)norm(s,                      kVcfRes),
        .env        = (float)norm(s,                      kVcfEnv),
        .mod        = (float)norm(s,                      kVcfMod),
        .kybd       = (float)norm(s,                      kVcfKybd),
        .vcaMode    = pick(s,                             kVcaMode),
        .envTrig    = pick(s,                             kEnvTrig),
        .attack     = (float)norm(s,                      kAttack),
        .decay      = (float)norm(s,                      kDecay),
        .sustain    = (float)norm(s,                      kSustain),
        .release    = (float)norm(s,                      kRelease),
        .tune       = (float)norm(s,                      kTune),
        .portamento = (float)norm(s,                      kPortamento),
        .bendVco    = (float)norm(s,                      kBendVco),
        .bendVcf    = (float)norm(s,                      kBendVcf),
        .lfoMod     = (float)norm(s,                      kLfoMod),
        .transpose  = pick(s,                             kTranspose),
    };

    sh101v_panel(&s->voice, &p);
    sh101v_bend(&s->voice, (float)(norm(s, kBend) * 2.0 - 1.0));
    sh101v_mod_wheel(&s->voice, (float)norm(s, kModWheel));
    apply_parts(s);
}

static float velocity_gain(const t101 * s) {   // notes §12
    return (float)pow(10.0, -norm(s, kVelVca) * VEL_VCA_DB * (1.0 - s->velocity) / 20.0);
}

static void set_rate(t101 * s, double rate) {
    s->hostRate       = rate;
    s->oversample     = (rate < 80000.0) ? 2 : 1;
    sh101v_init(&s->voice, rate * s->oversample);
    hb_reset(&s->hb);
    s->heldCount      = 0;
    s->sustainedCount = 0;

    for (int i = 0; i < eShcParts; i++) {   // the circuit starts at the board's: give it the dials' again
        s->partNow[i] = -1.0;
    }

    apply_parts(s);
    sllv_init(&s->levels, rate);
}

static bool glides(const t101 * s, bool legato) {   // notes §2
    int mode = pick(s, kPortaMode);

    return (mode == ePortaOn) || ((mode == ePortaAuto) && legato);
}

static void voice_on(t101 * s, uint8_t note, uint8_t velocity, bool legato, bool glide) {
    s->velocity = (velocity - 1) / 126.0;
    read_panel(s);
    sh101v_note_on(&s->voice, note, legato, glide);
    sllv_note(&s->levels, note, true);
}

static void voice_off(t101 * s, uint8_t note) {
    sh101v_note_off(&s->voice);
    sllv_note(&s->levels, note, false);
}

static void key_on(t101 * s, uint8_t note, uint8_t velocity) {
    bool legato = (s->heldCount > 0);

    for (int i = 0; i < s->sustainedCount; i++) {   // played again: held by the key now
        if (s->sustained[i] == note) {
            s->sustained[i] = s->sustained[--s->sustainedCount];
            break;
        }
    }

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
    voice_on(s, note, velocity, legato, glides(s, legato));
}

static void key_off(t101 * s, uint8_t note) {
    if (s->holding) {   // notes §10: HOLD keeps the note until it lets go
        for (int i = 0; i < s->heldCount; i++) {
            if ((s->held[i] == note) && (s->sustainedCount < KEYS_HELD)) {
                s->sustained[s->sustainedCount++] = note;
                return;
            }
        }
    }

    for (int i = 0; i < s->heldCount; i++) {
        if (s->held[i] == note) {
            bool last = (i == s->heldCount - 1);

            memmove(&s->held[i], &s->held[i + 1], (size_t)(s->heldCount - i - 1));
            s->heldCount--;

            if (s->heldCount == 0) {
                voice_off(s, note);
            } else if (last) {   // back to the key still held, as a legato note
                sh101v_note_on(&s->voice, s->held[s->heldCount - 1], true, glides(s, true));
            }
            return;
        }
    }
}

static void release_sustained(t101 * s) {   // HOLD let go: the keys already up go now
    s->holding = false;

    while (s->sustainedCount > 0) {
        key_off(s, s->sustained[--s->sustainedCount]);
    }
}

// ---- Presets - notes §7 ----------------------------------------------------------------------------------------

#define COUNT(a)    ((uint32_t)(sizeof(a) / sizeof((a)[0])))

static const uint32_t kSoundIds[]   = {
    kModRate,    kModWave,    kVcoMod,    kRange,      kPulseWidth, kPwmSource, kMixPulse,  kMixSaw,    kMixSub,    kSubMode,
    kMixNoise,   kVcfFreq,    kVcfRes,    kVcfEnv,     kVcfMod,     kVcfKybd,   kVcaMode,   kEnvTrig,   kAttack,    kDecay,
    kSustain,    kRelease,    kTune,      kPortamento, kPortaMode,  kTranspose, kBendVco,   kBendVcf,   kLfoMod,    kVolume,
    kPart0,      kPart0 + 1,  kPart0 + 2, kPart0 + 3,  kPart0 + 4,  kPart0 + 5, kPart0 + 6, kPart0 + 7, kPart0 + 8, kPart0 + 9,
    kPart0 + 10, kPart0 + 11, kArpMode,   kArpRate,    kVelVcf,     kVelVca,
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

static const tSlpDesc gSounds       = {
    "101Alike", "Presets.txt", "Preset", gParams, kParamCount, kSoundIds, COUNT(kSoundIds), NULL, 0, 0, NULL, NULL, NULL
};
static const tSlpDesc gPatterns     = {
    "101Alike",    "Pattern Presets.txt", "Pattern", gParams, kParamCount, kPatternIds, COUNT(kPatternIds), NULL, 0, sizeof(tMseqPattern),
    pattern_clear, pattern_read,          pattern_write
};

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

    s->velocity = 1.0;
    set_rate(s, 44100.0);
    read_panel(s);
    mseqp_init(&s->sp);
    mrand_init(&s->rand, (uint64_t)(uintptr_t)s ^ (uint64_t)time(NULL));
    arp_init(&s->arp);
    slp_join(&gSounds);
    slp_join(&gPatterns);
    return s;
}

static void a101_destroy(void * inst) {
    t101 * s = (t101 *)inst;

    slp_leave(&gSounds);
    slp_leave(&gPatterns);
    mseqp_free(&s->sp);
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

    s->heldCount      = 0;
    s->sustainedCount = 0;
    s->eventCount     = 0;
    sh101v_note_off(&s->voice);
    mseqp_reset(&s->sp);
    arp_reset(&s->arp);
}

// ---- Notes and audio -------------------------------------------------------------------------------------------

static void queue(t101 * s, uint8_t note, float velocity, uint32_t offset, bool on) {
    if (s->eventCount < EVENTS_MAX) {
        int v = (int)lroundf(velocity * 127.0f);

        s->event[s->eventCount++] = (tEvent){
            offset, note, (uint8_t)((v < 1) ? 1 : ((v > 127) ? 127 : v)), on
        };
    }
}

static void a101_note_on(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t offset) {
    (void)channel;
    queue((t101 *)inst, note, velocity, offset, velocity > 0.0f);
}

static void a101_note_off(void * inst, uint8_t channel, uint8_t note, float velocity, uint32_t offset) {
    (void)channel;
    (void)velocity;
    queue((t101 *)inst, note, 0.0f, offset, false);
}

static void a101_set_param(void * inst, uint32_t id, double normalized);

static void recall_program(t101 * s) {   // notes §7: on the audio thread, the lock only tried
    int recall = atomic_load(&s->recall);

    if (recall > 0) {
        double now[kParamCount];

        for (int i = 0; i < kParamCount; i++) {
            now[i] = norm(s, i);
        }

        if (slp_recall(&gSounds, recall - 1, s, a101_set_param, now)) {
            atomic_store(&s->recall, 0);
            atomic_store(&s->presetSlot, recall);
        }
    }
}

static void run_sequencer(t101 * s, uint32_t frames, const tSynthLibTransport * transport) {   // notes §6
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

static void run_arpeggio(t101 * s, uint32_t frames, const tSynthLibTransport * transport) {   // notes §10
    int  mode = pick(s, kArpMode);
    bool hold = (norm(s, kHold) >= 0.5) || (norm(s, kPedal) >= 0.5);

    if (s->holding && !hold) {
        release_sustained(s);
    }
    s->holding = hold && (mode == eArpOff);
    arp_begin(&s->arp, mode, pick(s, kArpRate), hold, transport, s->hostRate, frames);

    for (int e = 0; e < s->eventCount; e++) {   // it hears every key; it plays them when on
        tEvent * ev = &s->event[e];

        if (ev->note != 0xFF) {
            arp_key(&s->arp, ev->note, ev->velocity, ev->on, (ev->offset < frames) ? ev->offset : frames - 1);

            if (mode != eArpOff) {
                ev->note = 0xFF;
            }
        }
    }

    arp_end(&s->arp, frames);
}

static void key_event(t101 * s, const tEvent * e) {
    if (e->note == 0xFF) {
        return;
    }

    if (e->on) {
        key_on(s, e->note, e->velocity);
    } else {
        key_off(s, e->note);
    }
}

static void seq_event(t101 * s, const tMseqEvent * e) {   // notes §6: a slide is the voice's legato glide
    if (e->on) {
        voice_on(s, e->note, e->accent ? MSEQ_VEL_ACCENT : MSEQ_VEL_NORMAL, e->slide != 0, (e->slide != 0) || glides(s, false));
    } else {
        voice_off(s, e->note);
    }
}

static void arp_event(t101 * s, const tArpEvent * e) {
    if (e->on) {
        voice_on(s, e->note, e->velocity, false, glides(s, false));
    } else {
        voice_off(s, e->note);
    }
}

static void a101_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                         uint32_t frames, const tSynthLibTransport * transport) {
    t101 * s      = (t101 *)inst;
    int    ev = 0, sv = 0, av = 0;

    (void)in;
    (void)numIn;

    if ((out == NULL) || (numOut == 0u) || (frames == 0u)) {
        s->eventCount = 0;
        return;
    }
    recall_program(s);
    read_panel(s);
    run_sequencer(s, frames, transport);
    run_arpeggio(s, frames, transport);
    double vol    = norm(s, kVolume);
    float  level  = OUT_SCALE * (float)((pow(100.0, vol) - 1.0) / 99.0) * synthlib_headroom_gain(synthlib_headroom_step(norm(s, kHeadroom)));
    float  target = level * velocity_gain(s);

    for (uint32_t i = 0; i < frames; i++) {
        bool  noted = false;

        while ((sv < s->sp.seq.evCount) && (s->sp.seq.ev[sv].offset <= i)) {
            seq_event(s, &s->sp.seq.ev[sv++]);
            noted = true;
        }

        while ((av < s->arp.evCount) && (s->arp.ev[av].offset <= i)) {
            arp_event(s, &s->arp.ev[av++]);
            noted = true;
        }

        while ((ev < s->eventCount) && (s->event[ev].offset <= i)) {
            key_event(s, &s->event[ev++]);
            noted = true;
        }

        if (noted) {
            target = level * velocity_gain(s);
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

    while (sv < s->sp.seq.evCount) {
        seq_event(s, &s->sp.seq.ev[sv++]);
    }

    while (av < s->arp.evCount) {
        arp_event(s, &s->arp.ev[av++]);
    }

    while (ev < s->eventCount) {
        key_event(s, &s->event[ev++]);
    }
    s->eventCount = 0;
    sllv_write(&s->levels, out[0], (numOut > 1u) ? out[1] : out[0], frames);   // notes §11: the main output
}

// ---- Parameters ------------------------------------------------------------------------------------------------

static void a101_set_param(void * inst, uint32_t id, double normalized) {
    t101 * s = (t101 *)inst;

    if (id >= kParamCount) {
        return;
    }
    normalized = (normalized < 0.0) ? 0.0 : ((normalized > 1.0) ? 1.0 : normalized);

    if ((id == kProgram) && (normalized != atomic_load(&s->value[kProgram]))) {   // notes §7: a change, not a re-send
        atomic_store(&s->recall, (int)lround(normalized * 127.0) + 1);
    }
    atomic_store(&s->value[id], normalized);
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

        case kArpMode:    return kArpModeNames;

        case kArpRate:    return kArpRateNames;

        case kHold:       return kOffOnNames;

        default:          return NULL;
    }
}

static bool part_text(uint32_t id, double n, char * out, size_t len) {   // notes §9: in farads or ohms
    int          i    = (int)(id - kPart0);
    double       x    = part_value(i, n);
    const char * name = sh101c_part_name((eShcPart)i);

    if (name[0] == 'C') {
        if (x < 1e-9) {
            snprintf(out, len, "%.3g pF", x * 1e12);
        } else if (x < 1e-6) {
            snprintf(out, len, "%.3g nF", x * 1e9);
        } else {
            snprintf(out, len, "%.3g uF", x * 1e6);
        }
    } else if (x >= 1e6) {
        snprintf(out, len, "%.3g Mohm", x * 1e-6);
    } else if (x >= 1e3) {
        snprintf(out, len, "%.3g kohm", x * 1e-3);
    } else {
        snprintf(out, len, "%.3g ohm", x);
    }
    return true;
}

static bool param_text(uint32_t id, double n, char * out, size_t len) {
    const char *const * names = list_names(id);

    if (id >= kParamCount) {
        return false;
    }

    if ((id >= kSeqFirst) && (id < kRandFirst)) {
        return mseq_param_text((int)(id - kSeqFirst), n, out, len);
    }

    if ((id >= kRandFirst) && (id < kPart0)) {
        return mrand_param_text((int)(id - kRandFirst), n, out, len);
    }

    if ((id >= kPart0) && (id < kPart0 + eShcParts)) {
        return part_text(id, n, out, len);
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

        case kVelVcf:
        case kVelVca:

            if (n <= 0.0) {
                snprintf(out, len, "Off");
            } else {
                snprintf(out, len, "%.1f", n * 10.0);
            }
            return true;

        case kProgram:
            snprintf(out, len, "%.0f", n * 127.0 + 1.0);
            return true;

        case kBend:
        case kModWheel:
        case kPedal:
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

static size_t a101_get_state(void * inst, void * out, size_t len) {   // notes §8
    return mseqp_get_state(&((t101 *)inst)->sp, A101_STATE_MAGIC, out, len);
}

static void a101_set_state(void * inst, const void * data, size_t len) {
    t101 * s = (t101 *)inst;

    atomic_store(&s->presetSlot, 0);   // notes §7: a saved state may be anything
    atomic_store(&s->patternSlot, 0);
    mseqp_set_state(&s->sp, A101_STATE_MAGIC, data, len);
}

// ---- The editor - notes §5 -------------------------------------------------------------------------------------

#define SLIDE(id, label)            {id, label, eSynthLibControlDial, 100, 0.0, 0.1, "%.1f", NULL, {0, 0, 0}}
#define CHOICE(id, label, names)    {id, label, eSynthLibControlChoice, (uint32_t)(COUNT(names) - 1), 0.0, 1.0, NULL, names, {0, 0, 0}}
#define AMOUNT(id, label)           {id, label, eSynthLibControlDial, 100, 0.0, 1.0, "%.0f %%", NULL, {0, 0, 0}}
#define NOTE(id, label)             {id, label, eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}}
#define PART_DIAL(i, label)         {kPart0 + (i), label, eSynthLibControlDial, 200, 0.0, 1.0, NULL, NULL, {0, 0, 0}}
#define GAP    {0, "", eSynthLibControlGap, 0, 0.0, 1.0, NULL, NULL, {0, 0, 0}}

static const tSynthLibControl kArpControls[]    = {
    CHOICE(kArpMode, "Arpeggio", kArpModeNames), CHOICE(kArpRate, "Rate", kArpRateNames), CHOICE(kHold, "Hold", kOffOnNames),
};
static const tSynthLibControl kModControls[]    = {
    SLIDE(kModRate, "Rate"), CHOICE(kModWave, "Wave", kModWaveNames),
};
static const tSynthLibControl kVcoControls[]    = {
    SLIDE(kVcoMod, "Mod"), CHOICE(kRange, "Range", kRangeNames), SLIDE(kPulseWidth, "PW"), CHOICE(kPwmSource, "PW Src", kPwmNames),
};
static const tSynthLibControl kMixControls[]    = {
    SLIDE(kMixPulse, "Pulse"), SLIDE(kMixSaw, "Saw"), SLIDE(kMixSub, "Sub"), CHOICE(kSubMode, "Sub Mode", kSubNames), SLIDE(kMixNoise, "Noise"),
};
static const tSynthLibControl kVcfControls[]    = {
    SLIDE(kVcfFreq, "Freq"), SLIDE(kVcfRes, "Res"), SLIDE(kVcfEnv, "Env"), SLIDE(kVcfMod, "Mod"), SLIDE(kVcfKybd, "Kybd"),
};
static const tSynthLibControl kVcaControls[]    = {
    CHOICE(kVcaMode, "Mode", kVcaNames),
};
static const tSynthLibControl kEnvControls[]    = {
    CHOICE(kEnvTrig, "Trigger", kTrigNames), SLIDE(kAttack, "A"), SLIDE(kDecay, "D"), SLIDE(kSustain, "S"), SLIDE(kRelease, "R"),
};
static const tSynthLibControl kCtrlControls[]   = {
    {kTune, "Tune", eSynthLibControlDial, 128, -64.0, 1.0, "%+.0f ct", NULL, {0, 0, 0}},
    SLIDE(kPortamento, "Porta"), CHOICE(kPortaMode, "Porta Mode", kPortaNames), CHOICE(kTranspose, "Transpose", kTransposeNames),
    SLIDE(kBendVco, "Bend VCO"), SLIDE(kBendVcf, "Bend VCF"), SLIDE(kLfoMod, "LFO Mod"),
};
static const tSynthLibControl kVelControls[]    = {      // ours, not the panel's
    SLIDE(kVelVcf, "Vel VCF"), SLIDE(kVelVca, "Vel VCA"),
};
static const tSynthLibControl kPluginControls[] = {
    {kHeadroom, "Headroom", eSynthLibControlDial, 7, 0.0, 1.0, NULL, kHeadroomNames, {0, 0, 0}},
};
static const tSynthLibControl kOutputControls[] = {
    SLIDE(kVolume, "Volume"),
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
static const tSynthLibControl kFilterParts[]    = {
    PART_DIAL(eShcC48, "C48"), PART_DIAL(eShcC47, "C47"), PART_DIAL(eShcC50, "C50"), PART_DIAL(eShcC51, "C51"), PART_DIAL(eShcR130, "R130"),
};
static const tSynthLibControl kEnvParts[]       = {
    PART_DIAL(eShcC59,  "C59"),  PART_DIAL(eShcR148, "R148"), PART_DIAL(eShcR141, "R141"), PART_DIAL(eShcR164, "R164"),
    PART_DIAL(eShcVr22, "VR22"), PART_DIAL(eShcVr23, "VR23"), PART_DIAL(eShcVr25, "VR25"),
};

#define COLOUR_ARP     {0.90, 0.45, 0.35}
#define COLOUR_MOD     {0.75, 0.55, 0.90}
#define COLOUR_VCO     {0.95, 0.80, 0.35}
#define COLOUR_MIX     {0.60, 0.85, 0.40}
#define COLOUR_VCF     {0.90, 0.60, 0.30}
#define COLOUR_VCA     {0.40, 0.70, 0.90}
#define COLOUR_ENV     {0.40, 0.70, 0.90}
#define COLOUR_CTRL    {0.85, 0.85, 0.85}
#define COLOUR_SEQ     {0.55, 0.85, 0.55}
#define COLOUR_RAND    {0.90, 0.45, 0.35}
#define COLOUR_KEYS    {0.95, 0.80, 0.35}
#define DIM_VCF        {0.54, 0.36, 0.18}   // notes §9: the panel's colours x 0.6
#define DIM_ENV        {0.24, 0.42, 0.54}
#define DIM_CTRL       {0.51, 0.51, 0.51}

static const tSynthLibSection kMainPage[]       = {    // notes §5: the panel's order, Volume last
    {"ARPEGGIO",     COLOUR_ARP,         kArpControls,    COUNT(kArpControls),    false, {0, 0, 0}, NULL},
    {"MODULATOR",    COLOUR_MOD,         kModControls,    COUNT(kModControls),    false, {0, 0, 0}, NULL},
    {"VCO",          COLOUR_VCO,         kVcoControls,    COUNT(kVcoControls),    false, {0, 0, 0}, NULL},
    {"SOURCE MIXER", COLOUR_MIX,         kMixControls,    COUNT(kMixControls),    false, {0, 0, 0}, NULL},
    {"VCF",          COLOUR_VCF,         kVcfControls,    COUNT(kVcfControls),    true,  {0, 0, 0}, NULL},
    {"VCA",          COLOUR_VCA,         kVcaControls,    COUNT(kVcaControls),    false, {0, 0, 0}, NULL},
    {"ENV",          COLOUR_ENV,         kEnvControls,    COUNT(kEnvControls),    false, {0, 0, 0}, NULL},
    {"CONTROLLER",   COLOUR_CTRL,        kCtrlControls,   COUNT(kCtrlControls),   true,  {0, 0, 0}, NULL},
    {"VELOCITY",     COLOUR_CTRL,        kVelControls,    COUNT(kVelControls),    false, {0, 0, 0}, NULL},
    {"PLUG-IN",      RGB_SECTION_PLUGIN, kPluginControls, COUNT(kPluginControls), false, {0, 0, 0}, NULL},
    {"OUTPUT",       RGB_SECTION_OUTPUT, kOutputControls, COUNT(kOutputControls), false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kSeqPage[]        = {    // notes §6
    {"SEQUENCER",   COLOUR_SEQ,  kSeqControls,   COUNT(kSeqControls),   false, {0, 0, 0}, NULL},
    {"SCALE",       COLOUR_KEYS, kScaleControls, COUNT(kScaleControls), false, {0, 0, 0}, NULL},
    {"RANDOMIZER",  COLOUR_RAND, kRandControls,  COUNT(kRandControls),  true,  {0, 0, 0}, NULL},
    {"RANDOMIZES",  COLOUR_RAND, kPartsControls, COUNT(kPartsControls), false, {0, 0, 0}, NULL},
    {"SCALE NOTES", COLOUR_KEYS, kKeysControls,  COUNT(kKeysControls),  false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kCircuitPage[]    = {    // notes §9: the signal's order
    {"BOARD",       DIM_CTRL, kBoardControls, COUNT(kBoardControls), false, {0, 0, 0}, NULL},
    {"VCF AND VCA", DIM_VCF,  kFilterParts,   COUNT(kFilterParts),   false, {0, 0, 0}, NULL},
    {"ENV",         DIM_ENV,  kEnvParts,      COUNT(kEnvParts),      true,  {0, 0, 0}, NULL},
};
static const tSynthLibPage    kPages[]          = {
    {"101",     kMainPage,    COUNT(kMainPage)   },
    {"SEQ",     kSeqPage,     COUNT(kSeqPage)    },
    {"CIRCUIT", kCircuitPage, COUNT(kCircuitPage)},
};

#define SEQ_PAGE         (1)     // kPages' SEQ
#define A101_CANVAS_W    (900.0)
#define A101_CANVAS_H    (532.0) // the title, the preset rows, the tabs, three rows of controls or SEQ's pattern
#define TAB_Y            (58.0)
#define PAGE_Y           (90.0)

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

// The preset bar - notes §7

static const tSlpDesc * bar_list(void * user) {
    (void)user;
    return &gSounds;
}

static const tSlpDesc * bar_second(void * user) {
    (void)user;
    return &gPatterns;
}

static int bar_current(void * user, const tSlpDesc * d) {
    t101 * s = (t101 *)user;

    return atomic_load((d == &gPatterns) ? &s->patternSlot : &s->presetSlot);
}

static void bar_set_current(void * user, const tSlpDesc * d, int slot) {
    t101 * s = (t101 *)user;

    atomic_store((d == &gPatterns) ? &s->patternSlot : &s->presetSlot, slot);
}

static void bar_read_extra(void * user, const tSlpDesc * d, void * extra) {
    (void)d;
    memcpy(extra, mseqp_lock(&((t101 *)user)->sp), sizeof(tMseqPattern));
    mseqp_unlock(&((t101 *)user)->sp, false);
}

static void bar_write_extra(void * user, const tSlpDesc * d, const void * extra) {
    (void)d;
    memcpy(mseqp_lock(&((t101 *)user)->sp), extra, sizeof(tMseqPattern));
    mseqp_unlock(&((t101 *)user)->sp, true);
}

static const tSlpBarHost kBar = {bar_list, bar_current, bar_set_current, bar_read_extra, bar_write_extra, bar_second, 0.0};

// The sequencer's tab - notes §6

static tMseqPlug * tab_seq(void * user) {
    return &((t101 *)user)->sp;
}

static tMrand * tab_rand(void * user) {
    return &((t101 *)user)->rand;
}

static void tab_knobs(void * user, tMseqKnobs * k) {
    const double * v = synthlib_panel_ui_values();

    (void)user;
    mseq_knobs_from(k, v[SEQ(eMseqPStep)], v[SEQ(eMseqPSwing)], v[SEQ(eMseqPMode)], v[SEQ(eMseqPTranspose)]);
}

static const tMseqTab    kTab = {
    SEQ_PAGE, A101_CANVAS_W, "101Alike", kRandFirst, SEQ(eMseqPTranspose), kKeysControls, tab_seq, tab_rand, tab_knobs
};

static void draw_before(void * user) {   // notes §11
    sllv_draw(&((t101 *)user)->levels, "101Alike", A101_CANVAS_W);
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

    for (uint32_t id = kPart0; id < kPart0 + eShcParts; id++) {   // every part to the board's
        synthlib_panel_ui_edit(user, id, 0.5);
    }

    return true;
}

static const tSynthLibPanelUi gPanelUi = {
    .product     = "101Alike",
    .canvasWidth = A101_CANVAS_W,
    .tabsTop     = TAB_Y,
    .sectionsTop = PAGE_Y,
    .paramCount  = kParamCount,
    .pages       = kPages,
    .pageCount   = COUNT(kPages),
    .menuBar     = gA101MenuBar,
    .tick        = a101_update_tick,
    .hooks       = {
        .units          = a101_panel_units,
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

static void a101_panel_init(void) {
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
    int        slot = atomic_load(&((t101 *)user)->patternSlot);
    tSlpPreset p;

    if ((slot < 1) || (slp_get(&gPatterns, slot - 1, true, &p, NULL) == eSlpEmpty) || (p.name[0] == 0)) {
        snprintf(p.name, sizeof(p.name), "Pattern");
    }
    return mseqt_drag(user, (tCoord){x, y}, p.name, path, len);
}

static const tSynthLibPanel      gPanel = {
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
    .dragOut      = drag_seq,
    .contextPress = context_seq,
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
    .wantsMidiIn        = true,   // without it Live refuses an instrument: "no valid event input bus"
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
