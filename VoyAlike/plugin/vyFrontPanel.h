/*
 * VoyAlike - the instrument's front panel, as the PANEL tab.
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
// The instrument's own front panel, as the PANEL page.
// Notes: Docs/code-notes/vyFrontPanel.md - "// notes §k" refers there.
#ifndef __VY_FRONT_PANEL_H__
#define __VY_FRONT_PANEL_H__

#include "synthlibFrontPanel.h"

#define VY_FRONT_PAGE    (8)   // its place in gVyPages

extern const tSynthLibFrontPanel gVyFrontPanel;

tRectangle vy_front_pad(void);   // notes §5: the touch surface, which vyDraw.c draws and plays

#endif // __VY_FRONT_PANEL_H__
