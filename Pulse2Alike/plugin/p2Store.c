/*
 * Pulse2Alike - the instrument's own memory, for the stand-alone application's librarian. Not in the plug-in.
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
// Notes: Docs/code-notes/p2Store.md - "// notes §k" refers there.

#include <stdio.h>
#include <string.h>

#include "p2Hardware.h"
#include "p2Patch.h"
#include "synthlibLibrarian.h"

#define DEVICE_AT      (3)
#define COMMAND_AT     (4)
#define SOUND_AT       (7)
#define CHECKSUM_AT    (P2_DUMP_LENGTH - 2)
#define ANY_DEVICE     (0x7F)
#define SOUND_DUMP     (0x10)
#define A_HUNDRED      (100)             // it has no banks; Read Bank reads this many

static uint32_t request(int index, uint8_t device, uint8_t * out) {
    const uint8_t m[8] = {0xF0, 0x3E, 0x16, ANY_DEVICE, 0x00, (uint8_t)(index >> 7), (uint8_t)(index & 0x7F), 0xF7};

    (void)device;
    memcpy(out, m, sizeof(m));
    return sizeof(m);
}

static int take(const uint8_t * m, size_t length, uint8_t * sound, int * part) {
    int index = (length == P2_DUMP_LENGTH) ? ((m[5] << 7) | m[6]) : P2_PATCH_SLOTS;

    *part = 0;

    if ((index >= P2_PATCH_SLOTS) || (m[1] != 0x3E) || (m[2] != 0x16) || (m[COMMAND_AT] != SOUND_DUMP)) {
        return -1;
    }

    if (sound != NULL) {
        memcpy(sound, m, P2_DUMP_LENGTH);
    }
    return index;
}

static bool writable(int index) {
    return index < P2_HARDWARE_LAST_STORE_SLOT;      // p2Hardware notes §2
}

static uint32_t write_message(int index, const uint8_t * sound, int part, uint8_t device, uint8_t * out) {
    (void)part;
    (void)device;
    memcpy(out, sound, P2_DUMP_LENGTH);
    out[DEVICE_AT] = ANY_DEVICE;
    p2_patch_address(out, index + 1);
    return P2_DUMP_LENGTH;
}

static void strip(uint8_t * sound) {
    sound[DEVICE_AT]   = 0;
    sound[5]           = 0;
    sound[6]           = 0;
    sound[CHECKSUM_AT] = 0;
}

static void sound_name(const uint8_t * sound, char * out) {
    const uint8_t * from = &sound[SOUND_AT + P2_SOUND_NAME_OFFSET];
    int             n    = P2_SOUND_NAME_LENGTH;

    for (int i = 0; i < P2_SOUND_NAME_LENGTH; i++) {
        out[i] = ((from[i] >= 32) && (from[i] < 127)) ? (char)from[i] : ' ';
    }

    while ((n > 0) && (out[n - 1] == ' ')) {
        n--;
    }
    out[n] = '\0';
}

static void rename_sound(uint8_t * sound, const char * name) {
    memset(&sound[SOUND_AT + P2_SOUND_NAME_OFFSET], ' ', P2_SOUND_NAME_LENGTH);
    memcpy(&sound[SOUND_AT + P2_SOUND_NAME_OFFSET], name, strnlen(name, P2_SOUND_NAME_LENGTH));
}

static void label(int number, char * out, size_t len) {
    snprintf(out, len, "P%03d", number);
}

static void decode(const uint8_t * preset, double * normalized) {
    char name[P2_SOUND_NAME_LENGTH + 1];

    (void)p2_patch_from_syx(preset, P2_DUMP_LENGTH, normalized, name);
}

static const tHardwareStoreDesc kStore       = {
    .instrument = "Pulse 2",
    .sounds     = P2_PATCH_SLOTS,
    .bankSize   = A_HUNDRED,
    .length     = P2_DUMP_LENGTH,
    .parts      =                                                    1,
    .request    = request,
    .take       = take,
    .write      = write_message,
    .writable   = writable,
    .reply      =                                                 0.25,// p2Hardware notes §4: a sound comes within 20 ms, an empty one never
    .gap        =                                                 0.25,
    .strip      = strip,
    .name       = sound_name,
    .rename     = rename_sound,
    .nameLength = P2_SOUND_NAME_LENGTH,
    .label      = label,
    .advice     = "Check the MIDI port, and that MIDI runs both ways.",
};

const tSynthLibLibrarianDesc    gP2Librarian = {
    .store      = &kStore,
    .banks      = p2_presets,
    .params     = gP2Params,
    .paramCount = kP2ParamCount,
    .decode     = decode,
};
