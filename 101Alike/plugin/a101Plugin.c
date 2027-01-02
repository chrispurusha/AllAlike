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
#include "synthlibTails.h"
#include "synthlibSynthParts.h"
#include "synthlibPresets.h"
#include "synthlibPresetBar.h"
#include "synthlibPanelView.h"
#include "synthlibPanelUi.h"
#include "synthlibUpdate.h"
#include "synthlibKeyRing.h"
#include "a101FrontPanel.h"
#include "a101Help.h"
#include "a101Menu.h"
#include "a101Params.h"
#include "a101Arp.h"
#include "monoSeq.h"
#include "monoRand.h"
#include "monoSeqTab.h"
#include "sh101Circuit.h"
#include "fxTone.h"
#include "fxCrusher.h"
#include "fxDelay.h"
#include "fxReverb.h"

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
#define ACCENT_VELOCITY         (100)    // notes §13: a note harder than this is accented
#define SLIDE303_S              (0.022)  // notes §13: a TB-303's slide, R93 x C35

static const uint8_t        gProcessorUid[16]    = {0xE3, 0x0A, 0x83, 0x09, 0x9B, 0xF1, 0x46, 0x1E, 0x9A, 0x99, 0xFD, 0xD7, 0x38, 0x2C, 0x02, 0x60};
static const uint8_t        gControllerUid[16]   = {0xB7, 0x53, 0xB6, 0x85, 0x8D, 0x74, 0x48, 0x75, 0xAE, 0x99, 0xE8, 0x76, 0xB8, 0x67, 0xB4, 0x18};

// ---- Parameters - ids are saved in projects; a new one goes at the end ----------------------------------------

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
    {kModRate,      "LFO Rate",         "Rate",       eSynthLibUnitGeneric,     0.0,  10.0,                             0.5, 100, NONE,                                                                  0},
    {kModWave,      "LFO Waveform",     "LFO Wave",   eSynthLibUnitIndexed,     0.0,   3.0,                             0.0,   3, NONE,                     LIST                                          },
    {kVcoMod,       "VCO Mod",          "VCO Mod",    eSynthLibUnitGeneric,     0.0,  10.0,                             0.0, 100, NONE,                                                                  0},
    {kRange,        "VCO Range",        "Range",      eSynthLibUnitIndexed,     0.0,   3.0,                       1.0 / 3.0,   3, NONE,                     LIST                                          },
    {kPulseWidth,   "Pulse Width",      "PW",         eSynthLibUnitGeneric,     0.0,  10.0,                             0.0, 100, NONE,                                                                  0},
    {kPwmSource,    "PW Source",        "PW Src",     eSynthLibUnitIndexed,     0.0,   2.0,                             0.5,   2, NONE,                     LIST                                          },
    {kMixPulse,     "Pulse Level",      "Pulse",      eSynthLibUnitGeneric,     0.0,  10.0,                             0.0, 100, NONE,                                                                  0},
    {kMixSaw,       "Saw Level",        "Saw",        eSynthLibUnitGeneric,     0.0,  10.0,                             1.0, 100, NONE,                                                                  0},
    {kMixSub,       "Sub Level",        "Sub",        eSynthLibUnitGeneric,     0.0,  10.0,                             0.0, 100, NONE,                                                                  0},
    {kSubMode,      "Sub Mode",         "Sub Mode",   eSynthLibUnitIndexed,     0.0,   2.0,                             0.0,   2, NONE,                     LIST                                          },
    {kMixNoise,     "Noise Level",      "Noise",      eSynthLibUnitGeneric,     0.0,  10.0,                             0.0, 100, NONE,                                                                  0},
    {kVcfFreq,      "VCF Freq",         "Freq",       eSynthLibUnitGeneric,     0.0,  10.0,                             0.6, 100, NONE,                                                                  0},
    {kVcfRes,       "VCF Res",          "Res",        eSynthLibUnitGeneric,     0.0,  10.0,                             0.0, 100, NONE,                                                                  0},
    {kVcfEnv,       "VCF Env",          "Env",        eSynthLibUnitGeneric,     0.0,  10.0,                             0.0, 100, NONE,                                                                  0},
    {kVcfMod,       "VCF Mod",          "Mod",        eSynthLibUnitGeneric,     0.0,  10.0,                             0.0, 100, NONE,                                                                  0},
    {kVcfKybd,      "VCF Kybd",         "Kybd",       eSynthLibUnitGeneric,     0.0,  10.0,                             0.5, 100, NONE,                                                                  0},
    {kVcaMode,      "VCA Mode",         "VCA",        eSynthLibUnitIndexed,     0.0,   1.0,                             1.0,   1, NONE,                     LIST                                          },
    {kEnvTrig,      "Env Trigger",      "Trigger",    eSynthLibUnitIndexed,     0.0,   2.0,                             0.0,   2, NONE,                     LIST                                          },
    {kAttack,       "Attack",           "A",          eSynthLibUnitGeneric,     0.0,  10.0,                             0.0, 100, NONE,                                                                  0},
    {kDecay,        "Decay",            "D",          eSynthLibUnitGeneric,     0.0,  10.0,                             0.4, 100, NONE,                                                                  0},
    {kSustain,      "Sustain",          "S",          eSynthLibUnitGeneric,     0.0,  10.0,                             0.6, 100, NONE,                                                                  0},
    {kRelease,      "Release",          "R",          eSynthLibUnitGeneric,     0.0,  10.0,                             0.2, 100, NONE,                                                                  0},
    {kTune,         "Tune",             "Tune",       eSynthLibUnitGeneric,   -64.0,  64.0,                             0.5, 128, NONE,                                                                  0},
    {kPortamento,   "Portamento",       "Porta",      eSynthLibUnitGeneric,     0.0,  10.0,                             0.0, 100, NONE,                                                                  0},
    {kPortaMode,    "Portamento Mode",  "Porta Mode", eSynthLibUnitIndexed,     0.0,   2.0,                             1.0,   2, NONE,                     LIST                                          },
    {kTranspose,    "Transpose",        "Transpose",  eSynthLibUnitIndexed,     0.0,   2.0,                             0.5,   2, NONE,                     LIST                                          },
    {kBendVco,      "Bender VCO",       "Bend VCO",   eSynthLibUnitGeneric,     0.0,  10.0,                             1.0, 100, NONE,                                                                  0},
    {kBendVcf,      "Bender VCF",       "Bend VCF",   eSynthLibUnitGeneric,     0.0,  10.0,                             0.0, 100, NONE,                                                                  0},
    {kLfoMod,       "Bender LFO Mod",   "LFO Mod",    eSynthLibUnitGeneric,     0.0,  10.0,                             0.5, 100, NONE,                                                                  0},
    {kVolume,       "Volume",           "Volume",     eSynthLibUnitGeneric,     0.0,  10.0,                             0.9, 100, NONE,                                                                  0},
    {kHeadroom,     "Headroom",         "Head",       eSynthLibUnitIndexed,     0.0,   7.0, SYNTHLIB_HEADROOM_DEFAULT / 7.0,   7, NONE,                     LIST                                          },
    {kBend,         "Pitch Bend",       "Bend",       eSynthLibUnitGeneric,     0.0,   1.0,                             0.5,   0, SYNTHLIB_MIDI_PITCH_BEND, SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE},
    {kModWheel,     "Mod Wheel",        "Wheel",      eSynthLibUnitGeneric,     0.0,   1.0,                             0.0,   0, SYNTHLIB_MIDI_MOD_WHEEL,  SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_PICKUP },
    {
        kProgram, "Program", "Program", eSynthLibUnitGeneric, 0.0, 127.0, 0.0, 127, NONE,
        SYNTHLIB_PARAM_PROGRAM | SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE
    },
    MSEQ_PARAM_ROWS(kSeqFirst),
    MRAND_PARAM_ROWS(kRandFirst),
    PART(eShcC48, "C48"), PART(eShcC47, "C47"), PART(eShcC50, "C50"), PART(eShcC51, "C51"), PART(eShcR130, "R130"),
    PART(eShcC59, "C59"), PART(eShcR148, "R148"), PART(eShcR141, "R141"), PART(eShcR164, "R164"), PART(eShcVr22, "VR22"),
    PART(eShcVr23, "VR23"), PART(eShcVr25, "VR25"),
    {kArpMode,      "Arpeggio Type",    "Arp Type",   eSynthLibUnitIndexed,     0.0,   5.0,                             0.0,   5, NONE,                     LIST                                          },
    {kArpRate,      "Arpeggio Rate",    "Arp Rate",   eSynthLibUnitIndexed,     0.0,   5.0,                             0.6,   5, NONE,                     LIST                                          },
    {kHold,         "Hold",             "Hold",       eSynthLibUnitIndexed,     0.0,   1.0,                             0.0,   1, NONE,                     LIST                                          },
    {kPedal,        "Sustain Pedal",    "Pedal",      eSynthLibUnitGeneric,     0.0,   1.0,                             0.0,   0, SYNTHLIB_MIDI_SUSTAIN,    SYNTHLIB_PARAM_HIDDEN | SYNTHLIB_PARAM_NO_SAVE},
    {kVelVcf,       "Velocity VCF",     "Vel VCF",    eSynthLibUnitGeneric,     0.0,  10.0,                             0.0, 100, NONE,                                                                  0},
    {kVelVca,       "Velocity VCA",     "Vel VCA",    eSynthLibUnitGeneric,     0.0,  10.0,                             0.0, 100, NONE,                                                                  0},
    {kSeqOn,        "Seq On",           "Seq",        eSynthLibUnitIndexed,     0.0,   1.0,                             0.0,   1, NONE,                     LIST                                          },
    {kSlide303,     "303 Slide",        "Slide",      eSynthLibUnitIndexed,     0.0,   1.0,                             0.0,   1, NONE,                     LIST                                          },
    {kAccent303,    "303 Accent",       "Accent",     eSynthLibUnitPercent,     0.0, 100.0,                             0.0, 100, NONE,                                                                  0},
    {kVelEnv,       "Velocity VCF Env", "Vel Env",    eSynthLibUnitGeneric,     0.0,  10.0,                             0.0, 100, NONE,                                                                  0},
    {kBendRange,    "Bend Range",       "Bend",       eSynthLibUnitSemitones,   1.0,  24.0,                     11.0 / 23.0,  23, NONE,                                                                  0},
    {kMasterTune,   "Master Tune",      "Master",     eSynthLibUnitHertz,     420.0, 460.0,                             0.5, 400, NONE,                                                                  0},
    {kOscReset,     "Osc Reset",        "Osc Reset",  eSynthLibUnitIndexed,     0.0,   1.0,                             0.0,   1, NONE,                     LIST                                          },
    {kVcfEnvMode,   "VCF Env Mode",     "F Env",      eSynthLibUnitIndexed,     0.0,   1.0,                             1.0,   1, NONE,                     LIST                                          },
    {kFAttack,      "VCF Attack",       "F A",        eSynthLibUnitGeneric,     0.0,  10.0,                             0.0, 100, NONE,                                                                  0},
    {kFDecay,       "VCF Decay",        "F D",        eSynthLibUnitGeneric,     0.0,  10.0,                             0.4, 100, NONE,                                                                  0},
    {kFSustain,     "VCF Sustain",      "F S",        eSynthLibUnitGeneric,     0.0,  10.0,                             0.6, 100, NONE,                                                                  0},
    {kFRelease,     "VCF Release",      "F R",        eSynthLibUnitGeneric,     0.0,  10.0,                             0.2, 100, NONE,                                                                  0},
    {kScatterType,  "Scatter",          "Scatter",    eSynthLibUnitIndexed,     0.0,   5.0,                             0.0,   5, NONE,                     LIST                                          },
    {kScatterDepth, "Scatter Depth",    "Scat Dep",   eSynthLibUnitPercent,     0.0, 100.0,                             0.5, 100, NONE,                                                                  0},
    {kArpOn,        "Arpeggio",         "Arp",        eSynthLibUnitIndexed,     0.0,   1.0,                             0.0,   1, NONE,                     LIST                                          },
    {kR196,         "Circuit R196",     "R196",       eSynthLibUnitIndexed,     0.0,   1.0,                             0.0,   1, NONE,                     LIST                                          },
    {kAmpTone,      "Amp Tone",         "Tone",       eSynthLibUnitGeneric,     0.0, 255.0,                   128.0 / 255.0, 255, NONE,                                                                  0},
    {kCrusher,      "Crusher",          "Crusher",    eSynthLibUnitGeneric,     0.0, 255.0,                             0.0, 255, NONE,                                                                  0},
    {kReverb,       "Reverb",           "Reverb",     eSynthLibUnitGeneric,     0.0, 255.0,                             0.0, 255, NONE,                                                                  0},
    {kDelayLevel,   "Delay",            "Delay",      eSynthLibUnitGeneric,     0.0, 255.0,                             0.0, 255, NONE,                                                                  0},
    {kDelayTime,    "Delay Time",       "Dly Time",   eSynthLibUnitGeneric,     0.0, 255.0,                   128.0 / 255.0, 255, NONE,                                                                  0},
    {kDelaySync,    "Delay Sync",       "Dly Sync",   eSynthLibUnitIndexed,     0.0,   1.0,                             0.0,   1, NONE,                     LIST                                          },
    {kEffects,      "Effects",          "Effects",    eSynthLibUnitIndexed,     0.0,   1.0,                             1.0,   1, NONE,                     LIST                                          },
    {kTails,        "Tails",            "Tails",      eSynthLibUnitIndexed,     0.0,   1.0,                             0.0,   1, NONE,                     LIST                                          },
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
static const char *const    kHeadroomNames[8]  = {"-30 DB", "-24 DB", "-18 DB", "-12 DB", "-9 DB", "-6 DB", "-3 DB", "0 DB"};
static const char *const    kOffOnNames[2]     = {"Off", "On"};
static const char *const    kFEnvNames[2]      = {"Shared", "Own"};
static const char *const    kArpTypeNames[6]   = {"Up", "U&D", "Down", "Up 2 Oct", "U&D 2 Oct", "Down 2 Oct"};   // notes §10
static const char *const    kR196Names[2]      = {"Drawn", "Board"};

#define FX_CHUNK        (256)   // notes §17: the effects run on blocks of this many samples at most
#define QUIET_FLOOR     (1e-5f) // notes §21
#define TAIL_SILENCE    (4.1)   // notes §19: seconds, longer than the longest echo

// ---- The voice - notes §1, §2 ----------------------------------------------------------------------------------

typedef struct {
    uint32_t offset;
    uint8_t  note, velocity;
    bool     on;
} tEvent;

typedef struct {   // notes §19: a voice with what follows it, one playing and one its tail
    tSh101Voice voice;
    tHalfband   hb;
    float       gainNow;
    tFxTone     tone;                      // notes §17
    tFxCrusher  crusher;
    tFxDelay    delay;
    tFxReverb   reverb;
    bool        delayOk, reverbOk; // their lines were allocated
    float       dry[FX_CHUNK];
    float       target;            // the gain it glides to
    bool        fx;                // its Effects
    bool        unheard;           // no note since it took over: its values jump, not glide
    uint32_t    quiet;             // notes §21: samples under the floor
} tLine;

typedef struct {
    _Atomic double   value[kParamCount];
    double           hostRate;
    int              oversample; // notes §3
    tEvent           event[EVENTS_MAX];
    int              eventCount;
    uint8_t          held[KEYS_HELD];
    int              heldCount;
    tSynthLibKeyRing panelKeys;            // notes §20
    uint8_t          sustained[KEYS_HELD]; // keys let go while HOLD held them
    int              sustainedCount;
    bool             holding;
    double           velocity;           // notes §12: the last note's, 0..1
    double           partNow[eShcParts]; // notes §9: the values the circuit has, -1 not yet given
    tSlLevels        levels;             // notes §11
    atomic_int       presetSlot;         // notes §7: 1-based, 0 none
    atomic_int       patternSlot;
    atomic_int       recall;             // a program change's slot + 1, 0 none
    tMseqPlug        sp;                 // notes §6
    tMrand           rand;               // the editor's
    tArp             arp;                // notes §10
    double           tempo;              // the host's, kept when it stops
    tLine            line[2];            // notes §19
    tLine *          v;                  // the one the keys play
    tLine *          tail;
    tSynthLibTails   tails;
    bool             tailTaken; // by this program change
    int              tailNote;  // the key its note waits for, -1 none
    tSh101Voice      rest;      // as the voice starts
    uint8_t          noteNow;
    bool             hostPlays; // for synthlib_transport_stopped()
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
            sh101c_part(&s->v->voice.c, (eShcPart)i, part_value(i, n));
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
        .env        = (float)(norm(s,                     kVcfEnv) * (1.0 - norm(s, kVelEnv) * (1.0 - s->velocity))),// notes §12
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
        .vcfOwnEnv  = pick(s,                             kVcfEnvMode) == 1,   // notes §15
        .fAttack    = (float)norm(s,                      kFAttack),
        .fDecay     = (float)norm(s,                      kFDecay),
        .fSustain   = (float)norm(s,                      kFSustain),
        .fRelease   = (float)norm(s,                      kFRelease),
    };

    sh101v_panel(&s->v->voice, &p);
    sh101v_tuning(&s->v->voice, 420.0 + norm(s, kMasterTune) * 40.0, 1.0 + norm(s, kBendRange) * 23.0); // notes §14
    sh101v_osc_reset(&s->v->voice, pick(s, kOscReset) == 1);
    s->v->voice.c.r196Board = (pick(s, kR196) == 1);                                                    // notes §9
    sh101v_bend(&s->v->voice, (float)(norm(s, kBend) * 2.0 - 1.0));
    sh101v_mod_wheel(&s->v->voice, (float)norm(s, kModWheel));
    apply_parts(s);
}

static float velocity_gain(const t101 * s) {   // notes §12
    return (float)pow(10.0, -norm(s, kVelVca) * VEL_VCA_DB * (1.0 - s->velocity) / 20.0);
}

static void line_rate(t101 * s, double rate) {   // s->v's
    s->hostRate       = rate;
    s->oversample     = (rate < 80000.0) ? 2 : 1;
    sh101v_init(&s->v->voice, rate * s->oversample);
    hb_reset(&s->v->hb);
    s->heldCount      = 0;
    s->sustainedCount = 0;

    s->rest           = s->v->voice;

    for (int i = 0; i < eShcParts; i++) {   // the circuit starts at the board's: give it the dials' again
        s->partNow[i] = -1.0;
    }

    apply_parts(s);
    fx_tone_set_rate(&s->v->tone, rate);   // notes §17: at the host's rate, after the voice's decimation
    fx_crusher_set_rate(&s->v->crusher, rate);

    if (s->v->delayOk) {
        s->v->delayOk = fx_delay_set_rate(&s->v->delay, rate);
    }

    if (s->v->reverbOk) {
        s->v->reverbOk = fx_reverb_set_rate(&s->v->reverb, rate);
    }
}

static void set_rate(t101 * s, double rate) {   // not on the audio thread
    for (int k = 1; k >= 0; k--) {
        s->v = &s->line[k];
        line_rate(s, rate);
    }

    s->tail     = &s->line[1];
    s->tailNote = -1;
    synthlib_tails_init(&s->tails);
    sllv_init(&s->levels, rate);
}

static int knob255(const t101 * s, int id) {
    return (int)lround(norm(s, id) * 255.0);
}

static void read_effects(t101 * s, const tSynthLibTransport * transport) {   // notes §17
    if ((transport != NULL) && transport->tempoValid && (transport->tempo > 0.0)) {
        s->tempo = transport->tempo;
    }
    fx_tone_set(&s->v->tone, knob255(s, kAmpTone));
    fx_crusher_set(&s->v->crusher, knob255(s, kCrusher));

    if (s->v->delayOk) {
        fx_delay_set_tempo(&s->v->delay, s->tempo);
        fx_delay_set(&s->v->delay, eFxDelayEcho, knob255(s, kDelayTime), knob255(s, kDelayLevel), pick(s, kDelaySync) == 1);
    }

    if (s->v->reverbOk) {
        fx_reverb_set(&s->v->reverb, knob255(s, kReverb));
    }
}

static void effects(tLine * v, float ** out, uint32_t numOut, uint32_t at, uint32_t n) {   // notes §17: out[0] holds each sample's gain
    float * l = out[0] + at;
    float * r = (numOut > 1u) ? out[1] + at : NULL;
    float   right[FX_CHUNK];

    fx_tone_process(&v->tone, v->dry, (int)n);
    fx_crusher_process(&v->crusher, v->dry, (int)n);

    for (uint32_t k = 0; k < n; k++) {
        v->dry[k] *= l[k];
    }

    if (v->delayOk) {
        fx_delay_process(&v->delay, v->dry, l, right, (int)n);
    } else {
        memcpy(l, v->dry, n * sizeof(float));
    }

    if (v->reverbOk) {   // it hears the echoes
        fx_reverb_process(&v->reverb, l, l, right, (int)n);
    } else {
        memcpy(right, l, n * sizeof(float));
    }

    for (uint32_t k = 0; k < n; k++) {
        l[k] = isfinite(l[k]) ? l[k] : 0.0f;

        if (r != NULL) {
            r[k] = isfinite(right[k]) ? right[k] : 0.0f;
        }
    }
}

static bool glides(const t101 * s, bool legato) {   // notes §2
    int mode = pick(s, kPortaMode);

    return (mode == ePortaOn) || ((mode == ePortaAuto) && legato);
}

static bool slide303(const t101 * s) {
    return pick(s, kSlide303) == 1;
}

static void tail_release(t101 * s);

static void voice_on(t101 * s, uint8_t note, uint8_t velocity, bool legato, bool glide) {
    tail_release(s);   // notes §19: one note at a time, as ever
    s->noteNow    = note;
    s->v->unheard = false;
    legato        = legato && s->v->voice.gate;
    s->velocity   = (velocity - 1) / 126.0;
    read_panel(s);
    sh101v_accent(&s->v->voice, norm(s, kAccent303), velocity > ACCENT_VELOCITY);   // notes §13

    if (slide303(s) && legato) {   // notes §13: a TB-303's slide, the envelopes running on
        sh101v_slide(&s->v->voice, note, SLIDE303_S);
    } else {
        sh101v_note_on(&s->v->voice, note, legato, glide && !slide303(s));
    }
    sllv_note(&s->levels, note, true);
}

static void voice_off(t101 * s, uint8_t note) {
    tail_release(s);
    sh101v_note_off(&s->v->voice);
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
    if (!s->holding && (note == s->tailNote)) {
        tail_release(s);
        sllv_note(&s->levels, note, false);
    }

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
            } else if (last && slide303(s)) {   // back to the key still held, as a legato note
                sh101v_slide(&s->v->voice, s->held[s->heldCount - 1], SLIDE303_S);
            } else if (last) {
                sh101v_note_on(&s->v->voice, s->held[s->heldCount - 1], true, glides(s, true));
            }
            return;
        }
    }
}

static void release_sustained(t101 * s) {   // HOLD let go: the keys already up go now
    tail_release(s);
    s->holding = false;

    while (s->sustainedCount > 0) {
        key_off(s, s->sustained[--s->sustainedCount]);
    }
}

// ---- Presets - notes §7 ----------------------------------------------------------------------------------------

#define COUNT(a)    ((uint32_t)(sizeof(a) / sizeof((a)[0])))

static const uint32_t kSoundIds[]   = {
    kModRate,    kModWave,    kVcoMod,    kRange,      kPulseWidth,  kPwmSource,    kMixPulse,  kMixSaw,    kMixSub,    kSubMode,
    kMixNoise,   kVcfFreq,    kVcfRes,    kVcfEnv,     kVcfMod,      kVcfKybd,      kVcaMode,   kEnvTrig,   kAttack,    kDecay,
    kSustain,    kRelease,    kTune,      kPortamento, kPortaMode,   kTranspose,    kBendVco,   kBendVcf,   kLfoMod,    kVolume,
    kPart0,      kPart0 + 1,  kPart0 + 2, kPart0 + 3,  kPart0 + 4,   kPart0 + 5,    kPart0 + 6, kPart0 + 7, kPart0 + 8, kPart0 + 9,
    kPart0 + 10, kPart0 + 11, kArpMode,   kArpRate,    kVelVcf,      kVelVca,       kSlide303,  kAccent303, kVelEnv,    kVcfEnvMode,
    kFAttack,    kFDecay,     kFSustain,  kFRelease,   kScatterType, kScatterDepth, kArpOn,     kR196,
    kAmpTone,    kCrusher,    kReverb,    kDelayLevel, kDelayTime,   kDelaySync,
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

static tSynthLibParam gOpening[kParamCount];   // notes §18: gParams, opening on the first presets
static bool           gOpenSound;

__attribute__((constructor)) static void opening_defaults(void) {
    memcpy(gOpening, gParams, sizeof(gParams));
    gOpenSound = slp_opening(&gSounds, gOpening, NULL);
    slp_opening(&gPatterns, gOpening, NULL);
}

// ---- Lifecycle -------------------------------------------------------------------------------------------------

static void * a101_create(const tSynthLibPluginDesc * desc) {
    t101 * s = (t101 *)calloc(1, sizeof(t101));

    (void)desc;

    if (s == NULL) {
        return NULL;
    }
#ifndef SYNTHLIB_NO_EDITOR
    synthlib_panel_ui_prefs_init("101Alike");
#endif

    for (int id = 0; id < kParamCount; id++) {
        atomic_store(&s->value[id], gOpening[id].defaultNormalized);
    }

    s->velocity = 1.0;
    s->tempo    = 120.0;

    for (int k = 0; k < 2; k++) {
        s->v           = &s->line[k];
        s->v->fx       = true;
        fx_tone_init(&s->v->tone, 44100.0);
        fx_crusher_init(&s->v->crusher, 44100.0);
        s->v->delayOk  = fx_delay_init(&s->v->delay, 44100.0, 4.0);   // notes §17: off the audio thread
        fx_delay_set_voice(&s->v->delay, eFxDelayVoiceMono);
        s->v->reverbOk = fx_reverb_init(&s->v->reverb, 44100.0);
    }

    set_rate(s, 44100.0);
    read_panel(s);
    mseqp_init(&s->sp);
    mrand_init(&s->rand, (uint64_t)(uintptr_t)s ^ (uint64_t)time(NULL));
    arp_init(&s->arp);
    slp_join(&gSounds);
    slp_join(&gPatterns);
    atomic_store(&s->presetSlot, gOpenSound ? 1 : 0);   // notes §18
    atomic_store(&s->patternSlot, slp_opening(&gPatterns, NULL, mseqp_lock(&s->sp)) ? 1 : 0);
    mseqp_unlock(&s->sp, true);
    return s;
}

static void a101_destroy(void * inst) {
    t101 * s = (t101 *)inst;

    slp_leave(&gSounds);
    slp_leave(&gPatterns);
    mseqp_free(&s->sp);

    for (int k = 0; k < 2; k++) {
        fx_delay_free(&s->line[k].delay);
        fx_reverb_free(&s->line[k].reverb);
    }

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

static void effects_reset(tLine * v) {
    fx_tone_reset(&v->tone);
    fx_crusher_reset(&v->crusher);

    if (v->delayOk) {
        fx_delay_reset(&v->delay);
    }

    if (v->reverbOk) {
        fx_reverb_reset(&v->reverb);
    }
}

static void a101_reset(void * inst) {
    t101 * s = (t101 *)inst;

    s->heldCount      = 0;
    s->sustainedCount = 0;
    s->eventCount     = 0;
    sh101v_note_off(&s->v->voice);
    s->tails.on       = false;
    s->tailNote       = -1;
    mseqp_reset(&s->sp);
    arp_reset(&s->arp);
    effects_reset(s->v);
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

// ---- A change of preset - notes §19 ---------------------------------------------------------------------------------

static bool tails(const t101 * s) {
    return norm(s, kTails) >= 0.5;
}

static void tail_release(t101 * s) {   // its note ends as it would have
    if (s->tailNote >= 0) {
        sh101v_note_off(&s->tail->voice);
        s->tailNote = -1;
    }
}

static void tail_take(t101 * s) {   // on the audio thread, before the first value moves
    tLine *   old = s->v, * next = s->tail;
    tFxDelay  spare = next->delay;
    tFxReverb room  = next->reverb;
    bool      spareOk = next->delayOk, roomOk = next->reverbOk;

    if (!synthlib_tails_ready(&s->tails)) {
        return;
    }
    *next             = *old;
    next->delay       = spare;
    next->reverb      = room;
    sh101v_rest(&next->voice, &s->rest);
    hb_reset(&next->hb);
    fx_tone_reset(&next->tone);
    fx_crusher_reset(&next->crusher);
    next->delayOk     = spareOk;
    next->reverbOk    = roomOk;

    if (next->delayOk) {
        fx_delay_set_tempo(&next->delay, s->tempo);
        fx_delay_reset(&next->delay);
    }

    if (next->reverbOk) {
        fx_reverb_reset(&next->reverb);
    }
    next->unheard     = true;
    s->v              = next;
    s->tail           = old;
    s->tailNote       = (old->voice.gate) ? s->noteNow : -1;
    s->heldCount      = 0;
    s->sustainedCount = 0;
    synthlib_tails_start(&s->tails);
}

static void a101_before_load(void * inst, const tSlpDesc * list) {   // the main thread, before a preset's values
    t101 * s = (t101 *)inst;

    if (tails(s) && (list == &gSounds)) {
        synthlib_tails_begin(&s->tails);
    }
}

static void recall_param(void * inst, uint32_t id, double normalized) {   // the first value that differs takes the tail
    t101 * s = (t101 *)inst;

    if (tails(s) && !s->tailTaken) {
        tail_take(s);
        s->tailTaken = true;
    }
    a101_set_param(inst, id, normalized);
}

static void recall_program(t101 * s) {   // notes §7: on the audio thread, the lock only tried
    int recall = atomic_load(&s->recall);

    if ((recall > 0) && (!tails(s) || synthlib_tails_ready(&s->tails))) {   // notes §19: the last tail fades first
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

static void run_sequencer(t101 * s, uint32_t frames, const tSynthLibTransport * transport) {   // notes §6
    tMseqKnobs k;

    if (pick(s, kSeqOn) == 0) {   // notes §6: the sequencer is off: no steps, no keys taken
        s->sp.seq.evCount = 0;
        mseq_stop(&s->sp.seq, 0); // the note it was playing ends
        return;
    }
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
    int  type = ((pick(s, kSeqOn) == 1) || (pick(s, kArpOn) == 0)) ? -1 : pick(s, kArpMode);  // notes §6: the sequencer has the voice
    int  mode = (type < 0) ? eArpOff : eArpUp + type % 3;                                     // notes §10: the last three over two octaves
    bool hold = (norm(s, kHold) >= 0.5) || (norm(s, kPedal) >= 0.5);

    arp_shape(&s->arp, (type >= 3) ? 2 : 1, pick(s, kScatterType), norm(s, kScatterDepth));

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

static void line_sample(const t101 * s, tLine * v, float ** out, uint32_t numOut, uint32_t i, uint32_t frames, uint32_t * start) {   // start: the first sample the effects have not yet had
    float y;

    if (s->oversample == 2) {
        float a = sh101v_sample(&v->voice);
        y = hb_decimate(&v->hb, a, sh101v_sample(&v->voice));
    } else {
        y = sh101v_sample(&v->voice);
    }
    v->gainNow += 0.001f * (v->target - v->gainNow);   // notes §4

    if (v->fx) {   // notes §17: Tone and Crusher hear the voice at full Volume; the Level follows them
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

static void tail_render(t101 * s, float ** out, uint32_t numOut, uint32_t frames) {   // notes §19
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

// notes §20: the drawn panel's keys and PLAY

void a101_panel_key(void * inst, int note, double velocity) {
    synthlib_key_ring_put(&((t101 *)inst)->panelKeys, note, velocity);
}

void a101_run(void * inst, bool start) {
    mseqp_play(&((t101 *)inst)->sp, start);
}

static void panel_keys(t101 * s) {
    uint8_t note;
    float   velocity;

    while (synthlib_key_ring_take(&s->panelKeys, &note, &velocity)) {
        queue(s, note, velocity, 0u, velocity > 0.0f);
    }
}

static bool asleep(const t101 * s, const tLine * v) {   // notes §21: nothing left to hear, and no note in this block
    return (v->quiet >= (uint32_t)(TAIL_SILENCE * s->hostRate)) && !v->voice.gate
           && (s->eventCount == 0) && (s->sp.seq.evCount == 0) && (s->arp.evCount == 0);
}

static void a101_process(void * inst, const float *const * in, uint32_t numIn, float ** out, uint32_t numOut,
                         uint32_t frames, const tSynthLibTransport * transport) {
    t101 * s = (t101 *)inst;
    int    ev = 0, sv = 0, av = 0;

    (void)in;
    (void)numIn;

    if ((out == NULL) || (numOut == 0u) || (frames == 0u)) {
        s->eventCount = 0;
        return;
    }

    if (synthlib_tails_wanted(&s->tails)) {   // notes §19
        tail_take(s);
    }
    recall_program(s);
    panel_keys(s);
    read_panel(s);

    if (synthlib_transport_stopped(&s->hostPlays, transport)) {   // notes §6: nothing is held after a stop
        release_sustained(s);

        while (s->heldCount > 0) {
            key_off(s, s->held[s->heldCount - 1]);
        }
        s->arp.keyCount = 0;   // and it ends its own note
    }
    run_sequencer(s, frames, transport);
    run_arpeggio(s, frames, transport);
    double   vol    = norm(s, kVolume);
    float    level  = OUT_SCALE * (float)((pow(100.0, vol) - 1.0) / 99.0) * synthlib_headroom_gain(synthlib_headroom_step(norm(s, kHeadroom)));
    float    target = level * velocity_gain(s);
    bool     fx     = (pick(s, kEffects) == 1);
    uint32_t start  = 0u;  // notes §17: the first sample of the chunk the effects have not yet had

    if (fx) {
        read_effects(s, transport);
    }

    if (fx && !s->v->fx) {   // notes §17: on again, they start from silence
        effects_reset(s->v);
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
        sh101v_idle(&s->v->voice, frames * (uint32_t)s->oversample);
        s->v->gainNow = target;

        for (uint32_t c = 0; c < numOut; c++) {
            memset(out[c], 0, frames * sizeof(float));
        }

        tail_render(s, out, numOut, frames);
        sllv_write(&s->levels, out[0], (numOut > 1u) ? out[1] : out[0], frames);
        return;
    }

    for (uint32_t i = 0; i < frames; i++) {
        bool noted = false;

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
            s->v->target = level * velocity_gain(s);
        }
        line_sample(s, s->v, out, numOut, i, frames, &start);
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
    s->v->quiet   = synthlib_count_quiet(s->v->quiet, QUIET_FLOOR, out[0], (numOut > 1u) ? out[1] : NULL, frames); // notes §21
    tail_render(s, out, numOut, frames);
    sllv_write(&s->levels, out[0], (numOut > 1u) ? out[1] : out[0], frames);                                       // notes §11: the main output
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

        case kArpMode:    return kArpTypeNames;

        case kArpRate:    return kArpRateNames;

        case kHold:       return kOffOnNames;

        case kSeqOn:      return kOffOnNames;

        case kSlide303:   return kOffOnNames;

        case kOscReset:   return kOffOnNames;

        case kDelaySync:  return kOffOnNames;

        case kEffects:    return kOffOnNames;

        case kTails:    return kOffOnNames;

        case kArpOn:      return kOffOnNames;

        case kR196:       return kR196Names;

        case kVcfEnvMode: return kFEnvNames;

        case kScatterType: return kScatterNames;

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

static bool delay_time_text(bool sync, double n, char * out, size_t len) {   // notes §17: as fxDelay reads Time
    int t = (int)lround(n * 255.0);

    if (sync) {
        snprintf(out, len, "%s", fx_delay_sync_name(t));
    } else {
        snprintf(out, len, "%.0f ms", fx_delay_time_ms(t));
    }
    return true;
}

static bool param_text(uint32_t id, double n, char * out, size_t len) {
    const char *const * names = list_names(id);

    if (id >= kParamCount) {
        return false;
    }

    switch (id) {   // notes §17: the panel's 0..255
        case kAmpTone:
        {
            double t = fx_tone_display((int)lround(n * 255.0));

            snprintf(out, len, (t == 0.0) ? "%.0f" : "%+.0f", t);
            return true;
        }

        case kCrusher:
        case kReverb:
        case kDelayLevel:
            snprintf(out, len, "%ld", lround(n * 255.0));
            return true;

        case kDelayTime:
            return delay_time_text(false, n, out, len);

        default:
            break;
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

        case kBendRange:
            snprintf(out, len, "%.0f st", 1.0 + n * 23.0);
            return true;

        case kMasterTune:
            snprintf(out, len, "%.1f Hz", 420.0 + n * 40.0);
            return true;

        case kAccent303:
        case kScatterDepth:

            if ((id == kAccent303) && (n <= 0.0)) {
                snprintf(out, len, "Off");
            } else {
                snprintf(out, len, "%.0f %%", n * 100.0);
            }
            return true;

        case kVelVcf:
        case kVelVca:
        case kVelEnv:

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

    if ((id == kDelayTime) && (inst != NULL)) {
        return delay_time_text(norm((const t101 *)inst, kDelaySync) >= 0.5, normalized, out, len);
    }
    return param_text(id, normalized, out, len);
}

static bool a101_panel_units(uint32_t id, const double * values, char * out, size_t len) {
    if (id == kDelayTime) {
        return delay_time_text(values[kDelaySync] >= 0.5, values[id], out, len);
    }
    return param_text(id, values[id], out, len);
}

static size_t a101_get_state(void * inst, void * out, size_t len) {   // notes §8
    return mseqp_get_state(&((t101 *)inst)->sp, A101_STATE_MAGIC, out, len);
}

static void find_presets(t101 * s) {    // notes §7: the presets a restored state is, if any; its parameters are in already
    double now[kParamCount];

    for (int i = 0; i < kParamCount; i++) {
        now[i] = atomic_load(&s->value[i]);
    }

    atomic_store(&s->presetSlot, slp_find(&gSounds, now, NULL, atomic_load(&s->presetSlot) - 1) + 1);
    int    slot = slp_find(&gPatterns, now, mseqp_lock(&s->sp), atomic_load(&s->patternSlot) - 1);

    mseqp_unlock(&s->sp, false);
    atomic_store(&s->patternSlot, slot + 1);
}

static void a101_set_state(void * inst, const void * data, size_t len) {
    t101 * s = (t101 *)inst;

    atomic_store(&s->recall, 0);   // a program change still waiting would land on this sound
    mseqp_set_state(&s->sp, A101_STATE_MAGIC, data, len);
    find_presets(s);
}

// ---- The editor - notes §5 -------------------------------------------------------------------------------------

#define SLIDE(id, label)            {id, label, eSynthLibControlDial, 100, 0.0, 0.1, "%.1f", NULL, {0, 0, 0}}
#define CHOICE(id, label, names)    {id, label, eSynthLibControlChoice, (uint32_t)(COUNT(names) - 1), 0.0, 1.0, NULL, names, {0, 0, 0}}
#define AMOUNT(id, label)           {id, label, eSynthLibControlDial, 100, 0.0, 1.0, "%.0f %%", NULL, {0, 0, 0}}
#define NOTE(id, label)             {id, label, eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}}
#define PART_DIAL(i, label)         {kPart0 + (i), label, eSynthLibControlDial, 200, 0.0, 1.0, NULL, NULL, {0, 0, 0}}
#define GAP    {0, "", eSynthLibControlGap, 0, 0.0, 1.0, NULL, NULL, {0, 0, 0}}

#define TOGGLE(id, label)           {id, label, eSynthLibControlToggle, 1, 0.0, 1.0, NULL, kOffOnNames, {0, 0, 0}}

static const tSynthLibControl kArpControls[]     = {  // notes §5: Arpeggio, Type, Step, Hold
    TOGGLE(kArpOn, "Arpeggio"), CHOICE(kArpMode, "Type", kArpTypeNames), CHOICE(kArpRate, "Step", kArpRateNames), TOGGLE(kHold, "Hold"),
};
static const tSynthLibControl kModControls[]     = {
    SLIDE(kModRate, "Rate"), CHOICE(kModWave, "Wave", kModWaveNames), CHOICE(kEnvTrig, "Env Trig", kTrigNames),
};
static const tSynthLibControl kVcoControls[]     = {
    SLIDE(kVcoMod, "Mod"), CHOICE(kRange, "Range", kRangeNames), SLIDE(kPulseWidth, "PW"), CHOICE(kPwmSource, "PW Mod", kPwmNames),
};
static const tSynthLibControl kMixControls[]     = {
    SLIDE(kMixPulse, "Square"), SLIDE(kMixSaw, "Saw"), SLIDE(kMixSub, "Sub Osc"), CHOICE(kSubMode, "Sub Type", kSubNames), SLIDE(kMixNoise, "Noise"),
};
static const tSynthLibControl kVcfControls[]     = {
    SLIDE(kVcfFreq, "Freq"), SLIDE(kVcfRes, "Res"), SLIDE(kVcfEnv, "Env"), SLIDE(kVcfMod, "Mod"), SLIDE(kVcfKybd, "Kybd"),
};
static const tSynthLibControl kFEnvControls[]    = {  // notes §15: ours; Shared is the hardware's one envelope
    CHOICE(kVcfEnvMode, "Env", kFEnvNames), SLIDE(kFAttack, "A"), SLIDE(kFDecay, "D"), SLIDE(kFSustain, "S"), SLIDE(kFRelease, "R"),
};
static const tSynthLibControl kVcaControls[]     = {  // the hardware's ENV, the VCA's and (Shared) the VCF's
    CHOICE(kVcaMode, "Mode", kVcaNames), SLIDE(kAttack, "A"), SLIDE(kDecay, "D"), SLIDE(kSustain, "S"), SLIDE(kRelease, "R"),
};
static const tSynthLibControl kPortaControls[]   = {
    CHOICE(kPortaMode, "Mode", kPortaNames), SLIDE(kPortamento, "Time"),
};
static const tSynthLibControl kOutputControls[]  = {
    SLIDE(kVolume, "Volume"),
};
static const tSynthLibControl kScatterControls[] = {     // notes §16: ours
    {kScatterType,  "Type",  eSynthLibControlChoice,   5, 0.0, 1.0, NULL,      kScatterNames, {kArpOn, 1, 1}},
    {kScatterDepth, "Depth", eSynthLibControlDial,   100, 0.0, 1.0, "%.0f %%", NULL,          {kArpOn, 1, 1}},
};
static const tSynthLibControl kTb303Controls[]   = {     // notes §13: ours
    TOGGLE(kSlide303, "Slide"), AMOUNT(kAccent303, "Accent"),
};
static const tSynthLibControl kVelControls[]     = {     // notes §12: ours, not the panel's
    SLIDE(kVelVcf, "VCF Freq"), SLIDE(kVelEnv, "VCF Env"), SLIDE(kVelVca, "VCA"),
};
static const tSynthLibControl kPluginControls[]  = {     // notes §14: GLOBAL
    {kHeadroom, "Headroom", eSynthLibControlDial, 7, 0.0, 1.0, NULL, kHeadroomNames, {0, 0, 0}},
    TOGGLE(kOscReset, "Osc Reset"),
    TOGGLE(kTails, "Tails"),
    TOGGLE(kEffects, "Effects"),
};
#define FX255(id, label)    {id, label, eSynthLibControlDial, 255, 0.0, 1.0, "%.0f", NULL, {kEffects, 1, 1}}
static const tSynthLibControl kAmpControls[]     = {     // notes §17
    FX255(kAmpTone, "Tone"),
};
static const tSynthLibControl kFxControls[]      = {
    FX255(kCrusher, "Crusher"), FX255(kReverb,          "Reverb"), FX255(kDelayLevel, "Delay"), FX255(kDelayTime, "Time"),
    {kDelaySync,    "Sync",     eSynthLibControlToggle,         1,               0.0,      1.0, NULL,             kOffOnNames,{kEffects, 1, 1}},
};
static const tSynthLibControl kPlayControls[]    = {     // the bend range, then the hardware's bender and TRANSPOSE
    {kBendRange, "Bend", eSynthLibControlDial, 23, 1.0, 1.0, "%.0f st", NULL, {0, 0, 0}},
    SLIDE(kBendVco, "Bend VCO"), SLIDE(kBendVcf, "Bend VCF"), SLIDE(kLfoMod, "LFO Mod"), CHOICE(kTranspose, "Transpose", kTransposeNames),
    TOGGLE(SEQ(eMseqPControl), "Ctrl Keys"),   // notes §14: keys that steer the sequencer
};
static const tSynthLibControl kTuneControls[]    = {
    {kMasterTune, "Master", eSynthLibControlDial, 400, 420.0, 0.1, "%.1f Hz",  NULL, {0, 0, 0}},
    {kTune,       "Tune",   eSynthLibControlDial, 128, -64.0, 1.0, "%+.0f ct", NULL, {0, 0, 0}},
};

static const tSynthLibControl kSeqControls[]     = {     // notes §6
    TOGGLE(kSeqOn,          "Seq"),
    CHOICE(SEQ(eMseqPSync), "Sync",     kMseqOffOn),
    CHOICE(SEQ(eMseqPStep), "Scale",    kMseqStepNames),
    {SEQ(eMseqPSwing),      "Shuffle",  eSynthLibControlDial,    25,  50.0, 1.0, "%.0f %%",  NULL, {0, 0, 0}},
    CHOICE(SEQ(eMseqPMode), "Mode",     kMseqModeNames),
    CHOICE(SEQ(eMseqPKeys), "Keys",     kMseqKeysNames),
    {SEQ(eMseqPTranspose),  "Transpose",eSynthLibControlDial,    48, -24.0, 1.0, "%+.0f st", NULL, {0, 0, 0}},
    {SEQ(eMseqPTranspose),  "",         eSynthLibControlCustom,  48, -24.0, 1.0, NULL,       NULL, {0, 0, 0}},
};
static const tSynthLibControl kScaleControls[]   = {
    NOTE(RAND(eMrandRoot), "Root"),  NOTE(RAND(eMrandLow),   "Low Key"), NOTE(RAND(eMrandHigh), "High Key"),
    {RAND(eMrandScale0),   "Preset", eSynthLibControlCustom,          1,                   0.0,         1.0,NULL,NULL, {0, 0, 0}},
};
static const tSynthLibControl kRandControls[]    = {
    AMOUNT(RAND(eMrandDensity), "Density"), AMOUNT(RAND(eMrandAccent), "Accent"), AMOUNT(RAND(eMrandSlide),  "Slide"),
    AMOUNT(RAND(eMrandTie),     "Ties"),    AMOUNT(RAND(eMrandOctave), "Octave"), AMOUNT(RAND(eMrandSpread), "Spread"),
};
static const tSynthLibControl kPartsControls[]   = {
    CHOICE(RAND(eMrandUsePitch),  "Pitch",  kMseqOffOn), CHOICE(RAND(eMrandUseGate),  "Gate",  kMseqOffOn),
    CHOICE(RAND(eMrandUseAccent), "Accent", kMseqOffOn), CHOICE(RAND(eMrandUseSlide), "Slide", kMseqOffOn),
};
static const tSynthLibControl kKeysControls[]    = {GAP, GAP, GAP, GAP};     // the scale's keyboard, drawn by monoSeqTab

static const tSynthLibControl kBoardControls[]   = {
    {kPart0, "Parts", eSynthLibControlCustom, 1, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tSynthLibControl kFilterParts[]     = {
    PART_DIAL(eShcC48, "C48"), PART_DIAL(eShcC47, "C47"), PART_DIAL(eShcC50, "C50"), PART_DIAL(eShcC51, "C51"), PART_DIAL(eShcR130, "R130"),
};
static const tSynthLibControl kEnvParts[]        = {
    PART_DIAL(eShcC59,  "C59"),    PART_DIAL(eShcR148,     "R148"),   PART_DIAL(eShcR141, "R141"),   PART_DIAL(eShcR164, "R164"),
    PART_DIAL(eShcVr22, "VR22 A"), PART_DIAL(eShcVr23,     "VR23 D"), PART_DIAL(eShcVr25, "VR25 R"),
    {kR196,             "R196",    eSynthLibControlChoice,         1,                0.0,       1.0, NULL,               kR196Names,{kVcaMode, 1, 1}}, // notes §9: only S6 at ENV hears it
};

#define COLOUR_ARP      {0.60, 0.85, 0.55}  // notes §5
#define COLOUR_MOD      {0.55, 0.75, 0.95}
#define COLOUR_VCO      {0.95, 0.80, 0.35}
#define COLOUR_MIX      {0.85, 0.70, 0.45}
#define COLOUR_VCF      {0.90, 0.60, 0.30}
#define COLOUR_VCA      {0.95, 0.50, 0.40}
#define COLOUR_PORTA    {0.75, 0.55, 0.90}
#define COLOUR_SEQ      {0.60, 0.85, 0.55}
#define COLOUR_RAND     {0.90, 0.45, 0.35}
#define COLOUR_KEYS     {0.95, 0.80, 0.35}
#define DIM_VCF         {0.54, 0.36, 0.18}  // notes §9: the panel's colours x 0.6
#define DIM_VCA         {0.57, 0.30, 0.24}
#define DIM_VOICE       {0.45, 0.33, 0.54}

static const tSynthLibSection kMainPage[]        = {   // notes §5: the sections in the order the signal meets them
    {"MODULATOR",    COLOUR_MOD,   kModControls,    COUNT(kModControls),    false, {0, 0, 0}, NULL},
    {"VCO",          COLOUR_VCO,   kVcoControls,    COUNT(kVcoControls),    false, {0, 0, 0}, NULL},
    {"SOURCE MIXER", COLOUR_MIX,   kMixControls,    COUNT(kMixControls),    false, {0, 0, 0}, NULL},
    {"VCF",          COLOUR_VCF,   kVcfControls,    COUNT(kVcfControls),    true,  {0, 0, 0}, NULL},
    {"VCF ENV",      COLOUR_VCF,   kFEnvControls,   COUNT(kFEnvControls),   false, {0, 0, 0}, NULL},
    {"VCA",          COLOUR_VCA,   kVcaControls,    COUNT(kVcaControls),    true,  {0, 0, 0}, NULL},
    {"PORTAMENTO",   COLOUR_PORTA, kPortaControls,  COUNT(kPortaControls),  false, {0, 0, 0}, NULL},
    {"OUTPUT",       COLOUR_MIX,   kOutputControls, COUNT(kOutputControls), false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kArpPage[]         = {   // notes §5: the arpeggio on a tab of its own
    {"ARPEGGIO", COLOUR_ARP, kArpControls,     COUNT(kArpControls),     false, {0, 0, 0}, NULL},
    {"SCATTER",  COLOUR_ARP, kScatterControls, COUNT(kScatterControls), false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kExtrasPage[]      = {   // notes §5: ours, beside the panel's, then the amp and effects
    {"TB-303",   COLOUR_VCF, kTb303Controls, COUNT(kTb303Controls), false, {0, 0, 0}, NULL},
    {"VELOCITY", COLOUR_VCA, kVelControls,   COUNT(kVelControls),   false, {0, 0, 0}, NULL},
    {"AMP",      COLOUR_VCA, kAmpControls,   COUNT(kAmpControls),   false, {0, 0, 0}, NULL},       // notes §17
    {"EFFECTS",  COLOUR_MOD, kFxControls,    COUNT(kFxControls),    false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kGlobalPage[]      = {   // notes §14
    {"PLUG-IN", RGB_SECTION_PLUGIN, kPluginControls, COUNT(kPluginControls), false, {0, 0, 0}, NULL},
    {"PLAY",    COLOUR_MOD,         kPlayControls,   COUNT(kPlayControls),   false, {0, 0, 0}, NULL},
    {"TUNING",  COLOUR_VCO,         kTuneControls,   COUNT(kTuneControls),   false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kSeqPage[]         = {   // notes §6
    {"SEQUENCER",   COLOUR_SEQ,  kSeqControls,   COUNT(kSeqControls),   false, {0, 0, 0}, NULL},
    {"RANDOMIZE",   COLOUR_RAND, kRandControls,  COUNT(kRandControls),  false, {0, 0, 0}, NULL},
    {"RANDOMIZES",  COLOUR_RAND, kPartsControls, COUNT(kPartsControls), true,  {0, 0, 0}, NULL},
    {"SCALE",       COLOUR_KEYS, kScaleControls, COUNT(kScaleControls), false, {0, 0, 0}, NULL},
    {"SCALE NOTES", COLOUR_KEYS, kKeysControls,  COUNT(kKeysControls),  false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kCircuitPage[]     = {   // notes §9: the signal's order
    {"VOICE",           DIM_VOICE, kBoardControls, COUNT(kBoardControls), false, {0, 0, 0}, NULL},
    {"VCF: IR3109",     DIM_VCF,   kFilterParts,   COUNT(kFilterParts),   false, {0, 0, 0}, NULL},
    {"ENVELOPES: ADSR", DIM_VCA,   kEnvParts,      COUNT(kEnvParts),      true,  {0, 0, 0}, NULL},
};
static const tSynthLibPage    kPages[]           = {
    {"101",     kMainPage,    COUNT(kMainPage)   },
    {"ARP",     kArpPage,     COUNT(kArpPage)    },
    {"SEQ",     kSeqPage,     COUNT(kSeqPage)    },
    {"EXTRAS",  kExtrasPage,  COUNT(kExtrasPage) },
    {"CIRCUIT", kCircuitPage, COUNT(kCircuitPage)},
    {"PANEL",   NULL,                           0},   // a101FrontPanel.h A101_FRONT_PAGE
    {"GLOBAL",  kGlobalPage,  COUNT(kGlobalPage) },
};

#define SEQ_PAGE         (2)     // kPages' SEQ
#define A101_CANVAS_W    (970.0) // seven tabs beside the preset rows
#define A101_CANVAS_H    (532.0) // the title, the preset rows, the tabs, three rows of controls or SEQ's pattern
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

#define BAR_X    (486.0)   // notes §5: clear of the seventh tab

static const tSlpBarHost kBar = {bar_list, bar_current, bar_set_current, bar_read_extra, bar_write_extra, bar_second, BAR_X};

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

    if (synthlib_panel_ui_page() == SEQ_PAGE) {   // under the pattern
        synthlib_panel_ui_draw_card((tRectangle){{16.0, 302.0}, {A101_CANVAS_W - 32.0, 222.0}}, NULL, (tRgb)RGB_WHITE);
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

    for (uint32_t id = kPart0; id < kPart0 + eShcParts; id++) {   // every part to the board's
        synthlib_panel_ui_edit(user, id, 0.5);
    }

    return true;
}

static bool panel_lit(void * user, uint32_t id, const double * v) {   // notes §5: what does nothing as set is grey
    (void)user;

    switch (id) {
        case kPortamento:
            return (lround(v[kPortaMode] * 2.0) != ePortaOff) && (v[kSlide303] < 0.5);

        case kPortaMode:
            return v[kSlide303] < 0.5;

        case kArpOn:
        case kArpMode:
        case kArpRate:
            return v[kSeqOn] < 0.5;

        case kFAttack:
        case kFDecay:
        case kFSustain:
        case kFRelease:
            return v[kVcfEnvMode] >= 0.5;

        case kScatterDepth:
            return v[kScatterType] > 0.0;

        case kDelayTime:
        case kDelaySync:
            return (v[kEffects] >= 0.5) && (v[kDelayLevel] > 0.0);

        case kAmpTone:
        case kCrusher:
        case kReverb:
        case kDelayLevel:
            return v[kEffects] >= 0.5;

        default:
            return true;
    }
}

static const tSynthLibPanelUi gPanelUi = {
    .product      = "101Alike",
    .canvasWidth  = A101_CANVAS_W,
    .tabsTop      = TAB_Y,
    .sectionsTop  = PAGE_Y,
    .cards        = true,
    .tabsAsTitled = true,
    .paramCount   = kParamCount,
    .pages        = kPages,
    .pageCount    = COUNT(kPages),
    .menuBar      = gA101MenuBar,
    .tick         = a101_update_tick,
    .front        = &gA101FrontPanel,
    .frontPage    = A101_FRONT_PAGE,
    .help         = kA101Help,
    .helpCount    = sizeof(kA101Help) / sizeof(kA101Help[0]),
    .hooks        = {
        .units          = a101_panel_units,
        .lit            = panel_lit,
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
    slpb_set_around(a101_before_load, NULL);
    mseqt_init(&kTab);

    for (uint32_t i = 0; i < kParamCount; i++) {
        synthlib_panel_ui_set_default(gOpening[i].id, gOpening[i].defaultNormalized);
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
#endif // SYNTHLIB_NO_EDITOR

// ---- The plug-in ------------------------------------------------------------------------------------------------

static const tSynthLibBus        gOutputs[1] = {{"Out", 2, false, true}};

static const tSynthLibPluginDesc gDescriptor = {
    .name               = "101Alike",
    .vendor             = "Chris Purusha",
    .url                = "https://github.com/chrispurusha/AllAlike",
    .email              = "",
    .version            = A101_VERSION_STRING,

    .isInstrument       = true,
    .wantsMidiIn        = true,   // without it Live refuses an instrument: "no valid event input bus"
    .wantsTransport     = true,   // notes §6, §10: the sequencer and the arpeggio follow the host
    .wantsBypass        = true,
    .vst3SubCategory    = "Instrument|Synth",
    .inputs             = NULL,
    .numInputs          =                                          0,
    .outputs            = gOutputs,
    .numOutputs         =                                          1,

    .vst3ProcessorUid   = gProcessorUid,
    .vst3ControllerUid  = gControllerUid,
    .auType             = A101_AU_TYPE,
    .auSubType          = A101_AU_SUBTYPE,
    .auManufacturer     = A101_AU_MANUFACTURER,
    .auVersion          = A101_AU_VERSION,
    .auBundleId         = A101_AU_BUNDLE_ID,

    .params             = gOpening,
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
#ifndef SYNTHLIB_NO_EDITOR   // the MPC
        .createView     = a101_create_view,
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

#ifndef A101_NO_REGISTER
SYNTHLIB_PLUGIN_REGISTER(plugin_variants, "x101alike")
#endif
