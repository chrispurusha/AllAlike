/*
 * ProphAlike - the instrument's own memory, for the stand-alone application's librarian. Not in the plug-in.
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
// Notes: Docs/code-notes/prophStore.md - "// notes §k" refers there.

#include <stdio.h>
#include <string.h>

#include "presetPanel.h"
#include "synthlibLibrarian.h"
#include "prophPatch.h"

#define MODEL           (0x41)
#define CHANNEL_AT      (2)
#define UNIT_AT         (5)              // how it was dumped, not the sound
#define DUMP_REQUEST    (0x1C)
#define PROGRAM_DUMP    (0x4C)
#define DATA_AT         (6)              // of a held sound, which is a current-program dump
#define ADDRESS         (2)              // bytes a stored program's dump has more, before the data

static uint32_t request(int index, uint8_t device, uint8_t * out) {
    const uint8_t m[9] = {0xF0, 0x42, (uint8_t)(0x30 | (device & 0x0F)), MODEL, DUMP_REQUEST, (uint8_t)(index / PROPH_BANK_SIZE), (uint8_t)(index % PROPH_BANK_SIZE), 0x00, 0xF7};

    memcpy(out, m, sizeof(m));
    return sizeof(m);
}

// notes §1
static int take(const uint8_t * m, size_t length, uint8_t * sound, int * part) {
    *part = 0;

    if (  (length != (PROPH_SINGLE_LENGTH + ADDRESS)) || (m[1] != 0x42) || (m[3] != MODEL) || (m[4] != PROGRAM_DUMP)
       || (m[5] >= PROPH_FACTORY_BANKS) || (m[6] >= PROPH_BANK_SIZE)) {
        return -1;
    }

    if (sound != NULL) {
        const uint8_t header[DATA_AT] = {0xF0, 0x42, 0x30, MODEL, 0x40, 0x01};

        memcpy(sound, header, DATA_AT);
        memcpy(&sound[DATA_AT], &m[DATA_AT + ADDRESS], PROPH_SINGLE_LENGTH - DATA_AT);
    }
    return (m[5] * PROPH_BANK_SIZE) + m[6];
}

static uint32_t write_message(int index, const uint8_t * sound, int part, uint8_t device, uint8_t * out) {
    const uint8_t header[DATA_AT + ADDRESS] = {
        0xF0,                               0x42, (uint8_t)(0x30 | (device & 0x0F)), MODEL, PROGRAM_DUMP, (uint8_t)(index / PROPH_BANK_SIZE),
        (uint8_t)(index % PROPH_BANK_SIZE), 0x00
    };

    (void)part;
    memcpy(out, header, sizeof(header));
    memcpy(&out[sizeof(header)], &sound[DATA_AT], PROPH_SINGLE_LENGTH - DATA_AT);
    return PROPH_SINGLE_LENGTH + ADDRESS;
}

static void strip(uint8_t * sound) {
    sound[CHANNEL_AT] = 0;
    sound[UNIT_AT]    = 0;
}

// The name is packed with the program, so it goes back through the parameters; what has not changed keeps its bytes
static void rename_sound(uint8_t * sound, const char * name) {
    double  values[kProphParamCount];
    uint8_t was[PROPH_SINGLE_LENGTH];

    for (uint32_t i = 0; i < kProphParamCount; i++) {
        values[i] = gProphParams[i].defaultNormalized;
    }

    memcpy(was, sound, sizeof(was));
    proph_patch_from_single(was, values);
    proph_patch_to_single(values, was, name, sound);
}

static const tHardwareStoreDesc kStore          = {
    .instrument = "Prophecy",
    .sounds     = PROPH_PRESETS,
    .bankSize   = PROPH_BANK_SIZE,
    .length     = PROPH_SINGLE_LENGTH,
    .parts      =                                                                                                                                        1,
    .request    = request,
    .take       = take,
    .write      = write_message,
    .reply      =                                                                                                                                      2.0,
    .gap        =                                                                                                                                      0.6,
    .strip      = strip,
    .name       = proph_patch_name,
    .rename     = rename_sound,
    .nameLength = PROPH_SINGLE_NAME_LENGTH,
    .label      = proph_preset_label,
    .device     = preset_panel_device,
    .advice     = "Check the MIDI port, the Channel (its global MIDI channel), that MIDI runs both ways, and that the instrument's Memory Protect is off.",
};

const tSynthLibLibrarianDesc    gProphLibrarian = {
    .store      = &kStore,
    .banks      = proph_presets,
    .params     = gProphParams,
    .paramCount = kProphParamCount,
    .decode     = proph_patch_from_single,
};
