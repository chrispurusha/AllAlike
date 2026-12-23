/*
 * ProphAlike - the instrument's front panel, as the PANEL tab.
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
// Notes: Docs/code-notes/prophFrontPanel.md - "// notes §k" refers there.
#ifndef __PROPH_FRONT_PANEL_H__
#define __PROPH_FRONT_PANEL_H__

#include "synthlibFrontPanel.h"

#define PROPH_FRONT_PAGE    (17)   // its place in gProphPages

extern const tSynthLibFrontPanel gProphFrontPanel;

#endif // __PROPH_FRONT_PANEL_H__
