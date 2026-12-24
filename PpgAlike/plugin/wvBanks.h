/*
 * PpgAlike - preset banks out of files, beside the ones built in.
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
// Notes: Docs/code-notes/wvPlugin.md, "Banks"

#ifndef WV_BANKS_H
#define WV_BANKS_H

#include "synthlibPresets.h"

#define WV_BANKS    (32)   // PpgAlike lists: its Bank setting has a step for each
#define WV_FILES    (128)  // the most looked through

typedef struct {
    char        name[24], file[48];   // file: where presets stored over it go
    uint32_t    count;
    tSlpFactory preset[SLP_SLOTS];
} tWvFileBank;

int wv_banks_read(const char * product, tWvFileBank ** out, int most);   // for the life of the process

#endif // WV_BANKS_H
