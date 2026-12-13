/*
 * Pulse2Alike - the plug-in's settings file.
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
// Notes: Docs/code-notes/p2Prefs.md - "// notes §k" refers there.

#include <stdbool.h>

#include "prefs.h"
#include "synthlibPanelUi.h"
#include "p2Prefs.h"

void p2_prefs_init(void) {
    static bool done = false;

    if (done) {
        return;
    }
    done = true;
    synthlib_panel_ui_prefs_init("Pulse2Alike");   // the prefs file, the dial mode and the look
}
