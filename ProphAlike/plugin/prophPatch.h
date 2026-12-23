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

#ifndef __TI_PATCH_H__
#define __TI_PATCH_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "prophParams.h"
#include "presetBanks.h"

#define PROPH_SINGLE_LENGTH         (619)    // notes §1: a current-program dump, as the instrument sends it
#define PROPH_SINGLE_NAME_LENGTH    (16)
#define PROPH_MAX_SINGLES           (2048)   // in one file
#define PROPH_BANK_SIZE             (64)     // notes §6a: A00-A63, B00-B63

// notes §2: every Single in a .syx or a .mid, in file order; the count, 0 if there are none
int proph_patch_read_file(const char * path, uint8_t(*singles)[PROPH_SINGLE_LENGTH], int capacity);

// notes §3: the parameters a Single carries, to normalized values; the others keep theirs
void proph_patch_from_single(const uint8_t single[PROPH_SINGLE_LENGTH], double normalized[kProphParamCount]);
void proph_patch_name(const uint8_t single[PROPH_SINGLE_LENGTH], char name[PROPH_SINGLE_NAME_LENGTH + 1]);

// notes §4: the parameters back over base (NULL: zeros), the name, the edit buffer's address and fresh checksums
void proph_patch_to_single(const double normalized[kProphParamCount], const uint8_t * base, const char * name, uint8_t out[PROPH_SINGLE_LENGTH]);
bool proph_patch_save_file(const char * path, const uint8_t single[PROPH_SINGLE_LENGTH]);

const char * proph_patch_sounds_folder(void);   // where Load... starts with no file loaded

// notes §6a: the presets, in SynthLib's presetBanks: the instrument's banks A and B at least, and any added
// after them, up to one per Bank Select value; main thread only, but the audio thread may read a sound
#define PROPH_FACTORY_BANKS    (2)
#define PROPH_PRESETS          (PROPH_FACTORY_BANKS * PROPH_BANK_SIZE)   // the instrument's own, as Import and a read from it fill
#define PROPH_MAX_BANKS        (128)
#define PROPH_MAX_PRESETS      (PROPH_MAX_BANKS * PROPH_BANK_SIZE)

void proph_patch_init_single(uint8_t out[PROPH_SINGLE_LENGTH]);                                      // every carried parameter at its default, "Init"
void proph_patch_address(uint8_t single[PROPH_SINGLE_LENGTH], int number);                           // to preset number; 0 the edit buffer
void proph_preset_label(int number, char * out, size_t len);                                         // "A001"
const char * proph_presets_path(void);
bool proph_presets_refresh(void);                                                                    // re-read if the file changed; true if so
const uint8_t * proph_presets_single(int number);                                                    // 1..proph_presets_count(), as last refreshed
const char * proph_presets_name(int number);
bool proph_presets_store(int number, const uint8_t single[PROPH_SINGLE_LENGTH]);                     // false if not written
bool proph_presets_store_all(const uint8_t singles[][PROPH_SINGLE_LENGTH], int count);               // count sounds from the first
tPresetBanks * proph_presets(void);                                                                  // SynthLib's store, for its menus
void proph_presets_set_hooks(const char * (*startFolder)(void), void (*changed)(int bank, int to));  // the editor's
int proph_presets_banks(void);                                                                       // as last refreshed
int proph_presets_count(void);                                                                       // banks x 64
int proph_presets_read_file(const char * path, uint8_t singles[PROPH_PRESETS][PROPH_SINGLE_LENGTH]); // notes §6
int proph_presets_read_folder(const char * folder, uint8_t singles[PROPH_PRESETS][PROPH_SINGLE_LENGTH]);
bool proph_presets_write_file(const char * path);

#define PROPH_KNOBS         (5)
#define PROPH_KNOB_PAGES    (4)

typedef struct {
    uint32_t paramId;
    double   normalized;
} tProphKnobEdit;

// notes §11: what performance knob 0-4 sets, standing where its value says, on every page switched on; how many
uint32_t proph_patch_knob(const double normalized[kProphParamCount], int knob, tProphKnobEdit out[PROPH_KNOB_PAGES]);
int proph_patch_knob_target(const double normalized[kProphParamCount], uint32_t assign);   // the host parameter a PE's own Parameter names, -1 for none

#endif // __TI_PATCH_H__
