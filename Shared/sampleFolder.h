/*
 * AllAlike - the audio files of a sample's folder, to step through.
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
// Notes: Docs/code-notes/sampleFolder.md - "// notes §k" refers there.

#ifndef __SAMPLE_FOLDER_H__
#define __SAMPLE_FOLDER_H__

#include <stddef.h>

char * path_last_separator(const char * path);      // notes §1
int path_compare(const void * a, const void * b);   // for qsort() on names, letter case aside

// notes §2: lists the folder path is in; its place there, -1 when not found
int sample_folder_place(const char * path);
int sample_folder_count(void);
void sample_folder_file(int place, char * out, size_t len);

#endif // __SAMPLE_FOLDER_H__
