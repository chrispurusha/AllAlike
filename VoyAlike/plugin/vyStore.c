/*
 * VoyAlike - the instrument's own memory, for the stand-alone application's librarian. Not in the plug-in.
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
// Notes: Docs/code-notes/vyStore.md - "// notes §k" refers there.

#include <stdio.h>
#include <string.h>

#include "synthlibLibrarian.h"
#include "vyPatch.h"
#include "vyVoyager.h"

#define SINGLE_LENGTH    (VY_VOYAGER_SINGLE_LENGTH)
#define DEVICE_AT        (3)
#define MODE_AT          (4)
#define NUMBER_AT        (5)
#define SINGLE_DUMP      (0x03)
#define REQUEST          (0x06)

static uint32_t request(int index, uint8_t device, uint8_t * out) {
    const uint8_t m[7] = {0xF0, 0x04, 0x01, 0x00, REQUEST, (uint8_t)index, 0xF7};

    (void)device;
    memcpy(out, m, sizeof(m));
    return sizeof(m);
}

static int take(const uint8_t * m, size_t length, uint8_t * sound, int * part) {
    *part = 0;

    if ((length != SINGLE_LENGTH) || (m[1] != 0x04) || (m[2] != 0x01) || (m[MODE_AT] != SINGLE_DUMP) || (m[NUMBER_AT] >= VY_VOYAGER_PRESETS)) {
        return -1;
    }

    if (sound != NULL) {
        memcpy(sound, m, SINGLE_LENGTH);
    }
    return m[NUMBER_AT];
}

static uint32_t write_message(int index, const uint8_t * sound, int part, uint8_t device, uint8_t * out) {
    (void)part;
    (void)device;
    memcpy(out, sound, SINGLE_LENGTH);
    out[NUMBER_AT] = (uint8_t)index;
    return SINGLE_LENGTH;
}

static void strip(uint8_t * sound) {
    sound[DEVICE_AT] = 0;
    sound[NUMBER_AT] = 0;
}

static void sound_name(const uint8_t * sound, char * out) {
    double values[kVyParamCount];

    if (!vy_voyager_from_single(sound, SINGLE_LENGTH, values, out)) {
        out[0] = '\0';
    }
}

static void rename_sound(uint8_t * sound, const char * name) {
    vy_voyager_rename_single(sound, name);
}

static void label(int number, char * out, size_t len) {
    snprintf(out, len, "%d", number);
}

// notes §2: a preset here is the plug-in's own form, not the Voyager's
static void to_preset(const uint8_t * sound, uint8_t * preset) {
    double values[kVyParamCount];
    char   name[VY_SOUND_NAME_LENGTH + 1];

    if (vy_voyager_from_single(sound, SINGLE_LENGTH, values, name)) {
        vy_patch_to_syx(values, NULL, name, preset);
        preset[VY_DUMP_CATEGORY] = (uint8_t)vy_voyager_category(sound, SINGLE_LENGTH);
        vy_patch_address(preset, 1);
    }
}

static bool from_preset(const uint8_t * preset, uint8_t * sound, bool have) {
    double values[kVyParamCount];
    char   name[VY_SOUND_NAME_LENGTH + 1];

    if (!have || !vy_patch_from_syx(preset, VY_DUMP_LENGTH, values, name)) {
        return false;
    }
    vy_voyager_to_single(values, name, preset[VY_DUMP_CATEGORY], sound);
    return true;
}

// notes §3: a preset as the Voyager would give it back, with its steps and without what it has no setting for
static void as_the_voyager(uint8_t * preset) {
    uint8_t sound[SINGLE_LENGTH] = {0xF0, 0x04, 0x01, 0x00, SINGLE_DUMP};

    sound[SINGLE_LENGTH - 1] = 0xF7;

    if (from_preset(preset, sound, true)) {
        to_preset(sound, preset);
    }
}

static void rename_preset(uint8_t * preset, const char * name) {
    memset(&preset[VY_DUMP_NAME], ' ', VY_SOUND_NAME_LENGTH);
    memcpy(&preset[VY_DUMP_NAME], name, strnlen(name, VY_SOUND_NAME_LENGTH));
}

static void decode(const uint8_t * preset, double * normalized) {
    uint8_t given[VY_DUMP_LENGTH];
    char    name[VY_SOUND_NAME_LENGTH + 1];

    memcpy(given, preset, sizeof(given));
    as_the_voyager(given);
    (void)vy_patch_from_syx(given, VY_DUMP_LENGTH, normalized, name);
}

static const tHardwareStoreDesc kStore = {
    .instrument = "Voyager",
    .sounds     = VY_VOYAGER_PRESETS,
    .bankSize   = VY_VOYAGER_PRESETS,
    .length     = SINGLE_LENGTH,
    .parts      =                                                    1,
    .request    = request,
    .take       = take,
    .write      = write_message,
    .reply      =                                                  1.0,
    .gap        =                                                  0.5,
    .strip      = strip,
    .name       = sound_name,
    .rename     = rename_sound,
    .nameLength =                                                   24, // two lines of 12
    .label      = label,
    .toPreset   = to_preset,
    .fromPreset = from_preset,
    .advice     = "Check the MIDI port, and that MIDI runs both ways.",
};

const tSynthLibLibrarianDesc    gVyLibrarian = {
    .store        = &kStore,
    .banks        = vy_presets,
    .presetCount  = vy_presets_count,
    .preset       = vy_presets_dump,
    .renamePreset = rename_preset,
    .stripPreset  = as_the_voyager,
    .params       = gVyParams,
    .paramCount   = kVyParamCount,
    .decode       = decode,
};
