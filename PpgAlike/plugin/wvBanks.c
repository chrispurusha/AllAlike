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

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "wvBanks.h"

#define FILE_MOST    (4 << 20)

static char * read_text(const char * path) {
    FILE * f    = fopen(path, "rb");
    char * text = NULL;
    long   size = 0;

    if (f == NULL) {
        return NULL;
    }

    if ((fseek(f, 0, SEEK_END) == 0) && ((size = ftell(f)) > 0) && (size < FILE_MOST)) {
        rewind(f);
        text = calloc((size_t)size + 1, 1);

        if ((text != NULL) && (fread(text, 1, (size_t)size, f) != (size_t)size)) {
            free(text);
            text = NULL;
        }
    }
    fclose(f);
    return text;
}

// "slot n", "name = ...", then the values, as a list stores them: cut up where the text lies
static uint32_t cut_up(char * text, tSlpFactory * out) {
    uint32_t n    = 0;
    char *   line = text;

    while (line != NULL) {
        char * next = strchr(line, '\n');

        if ((strncmp(line, "slot ", 5) == 0) && (next != NULL) && (strncmp(next + 1, "name = ", 7) == 0) && (n < SLP_SLOTS)) {
            char * name = next + 8;

            *line                       = '\0'; // the one before ends here
            next                        = strchr(name, '\n');
            out[n].name                 = name;
            out[n].text                 = (next != NULL) ? next + 1 : "";
            n++;
            name[strcspn(name, "\r\n")] = '\0';
        }
        line = (next != NULL) ? next + 1 : NULL;
    }
    return n;
}

static int by_name(const void * a, const void * b) {
    return strcasecmp((const char *)a, (const char *)b);
}

int wv_banks_read(const char * product, tWvFileBank ** out, int most) {
    char            folder[900], path[1000];
    char            files[WV_BANKS][64];
    int             count = 0, banks = 0;
    const char *    home = getenv("HOME");

#ifdef __APPLE__
    snprintf(folder, sizeof(folder), "%s/Library/Application Support/%s/Banks", home ? home : ".", product);
#else
    const char *    xdg  = getenv("XDG_CONFIG_HOME");
    bool            set  = (xdg != NULL) && (xdg[0] != '\0');

    snprintf(folder, sizeof(folder), "%s%s/%s/Banks", set ? xdg : (home ? home : "."), set ? "" : "/.config", product);
#endif
    DIR *           dir  = opendir(folder);
    struct dirent * entry;

    if (dir == NULL) {
        return 0;
    }

    while (((entry = readdir(dir)) != NULL) && (count < WV_BANKS)) {
        size_t n = strlen(entry->d_name);

        if ((n > 4) && (n < sizeof(files[0])) && (entry->d_name[0] != '.') && (strcasecmp(&entry->d_name[n - 4], ".txt") == 0)) {
            memcpy(files[count++], entry->d_name, n + 1);
        }
    }
    closedir(dir);
    qsort(files, (size_t)count, sizeof(files[0]), by_name);

    for (int i = 0; (i < count) && (banks < most); i++) {
        const char *  name = files[i] + strspn(files[i], "0123456789");

        snprintf(path, sizeof(path), "%s/%s", folder, files[i]);
        char *        text = read_text(path);
        tWvFileBank * b    = (text != NULL) ? calloc(1, sizeof(tWvFileBank)) : NULL;   // both kept: the lists point into them

        if ((b == NULL) || ((b->count = cut_up(text, b->preset)) == 0)) {
            free(b);
            free(text);
            continue;
        }
        name         = ((name != files[i]) && (*name == ' ')) ? name + 1 : files[i];   // a number in front only sorts it
        snprintf(b->name, sizeof(b->name), "%.*s", (int)strlen(name) - 4, name);
        snprintf(b->file, sizeof(b->file), "%s Presets.txt", b->name);
        out[banks++] = b;
    }

    return banks;
}
