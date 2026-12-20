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

#ifndef __TI_PATCH_H__
#define __TI_PATCH_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "z1Params.h"
#include "presetBanks.h"

#define Z1_SINGLE_LENGTH         (666)    // notes §1: a current-program dump, as the instrument sends it
#define Z1_SINGLE_NAME_LENGTH    (16)
#define Z1_MAX_SINGLES           (2048)   // in one file
#define Z1_BANK_SIZE             (128)

// notes §2: every Single in a .syx or a .mid, in file order; the count, 0 if there are none
int z1_patch_read_file(const char * path, uint8_t(*singles)[Z1_SINGLE_LENGTH], int capacity);

// notes §3: the parameters a Single carries, to normalized values; the others keep theirs
void z1_patch_from_single(const uint8_t single[Z1_SINGLE_LENGTH], double normalized[kZ1ParamCount]);
void z1_patch_name(const uint8_t single[Z1_SINGLE_LENGTH], char name[Z1_SINGLE_NAME_LENGTH + 1]);
void z1_patch_arp_from_single(const uint8_t single[Z1_SINGLE_LENGTH], double normalized[kZ1ParamCount]); // notes §20
void z1_patch_arp_to_single(const double normalized[kZ1ParamCount], uint8_t single[Z1_SINGLE_LENGTH]);

// notes §4: the parameters back over base (NULL: zeros), with the name
void z1_patch_to_single(const double normalized[kZ1ParamCount], const uint8_t * base, const char * name, uint8_t out[Z1_SINGLE_LENGTH]);
bool z1_patch_save_file(const char * path, const uint8_t single[Z1_SINGLE_LENGTH]);

const char * z1_patch_sounds_folder(void);   // where Load... starts with no file loaded

// notes §5: the presets, in SynthLib's presetBanks: the instrument's two banks at least, and any added after
// them, up to one per Bank Select value; main thread only, but the audio thread may read a sound
#define Z1_FACTORY_BANKS    (2)                               // notes §5: the Z1 holds A and B, 128 programs each
#define Z1_PRESETS          (Z1_FACTORY_BANKS * Z1_BANK_SIZE) // the instrument's own, as Import and a read from it fill
#define Z1_MAX_BANKS        (128)
#define Z1_MAX_PRESETS      (Z1_MAX_BANKS * Z1_BANK_SIZE)

void z1_patch_init_single(uint8_t out[Z1_SINGLE_LENGTH]);                                        // every carried parameter at its default, "Init"
void z1_patch_address(uint8_t single[Z1_SINGLE_LENGTH], int number);                             // to preset number; 0 the edit buffer
void z1_preset_label(int number, char * out, size_t len);                                        // "A001"
const char * z1_presets_path(void);
bool z1_presets_refresh(void);                                                                   // re-read if the file changed; true if so
const uint8_t * z1_presets_single(int number);                                                   // 1..z1_presets_count(), as last refreshed
const char * z1_presets_name(int number);
bool z1_presets_store(int number, const uint8_t single[Z1_SINGLE_LENGTH]);                       // false if not written
bool z1_presets_store_all(const uint8_t singles[][Z1_SINGLE_LENGTH], int count);                 // count sounds from the first
tPresetBanks * z1_presets(void);                                                                 // SynthLib's store, for its menus
void z1_presets_set_hooks(const char * (*startFolder)(void), void (*changed)(int bank, int to)); // the editor's
int z1_presets_banks(void);                                                                      // as last refreshed
int z1_presets_count(void);                                                                      // banks x 128
int z1_presets_read_file(const char * path, uint8_t singles[Z1_PRESETS][Z1_SINGLE_LENGTH]);      // notes §6
int z1_presets_read_folder(const char * folder, uint8_t singles[Z1_PRESETS][Z1_SINGLE_LENGTH]);
bool z1_presets_write_file(const char * path);

#endif // __TI_PATCH_H__
