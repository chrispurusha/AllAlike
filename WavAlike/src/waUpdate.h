/*
 * WavAlike - the waves in the instrument's own OS update file, which the user brings.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If not, see
 * <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/waUpdate.md
#ifndef WA_UPDATE_H
#define WA_UPDATE_H

#include "waWaves.h"

// The waves in the instrument's own OS update file, which the user brings. notes §1
typedef struct tWaUpdate tWaUpdate;

tWaUpdate * wa_update_open(const uint8_t * bytes, size_t size, const char ** problem); // checks all of it; copies what it keeps
void wa_update_free(tWaUpdate * u);
bool wa_update_known(const tWaUpdate * u);                                             // its checksum is one that has been tried
const char * wa_update_table_name(const tWaUpdate * u, int i);
const char * wa_update_swave_name(const tWaUpdate * u, int i);
tWaTable * wa_update_table(const tWaUpdate * u, int i); // a new one each: not on the audio thread
tWaInst * wa_update_swave(const tWaUpdate * u, int i);

void wa_update_sum(const uint8_t * bytes, size_t size, char out[33]);   // MD5

#endif // WA_UPDATE_H
