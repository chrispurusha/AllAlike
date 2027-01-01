/*
 * 303Alike - the instrument's front panel, as the PANEL tab.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/a303FrontPanel.md - "// notes §k" refers there.

#ifndef __A303_FRONT_PANEL_H__
#define __A303_FRONT_PANEL_H__

#include "synthlibFrontPanel.h"

#define A303_FRONT_PAGE    (3)   // its place in kPages
#define A303_SEQ_PAGE      (1)

extern const tSynthLibFrontPanel gA303FrontPanel;


// a303Plugin.c's, for it
int a303_pattern(void * inst);                                // 1-based; 0 for none
bool a303_running(void * inst);
void a303_run(void * inst, bool start);
void a303_panel_key(void * inst, int note, double velocity);  // 0 lets it go

#endif // __A303_FRONT_PANEL_H__
