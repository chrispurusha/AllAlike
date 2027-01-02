/*
 * WavAlike - the wavetables: made here, or read from the instrument's own update file.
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
// Notes: Docs/code-notes/waWaves.md
#ifndef WA_WAVES_H
#define WA_WAVES_H

#include "waSample.h"

#define WA_TABLES    (62)
#define WA_SWAVES    (22)
#define WA_CYCLES    (80)               // the most in one table
#define WA_FINER     (4)                // readings stored for each of a cycle's own

typedef struct {
    int       count;
    uint32_t  start[WA_CYCLES];         // in data, each cycle with a few of its own before and after it
    uint32_t  size[WA_CYCLES];          // readings, and so WA_FINER times its length; the shortest cycle first
    int16_t * data;
    size_t    used;
} tWaTable;

typedef struct {                        // for tables from elsewhere: count cycles, one after another, the shortest first
    const int16_t * sample;
    int             count;
    int             length[WA_CYCLES];
} tWaCycles;

const char * wa_table_name(int i);      // of those made here
const char * wa_swave_name(int i);
tWaTable * wa_table_make(int i);        // not on the audio thread
tWaTable * wa_table_from(const tWaCycles * from);
void wa_table_free(tWaTable * t);
int wa_table_cycle(const tWaTable * t, double length);   // the best for a period of that many samples
tWaInst * wa_swave_make(int i);

#endif // WA_WAVES_H
