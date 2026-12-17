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

// notes §2: the folder's "NNN Name.syx" singles, then any All Presets Dump for the numbers still missing; the count read
// vyVoyager notes §8: what the Voyager's panel controllers have said so far, so a 14-bit pair, an octave
// switch beside its Frequency knob or an oscillator's On beside its level each lands whole
#define VY_VOYAGER_CC_MAX    (2)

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

int vy_voyager_read_folder(const char * folder, double values[VY_VOYAGER_PRESETS][kVyParamCount], char names[VY_VOYAGER_PRESETS][VY_SOUND_NAME_LENGTH + 1], bool have[VY_VOYAGER_PRESETS]);

#endif // __VY_VOYAGER_H__
