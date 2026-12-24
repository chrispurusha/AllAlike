/*
 * ProphAlike - Singles: reading them out of .syx and .mid files, and writing one back.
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
// Notes: Docs/code-notes/prophPatch.md - "// notes §k" refers there.

#include <pthread.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "prophPatch.h"
#include "presetBanks.h"
#include "soundFiles.h"
#include "synthlibPluginFiles.h"

#define SOUNDS_FOLDER      "Library/Application Support/ProphAlike/Patches"     // under $HOME
#define PRESETS_FILE       "Presets.syx"

// notes §1: a program is the instrument's current-program dump, 535 bytes packed seven to eight
#define PROGRAM_BYTES      (535)
#define PACKED_AT          (6)
#define PACKED_BYTES       (PROPH_SINGLE_LENGTH - PACKED_AT - 1)
#define PROGRAM_DUMP       (0x40)
#define BANK_DUMP          (0x4C)
#define NAME_AT            (0)
#define OSC_SET_AT         (138)    // notes §3: the Standard oscillator's bytes are its only with OSC Sets 1-4
#define STANDARD_SETS      (4)
#define LARGEST_MESSAGE    (64 * 1024)

static const uint8_t kHeader[6] = {0xF0, 0x42, 0x30, 0x41, PROGRAM_DUMP, 0x01};

// notes §3: where a parameter sits in the program, and the byte at its lowest step (negative: a signed byte)
static const struct {
    uint32_t paramId;
    uint16_t at;
    int16_t  low;
    bool     standard;   // a Standard oscillator byte
}                    kCarried[] = {
    {kProphParamVolume,         432,   0, false},
    {kProphParamOsc1Octave,     158,   0, false},
    {kProphParamOsc1Semitone,   159, -12, false},
    {kProphParamOsc1Fine,       160, -64, false},
    {kProphParamOsc2Octave,     206,   0, false},
    {kProphParamOsc2Semitone,   207, -12, false},
    {kProphParamOsc2Fine,       208, -64, false},
    {kProphParamStdWave,        172,   0, true },
    {kProphParamStdEdge,        173,   0, true },
    {kProphParamStdWaveLevel,   174,   0, true },
    {kProphParamStdRampLevel,   175,   0, true },
    {kProphParamStdWaveForm,    176, -99, true },
    {kProphParamOsc1Mix,        285,   0, false},
    {kProphParamFilterType,     316,   0, false},
    {kProphParamFilterTrim,     317,   0, false},
    {kProphParamCutoff,         318,   0, false},
    {kProphParamResonance,      329,   0, false},
    {kProphParamAmpStart,       366,   0, false},
    {kProphParamAmpAttack,      367,   0, false},
    {kProphParamAmpAttackLevel, 368,   0, false},
    {kProphParamAmpDecay,       369,   0, false},
    {kProphParamAmpBreak,       370,   0, false},
    {kProphParamAmpSlope,       371,   0, false},
    {kProphParamAmpSustain,     372,   0, false},
    {kProphParamAmpRelease,     373,   0, false},
};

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

static void program_of(const uint8_t single[PROPH_SINGLE_LENGTH], uint8_t program[PROGRAM_BYTES]) {
    memset(program, 0, PROGRAM_BYTES);
    (void)unpack(single + PACKED_AT, PACKED_BYTES, program, PROGRAM_BYTES);
}

static void single_of(const uint8_t program[PROGRAM_BYTES], uint8_t single[PROPH_SINGLE_LENGTH]) {
    memcpy(single, kHeader, sizeof(kHeader));
    pack(program, single + PACKED_AT);
    single[PROPH_SINGLE_LENGTH - 1] = 0xF7;
}

static bool korg_message(const uint8_t * m, size_t len, uint8_t command) {
    return (len > 6) && (m[1] == 0x42) && ((m[2] & 0xF0) == 0x30) && (m[3] == 0x41) && (m[4] == command) && (m[len - 1] == 0xF7);
}

// notes §2: a program dump is a Single; a bank dump is split into its programs
#define SINGLE(singles, i)    ((singles) + ((size_t)(i) * PROPH_SINGLE_LENGTH))

static int add_if_single(const uint8_t * m, size_t len, uint8_t * singles, int count, int capacity) {
    static uint8_t programs[LARGEST_MESSAGE];

    if ((count < capacity) && (len == PROPH_SINGLE_LENGTH) && korg_message(m, len, PROGRAM_DUMP)) {
        memcpy(SINGLE(singles, count), m, PROPH_SINGLE_LENGTH);
        SINGLE(singles, count)[2] = 0x30;
        return count + 1;
    }

    if (korg_message(m, len, BANK_DUMP)) {
        for (size_t at = 6; at <= 8; at++) {   // notes §2: take the start that splits evenly; 8 for one program
            size_t made = unpack(m + at, len - at - 1, programs, sizeof(programs));

            if ((made >= PROGRAM_BYTES) && ((made % PROGRAM_BYTES) == 0)) {
                for (size_t p = 0; (p < made) && (count < capacity); p += PROGRAM_BYTES) {
                    single_of(&programs[p], SINGLE(singles, count++));
                }

                break;
            }
        }
    }
    return count;
}

int proph_patch_read_file(const char * path, uint8_t * singles, int capacity) {
    return sound_file_read(path, LARGEST_MESSAGE - 1, add_if_single, NULL, singles, capacity);
}

// notes §8: audio inputs are not built, and play as a Saw
static bool standard_on_osc1(const uint8_t program[PROGRAM_BYTES]) {
    return program[OSC_SET_AT] < STANDARD_SETS;
}

static int32_t stored_byte(const uint8_t program[PROGRAM_BYTES], size_t k) {
    return (kCarried[k].low < 0) ? (int32_t)(int8_t)program[kCarried[k].at] : (int32_t)program[kCarried[k].at];
}

// notes §9: a field's value, plain, from its bits (a signed field when its lowest value is below zero)
static int32_t field_value(const uint8_t program[PROGRAM_BYTES], const tProphField * f) {
    uint32_t mask = (1u << f->width) - 1u;
    int32_t  raw  = (int32_t)((program[f->at] >> f->shift) & mask);

    if ((f->low < 0) && (raw & (int32_t)(1u << (f->width - 1)))) {
        raw -= (int32_t)(1u << f->width);
    }
    return raw;
}

static void set_field(uint8_t program[PROGRAM_BYTES], const tProphField * f, int32_t value) {
    uint32_t mask = ((1u << f->width) - 1u) << f->shift;

    program[f->at] = (uint8_t)((program[f->at] & ~mask) | (((uint32_t)value << f->shift) & mask));
}

// notes §10: a model's field is the program's only while its OSC Set puts that model in that slot
static bool field_here(const uint8_t program[PROGRAM_BYTES], const tProphField * f) {
    return (f->slot == 0) || (proph_osc_set_model(program[OSC_SET_AT], f->slot) == f->model);
}

void proph_patch_from_single(const uint8_t single[PROPH_SINGLE_LENGTH], double normalized[kProphParamCount]) {
    uint8_t program[PROGRAM_BYTES];

    program_of(single, program);

    for (size_t k = 0; k < sizeof(kCarried) / sizeof(kCarried[0]); k++) {
        int32_t steps = gProphParams[kCarried[k].paramId].stepCount;
        int32_t value = stored_byte(program, k) - kCarried[k].low;

        if (kCarried[k].standard && !standard_on_osc1(program)) {
            continue;   // notes §3: another oscillator, not modelled yet; OSC 1 keeps its controls
        }
        value                           = (value < 0) ? 0 : ((value > steps) ? steps : value);
        normalized[kCarried[k].paramId] = (steps > 0) ? ((double)value / steps) : 0.0;
    }

    for (uint32_t k = 0; k < gProphFieldCount; k++) {
        const tProphField * f     = &gProphFields[k];
        int32_t             steps = gProphParams[f->paramId].stepCount;
        int32_t             value;

        if (!field_here(program, f)) {
            continue;   // another model's: its parameters keep what they had
        }
        value                  = field_value(program, f) - f->low;
        value                  = (value < 0) ? 0 : ((value > steps) ? steps : value);
        normalized[f->paramId] = (steps > 0) ? ((double)value / steps) : 0.0;   // a list of one has no steps
    }
}

void proph_patch_name(const uint8_t single[PROPH_SINGLE_LENGTH], char name[PROPH_SINGLE_NAME_LENGTH + 1]) {
    uint8_t program[PROGRAM_BYTES];
    int     n = PROPH_SINGLE_NAME_LENGTH;

    program_of(single, program);

    for (int i = 0; i < PROPH_SINGLE_NAME_LENGTH; i++) {
        uint8_t c = program[NAME_AT + i];

        name[i] = ((c >= 32) && (c < 127)) ? (char)c : ' ';
    }

    while ((n > 0) && (name[n - 1] == ' ')) {
        n--;
    }
    name[n] = '\0';
}

void proph_patch_to_single(const double normalized[kProphParamCount], const uint8_t * base, const char * name, uint8_t out[PROPH_SINGLE_LENGTH]) {
    uint8_t program[PROGRAM_BYTES];
    double  was[kProphParamCount];
    size_t  len = (name != NULL) ? strlen(name) : 0;

    memset(program, 0, sizeof(program));

    for (uint32_t id = 0; id < kProphParamCount; id++) {
        was[id] = -1.0;   // a field the base did not hold is always written
    }

    if (base != NULL) {
        program_of(base, program);
        proph_patch_from_single(base, was);
    }

    for (int pass = 0; pass < 2; pass++) {   // every program's fields first: the OSC Set decides the models'
        for (uint32_t k = 0; k < gProphFieldCount; k++) {
            const tProphField * f     = &gProphFields[k];
            int32_t             steps = gProphParams[f->paramId].stepCount;
            long                value = lround(fmin(1.0, fmax(0.0, normalized[f->paramId])) * steps);

            if (((f->slot == 0) != (pass == 0)) || !field_here(program, f)) {
                continue;
            }

            if ((base != NULL) && (value == lround(was[f->paramId] * steps))) {
                continue;   // notes §4
            }
            set_field(program, f, (int32_t)value + f->low);
        }
    }

    for (size_t k = 0; k < sizeof(kCarried) / sizeof(kCarried[0]); k++) {
        int32_t steps = gProphParams[kCarried[k].paramId].stepCount;
        long    value = lround(fmin(1.0, fmax(0.0, normalized[kCarried[k].paramId])) * steps);

        if (kCarried[k].standard && !standard_on_osc1(program)) {
            continue;
        }

        // notes §4: a byte is kept as it came unless its parameter changed
        if ((base != NULL) && (value == lround(was[kCarried[k].paramId] * steps))) {
            continue;
        }
        program[kCarried[k].at] = (uint8_t)(value + kCarried[k].low);
    }

    for (size_t i = 0; (name != NULL) && (i < PROPH_SINGLE_NAME_LENGTH); i++) {
        char c = (i < len) ? name[i] : ' ';

        program[NAME_AT + i] = ((c >= 32) && (c < 127)) ? (uint8_t)c : ' ';
    }

    single_of(program, out);
}

void proph_patch_address(uint8_t single[PROPH_SINGLE_LENGTH], int number) {
    (void)single;   // notes §1: a program dump carries no address
    (void)number;
}

void proph_patch_init_single(uint8_t out[PROPH_SINGLE_LENGTH]) {
    double values[kProphParamCount];

    for (uint32_t id = 0; id < kProphParamCount; id++) {
        values[id] = gProphParams[id].defaultNormalized;
    }

    proph_patch_to_single(values, NULL, "Init", out);
}

bool proph_patch_save_file(const char * path, const uint8_t single[PROPH_SINGLE_LENGTH]) {
    return sound_file_write(path, single, PROPH_SINGLE_LENGTH);
}

const char * proph_patch_sounds_folder(void) {
    static char folder[1024];

    snprintf(folder, sizeof(folder), "%s/%s", getenv("HOME") ? getenv("HOME") : "", SOUNDS_FOLDER);
    return folder;
}

// ---- the presets - notes §5: SynthLib's presetBanks holds them -------------------------------------------

const char * proph_presets_path(void) {
    static char path[1024];

    return synthlib_plugin_presets_path("AllAlike Presets", "ProphAlike", PRESETS_FILE, path, sizeof(path));
}

void proph_preset_label(int number, char * out, size_t len) {
    char letters[8];

    preset_banks_letters(((number - 1) / PROPH_BANK_SIZE) + 1, letters, sizeof(letters));
    snprintf(out, len, "%s%03d", letters, ((number - 1) % PROPH_BANK_SIZE));   // the instrument counts from 000
}

static tPresetBanks * gPresets;

static void presets_make(void) {
    gPresets = preset_banks_create(&(tPresetBanksDesc){
        .title         = "ProphAlike",
        .singleLength  = PROPH_SINGLE_LENGTH,
        .nameLength    = PROPH_SINGLE_NAME_LENGTH,
        .bankSize      = PROPH_BANK_SIZE,
        .minBanks      = PROPH_FACTORY_BANKS,
        .maxBanks      = PROPH_MAX_BANKS,
        .numberedBanks = false,
        .path          = proph_presets_path,
        .initSingle    = proph_patch_init_single,
        .address       = proph_patch_address,
        .name          = proph_patch_name,
        .readFile      = proph_patch_read_file,
        .label         = proph_preset_label,
    });
}

tPresetBanks * proph_presets(void) {
    static pthread_once_t once = PTHREAD_ONCE_INIT;   // any thread may ask first

    (void)pthread_once(&once, presets_make);
    return gPresets;
}

#include "prophKnobTargets.inc"

// notes §11: whose parameters the numbers from `first` on are
static const struct {
    uint8_t first, slot, model;
} kKnobBlocks[] = {
    {  0, 0, kProphModelAny}, {190, 1, kProphModelStd}, {196, 2, kProphModelStd  }, {201, 1, kProphModelComb}, {207, 2, kProphModelComb }, {213, 1, kProphModelVpm},
    {226, 2, kProphModelVpm}, {239, 2, kProphModelMod}, {243, 1, kProphModelBrass}, {248, 1, kProphModelReed}, {251, 1, kProphModelPluck},
};

// notes §11: how far along its travel a knob's curve has come
static double knob_curve(int curve, double position) {
    double at = 127.0 * position;

    if (curve == 1) {
        return 1.0 - (log(128.0 - at) / log(128.0));
    }
    return (curve == 2) ? (log(at + 1.0) / log(128.0)) : fmin(1.0, at / 126.0);
}

// notes §11: the parameter a number means in this OSC Set, and its steps from the lowest; -1 for none
static int knob_parameter(int number, int oscSet) {
    size_t   b     = (sizeof(kKnobBlocks) / sizeof(kKnobBlocks[0])) - 1;
    uint16_t at    = kKnobTarget[number];
    uint8_t  shift = (number == 183) ? 6 : ((number == 187) ? 4 : 0);   // the numbers that share a byte

    while (kKnobBlocks[b].first > number) {
        b--;
    }

    if ((at == 0) || ((kKnobBlocks[b].slot != 0) && (proph_osc_set_model(oscSet, kKnobBlocks[b].slot) != kKnobBlocks[b].model))) {
        return -1;
    }

    for (size_t k = 0; k < sizeof(kCarried) / sizeof(kCarried[0]); k++) {
        if ((kCarried[k].at == at) && (kCarried[k].standard == ((kKnobBlocks[b].slot == 1) && (kKnobBlocks[b].model == kProphModelStd)))) {
            return (int)kCarried[k].paramId;
        }
    }

    for (uint32_t k = 0; k < gProphFieldCount; k++) {
        const tProphField * f = &gProphFields[k];

        if ((f->at == at) && (f->shift == shift) && (f->slot == kKnobBlocks[b].slot) && (f->model == kKnobBlocks[b].model)) {
            return (int)f->paramId;
        }
    }

    return -1;
}

int proph_patch_knob_target(const double normalized[kProphParamCount], uint32_t assign) {
    return knob_parameter((int)lround(normalized[assign] * 255.0), (int)lround(normalized[kProphPOSCSet] * gProphParams[kProphPOSCSet].stepCount));
}

// notes §11
uint32_t proph_patch_knob(const double normalized[kProphParamCount], int knob, tProphKnobEdit out[PROPH_KNOB_PAGES]) {
    uint32_t count  = 0;
    int      oscSet = (int)lround(normalized[kProphPOSCSet] * gProphParams[kProphPOSCSet].stepCount);

    for (int page = 0; page < PROPH_KNOB_PAGES; page++) {
        const double * assign = &normalized[kProphPPE1Knob1Parameter + (((page * PROPH_KNOBS) + knob) * 4)];   // number, left, right, curve
        int            id     = knob_parameter((int)lround(assign[0] * 255.0), oscSet);

        if ((normalized[kProphPPE1SW + page] < 0.5) || (id < 0)) {
            continue;
        }
        double         x      = knob_curve((int)lround(assign[3] * 2.0), normalized[kProphPPENob1Value + knob]);
        double         steps  = gProphParams[id].stepCount;

        out[count++] = (tProphKnobEdit){
            .paramId = (uint32_t)id, .normalized = round((assign[1] + ((assign[2] - assign[1]) * x)) * steps) / steps
        };
    }

    return count;
}
