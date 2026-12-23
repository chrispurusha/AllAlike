/*
 * PpgAlike - the user's own ROM: its waves and the control program's tables.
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
// Notes: Docs/code-notes/wvRom.md - "// notes §k" refers there.

#ifndef WV_ROM_H
#define WV_ROM_H

#include <stdbool.h>
#include <stdint.h>

#define WV_TABLES    (30)    // the wavetables a program can choose; the upper one is WV_UPPER
#define WV_UPPER     (30)
#define WV_WAVES     (64)
#define WV_STEPS     (128)

typedef struct {   // notes §1
    uint8_t m[65536];
} tWvRom;

// One 64 KB image, or one of its six 8 KB chips with the others beside it. NULL, with the reason in why, when it is not
// a ROM this plays. Allocates: never on the audio thread
tWvRom * wv_rom_load(const char * path, const char ** why);
// Notes §2: a table's 64 waves as the instrument's loader makes them
void wv_rom_table(const tWvRom * rom, int table, uint8_t out[WV_WAVES][WV_STEPS]);

#endif // WV_ROM_H
