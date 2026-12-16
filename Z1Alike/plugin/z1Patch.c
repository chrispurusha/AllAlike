/*
 * Z1Alike - Singles: reading them out of .syx and .mid files, and writing one back.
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
// Notes: Docs/code-notes/z1Patch.md - "// notes §k" refers there.

#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "z1Patch.h"
#include "presetBanks.h"

#include <sys/stat.h>

#define SOUNDS_FOLDER        "Library/Application Support/Z1Alike/Patches"   // under $HOME
#define PRESETS_FOLDER       "Library/Application Support/Z1Alike"           // beside prefs.txt
#define PRESETS_FILE         "Presets.syx"

// notes §1: a program is the instrument's current-program dump, 576 bytes packed seven to eight
#define PROGRAM_BYTES        (576)
#define PACKED_AT            (6)
#define PACKED_BYTES         (Z1_SINGLE_LENGTH - PACKED_AT - 1)
#define PROGRAM_DUMP         (0x40)
#define BANK_DUMP            (0x4C)
#define MODEL_ID             (0x46)
#define NAME_AT              (0)
#define OSC1_TYPE_AT         (154)  // notes §10: each oscillator's type, then its block
#define OSC_BLOCK            (52)
#define MIXER_OSC_AT         (280)  // notes §10: OSC 1's two mixer outputs, then OSC 2's
#define MIXER_OSC_BYTES      (6)
#define RING_TYPE            (4)
#define FILTER1_ROUTES_AT    (321)  // notes §16: Mod1 source and intensity, then Mod2's
#define FILTER2_ROUTES_AT    (348)
#define Z1_SOURCE_LFO1       (6)    // the Z1's modulation sources: Off, EG1-4, Amp EG, then LFO1-4
#define Z1_SOURCE_LFO4       (9)
#define VOICE_ASSIGN_AT      (18)   // notes §15: bits 3-4, 0 Mono-Multi, 1 Mono-Single, 2 Poly
#define SUB_AT               (258)  // notes §12: the sub oscillator's own octave, semitone and fine tune
#define LARGEST_MESSAGE      (256 * 1024)

#define MAX_FILE_BYTES       (16 * 1024 * 1024)
#define MAX_FOLDER_FILES     (4096)

static const uint8_t kHeader[6] = {0xF0, 0x42, 0x30, MODEL_ID, PROGRAM_DUMP, 0x01};

// notes §11: where a Z1 field sits and how its value becomes a Z1Alike parameter's plain value
typedef struct {
    uint32_t paramId;
    uint16_t at;
    uint8_t  shift, width;
    bool     sign;
    uint8_t  slot;    // 0 every program; 1 or 2 only while that oscillator's type is model
    uint8_t  model;   // tZ1Model
    float    scale;   // plain = raw x scale + offset, or through a value map
    int16_t  offset;
    int16_t  map;     // -1 none
    int16_t  low;     // the map's first raw value
} tZ1ProgramField;

#include "z1ProgramMap.inc"

#define FIELD_COUNT    (sizeof(kZ1ProgramFields) / sizeof(kZ1ProgramFields[0]))

// notes §1: each group of up to seven bytes follows a byte holding their top bits
static size_t unpack(const uint8_t * in, size_t n, uint8_t * out, size_t room) {
    size_t made = 0;

    for (size_t i = 0; i < n;) {
        uint8_t high = in[i++];

        for (int k = 0; (k < 7) && (i < n) && (made < room); k++) {
            out[made++] = (uint8_t)((in[i++] & 0x7F) | (((high >> k) & 1) << 7));
        }
    }

    return made;
}

static void pack(const uint8_t * in, uint8_t * out) {
    for (size_t g = 0, o = 0; g < PROGRAM_BYTES; g += 7) {
        uint8_t * high = &out[o++];

        *high = 0;

        for (size_t k = 0; (k < 7) && (g + k < PROGRAM_BYTES); k++) {
            *high   |= (uint8_t)(((in[g + k] >> 7) & 1) << k);
            out[o++] = in[g + k] & 0x7F;
        }
    }
}

static void program_of(const uint8_t single[Z1_SINGLE_LENGTH], uint8_t program[PROGRAM_BYTES]) {
    memset(program, 0, PROGRAM_BYTES);
    (void)unpack(single + PACKED_AT, PACKED_BYTES, program, PROGRAM_BYTES);
}

static void single_of(const uint8_t program[PROGRAM_BYTES], uint8_t single[Z1_SINGLE_LENGTH]) {
    memcpy(single, kHeader, sizeof(kHeader));
    pack(program, single + PACKED_AT);
    single[Z1_SINGLE_LENGTH - 1] = 0xF7;
}

static bool korg_message(const uint8_t * m, size_t len, uint8_t command) {
    return (len > 6) && (m[1] == 0x42) && ((m[2] & 0xF0) == 0x30) && (m[3] == MODEL_ID) && (m[4] == command) && (m[len - 1] == 0xF7);
}

// notes §2: a program dump is a Single; a bank dump is split into its programs
static int add_if_single(const uint8_t * m, size_t len, uint8_t(*singles)[Z1_SINGLE_LENGTH], int count, int capacity) {
    static uint8_t programs[LARGEST_MESSAGE];

    if ((count < capacity) && (len == Z1_SINGLE_LENGTH) && korg_message(m, len, PROGRAM_DUMP)) {
        memcpy(singles[count], m, Z1_SINGLE_LENGTH);
        singles[count][2] = 0x30;
        return count + 1;
    }

    if (korg_message(m, len, BANK_DUMP)) {
        for (size_t at = 6; at <= 9; at++) {   // notes §2: take the header length that splits the data evenly
            size_t made = unpack(m + at, len - at - 1, programs, sizeof(programs));

            if ((made >= PROGRAM_BYTES) && ((made % PROGRAM_BYTES) == 0)) {
                for (size_t p = 0; (p < made) && (count < capacity); p += PROGRAM_BYTES) {
                    single_of(&programs[p], singles[count++]);
                }

                break;
            }
        }
    }
    return count;
}

static int from_syx(const uint8_t * d, size_t n, uint8_t(*singles)[Z1_SINGLE_LENGTH], int capacity) {
    int count = 0;

    for (size_t i = 0; i < n; i++) {
        if (d[i] != 0xF0) {
            continue;
        }
        size_t end = i + 1;

        while ((end < n) && (d[end] != 0xF7)) {
            end++;
        }

        if (end >= n) {
            break;
        }
        count = add_if_single(&d[i], end + 1 - i, singles, count, capacity);
        i     = end;
    }

    return count;
}

static bool vlq(const uint8_t * d, size_t n, size_t * i, uint32_t * value) {
    *value = 0;

    for (int k = 0; (k < 4) && (*i < n); k++) {
        uint8_t b = d[(*i)++];

        *value = (*value << 7) | (b & 0x7Fu);

        if ((b & 0x80u) == 0) {
            return true;
        }
    }

    return false;
}

// notes §2: every SysEx event of every track; an F7 event continues the message before it
static int from_mid(const uint8_t * d, size_t n, uint8_t(*singles)[Z1_SINGLE_LENGTH], int capacity) {
    static uint8_t pending[LARGEST_MESSAGE];
    int            count = 0;
    size_t         i     = 14;

    while ((i + 8 <= n) && (count < capacity)) {
        uint32_t length = ((uint32_t)d[i + 4] << 24) | ((uint32_t)d[i + 5] << 16) | ((uint32_t)d[i + 6] << 8) | d[i + 7];
        size_t   j      = i + 8;
        size_t   end    = (j + length <= n) ? (j + length) : n;
        size_t   have   = 0;
        bool     open   = false;
        uint8_t  status = 0;

        if (memcmp(&d[i], "MTrk", 4) != 0) {
            i = end;
            continue;
        }

        while (j < end) {
            uint32_t delta, size;

            if (!vlq(d, end, &j, &delta) || (j >= end)) {
                break;
            }
            uint8_t  b = d[j];

            if (b == 0xFF) {
                j += 2;

                if (!vlq(d, end, &j, &size)) {
                    break;
                }
                j += size;
            } else if ((b == 0xF0) || (b == 0xF7)) {
                j++;

                if (!vlq(d, end, &j, &size) || (j + size > end)) {
                    break;
                }

                if (b == 0xF0) {
                    pending[0] = 0xF0;
                    have       = 1;
                    open       = true;
                }

                for (uint32_t k = 0; open && (k < size); k++) {
                    if (have >= sizeof(pending)) {
                        open = false;   // too long for a Single
                    } else {
                        pending[have++] = d[j + k];
                    }
                }

                j += size;

                if (open && (have > 0) && (pending[have - 1] == 0xF7)) {
                    count = add_if_single(pending, have, singles, count, capacity);
                    open  = false;
                }
            } else {
                if ((b & 0x80u) != 0) {
                    status = b;
                    j++;
                }
                j += (((status & 0xF0u) == 0xC0u) || ((status & 0xF0u) == 0xD0u)) ? 1 : 2;
            }
        }
        i = end;
    }
    return count;
}

int z1_patch_read_file(const char * path, uint8_t(*singles)[Z1_SINGLE_LENGTH], int capacity) {
    FILE *    f = fopen(path, "rb");
    uint8_t * d;
    long      n;
    int       count;

    if (f == NULL) {
        return 0;
    }

    if ((fseek(f, 0, SEEK_END) != 0) || ((n = ftell(f)) <= 0) || (n > MAX_FILE_BYTES) || (fseek(f, 0, SEEK_SET) != 0)) {
        fclose(f);
        return 0;
    }
    d     = (uint8_t *)malloc((size_t)n);

    if ((d == NULL) || (fread(d, 1, (size_t)n, f) != (size_t)n)) {
        free(d);
        fclose(f);
        return 0;
    }
    fclose(f);
    count = ((n >= 14) && (memcmp(d, "MThd", 4) == 0)) ? from_mid(d, (size_t)n, singles, capacity) : from_syx(d, (size_t)n, singles, capacity);
    free(d);
    return count;
}

// notes §10: the Z1's oscillator types as the engine's models; 0 for one it does not have
static int model_of_type(int type) {
    static const uint8_t kModels[13] = {
        kZ1ModelStd, kZ1ModelComb, kZ1ModelVpm,              0, kZ1ModelMod,   kZ1ModelMod, kZ1ModelMod,
        0,                      0, kZ1ModelBrass, kZ1ModelReed, kZ1ModelPluck, 0
    };

    return ((type >= 0) && (type < 13)) ? kModels[type] : 0;
}

static int type_of_model(int model, int had, int was) {
    static const uint8_t kTypes[8] = {0, 0, 1, 2, 4, 9, 10, 11};

    return (had == model) ? was : kTypes[(model >= 0) && (model < 8) ? model : 0];
}

// notes §10: the OSC Set holding these two models, a model it cannot hold being Standard; -1 if only swapped
static int set_of(int m1, int m2) {
    m1 = (m1 == 0) ? kZ1ModelStd : m1;
    m2 = (m2 == 0) ? kZ1ModelStd : m2;

    if ((m1 == kZ1ModelBrass) || (m1 == kZ1ModelReed) || (m1 == kZ1ModelPluck)) {
        return (m1 == kZ1ModelBrass) ? 9 : ((m1 == kZ1ModelReed) ? 10 : 11);
    }

    for (int set = 0; set < 9; set++) {
        if (((int)z1_osc_set_model(set, 1) == m1) && ((int)z1_osc_set_model(set, 2) == m2)) {
            return set;
        }
    }

    return -1;
}

static void swap_oscillators(uint8_t program[PROGRAM_BYTES]) {
    uint8_t keep[OSC_BLOCK];

    memcpy(keep, &program[OSC1_TYPE_AT], OSC_BLOCK);
    memcpy(&program[OSC1_TYPE_AT], &program[OSC1_TYPE_AT + OSC_BLOCK], OSC_BLOCK);
    memcpy(&program[OSC1_TYPE_AT + OSC_BLOCK], keep, OSC_BLOCK);
    memcpy(keep, &program[MIXER_OSC_AT], MIXER_OSC_BYTES);
    memcpy(&program[MIXER_OSC_AT], &program[MIXER_OSC_AT + MIXER_OSC_BYTES], MIXER_OSC_BYTES);
    memcpy(&program[MIXER_OSC_AT + MIXER_OSC_BYTES], keep, MIXER_OSC_BYTES);
}

// notes §10: true if the oscillators must trade places for an OSC Set to hold them
static bool needs_swap(const uint8_t program[PROGRAM_BYTES]) {
    int m1 = model_of_type(program[OSC1_TYPE_AT]);
    int m2 = model_of_type(program[OSC1_TYPE_AT + OSC_BLOCK]);

    return (set_of(m1, m2) < 0) && (set_of(m2, m1) >= 0);
}

// notes §10: the model each slot plays once the pair fits an OSC Set: what no set holds stands as Standard
static void effective_models(const uint8_t program[PROGRAM_BYTES], int * m1, int * m2) {
    *m1 = model_of_type(program[OSC1_TYPE_AT]);
    *m2 = model_of_type(program[OSC1_TYPE_AT + OSC_BLOCK]);
    *m1 = (*m1 == 0) ? kZ1ModelStd : *m1;
    *m2 = (*m2 == 0) ? kZ1ModelStd : *m2;

    if (set_of(*m1, *m2) < 0) {
        *m1 = (*m1 == kZ1ModelMod) ? kZ1ModelStd : *m1;
    }

    if (set_of(*m1, *m2) < 0) {
        *m2 = kZ1ModelStd;
    }
}

static int32_t raw_value(const uint8_t program[PROGRAM_BYTES], const tZ1ProgramField * f) {
    uint32_t mask = (f->width >= 8) ? 0xFFu : ((1u << f->width) - 1u);
    int32_t  raw  = (int32_t)((program[f->at] >> f->shift) & mask);

    if (f->sign && (raw & (int32_t)(1u << (f->width - 1)))) {
        raw -= (int32_t)(1u << f->width);
    }
    return raw;
}

static void set_raw(uint8_t program[PROGRAM_BYTES], const tZ1ProgramField * f, int32_t value) {
    uint32_t mask = ((f->width >= 8) ? 0xFFu : ((1u << f->width) - 1u)) << f->shift;

    program[f->at] = (uint8_t)((program[f->at] & ~mask) | (((uint32_t)value << f->shift) & mask));
}

// notes §11: a model's field only while its slot plays that model, and the Mod rows only for a Ring
static bool field_here(const uint8_t program[PROGRAM_BYTES], const tZ1ProgramField * f) {
    int type = program[OSC1_TYPE_AT + ((f->slot - 1) * OSC_BLOCK)];

    return (f->slot == 0) || ((model_of_type(type) == f->model) && ((f->model != kZ1ModelMod) || (type == RING_TYPE)));
}

static double to_normalized(uint32_t id, double plain) {
    double lo = gZ1Params[id].plainMin;
    double hi = (gZ1Params[id].flags & SYNTHLIB_PARAM_LIST) ? (double)gZ1Params[id].stepCount : gZ1Params[id].plainMax;

    return (hi > lo) ? fmin(1.0, fmax(0.0, (plain - lo) / (hi - lo))) : 0.0;
}

static double to_plain(uint32_t id, double normalized) {
    double lo = gZ1Params[id].plainMin;
    double hi = (gZ1Params[id].flags & SYNTHLIB_PARAM_LIST) ? (double)gZ1Params[id].stepCount : gZ1Params[id].plainMax;

    return lo + (fmin(1.0, fmax(0.0, normalized)) * (hi - lo));
}

static bool plain_of(const tZ1ProgramField * f, int32_t raw, double * plain) {
    if (f->map >= 0) {
        int k = raw - f->low;

        k      = (k < 0) ? 0 : ((k > 63) ? 63 : k);                           // notes §11: a stored value outside the field's range
        *plain = (kZ1ValueMaps[f->map][k] < 0) ? 0 : kZ1ValueMaps[f->map][k]; // notes §11: no counterpart
        return true;
    }
    *plain = (raw * (double)f->scale) + f->offset;
    return true;
}

static int32_t raw_of(const tZ1ProgramField * f, double plain) {
    if (f->map >= 0) {
        int best = 0;

        for (int k = 0; k < 64; k++) {   // the nearest value the map reaches
            if ((kZ1ValueMaps[f->map][k] >= 0) && (fabs(kZ1ValueMaps[f->map][k] - plain) < fabs(kZ1ValueMaps[f->map][best] - plain))) {
                best = k;
            }
        }

        return best + f->low;
    }
    return (int32_t)lround((plain - f->offset) / f->scale);
}

// notes §16: a cutoff's two Z1 routes, an LFO among them into the filter's LFO slot
static void cutoff_routes(const uint8_t program[PROGRAM_BYTES], double normalized[kZ1ParamCount], int at, uint32_t sourceId,
                          uint32_t intensityId, uint32_t lfoId, uint32_t lfoIntensityId) {
    int                     s1 = program[at], s2 = program[at + 2];
    bool                    lfo1 = (s1 >= Z1_SOURCE_LFO1) && (s1 <= Z1_SOURCE_LFO4), lfo2 = (s2 >= Z1_SOURCE_LFO1) && (s2 <= Z1_SOURCE_LFO4);
    int                     lfoRoute, other;
    const tZ1ProgramField * sourceField = NULL;
    double                  plain;

    if (lfo2) {
        lfoRoute = at + 2;
        other    = at;
    } else if (lfo1) {
        lfoRoute = at;
        other    = at + 2;
    } else {
        return;
    }
    normalized[lfoId]          = to_normalized(lfoId, program[lfoRoute] - Z1_SOURCE_LFO1);
    normalized[lfoIntensityId] = to_normalized(lfoIntensityId, (int8_t)program[lfoRoute + 1]);

    for (size_t k = 0; k < FIELD_COUNT; k++) {
        if (kZ1ProgramFields[k].paramId == sourceId) {
            sourceField = &kZ1ProgramFields[k];
        }
    }

    if ((sourceField != NULL) && plain_of(sourceField, program[other], &plain)) {
        normalized[sourceId]    = to_normalized(sourceId, plain);
        normalized[intensityId] = to_normalized(intensityId, (int8_t)program[other + 1]);
    }
}

void z1_patch_from_single(const uint8_t single[Z1_SINGLE_LENGTH], double normalized[kZ1ParamCount]) {
    uint8_t program[PROGRAM_BYTES];

    program_of(single, program);

    if (needs_swap(program)) {
        swap_oscillators(program);
    }

    for (size_t k = 0; k < FIELD_COUNT; k++) {
        const tZ1ProgramField * f = &kZ1ProgramFields[k];
        double                  plain;

        if (field_here(program, f) && plain_of(f, raw_value(program, f), &plain)) {
            normalized[f->paramId] = to_normalized(f->paramId, plain);
        }
    }

    int     m1, m2;

    effective_models(program, &m1, &m2);
    normalized[kZ1POSCSet]                          = to_normalized(kZ1POSCSet, set_of(m1, m2));

    if (m2 == kZ1ModelMod) {   // notes §10: Ring, Cross and Sync are the Mod oscillator's three types
        normalized[kZ1POsc2ModOSCModulationType] = to_normalized(kZ1POsc2ModOSCModulationType, program[OSC1_TYPE_AT + OSC_BLOCK] - RING_TYPE);
    }

    if (model_of_type(program[OSC1_TYPE_AT]) != m1) {   // notes §10: a model the engine does not have plays as a saw
        normalized[kZ1ParamStdWave]      = 0.0;
        normalized[kZ1ParamStdWaveLevel] = 1.0;
        normalized[kZ1ParamStdRampLevel] = 0.0;
        normalized[kZ1ParamStdSineLevel] = 0.0;
        normalized[kZ1ParamStdWaveForm]  = 0.5;
    }
    // notes §12: the sub oscillator's pitch, against OSC 1's
    int     sub    = (12 * ((int)program[SUB_AT] - (int)program[OSC1_TYPE_AT + 1])) + ((int8_t)program[SUB_AT + 1] - (int8_t)program[OSC1_TYPE_AT + 2]);

    normalized[kZ1PSubOSCPitchSource]               = 0.0;
    normalized[kZ1PSubOSCRelativeSemiTone]          = to_normalized(kZ1PSubOSCRelativeSemiTone, sub);
    normalized[kZ1PSubOSCRelativeFineTune]          = to_normalized(kZ1PSubOSCRelativeFineTune, (int8_t)program[SUB_AT + 2] - (int8_t)program[OSC1_TYPE_AT + 3]);
    normalized[kZ1ParamAmpStart]                    = 0.0; // notes §13: the Z1's amp EG has no Start Level; it starts from zero
    normalized[kZ1POsc1PluckOSCAttackNoiseFilterFc] = 1.0; // notes §14: the Z1's pluck noise is not filtered
    cutoff_routes(program, normalized, FILTER1_ROUTES_AT, kZ1PFilter1CutoffFrequencyModSource, kZ1PFilter1CutoffFrequencyModIntensity,
                  kZ1PFilter1CutoffFrequencyModLFO, kZ1PFilter1CutoffFrequencyModLFOInt);
    cutoff_routes(program, normalized, FILTER2_ROUTES_AT, kZ1PFilter2CutoffFrequencyModSource, kZ1PFilter2CutoffFrequencyModIntensity,
                  kZ1PFilter2CutoffFrequencyModLFO, kZ1PFilter2CutoffFrequencyModLFOInt);
    int     assign = (program[VOICE_ASSIGN_AT] >> 3) & 3;  // notes §15

    normalized[kZ1ParamPolyMode]                    = (assign < 2) ? 1.0 : 0.0;

    if (assign < 2) {
        normalized[kZ1PTriggerModeRetriggerVelocityControl] = to_normalized(kZ1PTriggerModeRetriggerVelocityControl, assign);
    }
}

void z1_patch_name(const uint8_t single[Z1_SINGLE_LENGTH], char name[Z1_SINGLE_NAME_LENGTH + 1]) {
    uint8_t program[PROGRAM_BYTES];
    int     n = Z1_SINGLE_NAME_LENGTH;

    program_of(single, program);

    for (int i = 0; i < Z1_SINGLE_NAME_LENGTH; i++) {
        uint8_t c = program[NAME_AT + i];

        name[i] = ((c >= 32) && (c < 127)) ? (char)c : ' ';
    }

    while ((n > 0) && (name[n - 1] == ' ')) {
        n--;
    }
    name[n] = '\0';
}

void z1_patch_to_single(const double normalized[kZ1ParamCount], const uint8_t * base, const char * name, uint8_t out[Z1_SINGLE_LENGTH]) {
    uint8_t program[PROGRAM_BYTES];
    double  was[kZ1ParamCount];
    size_t  len     = (name != NULL) ? strlen(name) : 0;
    bool    swapped = false;

    memset(program, 0, sizeof(program));

    for (uint32_t id = 0; id < kZ1ParamCount; id++) {
        was[id] = -1.0;   // a field the base did not hold is always written
    }

    if (base != NULL) {
        program_of(base, program);
        z1_patch_from_single(base, was);
        swapped = needs_swap(program);
    }

    if (swapped) {
        swap_oscillators(program);
    }
    // notes §10: the OSC Set decides the two oscillators' types, kept as they came where the model is the same
    int     set     = (int)lround(to_plain(kZ1POSCSet, normalized[kZ1POSCSet]));
    int     m1, m2;

    effective_models(program, &m1, &m2);
    program[OSC1_TYPE_AT] = (uint8_t)type_of_model(z1_osc_set_model(set, 1), m1, program[OSC1_TYPE_AT]);

    if (set < 9) {   // a one-oscillator set leaves OSC 2 as it was
        int ring = RING_TYPE + (int)lround(to_plain(kZ1POsc2ModOSCModulationType, normalized[kZ1POsc2ModOSCModulationType]));

        program[OSC1_TYPE_AT + OSC_BLOCK] = (uint8_t)((z1_osc_set_model(set, 2) == kZ1ModelMod) ? ring
                                                       : type_of_model(z1_osc_set_model(set, 2), m2, program[OSC1_TYPE_AT + OSC_BLOCK]));
    }

    for (size_t k = 0; k < FIELD_COUNT; k++) {
        const tZ1ProgramField * f     = &kZ1ProgramFields[k];
        int32_t                 steps = gZ1Params[f->paramId].stepCount;

        if (!field_here(program, f)) {
            continue;
        }

        if ((base != NULL) && (lround(normalized[f->paramId] * steps) == lround(was[f->paramId] * steps))) {
            continue;   // notes §4: a byte is kept as it came unless its parameter changed
        }
        set_raw(program, f, raw_of(f, to_plain(f->paramId, normalized[f->paramId])));
    }

    if (swapped) {
        swap_oscillators(program);
    }

    for (size_t i = 0; (name != NULL) && (i < Z1_SINGLE_NAME_LENGTH); i++) {
        char c = (i < len) ? name[i] : ' ';

        program[NAME_AT + i] = ((c >= 32) && (c < 127)) ? (uint8_t)c : ' ';
    }

    single_of(program, out);
}

void z1_patch_address(uint8_t single[Z1_SINGLE_LENGTH], int number) {
    (void)single;   // notes §1: a program dump carries no address
    (void)number;
}

void z1_patch_init_single(uint8_t out[Z1_SINGLE_LENGTH]) {
    double values[kZ1ParamCount];

    for (uint32_t id = 0; id < kZ1ParamCount; id++) {
        values[id] = gZ1Params[id].defaultNormalized;
    }

    z1_patch_to_single(values, NULL, "Init", out);
}

bool z1_patch_save_file(const char * path, const uint8_t single[Z1_SINGLE_LENGTH]) {
    FILE * f = fopen(path, "wb");
    bool   ok;

    if (f == NULL) {
        return false;
    }
    ok = fwrite(single, 1, Z1_SINGLE_LENGTH, f) == Z1_SINGLE_LENGTH;
    return (fclose(f) == 0) && ok;
}

const char * z1_patch_sounds_folder(void) {
    static char folder[1024];

    snprintf(folder, sizeof(folder), "%s/%s", getenv("HOME") ? getenv("HOME") : "", SOUNDS_FOLDER);
    return folder;
}

static bool patch_file_name(const char * name) {
    size_t n = strlen(name);

    return (name[0] != '.') && (n > 4) && ((strcasecmp(name + n - 4, ".syx") == 0) || (strcasecmp(name + n - 4, ".mid") == 0));
}

static int by_name(const void * a, const void * b) {
    return strcasecmp(*(const char *const *)a, *(const char *const *)b);
}

// ---- the presets - notes §5 ---------------------------------------------------------------------------------


#if defined (__linux__)
#include "synthlibPluginFiles.h"

// on the MPC: the user's AllAlike Presets/Z1Alike.syx at the top of the drive, else Content/ in the plug-in's own folder
// (the library is <drive>/VST2 Plugins/<folder>/VST/) - SynthLib's synthlibPluginFiles notes
const char * z1_presets_path(void) {
    static char path[1024];
    char        dir[1024];

    if (synthlib_plugin_user_bank((const void *)z1_presets_path, 4, "AllAlike Presets", "Z1Alike", path, sizeof(path))) {
        return path;
    }

    if (!synthlib_plugin_library_dir((const void *)z1_presets_path, 2, dir, sizeof(dir))) {
        return "";
    }
    snprintf(path, sizeof(path), "%s/Content/%s", dir, PRESETS_FILE);
    return path;
}
#else

const char * z1_presets_path(void) {
    static char path[1024];

    snprintf(path, sizeof(path), "%s/%s/%s", getenv("HOME") ? getenv("HOME") : "", PRESETS_FOLDER, PRESETS_FILE);
    return path;
}
#endif

// slots past what was found are Init, and each is addressed to its own place
static void fill_and_address(uint8_t singles[Z1_PRESETS][Z1_SINGLE_LENGTH], int found) {
    for (int i = 0; i < Z1_PRESETS; i++) {
        if (i >= found) {
            z1_patch_init_single(singles[i]);
        }
        z1_patch_address(singles[i], i + 1);
    }
}

// notes §6: in file order from A000; what is left over is Init
int z1_presets_read_file(const char * path, uint8_t singles[Z1_PRESETS][Z1_SINGLE_LENGTH]) {
    int count = z1_patch_read_file(path, singles, Z1_PRESETS);

    fill_and_address(singles, count);
    return count;
}

// notes §6: every .syx and .mid in the folder, in name order, one after the other
int z1_presets_read_folder(const char * folder, uint8_t singles[Z1_PRESETS][Z1_SINGLE_LENGTH]) {
    const char *    names[MAX_FOLDER_FILES];
    int             files = 0, count = 0;
    DIR *           dir = opendir(folder);
    struct dirent * e;
    char            path[2048];

    if (dir == NULL) {
        return 0;
    }

    while (((e = readdir(dir)) != NULL) && (files < MAX_FOLDER_FILES)) {
        if (patch_file_name(e->d_name)) {
            names[files++] = strdup(e->d_name);
        }
    }
    closedir(dir);
    qsort(names, (size_t)files, sizeof(names[0]), by_name);

    for (int i = 0; i < files; i++) {
        if ((names[i] != NULL) && (count < Z1_PRESETS)) {
            snprintf(path, sizeof(path), "%s/%s", folder, names[i]);
            count += z1_patch_read_file(path, &singles[count], Z1_PRESETS - count);
        }
        free((void *)names[i]);
    }

    fill_and_address(singles, count);
    return count;
}

// ---- the presets - notes §5: SynthLib's presetBanks holds them -------------------------------------------

static const char * (*gStartFolder)(void);
static void         (*gChanged)(int bank, int to);

static const char * start_folder(void) {
    return (gStartFolder != NULL) ? gStartFolder() : z1_patch_sounds_folder();
}

static void banks_changed(int bank, int to) {
    if (gChanged != NULL) {
        gChanged(bank, to);
    }
}

static void init_single(uint8_t * out) {
    z1_patch_init_single(out);
}

static void address_single(uint8_t * single, int number) {
    z1_patch_address(single, number);
}

static void name_single(const uint8_t * single, char * out) {
    z1_patch_name(single, out);
}

static int read_singles(const char * path, uint8_t * singles, int capacity) {
    return z1_patch_read_file(path, (uint8_t(*)[Z1_SINGLE_LENGTH]) singles, capacity);
}

tPresetBanks * z1_presets(void) {
    static tPresetBanks * pb;

    if (pb == NULL) {
        pb = preset_banks_create(&(tPresetBanksDesc){
            .title         = "Z1Alike",
            .singleLength  = Z1_SINGLE_LENGTH,
            .nameLength    = Z1_SINGLE_NAME_LENGTH,
            .bankSize      = Z1_BANK_SIZE,
            .minBanks      = Z1_FACTORY_BANKS,
            .maxBanks      = Z1_MAX_BANKS,
            .numberedBanks = false,
            .path          = z1_presets_path,
            .initSingle    = init_single,
            .address       = address_single,
            .name          = name_single,
            .readFile      = read_singles,
            .startFolder   = start_folder,
            .changed       = banks_changed,
        });
    }
    return pb;
}

void z1_presets_set_hooks(const char * (*startFolder)(void), void (*changed)(int bank, int to)) {
    gStartFolder = startFolder;
    gChanged     = changed;
}

void z1_preset_label(int number, char * out, size_t len) {
    char letters[8];

    preset_banks_letters(((number - 1) / Z1_BANK_SIZE) + 1, letters, sizeof(letters));
    snprintf(out, len, "%s%03d", letters, ((number - 1) % Z1_BANK_SIZE));   // the instrument counts from 000
}

int z1_presets_banks(void) {
    return preset_banks_banks(z1_presets());
}

int z1_presets_count(void) {
    return preset_banks_count(z1_presets());
}

bool z1_presets_refresh(void) {
    return preset_banks_refresh(z1_presets());
}

const uint8_t * z1_presets_single(int number) {
    return preset_banks_single(z1_presets(), number);
}

const char * z1_presets_name(int number) {
    return preset_banks_name(z1_presets(), number);
}

bool z1_presets_store(int number, const uint8_t single[Z1_SINGLE_LENGTH]) {
    return preset_banks_store(z1_presets(), number, single);
}

bool z1_presets_store_all(const uint8_t singles[][Z1_SINGLE_LENGTH], int count) {
    return preset_banks_store_all(z1_presets(), (const uint8_t *)singles, count);
}

bool z1_presets_write_file(const char * path) {
    return preset_banks_write_file(z1_presets(), path);
}
