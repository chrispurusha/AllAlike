/*
 * Z1Alike - the plug-in\'s own preferences.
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
// Notes: Docs/code-notes/z1Prefs.md - "// notes §k" refers there.

#include <stdbool.h>
#include <stdio.h>

#include "prefs.h"
#include "synthlibPanelUi.h"
#include "z1Prefs.h"

static char gHwPort[256];

const char * z1_hw_port(void) {
    return gHwPort;
}

void z1_set_hw_port(const char * name) {
    snprintf(gHwPort, sizeof(gHwPort), "%s", name);
    prefs_set_string(Z1_PREF_HW_PORT, gHwPort);
}

void z1_prefs_init(void) {
    static bool done = false;

    if (done) {
        return;
    }
    done = true;
    synthlib_panel_ui_prefs_init("Z1Alike");   // the prefs file, the dial mode and the look
    snprintf(gHwPort, sizeof(gHwPort), "%s", prefs_get_string(Z1_PREF_HW_PORT, ""));
}
