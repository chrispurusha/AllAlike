/*
 * TempestAlike - the main output's distortion and compressor.
 *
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
// Notes: Docs/code-notes/tpListPage.md - "// notes §k" refers there.

#ifndef TP_LIST_PAGE_H
#define TP_LIST_PAGE_H

#include <stdbool.h>

#include "geometry.h"

#define TP_LIST_PAGE    (3)

void tplp_draw(void * user);                                  // the panel's drawAfter
bool tplp_press(void * user, tCoord at);                      // its press: false not the page's
bool tplp_release(void * user, const void * held, tCoord at);
void tplp_play(void * user);                                  // the list last shown, on or off: the PANEL page's button too

#endif // TP_LIST_PAGE_H
