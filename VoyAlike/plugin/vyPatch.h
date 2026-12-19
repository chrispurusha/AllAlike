/*
 * VoyAlike - the instrument's sound dumps (.syx) read into parameter values.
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
// Notes: Docs/code-notes/vyPatch.md - "// notes §k" refers there.

#ifndef __P2_PATCH_H__
#define __P2_PATCH_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "vyParams.h"

// A sound dump's bytes to normalized parameter values (parameters a sound does not carry keep theirs) and the
// sound's name. False if it is not a VoyAlike sound; vy_patch_load_file also reads a Voyager's single or Panel Dump.
bool vy_patch_from_syx(const uint8_t * data, size_t len, double normalized[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1]);
bool vy_patch_load_file(const char * path, double normalized[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1]);

// notes §1: header, category, name, parameter count, then three 7-bit bytes for each parameter by id
#define VY_DUMP_PARAMS      (512)
#define VY_DUMP_CATEGORY    (7)
#define VY_DUMP_NAME        (8)
#define VY_DUMP_COUNT       (VY_DUMP_NAME + VY_SOUND_NAME_LENGTH)
#define VY_DUMP_VALUES      (VY_DUMP_COUNT + 2)
#define VY_DUMP_LENGTH      (VY_DUMP_VALUES + (3 * VY_DUMP_PARAMS) + 2)
_Static_assert(kVyParamCount <= VY_DUMP_PARAMS, "a sound has room for every parameter");

bool vy_patch_carries(uint32_t id);                                                         // the parameter belongs to a sound, not to the plug-in's settings or the player
bool vy_patch_same_sound(const uint8_t a[VY_DUMP_LENGTH], const uint8_t b[VY_DUMP_LENGTH]); // notes §1

bool vy_patch_read_dump(const char * path, uint8_t dump[VY_DUMP_LENGTH]);                   // a sound of its own or the Voyager's
// notes §4: parameters back to a dump - unmodelled bytes from base (NULL: zero, addressed to the edit buffer)
void vy_patch_to_syx(const double normalized[kVyParamCount], const uint8_t * base, const char * name, uint8_t out[VY_DUMP_LENGTH]);
bool vy_patch_save_file(const char * path, const uint8_t dump[VY_DUMP_LENGTH]);
int vy_patch_param_byte(uint32_t paramId, double normalized);   // its sound byte (= its CC value), -1 if none

// notes §2, §6: the presets - P001..P500 in one file, read once into a cache that program changes read
#define VY_PATCH_SLOTS          (128)      // vyVoyager notes §1: the Voyager's one bank, 1-128
#define VY_PRESET_VOICES_MAX    (32)       // the Voices parameter's range
#define VY_ADDED_BANKS          (15)       // notes §11: banks 2-16, read only
#define VY_PRESETS_MAX          (VY_PATCH_SLOTS * (1 + VY_ADDED_BANKS))

const char * vy_patch_sounds_folder(void);                 // where single .syx files are looked for first
const char * vy_presets_path(void);
const char * vy_presets_voices_path(void);                 // notes §6: each preset's voice count, beside the presets
void vy_presets_make_folder(void);
int vy_patch_file_number(const char * path);               // "NNN Name.syx" in any folder -> NNN, else 0
void vy_patch_address(uint8_t dump[VY_DUMP_LENGTH], int number);
void vy_patch_init_dump(int number, uint8_t dump[VY_DUMP_LENGTH]);
void vy_presets_load(void);                                                                              // once per process
bool vy_presets_refresh(void);                                                                           // main thread: re-read if the file changed; true if so
bool vy_presets_store(int number, const uint8_t dump[VY_DUMP_LENGTH], int voices);                       // main thread; false if not written
bool vy_presets_store_all(const uint8_t dumps[VY_PATCH_SLOTS][VY_DUMP_LENGTH]);

bool vy_patch_cached(int number, double normalized[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1]);   // audio thread
void vy_presets_dump(int number, uint8_t dump[VY_DUMP_LENGTH]);                                            // main thread
bool vy_presets_values(int number, double normalized[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1]); // main thread
const char * vy_presets_name(int number);                                                                  // main thread
int vy_presets_voices(int number);                                                                         // any thread: 1 unless stored with more
int vy_presets_read_file(const char * path, uint8_t dumps[VY_PATCH_SLOTS][VY_DUMP_LENGTH]);                // notes §7
int vy_presets_read_folder(const char * folder, uint8_t dumps[VY_PATCH_SLOTS][VY_DUMP_LENGTH]);
bool vy_presets_write_file(const char * path);
int vy_presets_write_folder(const char * folder);          // files written, of 500
int vy_patch_program_number(int bank, int program);
int vy_presets_count(void);                                // 128 for each bank, the Voyager's own and those added
void vy_preset_label(int number, char * out, size_t len);  // "P012", or "3:012" in an added bank

#endif // __P2_PATCH_H__
