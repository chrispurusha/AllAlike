/*
 * Sn2Alike - the instrument's own memory, for the stand-alone application's librarian. Not in the plug-in.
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
// Notes: Docs/code-notes/sn2Store.md - "// notes §k" refers there.

#include <stdio.h>
#include <string.h>

#include "presetPanel.h"
#include "sn2Patch.h"
#include "synthlibLibrarian.h"

#define MAIN_LENGTH     (297)
#define EXT_LENGTH      (99)
#define DEVICE_AT       (6)
#define COMMAND_AT      (7)
#define BANK_AT         (8)
#define PROGRAM_AT      (9)
#define NAME_AT         (10)
#define MAIN_DUMP       (0x02)
#define EXT_DUMP        (0x1F)
#define BANK_REQUEST    (0x12)
#define FIRST_BANK      (5)              // notes §1: what its messages call bank A
#define BANKS           (8)
#define HELD_DEVICE     (0x01)

static const uint8_t kHeader[6] = {0xF0, 0x00, 0x20, 0x29, 0x01, 0x24};

static uint32_t request_bank(int bank, uint8_t device, uint8_t * out) {
    memcpy(out, kHeader, sizeof(kHeader));
    out[DEVICE_AT]  = device;
    out[COMMAND_AT] = BANK_REQUEST;
    out[BANK_AT]    = (uint8_t)(FIRST_BANK + bank);
    out[PROGRAM_AT] = 0xF7;
    return PROGRAM_AT + 1;
}

// The main dump, then the extension
static int take(const uint8_t * m, size_t length, uint8_t * sound, int * part) {
    bool     ext  = (length == EXT_LENGTH) && (m[COMMAND_AT] == EXT_DUMP);
    uint32_t from = ext ? MAIN_LENGTH : 0;

    *part = ext ? 1 : 0;

    if (  (!ext && ((length != MAIN_LENGTH) || (m[COMMAND_AT] != MAIN_DUMP))) || (memcmp(m, kHeader, sizeof(kHeader)) != 0)
       || (m[BANK_AT] < FIRST_BANK) || (m[BANK_AT] >= (FIRST_BANK + BANKS))) {
        return -1;
    }

    if (sound != NULL) {
        memcpy(&sound[from], m, length);
        sound[from + DEVICE_AT] = HELD_DEVICE;
    }
    return ((m[BANK_AT] - FIRST_BANK) * SN2_BANK_SIZE) + m[PROGRAM_AT];
}

static uint32_t write_message(int index, const uint8_t * sound, int part, uint8_t device, uint8_t * out) {
    uint32_t length = (part == 0) ? MAIN_LENGTH : EXT_LENGTH;

    memcpy(out, &sound[(part == 0) ? 0 : MAIN_LENGTH], length);
    out[DEVICE_AT]  = device;
    out[BANK_AT]    = (uint8_t)(FIRST_BANK + (index / SN2_BANK_SIZE));
    out[PROGRAM_AT] = (uint8_t)(index % SN2_BANK_SIZE);
    return length;
}

static void strip(uint8_t * sound) {
    for (uint32_t at = DEVICE_AT; at <= PROGRAM_AT; at++) {
        sound[at]               = 0;
        sound[MAIN_LENGTH + at] = 0;
    }
}

static void rename_sound(uint8_t * sound, const char * name) {
    memset(&sound[NAME_AT], ' ', SN2_SINGLE_NAME_LENGTH);
    memcpy(&sound[NAME_AT], name, strnlen(name, SN2_SINGLE_NAME_LENGTH));
}

static const tHardwareStoreDesc kStore        = {
    .instrument  = "Supernova II",
    .sounds      = BANKS * SN2_BANK_SIZE,
    .bankSize    = SN2_BANK_SIZE,
    .length      = SN2_SINGLE_LENGTH,
    .parts       =                                                                                                                                        2,
    .requestBank = request_bank,         // notes §2: there is no request for one program
    .take        = take,
    .write       = write_message,
    .reply       =                                                                                                                                      1.0,
    .gap         =                                                                                                                                      0.3,
    .strip       = strip,
    .name        = sn2_patch_name,
    .rename      = rename_sound,
    .nameLength  = SN2_SINGLE_NAME_LENGTH,
    .label       = sn2_preset_label,
    .device      = preset_panel_device,
    .advice      = "Check the MIDI port, the Channel (its Global MIDI channel), that MIDI runs both ways, and that the instrument's Memory Protect is off.",
};

const tSynthLibLibrarianDesc    gSn2Librarian = {
    .store      = &kStore,
    .banks      = sn2_presets,
    .params     = gSn2Params,
    .paramCount = kSn2ParamCount,
    .decode     = sn2_patch_from_single,
};
