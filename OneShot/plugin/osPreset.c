/*
 * OneShot - preset files.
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
// Notes: Docs/code-notes/osPreset.md - "// notes §k" refers there.

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "osPreset.h"

#define MAGIC     "OneShot preset"
#define FORMAT    (1)

void os_preset_defaults(tOsPreset * preset) {
    memset(preset, 0, sizeof(*preset));
    preset->tails = true;

    for (int layer = 0; layer < OS_LAYERS; layer++) {
        for (uint32_t id = 0; id < kOsParamCount; id++) {
            preset->value[layer][id] = gOsParams[id].defaultNormalized;
        }
    }
}

static char * trimmed(char * s) {
    while ((*s == ' ') || (*s == '\t')) {
        s++;
    }
    char * end = s + strlen(s);

    while ((end > s) && ((end[-1] == ' ') || (end[-1] == '\t') || (end[-1] == '\r') || (end[-1] == '\n'))) {
        *--end = '\0';
    }
    return s;
}

static void folder_of(const char * path, char * out, size_t len) {
    snprintf(out, len, "%s", path);
    char * slash = strrchr(out, '/');

    if (slash != NULL) {
        *slash = '\0';
    } else {
        snprintf(out, len, ".");
    }
}

static bool is_on(const char * value) {
    return (strcmp(value, "On") == 0) || (strcmp(value, "on") == 0) || (strcmp(value, "1") == 0);
}

bool os_preset_read(const char * path, tOsPreset * preset, char * error, size_t errorLength) {
    char   line[OS_PRESET_PATH + 128];
    char   folder[OS_PRESET_PATH];
    FILE * f = fopen(path, "r");

    os_preset_defaults(preset);

    if (f == NULL) {
        snprintf(error, errorLength, "Could not open it: %s", strerror(errno));
        return false;
    }

    if ((fgets(line, sizeof(line), f) == NULL) || (strncmp(line, MAGIC, strlen(MAGIC)) != 0)) {
        snprintf(error, errorLength, "Not a OneShot preset.");
        fclose(f);
        return false;
    }

    if (atoi(line + strlen(MAGIC)) > FORMAT) {
        snprintf(error, errorLength, "Written by a newer OneShot: update OneShot to open it.");
        fclose(f);
        return false;
    }
    folder_of(path, folder, sizeof(folder));

    while (fgets(line, sizeof(line), f) != NULL) {
        char *   equals = strchr(line, '=');
        char *   hash   = trimmed(line);

        if ((hash[0] == '#') || (equals == NULL)) {
            continue;
        }
        *equals = '\0';
        char *   key    = trimmed(line);
        char *   value  = trimmed(equals + 1);
        int      layer;
        unsigned id;
        char     word[32];

        if (strcmp(key, "name") == 0) {
            snprintf(preset->name, sizeof(preset->name), "%s", value);
        } else if (strcmp(key, "oversample") == 0) {
            preset->oversample = is_on(value);
        } else if (strcmp(key, "tails") == 0) {
            preset->tails = is_on(value);
        } else if (  (sscanf(key, "layer %d %31s", &layer, word) == 2) && (strcmp(word, "sample") == 0)
                  && (layer >= 1) && (layer <= OS_LAYERS)) {
            if (value[0] == '\0') {
                preset->sample[layer - 1][0] = '\0';
            } else if (value[0] == '/') {
                snprintf(preset->sample[layer - 1], OS_PRESET_PATH, "%s", value);
            } else {
                snprintf(preset->sample[layer - 1], OS_PRESET_PATH, "%s/%s", folder, value);
            }
        } else if (  (sscanf(key, "layer %d %u", &layer, &id) == 2) && (layer >= 1) && (layer <= OS_LAYERS)
                  && (id < kOsParamCount)) {    // an id this build does not know is skipped
            double v = strtod(value, NULL);

            preset->value[layer - 1][id] = (v < 0.0) ? 0.0 : ((v > 1.0) ? 1.0 : v);
        }
    }
    fclose(f);
    return true;
}

// notes §2: beside or below the preset, a sample is named relative to it
static const char * relative(const char * sample, const char * folder) {
    size_t n = strlen(folder);

    if ((strncmp(sample, folder, n) == 0) && (sample[n] == '/')) {
        return sample + n + 1;
    }
    return sample;
}

bool os_preset_write(const char * path, const tOsPreset * preset, char * error, size_t errorLength) {
    char   folder[OS_PRESET_PATH];
    FILE * f = fopen(path, "w");

    if (f == NULL) {
        snprintf(error, errorLength, "Could not write it: %s", strerror(errno));
        return false;
    }
    folder_of(path, folder, sizeof(folder));
    fprintf(f, MAGIC " %d\n", FORMAT);
    fprintf(f, "name = %s\n", preset->name);
    fprintf(f, "oversample = %s\n", preset->oversample ? "On" : "Off");
    fprintf(f, "tails = %s\n", preset->tails ? "On" : "Off");

    for (int layer = 0; layer < OS_LAYERS; layer++) {
        fprintf(f, "\n# layer %d\n", layer + 1);
        fprintf(f, "layer %d sample = %s\n", layer + 1, relative(preset->sample[layer], folder));

        for (uint32_t id = 0; id < kOsParamCount; id++) {
            char text[64];

            os_param_text(id, preset->value[layer][id], text, sizeof(text));
            fprintf(f, "layer %d %u = %.17g   # %s: %s\n", layer + 1, id, preset->value[layer][id], gOsParams[id].title, text);
        }
    }

    bool ok = (fclose(f) == 0);

    if (!ok) {
        snprintf(error, errorLength, "Could not finish writing it.");
    }
    return ok;
}
