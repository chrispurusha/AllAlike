/*
 * VoyAlike - the Voyager's own preset dumps read into parameter values.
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
// Notes: Docs/code-notes/vyVoyager.md - "// notes §k" refers there.

#ifndef __VY_VOYAGER_H__
#define __VY_VOYAGER_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "vyParams.h"

#define VY_VOYAGER_PRESETS        (128)   // notes §1: one bank, numbered 1-128
#define VY_VOYAGER_BANK_LENGTH    (18734) // notes §3: an All Presets Dump

// A Single Preset Dump (F0 04 01 00 03 ...) to parameter values (every one not carried at its default) and the name
bool vy_voyager_from_single(const uint8_t * data, size_t len, double normalized[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1]);
bool vy_voyager_from_panel(const uint8_t * data, size_t len, double normalized[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1]);
bool vy_voyager_is_bank(const uint8_t * data, size_t len);
void vy_voyager_from_bank(const uint8_t * bank, int index, double normalized[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1]); // index 0-127
int vy_voyager_category(const uint8_t * data, size_t len);                                                                         // a single or a Panel Dump; 0 if neither
int vy_voyager_bank_category(const uint8_t * bank, int index);                                                                     // notes §16: 0-31

// notes §2: the folder's "NNN Name.syx" singles, then any All Presets Dump for the numbers still missing; the count read
// vyVoyager notes §8: what the Voyager's panel controllers have said so far, so a 14-bit pair, an octave
// switch beside its Frequency knob or an oscillator's On beside its level each lands whole
#define VY_VOYAGER_CC_MAX    (4)

typedef struct {
    int msb[128], lsb[128];
    int octave[3], freq[3];      // -1 until seen
    int level[5], on[5];         // oscillators 1-3, noise and EXTERNAL
} tVyVoyagerCc;

void vy_voyager_cc_reset(tVyVoyagerCc * s);

// notes §10: the release dial (0-127) the Voyager's release comes to with its Release switch off
double vy_voyager_release_off(double dial);

// One controller and its value from the Voyager: the parameters it moves, as normalized values. Returns how many.
int vy_voyager_cc(tVyVoyagerCc * s, const double current[kVyParamCount], int control, int value, uint32_t ids[VY_VOYAGER_CC_MAX], double normalized[VY_VOYAGER_CC_MAX]);

// notes §12: a Panel Dump (F0 04 01 <id> 02 ... F7) of the sound, written over panel, which holds the Voyager's
// own Panel Dump on entry so that everything the plug-in does not model stays as the instrument has it
#define VY_VOYAGER_PANEL_LENGTH    (149)
bool vy_voyager_is_panel(const uint8_t * data, size_t len);
void vy_voyager_to_panel(const double normalized[kVyParamCount], const char * name, uint8_t panel[VY_VOYAGER_PANEL_LENGTH]);
// notes §19: a Single Preset Dump the same way, over the one that is in the preset now; and only its name
#define VY_VOYAGER_SINGLE_LENGTH    (154)
void vy_voyager_to_single(const double normalized[kVyParamCount], const char * name, int category, uint8_t single[VY_VOYAGER_SINGLE_LENGTH]);
void vy_voyager_rename_single(uint8_t single[VY_VOYAGER_SINGLE_LENGTH], const char * name);
double vy_voyager_time_position(uint32_t id, double plain);
bool vy_voyager_carries(uint32_t id);    // the parameter is one of the Voyager's own, which a Panel Dump holds

// notes §11: a parameter as the Voyager panel's own controller messages (status, control, value), the reverse of
// vy_voyager_cc; 0 if the Voyager has no controller for it
#define VY_VOYAGER_CC_OUT_MAX    (4)
int vy_voyager_cc_out(const double current[kVyParamCount], uint32_t id, int channel, uint8_t out[VY_VOYAGER_CC_OUT_MAX][3]);

int vy_voyager_read_folder(const char * folder, double values[VY_VOYAGER_PRESETS][kVyParamCount], char names[VY_VOYAGER_PRESETS][VY_SOUND_NAME_LENGTH + 1], uint8_t categories[VY_VOYAGER_PRESETS], bool have[VY_VOYAGER_PRESETS]);

#endif // __VY_VOYAGER_H__
