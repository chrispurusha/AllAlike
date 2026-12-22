/*
 * UltraAlike - a sampler (a placeholder on a sample player's engine), as a VST3 and Audio Unit instrument.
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
// Notes: Docs/code-notes/uaModDials.md - "// notes §k" refers there.

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "uaModDials.h"

#define MORPH_FLAT    (64)   // notes §5: what the morph dials show for a voice with no filter
#define COUNT(a)    ((int)(sizeof(a) / sizeof((a)[0])))

// notes §2: E-mu's own numbers and names
static const int  kFilterTypes[]       = {
    0x00, 0x01, 0x02, 0x08, 0x09, 0x10, 0x11, 0x12, 0x20, 0x21, 0x22, 0x40, 0x41, 0x42, 0x48, 0x50, 0x51, 0x60, 0x61, 0x62, 0x68, 0x7F,
};
const char *const gUaFilterTypeNames[] = {
    "4 Pole LP",     "2 Pole LP",    "6 Pole LP",     "2nd Ord HP", "4th Ord HP", "2nd Ord BP", "4th Ord BP",   "Contrary BP",
    "Swept EQ 1oct", "Swept EQ 2>1", "Swept EQ 3>1",  "Phaser 1",   "Phaser 2",   "Bat-Phaser", "Flanger Lite", "Vocal Ah-Ay-Ee","Vocal Oo-Ah",
    "Dual EQ Morph", "2EQ+LP Morph", "2EQ Morph+Exp", "Peak/Shelf", "No Filter",  "Other",
};
const char *const gUaLfoShapeNames[]   = {
    "Random",  "Triangle",  "Sine",      "Sawtooth", "Sqr 50%",  "Sqr 33%", "Sqr 25%",  "Sqr 16%",  "Sqr 12%",
    "Octaves", "Fifth+Oct", "Sus4 Trip", "Neener",   "Sine 1,2", "Sine135", "Sine+Nse", "Hemi-qvr", "Other",
};
const char *const gUaLfoSyncNames[]    = {"Key Sync", "Free Run"};
static const int  kSources[]           = {
    0,     4,   8,   9,  10,  11,  12,  14,  16,  17,  18,  20,  21,  22,  26,  32,  33,  34,  35,  36,
    37,   48,  72,  73,  74,  80,  81,  82,  88,  89,  90,  96,  97,  98,  99, 100, 101, 104, 105, 106,
    107, 108, 109, 144, 145, 146, 147, 148, 149, 160, 161, 162, 163, 164, 165, 166, 167,
};
const char *const gUaCordSourceNames[] = {
    "Off",   "XfdRnd", "Key+",  "Key~",   "Vel+",     "Vel~",     "Vel<",   "Gate",   "PitWl",   "ModWl",
    "Press", "MidiA",  "MidiB", "FtSw1",  "MidiVl",   "MidiC",    "MidiD",  "MidiE",  "MidiF",   "MidiG",
    "MidiH", "KeyGld", "VEnv+", "VEnv~",  "VEnv<",    "FEnv+",    "FEnv~",  "FEnv<",  "AEnv+",   "AEnv~",
    "AEnv<", "Lfo1~",  "Lfo1+", "White",  "Pink",     "Rand1",    "Rand2",  "Lfo2~",  "Lfo2+",   "Lag0in",
    "Lag0",  "Lag1in", "Lag1",  "Clk2/1", "Clk1/1",   "Clk1/2",   "Clk1/4", "Clk1/8", "Clk1/16", "DC",
    "Sum",   "Switch", "Abs",   "Diode",  "FlipFlop", "Quantize", "Gain4x", "Other",
};
static const int  kDests[]             = {
    0,     8,  47,  48,  50,  51,  52,  56,  57,  64,  65,  66,  72,  73,  74,  75,  80,  81,  82,  83,
    86,   88,  89,  90,  91,  94,  96,  97, 104, 105, 106, 108, 161, 162, 163, 164, 165, 166, 167, 168,
    169, 170, 171, 172, 173, 174, 175, 176, 177, 178, 179, 180, 181, 182, 183, 184, 185,
};
const char *const gUaCordDestNames[]   = {
    "Off",      "KeySust", "FinePtch", "Pitch",   "ChrsAmt", "ChrsITD",  "SStart",   "FilFreq",  "FilRes",  "AmpVol",
    "AmpPan",   "AmpXfd",  "VEnvRts",  "VEnvAtk", "VEnvDcy", "VEnvRls",  "FEnvRts",  "FEnvAtk",  "FEnvDcy", "FEnvRls",
    "FEnvTrig", "AEnvRts", "AEnvAtk",  "AEnvDcy", "AEnvRls", "AEnvTrig", "Lfo1Rt",   "Lfo1Trig", "Lfo2Rt",  "Lfo2Trig",
    "Lag0in",   "Lag1in",  "Sum",      "Switch",  "Abs",     "Diode",    "FlipFlop", "Quantize", "Gain4x",  "C00Amt",
    "C01Amt",   "C02Amt",  "C03Amt",   "C04Amt",  "C05Amt",  "C06Amt",   "C07Amt",   "C08Amt",   "C09Amt",  "C10Amt",
    "C11Amt",   "C12Amt",  "C13Amt",   "C14Amt",  "C15Amt",  "C16Amt",   "C17Amt",   "Other",
};
_Static_assert(COUNT(gUaFilterTypeNames) == UA_FILTER_TYPES && COUNT(kFilterTypes) + 1 == UA_FILTER_TYPES, "filter list");
_Static_assert(COUNT(gUaLfoShapeNames) == UA_LFO_SHAPES, "shape list");
_Static_assert(COUNT(gUaCordSourceNames) == UA_CORD_SOURCES && COUNT(kSources) + 1 == UA_CORD_SOURCES, "source list");
_Static_assert(COUNT(gUaCordDestNames) == UA_CORD_DESTS && COUNT(kDests) + 1 == UA_CORD_DESTS, "destination list");

static int index_of(const int * numbers, int count, int number) {
    for (int i = 0; i < count; i++) {
        if (numbers[i] == number) {
            return i;
        }
    }

    return count;   // Other
}

static int clamp(int v, int lo, int hi) {
    return (v < lo) ? lo : (v > hi) ? hi : v;
}

// notes §3: a list moved from the reference gives every voice its choice; Other, or unmoved, keeps each voice's own
static int chosen(int own, int dial, int ref, const int * numbers, int count) {
    return ((dial != ref) && (dial >= 0) && (dial < count)) ? numbers[dial] : own;
}

uint8_t ua_mod_dials_filter_type(const tUaModDials * dials) {
    return ((dials->filterType >= 0) && (dials->filterType < (int)COUNT(kFilterTypes))) ? (uint8_t)kFilterTypes[dials->filterType] : 0xFF;
}

// every field but set's padding
bool ua_mod_dials_equal(const tUaModDials * a, const tUaModDials * b) {
    size_t from = offsetof(tUaModDials, filterType);

    return (a->set == b->set) && (memcmp(&a->filterType, &b->filterType, sizeof(tUaModDials) - from) == 0);
}

int ua_filter_type_of_step(int step) {
    return ((step >= 0) && (step < (int)COUNT(kFilterTypes))) ? kFilterTypes[step] : 0x7F;
}

void ua_mod_dials_from_zone(const tEmuZone * zone, tUaModDials * out) {
    const tEmuEnvelope * env[UA_MOD_ENVS] = {&zone->filterEnv, &zone->auxEnv};

    *out = (tUaModDials){
        .filterType = index_of(kFilterTypes, COUNT(kFilterTypes), zone->filter.type), .freq = zone->filter.freq, .q = zone->filter.q,
    };

    if (!zone->filter.present) {   // notes §4: a voice with no filter of its own shows one fully open
        out->filterType = 0;
        out->freq       = 255;
        out->q          = 0;
    }

    for (int e = 0; e < UA_MOD_ENVS; e++) {
        if (!env[e]->present || env[e]->seconds) {   // notes §4: none of its own (or an SFZ's, in seconds) - an empty one
            continue;
        }

        for (int s = 0; s < EMU_ENV_STAGES; s++) {
            out->envRate[e][s]  = clamp((int)lround(env[e]->time[s] * 254.0), 0, 127);
            out->envLevel[e][s] = clamp((int)lround(env[e]->level[s]), -100, 100);
        }
    }

    for (int l = 0; l < 2; l++) {
        const tEmuLfo * lfo = &zone->lfo[l];

        out->lfoRate[l]      = lfo->rate;
        out->lfoShape[l]     = ((lfo->shape >= -1) && (lfo->shape < UA_LFO_SHAPES - 2)) ? lfo->shape + 1 : UA_LFO_SHAPES - 1;
        out->lfoDelay[l]     = lfo->delay;
        out->lfoVariation[l] = lfo->variation;
        out->lfoSync[l]      = lfo->freeRun ? 1 : 0;
        out->lag[l]          = clamp(zone->lag[l], 0, 15);
    }

    for (int m = 0; m < EMU_MORPHS; m++) {
        out->morph[m] = zone->filter.present ? zone->filter.morph[m] : MORPH_FLAT;
    }

    out->chorus      = zone->start.chorusAmount;   // notes §5
    out->chorusWidth = zone->start.chorusWidth + 128;
    out->chorusDelay = zone->start.chorusDelay;
    out->startOffset = zone->start.startOffset;
    out->glide       = zone->start.glideRate;

    for (int c = 0; c < EMU_CORDS; c++) {
        out->cordSource[c] = index_of(kSources, COUNT(kSources), zone->cord[c].source);
        out->cordDest[c]   = index_of(kDests, COUNT(kDests), zone->cord[c].destination);
        out->cordAmount[c] = (int)lround(zone->cord[c].amount * 100.0 / 127.0);
    }
}

void ua_mod_dials_apply(tEmuZone * zone, const tUaModDials * dials, const tUaModDials * ref) {
    tEmuEnvelope * env[UA_MOD_ENVS] = {&zone->filterEnv, &zone->auxEnv};

    zone->filter.type        = (uint8_t)chosen(zone->filter.type, dials->filterType, ref->filterType, kFilterTypes, COUNT(kFilterTypes));
    zone->filter.freq        = (uint8_t)clamp(zone->filter.freq + dials->freq - ref->freq, 0, 255);
    zone->filter.q           = (uint8_t)clamp(zone->filter.q + dials->q - ref->q, 0, 127);

    for (int m = 0; m < EMU_MORPHS; m++) {
        zone->filter.morph[m] = (uint8_t)clamp(zone->filter.morph[m] + dials->morph[m] - ref->morph[m], 0, 127);
    }

    zone->start.chorusAmount = (uint8_t)clamp(zone->start.chorusAmount + dials->chorus - ref->chorus, 0, 127);   // notes §5
    zone->start.chorusWidth  = (int8_t)clamp(zone->start.chorusWidth + dials->chorusWidth - ref->chorusWidth, -128, 0);
    zone->start.chorusDelay  = (int8_t)clamp(zone->start.chorusDelay + dials->chorusDelay - ref->chorusDelay, -32, 32);
    zone->start.startOffset  = (uint8_t)clamp(zone->start.startOffset + dials->startOffset - ref->startOffset, 0, 127);
    zone->start.glideRate    = (uint8_t)clamp(zone->start.glideRate + dials->glide - ref->glide, 0, 127);

    for (int e = 0; e < UA_MOD_ENVS; e++) {
        if (!env[e]->present || env[e]->seconds) {   // notes §4: an empty envelope for the dials to fill
            *env[e] = (tEmuEnvelope){
                .present = true
            };
        }

        for (int s = 0; s < EMU_ENV_STAGES; s++) {
            int rate = dials->envRate[e][s] - ref->envRate[e][s];
            int lvl  = dials->envLevel[e][s] - ref->envLevel[e][s];

            if (rate != 0) {
                env[e]->time[s] = (float)(clamp((int)lround(env[e]->time[s] * 254.0) + rate, 0, 127) / 254.0);
            }

            if (lvl != 0) {
                env[e]->level[s] = (float)fmin(100.0, fmax(-100.0, env[e]->level[s] + lvl));
            }
        }
    }

    for (int l = 0; l < 2; l++) {
        tEmuLfo * lfo = &zone->lfo[l];

        lfo->rate      = (uint8_t)clamp(lfo->rate + dials->lfoRate[l] - ref->lfoRate[l], 0, 127);
        lfo->delay     = (uint8_t)clamp(lfo->delay + dials->lfoDelay[l] - ref->lfoDelay[l], 0, 127);
        lfo->variation = (uint8_t)clamp(lfo->variation + dials->lfoVariation[l] - ref->lfoVariation[l], 0, 100);

        if ((dials->lfoShape[l] != ref->lfoShape[l]) && (dials->lfoShape[l] < UA_LFO_SHAPES - 1)) {
            lfo->shape = (int8_t)(dials->lfoShape[l] - 1);
        }

        if (dials->lfoSync[l] != ref->lfoSync[l]) {
            lfo->freeRun = dials->lfoSync[l] != 0;
        }
        zone->lag[l]   = (uint8_t)clamp(zone->lag[l] + dials->lag[l] - ref->lag[l], 0, 15);
    }

    for (int c = 0; c < EMU_CORDS; c++) {
        tEmuCord * cord = &zone->cord[c];

        cord->source      = (uint8_t)chosen(cord->source, dials->cordSource[c], ref->cordSource[c], kSources, COUNT(kSources));
        cord->destination = (uint8_t)chosen(cord->destination, dials->cordDest[c], ref->cordDest[c], kDests, COUNT(kDests));

        if (dials->cordAmount[c] != ref->cordAmount[c]) {
            cord->amount = (int8_t)clamp(cord->amount + (int)lround((dials->cordAmount[c] - ref->cordAmount[c]) * 1.27), -127, 127);
        }
    }
}
