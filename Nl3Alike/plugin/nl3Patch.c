/*
 * Nl3Alike - Singles: reading them out of .syx and .mid files, and writing one back.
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
// Notes: Docs/code-notes/nl3Patch.md - "// notes §k" refers there.

#include <pthread.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nl3Patch.h"
#include "presetBanks.h"
#include "soundFiles.h"
#include "synthlibPluginFiles.h"

#define SOUNDS_FOLDER    "Library/Mobile Documents/com~apple~CloudDocs/Patches/Nord Lead 3"     // under $HOME
#define PRESETS_FILE     "Presets.syx"

// notes §1: one message
#define DEVICE_AT        (2)
#define MODEL_AT         (3)
#define COMMAND_AT       (4)
#define BANK_AT          (5)        // the Slot for a dump from a Slot
#define PROGRAM_AT       (6)
#define NAME_AT          (7)
#define CATEGORY_AT      (23)
#define VERSION_AT       (39)
#define PACKED_AT        (41)
#define PACKED_LENGTH    (NL3_SINGLE_LENGTH - PACKED_AT - 1)

#define CLAVIA           (0x33)
#define MODEL            (0x09)
#define FROM_SLOT        (0x20)
#define FROM_MEMORY      (0x21)
#define ALL_DEVICES      (0x7F)
#define VERSION          (120)
#define BODY_LENGTH      (191)
#define CHECKSUM_AT      (BODY_LENGTH - 1)

static bool is_program(const uint8_t * m, size_t len) {
    return (len == NL3_SINGLE_LENGTH) && (m[0] == 0xF0) && (m[1] == CLAVIA) && (m[MODEL_AT] == MODEL)
           && ((m[COMMAND_AT] == FROM_SLOT) || (m[COMMAND_AT] == FROM_MEMORY)) && (m[len - 1] == 0xF7);
}

#define SINGLE(singles, i)    ((singles) + ((size_t)(i) * NL3_SINGLE_LENGTH))

static int add_if_single(const uint8_t * m, size_t len, uint8_t * singles, int count, int capacity) {
    if ((count < capacity) && is_program(m, len)) {
        memcpy(SINGLE(singles, count++), m, NL3_SINGLE_LENGTH);
    }
    return count;
}

int nl3_patch_read_file(const char * path, uint8_t * singles, int capacity) {
    return sound_file_read(path, NL3_SINGLE_LENGTH, add_if_single, NULL, singles, capacity);
}

// notes §1: the body is a stream of 7-bit bytes read as one run of bits, eight at a time
static void unpack(const uint8_t * single, uint8_t body[BODY_LENGTH]) {
    uint32_t acc = 0, have = 0, n = 0;

    for (uint32_t i = 0; (i < PACKED_LENGTH) && (n < BODY_LENGTH); i++) {
        acc   = (acc << 7) | (single[PACKED_AT + i] & 0x7Fu);
        have += 7;

        if (have >= 8) {
            have     -= 8;
            body[n++] = (uint8_t)(acc >> have);
            acc      &= (1u << have) - 1u;
        }
    }

    while (n < BODY_LENGTH) {
        body[n++] = 0;
    }
}

static void pack(const uint8_t body[BODY_LENGTH], uint8_t * single) {
    uint32_t acc = 0, have = 0, n = 0;

    for (uint32_t i = 0; (i < BODY_LENGTH) && (n < PACKED_LENGTH); i++) {
        acc   = (acc << 8) | body[i];
        have += 8;

        while ((have >= 7) && (n < PACKED_LENGTH)) {
            have                   -= 7;
            single[PACKED_AT + n++] = (uint8_t)((acc >> have) & 0x7Fu);
            acc                    &= (1u << have) - 1u;
        }
    }

    if ((have > 0) && (n < PACKED_LENGTH)) {
        single[PACKED_AT + n++] = (uint8_t)((acc << (7 - have)) & 0x7Fu);
    }

    while (n < PACKED_LENGTH) {
        single[PACKED_AT + n++] = 0;
    }
}

static uint32_t get_bits(const uint8_t * body, uint32_t at, uint32_t bits) {
    uint32_t v = 0;

    for (uint32_t i = 0; i < bits; i++) {
        v = (v << 1) | ((body[(at + i) / 8] >> (7 - ((at + i) % 8))) & 1u);
    }

    return v;
}

static void set_bits(uint8_t * body, uint32_t at, uint32_t bits, uint32_t v) {
    for (uint32_t i = 0; i < bits; i++) {
        uint32_t bit  = at + i;
        uint8_t  mask = (uint8_t)(1u << (7 - (bit % 8)));
        bool     one  = ((v >> (bits - 1 - i)) & 1u) != 0;

        body[bit / 8] = (uint8_t)(one ? (body[bit / 8] | mask) : (body[bit / 8] & ~mask));
    }
}

// notes §1: the byte sum of the body before it
static uint8_t checksum(const uint8_t body[BODY_LENGTH]) {
    uint8_t sum = 0;

    for (uint32_t i = 0; i < CHECKSUM_AT; i++) {
        sum = (uint8_t)(sum + body[i]);
    }

    return sum;
}

// notes §3: a field's stored value as the parameter's plain value
static int32_t field_plain(const uint8_t body[BODY_LENGTH], const tNl3Field * f) {
    int32_t v = (int32_t)get_bits(body, f->at, f->bits);

    if (f->isSigned && (v >= (1 << (f->bits - 1)))) {
        v -= 1 << f->bits;
    }
    return v;
}

void nl3_patch_from_single(const uint8_t single[NL3_SINGLE_LENGTH], double normalized[kNl3ParamCount]) {
    uint8_t body[BODY_LENGTH];

    unpack(single, body);

    for (uint32_t k = 0; k < gNl3FieldCount; k++) {
        const tNl3Field *      f     = &gNl3Fields[k];
        const tSynthLibParam * p     = &gNl3Params[f->paramId];
        double                 value = fmin(p->plainMax, fmax(p->plainMin, (double)field_plain(body, f)));

        normalized[f->paramId] = (value - p->plainMin) / (p->plainMax - p->plainMin);
    }
}

void nl3_patch_name(const uint8_t single[NL3_SINGLE_LENGTH], char name[NL3_SINGLE_NAME_LENGTH + 1]) {
    int n = 0;

    for (int i = 0; (i < NL3_SINGLE_NAME_LENGTH) && (single[NAME_AT + i] != 0); i++) {
        uint8_t c = single[NAME_AT + i];

        name[n++] = ((c >= 32) && (c < 127)) ? (char)c : ' ';
    }

    while ((n > 0) && (name[n - 1] == ' ')) {
        n--;
    }
    name[n] = '\0';
}

static void fresh_header(uint8_t * single) {
    single[0]                     = 0xF0;
    single[1]                     = CLAVIA;
    single[DEVICE_AT]             = ALL_DEVICES;
    single[MODEL_AT]              = MODEL;
    single[NL3_SINGLE_LENGTH - 1] = 0xF7;
}

void nl3_patch_to_single(const double normalized[kNl3ParamCount], const uint8_t * base, const char * name, uint8_t out[NL3_SINGLE_LENGTH]) {
    uint8_t body[BODY_LENGTH];

    if (base != NULL) {
        memcpy(out, base, NL3_SINGLE_LENGTH);
        unpack(base, body);
    } else {
        memset(out, 0, NL3_SINGLE_LENGTH);
        memset(body, 0, sizeof(body));
        set_bits(body, 0, 16, VERSION);
        out[VERSION_AT]     = (uint8_t)(VERSION >> 7);    // notes §4: a program keeps the version it came with
        out[VERSION_AT + 1] = (uint8_t)(VERSION & 0x7F);
    }
    fresh_header(out);

    // notes §4: every field is written; the bits no parameter covers stay as they came
    for (uint32_t k = 0; k < gNl3FieldCount; k++) {
        const tNl3Field *      f     = &gNl3Fields[k];
        const tSynthLibParam * p     = &gNl3Params[f->paramId];
        long                   value = lround(p->plainMin + (fmin(1.0, fmax(0.0, normalized[f->paramId])) * (p->plainMax - p->plainMin)));

        set_bits(body, f->at, f->bits, (uint32_t)value & ((1u << f->bits) - 1u));
    }

    body[CHECKSUM_AT] = checksum(body);
    pack(body, out);

    if ((name != NULL) || (base == NULL)) {
        size_t len = (name != NULL) ? strlen(name) : 0;

        for (size_t i = 0; i < NL3_SINGLE_NAME_LENGTH; i++) {
            char c = (i < len) ? name[i] : '\0';

            out[NAME_AT + i] = ((c >= 32) && (c < 127)) ? (uint8_t)c : 0;
        }
    }
    nl3_patch_address(out, 0);
}

// notes §5: 0 is Slot A's edit buffer; a preset is bank and program
void nl3_patch_address(uint8_t single[NL3_SINGLE_LENGTH], int number) {
    single[COMMAND_AT] = (number > 0) ? FROM_MEMORY : FROM_SLOT;
    single[BANK_AT]    = (number > 0) ? (uint8_t)((number - 1) / NL3_BANK_SIZE) : 0;
    single[PROGRAM_AT] = (number > 0) ? (uint8_t)((number - 1) % NL3_BANK_SIZE) : 0;
}

void nl3_patch_init_single(uint8_t out[NL3_SINGLE_LENGTH]) {
    double values[kNl3ParamCount];

    for (uint32_t id = 0; id < kNl3ParamCount; id++) {
        values[id] = gNl3Params[id].defaultNormalized;
    }

    nl3_patch_to_single(values, NULL, "Init", out);
}

bool nl3_patch_save_file(const char * path, const uint8_t single[NL3_SINGLE_LENGTH]) {
    return sound_file_write(path, single, NL3_SINGLE_LENGTH);
}

const char * nl3_patch_sounds_folder(void) {
    static char folder[1024];

    snprintf(folder, sizeof(folder), "%s/%s", getenv("HOME") ? getenv("HOME") : "", SOUNDS_FOLDER);
    return folder;
}

// ---- the presets - notes §5: SynthLib's presetBanks holds them -------------------------------------------

const char * nl3_presets_path(void) {
    static char path[1024];

    return synthlib_plugin_presets_path("AllAlike Presets", "Nl3Alike", PRESETS_FILE, path, sizeof(path));
}

void nl3_preset_label(int number, char * out, size_t len) {
    snprintf(out, len, "%d:%d", 1 + ((number - 1) / NL3_BANK_SIZE), 1 + ((number - 1) % NL3_BANK_SIZE));   // bank:program from 1, as the instrument shows them
}

// notes §6a: Add Banks' layout - as Import's above, from out's first slot; fromFirstBank, the lowest bank found
// goes there. The slots used, gaps (left zero, for Init) included
static int arrange(const uint8_t * found, int count, uint8_t * out, int capacity, bool fromFirstBank) {
    static int  where[NL3_MAX_PRESETS];
    static bool taken[NL3_MAX_PRESETS];
    bool        distinct = true;
    int         bank = 0, last = NL3_BANK_SIZE, lowest = -1, used = 0, next = 0;

#define FOUND(i)    (found + ((size_t)(i) * NL3_SINGLE_LENGTH))

    count = (count > NL3_MAX_PRESETS) ? NL3_MAX_PRESETS : count;
    memset(taken, 0, sizeof(taken));

    for (int i = 0; i < count; i++) {
        where[i] = (FOUND(i)[COMMAND_AT] == FROM_MEMORY) ? ((FOUND(i)[BANK_AT] * NL3_BANK_SIZE) + FOUND(i)[PROGRAM_AT]) : -1;

        for (int j = 0; distinct && (where[i] >= 0) && (j < i); j++) {
            distinct = (where[j] != where[i]);
        }
    }

    for (int i = 0; i < count; i++) {
        if (where[i] < 0) {
            continue;
        }

        if (!distinct) {
            bank    += (i > 0) && (FOUND(i)[PROGRAM_AT] <= last) ? 1 : 0;
            last     = FOUND(i)[PROGRAM_AT];
            where[i] = (bank * NL3_BANK_SIZE) + FOUND(i)[PROGRAM_AT];
        }
        lowest = ((lowest < 0) || ((where[i] / NL3_BANK_SIZE) < lowest)) ? (where[i] / NL3_BANK_SIZE) : lowest;
    }

    for (int i = 0; i < count; i++) {
        int at = (where[i] < 0) ? -1 : (where[i] - ((fromFirstBank && (lowest > 0)) ? (lowest * NL3_BANK_SIZE) : 0));

        if ((at >= 0) && (at < capacity) && !taken[at]) {
            memcpy(out + ((size_t)at * NL3_SINGLE_LENGTH), FOUND(i), NL3_SINGLE_LENGTH);
            taken[at] = true;
            used      = (at + 1 > used) ? (at + 1) : used;
        }
    }

    for (int i = 0; i < count; i++) {
        if (where[i] < 0) {
            while ((next < capacity) && taken[next]) {
                next++;
            }

            if (next < capacity) {
                memcpy(out + ((size_t)next * NL3_SINGLE_LENGTH), FOUND(i), NL3_SINGLE_LENGTH);
                taken[next] = true;
                used        = (next + 1 > used) ? (next + 1) : used;
            }
        }
    }

#undef FOUND
    return used;
}

static tPresetBanks * gPresets;

static void presets_make(void) {
    gPresets = preset_banks_create(&(tPresetBanksDesc){
        .title         = "Nl3Alike",
        .singleLength  = NL3_SINGLE_LENGTH,
        .nameLength    = NL3_SINGLE_NAME_LENGTH,
        .bankSize      = NL3_BANK_SIZE,
        .minBanks      = NL3_FACTORY_BANKS,
        .maxBanks      = NL3_MAX_BANKS,
        .numberedBanks = true,
        .path          = nl3_presets_path,
        .initSingle    = nl3_patch_init_single,
        .address       = nl3_patch_address,
        .name          = nl3_patch_name,
        .readFile      = nl3_patch_read_file,
        .arrange       = arrange,
        .label         = nl3_preset_label,
    });
}

tPresetBanks * nl3_presets(void) {
    static pthread_once_t once = PTHREAD_ONCE_INIT;   // any thread may ask first

    (void)pthread_once(&once, presets_make);
    return gPresets;
}
