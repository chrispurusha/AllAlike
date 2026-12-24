/*
 * Nl3Alike - the instrument's own memory, for the stand-alone application's librarian. Not in the plug-in.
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
// Notes: Docs/code-notes/nl3Store.md - "// notes §k" refers there.

#include <stdio.h>
#include <string.h>

#include "nl3Patch.h"
#include "presetPanel.h"
#include "synthlibLibrarian.h"

#define DEVICE_AT      (2)
#define COMMAND_AT     (4)
#define BANK_AT        (5)
#define PROGRAM_AT     (6)
#define NAME_AT        (7)
#define FROM_MEMORY    (0x21)
#define REQUEST        (0x31)
#define ALL_DEVICES    (0x7F)

static uint32_t request(int index, uint8_t device, uint8_t * out) {
    const uint8_t m[8] = {0xF0, 0x33, device, 0x09, REQUEST, (uint8_t)(index / NL3_BANK_SIZE), (uint8_t)(index % NL3_BANK_SIZE), 0xF7};

    memcpy(out, m, sizeof(m));
    return sizeof(m);
}

static int take(const uint8_t * m, size_t length, uint8_t * sound, int * part) {
    *part = 0;

    if ((length != NL3_SINGLE_LENGTH) || (m[1] != 0x33) || (m[3] != 0x09) || (m[COMMAND_AT] != FROM_MEMORY) || (m[BANK_AT] >= NL3_FACTORY_BANKS)) {
        return -1;
    }

    if (sound != NULL) {
        memcpy(sound, m, NL3_SINGLE_LENGTH);
        sound[DEVICE_AT] = ALL_DEVICES;
    }
    return (m[BANK_AT] * NL3_BANK_SIZE) + m[PROGRAM_AT];
}

static uint32_t write_message(int index, const uint8_t * sound, int part, uint8_t device, uint8_t * out) {
    (void)part;
    memcpy(out, sound, NL3_SINGLE_LENGTH);
    nl3_patch_address(out, index + 1);
    out[DEVICE_AT] = device;
    return NL3_SINGLE_LENGTH;
}

static void strip(uint8_t * sound) {
    sound[DEVICE_AT]  = 0;
    sound[COMMAND_AT] = 0;
    sound[BANK_AT]    = 0;
    sound[PROGRAM_AT] = 0;
}

static void rename_sound(uint8_t * sound, const char * name) {
    memset(&sound[NAME_AT], 0, NL3_SINGLE_NAME_LENGTH);
    memcpy(&sound[NAME_AT], name, strnlen(name, NL3_SINGLE_NAME_LENGTH));
}

static const tHardwareStoreDesc kStore        = {
    .instrument = "Nord Lead 3",
    .sounds     = NL3_PRESETS,
    .bankSize   = NL3_BANK_SIZE,
    .length     = NL3_SINGLE_LENGTH,
    .parts      =                                                                                                               1,
    .request    = request,
    .take       = take,
    .write      = write_message,
    .reply      =                                                                                                             0.6,// nl3Hardware notes §3: an empty location does not answer
    .gap        =                                                                                                             0.4,
    .strip      = strip,
    .name       = nl3_patch_name,
    .rename     = rename_sound,
    .nameLength = NL3_SINGLE_NAME_LENGTH,
    .label      = nl3_preset_label,
    .device     = preset_panel_device,
    .advice     = "Check the MIDI port, the SysEx ID, that MIDI runs both ways, and that the instrument's Memory Protect is off.",
};

const tSynthLibLibrarianDesc    gNl3Librarian = {
    .store      = &kStore,
    .banks      = nl3_presets,
    .params     = gNl3Params,
    .paramCount = kNl3ParamCount,
    .decode     = nl3_patch_from_single,
};
