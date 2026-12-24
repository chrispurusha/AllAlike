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

#include <ctype.h>
#include <stddef.h>
#include <string.h>

#include "pvDump.h"

// notes §1: each to the slot it is addressed to, the first to claim it, or in turn when addressed to the edit buffer
int pv_dump_arrange(const uint8_t * found, int count, uint8_t * out, int capacity, int length) {
    int next = 0, used = 0;

    for (int i = 0; i < count; i++) {
        const uint8_t * dump = found + ((size_t)i * length);
        int             slot = (dump[5] << 7) | dump[6];

        slot = ((dump[5] == 0x7F) || (slot >= capacity)) ? next : slot;

        if ((slot < capacity) && (out[(size_t)slot * length] == 0)) {
            memcpy(out + ((size_t)slot * length), dump, length);
            used = (slot + 1 > used) ? (slot + 1) : used;
        }
        next = slot + 1;
    }

    return used;
}

// notes §2: the file's name without the folder, ".syx" and a leading "NNN ", in capitals
void pv_dump_name_from_path(const char * path, char * name, int nameLength) {
    const char * slash = strrchr(path, '/');
    const char * from  = (slash != NULL) ? slash + 1 : path;
    size_t       n     = strlen(from);
    int          k     = 0;

    if ((n > 4) && (strcmp(from + n - 4, ".syx") == 0)) {
        n -= 4;
    }

    if ((n > 4) && isdigit((unsigned char)from[0]) && isdigit((unsigned char)from[1]) && isdigit((unsigned char)from[2]) && (from[3] == ' ')) {
        from += 4;
        n    -= 4;
    }

    for (size_t i = 0; (i < n) && (k < nameLength); i++) {
        char c = (char)toupper((unsigned char)from[i]);

        name[k++] = ((c >= 32) && (c < 127)) ? c : ' ';
    }

    name[k] = '\0';
}
