/*
 * OneShot - preferences shared by every instance.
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

#include <stdio.h>
#include <stdlib.h>

#include "prefs.h"
#include "synthlibPanelUi.h"
#include "osPrefs.h"

#define PREF_AUDITION         "auditionOnBrowse"
#define PREF_LAST_FOLDER      "lastFolder"
#define PREF_PRESET_FOLDER    "presetFolder"
#define DEFAULT_FOLDER        "/Users/Shared"

static bool gAudition = true;
static char gLastFolder[2048];
static char gPresetFolder[2048];

bool os_audition_on_browse(void) {
    return gAudition;
}

void os_set_audition_on_browse(bool on) {
    gAudition = on;
    prefs_set_int(PREF_AUDITION, on ? 1 : 0);
}

const char * os_last_folder(void) {
    return gLastFolder;
}

void os_set_last_folder(const char * path) {
    if ((path != NULL) && (path[0] != '\0')) {
        snprintf(gLastFolder, sizeof(gLastFolder), "%s", path);
        prefs_set_string(PREF_LAST_FOLDER, gLastFolder);
    }
}

const char * os_preset_folder(void) {
    return (gPresetFolder[0] != '\0') ? gPresetFolder : gLastFolder;
}

void os_set_preset_folder(const char * path) {
    if ((path != NULL) && (path[0] != '\0')) {
        snprintf(gPresetFolder, sizeof(gPresetFolder), "%s", path);
        prefs_set_string(PREF_PRESET_FOLDER, gPresetFolder);
    }
}

void os_prefs_init(void) {
    static bool  done    = false;

    if (done) {
        return;
    }
    done      = true;
    synthlib_panel_ui_prefs_init("OneShot");   // the prefs file, the dial mode and the look
    const char * folder  = prefs_get_string(PREF_LAST_FOLDER, DEFAULT_FOLDER);

    gAudition = prefs_get_int(PREF_AUDITION, 1) != 0;
    snprintf(gLastFolder, sizeof(gLastFolder), "%s", (folder != NULL) ? folder : DEFAULT_FOLDER);
    const char * presets = prefs_get_string(PREF_PRESET_FOLDER, "");

    snprintf(gPresetFolder, sizeof(gPresetFolder), "%s", (presets != NULL) ? presets : "");
}
