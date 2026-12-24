/*
 * AllAlike - files of SysEx sound dumps: a sound's place and its name.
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
// Notes: Docs/code-notes/pvDump.md - "// notes §k" refers there.

#ifndef __PV_DUMP_H__
#define __PV_DUMP_H__

#include <stdint.h>

// notes §1: places count dumps of `length` bytes in out, which holds capacity of them; the places used
int pv_dump_arrange(const uint8_t * found, int count, uint8_t * out, int capacity, int length);

// notes §2: name holds nameLength + 1
void pv_dump_name_from_path(const char * path, char * name, int nameLength);

#endif // __PV_DUMP_H__
