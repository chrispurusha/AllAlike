/*
 * Restrike - the sounds it comes with, worked out from formulas.
 *
 * Copyright (C) 2027 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/rsSounds.md - "// notes §k" refers there.

#ifndef RS_SOUNDS_H
#define RS_SOUNDS_H

#include "rsModel.h"

#define RS_PADS          (8)
#define RS_GROUPS        (12)
#define RS_KIT_GROUPS    (4)

int rs_sound_count(void);
const char * rs_sound_name(int index);
int rs_sound_group(int index);
const char * rs_group_name(int group);
int rs_sound_find(const char * name);                   // -1: none
void rs_sound_make(int index, tRsModel * out);

// A kit: a sound for each pad, and what goes with it
typedef struct {
    const char * sound, * other;                         // other NULL for none
    float        tune, pan;
    int          choke;
} tRsPadSetup;

typedef struct {
    const char * name;
    int          group;
    tRsPadSetup  pad[RS_PADS];
} tRsKit;

int rs_kit_count(void);
const char * rs_kit_group_name(int group);
const tRsKit * rs_kit(int index);

#endif
