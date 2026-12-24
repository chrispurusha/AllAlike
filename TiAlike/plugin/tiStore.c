/*
 * TiAlike - the instrument's own memory, for the stand-alone application's librarian. Not in the plug-in.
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
// Notes: Docs/code-notes/tiStore.md - "// notes §k" refers there.

#include <stdio.h>
#include <string.h>

#include "synthlibLibrarian.h"
#include "tiPatch.h"

#define OMNI              (0x10)
#define DEVICE_AT         (5)
#define COMMAND_AT        (6)
#define BANK_AT           (7)
#define PROGRAM_AT        (8)
#define DATA_AT           (9)
#define CHECKSUM1_AT      (DATA_AT + 256)
#define CHECKSUM2_AT      (TI_SINGLE_LENGTH - 2)
#define NAME_AT           (DATA_AT + 240)
#define SINGLE_DUMP       (0x10)
#define SINGLE_REQUEST    (0x30)
#define BANK_REQUEST      (0x32)
#define RAM_BANKS         (4)            // tiHardware notes §5: A-D; the others are ROM

static const uint8_t kHeader[5] = {0xF0, 0x00, 0x20, 0x33, 0x01};

static uint32_t request(int index, uint8_t device, uint8_t * out) {
    const uint8_t m[10] = {0xF0, 0x00, 0x20, 0x33, 0x01, OMNI, SINGLE_REQUEST, (uint8_t)(1 + (index / TI_BANK_SIZE)), (uint8_t)(index % TI_BANK_SIZE), 0xF7};

    (void)device;
    memcpy(out, m, sizeof(m));
    return sizeof(m);
}

static uint32_t request_bank(int bank, uint8_t device, uint8_t * out) {
    const uint8_t m[9] = {0xF0, 0x00, 0x20, 0x33, 0x01, OMNI, BANK_REQUEST, (uint8_t)(1 + bank), 0xF7};

    (void)device;
    memcpy(out, m, sizeof(m));
    return sizeof(m);
}

static int take(const uint8_t * m, size_t length, uint8_t * sound, int * part) {
    *part = 0;

    if (  (length != TI_SINGLE_LENGTH) || (memcmp(m, kHeader, sizeof(kHeader)) != 0) || (m[COMMAND_AT] != SINGLE_DUMP)
       || (m[BANK_AT] < 1) || (m[BANK_AT] > TI_FACTORY_BANKS)) {
        return -1;
    }

    if (sound != NULL) {
        memcpy(sound, m, TI_SINGLE_LENGTH);
        sound[DEVICE_AT] = OMNI;
    }
    return ((m[BANK_AT] - 1) * TI_BANK_SIZE) + m[PROGRAM_AT];
}

static bool writable(int index) {
    return index < (RAM_BANKS * TI_BANK_SIZE);
}

static uint32_t write_message(int index, const uint8_t * sound, int part, uint8_t device, uint8_t * out) {
    (void)part;
    (void)device;
    memcpy(out, sound, TI_SINGLE_LENGTH);
    out[DEVICE_AT] = OMNI;
    ti_patch_address(out, index + 1);
    return TI_SINGLE_LENGTH;
}

// tiHardware notes §5: a read-back may also differ in page A's bytes 1-3
static void strip(uint8_t * sound) {
    static const uint16_t kNot[] = {DEVICE_AT, BANK_AT, PROGRAM_AT, DATA_AT + 1, DATA_AT + 2, DATA_AT + 3, CHECKSUM1_AT, CHECKSUM2_AT};

    for (size_t i = 0; i < (sizeof(kNot) / sizeof(kNot[0])); i++) {
        sound[kNot[i]] = 0;
    }
}

static void rename_sound(uint8_t * sound, const char * name) {
    memset(&sound[NAME_AT], ' ', TI_SINGLE_NAME_LENGTH);
    memcpy(&sound[NAME_AT], name, strnlen(name, TI_SINGLE_NAME_LENGTH));
}

static const tHardwareStoreDesc kStore = {
    .instrument  = "Virus TI",
    .sounds      = TI_PRESETS,
    .bankSize    = TI_BANK_SIZE,
    .length      = TI_SINGLE_LENGTH,
    .parts       =                                                                                 1,
    .request     = request,
    .requestBank = request_bank,
    .take        = take,
    .write       = write_message,
    .writable    = writable,
    .reply       =                                                                               3.0,
    .gap         =                                                                               1.0,// a Single takes 0.9 s over this port
    .strip       = strip,
    .name        = ti_patch_name,
    .rename      = rename_sound,
    .nameLength  = TI_SINGLE_NAME_LENGTH,
    .label       = ti_preset_label,
    .advice      = "Check that it is on and connected over USB, and that its Memory Protect is off.",
};

const tSynthLibLibrarianDesc    gTiLibrarian = {
    .store      = &kStore,
    .banks      = ti_presets,
    .params     = gTiParams,
    .paramCount = kTiParamCount,
    .decode     = ti_patch_from_single,
};
