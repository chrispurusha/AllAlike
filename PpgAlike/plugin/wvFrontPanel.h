/*
 * PpgAlike - the instrument's front panel, as the PANEL tab.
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
// Notes: Docs/code-notes/wvFrontPanel.md - "// notes §k" refers there.

#ifndef WV_FRONT_PANEL_H
#define WV_FRONT_PANEL_H

#include "synthlibFrontPanel.h"

#define WV_FRONT_PAGE    (3)  // its place among the tabs

typedef struct {              // what the panel asks of the plug-in
    int (*bank)(void * user);
    int (*slot)(void * user); // 1-based, 0 for none
    void (*load)(void * user, int bank, int slot);
    void (*store)(void * user);
    void (*key)(void * user, int note, double velocity);   // 0 lets it go
} tWvFrontHost;

extern const tSynthLibFrontPanel gWvFrontPanel;

void wv_front_panel_init(const tWvFrontHost * host);

#endif // WV_FRONT_PANEL_H
