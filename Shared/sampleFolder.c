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

#include <dirent.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "samplerSample.h"
#include "sampleFolder.h"

#define MAX_FOLDER_FILES    (4096)

static char   gFolder[2048];
static char * gFolderFiles[MAX_FOLDER_FILES];
static int    gFolderCount;

// notes §1
char * path_last_separator(const char * path) {
    const char * a = strrchr(path, '/');
    const char * b = strrchr(path, '\\');

    return (char *)((a == NULL) ? b : ((b == NULL) ? a : ((a > b) ? a : b)));
}

int path_compare(const void * a, const void * b) {
    return strcasecmp(*(char *const *)a, *(char *const *)b);
}

// notes §2: listed again only when the folder changes
static void list_folder(const char * folder) {
    DIR *           dir;
    struct dirent * entry;

    if (strcmp(folder, gFolder) == 0) {
        return;
    }

    for (int i = 0; i < gFolderCount; i++) {
        free(gFolderFiles[i]);
    }

    gFolderCount = 0;
    snprintf(gFolder, sizeof(gFolder), "%s", folder);
    dir          = opendir(folder);

    if (dir == NULL) {
        return;
    }

    while (((entry = readdir(dir)) != NULL) && (gFolderCount < MAX_FOLDER_FILES)) {
        if (sampler_sample_is_audio_file(entry->d_name)) {
            gFolderFiles[gFolderCount] = strdup(entry->d_name);
            gFolderCount              += (gFolderFiles[gFolderCount] != NULL) ? 1 : 0;
        }
    }
    closedir(dir);
    qsort(gFolderFiles, (size_t)gFolderCount, sizeof(gFolderFiles[0]), path_compare);
}

int sample_folder_place(const char * path) {
    char         folder[2048];
    const char * slash = path_last_separator(path);

    if (slash == NULL) {
        return -1;
    }
    snprintf(folder, sizeof(folder), "%.*s", (int)(slash - path), path);
    list_folder(folder);

    for (int i = 0; i < gFolderCount; i++) {
        if (strcmp(gFolderFiles[i], slash + 1) == 0) {
            return i;
        }
    }

    return -1;
}

int sample_folder_count(void) {
    return gFolderCount;
}

void sample_folder_file(int place, char * out, size_t len) {
    snprintf(out, len, "%s/%s", gFolder, gFolderFiles[place]);
}
