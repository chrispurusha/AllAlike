/*
 * OneShot - preset files.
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
// Notes: Docs/code-notes/osPreset.md - "// notes §k" refers there.

#ifndef __OS_PRESET_H__
#define __OS_PRESET_H__

#include <stdbool.h>
#include <stddef.h>

#include "osParams.h"

#define OS_PRESET_EXTENSION    ".oneshot"
#define OS_PRESET_PATH         (2048)

typedef struct {
    char   name[128];
    char   sample[OS_LAYERS][OS_PRESET_PATH];   // absolute; empty = the layer has none
    char   wave[OS_LAYERS][OS_PRESET_PATH];     // notes §5: a Body layer's Drive wave, absolute; empty = none
    double value[OS_LAYERS][kOsParamCount];     // normalized
    double global[kOsGlobalCount];              // notes §3: the Global tab, normalized
    bool   oversample;
    bool   minimumPhase;                        // notes §4
    bool   tails;
} tOsPreset;

void os_preset_defaults(tOsPreset * preset);
bool os_preset_read(const char * path, tOsPreset * preset, char * error, size_t errorLength);          // notes §1
bool os_preset_write(const char * path, const tOsPreset * preset, char * error, size_t errorLength);   // notes §2

#endif // __OS_PRESET_H__
