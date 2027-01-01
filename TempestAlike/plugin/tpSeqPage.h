/*
 * TempestAlike - the SEQ page's steps, drawn and edited.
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
// Notes: Docs/code-notes/tpSeqPage.md - "// notes §k" refers there.

#ifndef TP_SEQ_PAGE_H
#define TP_SEQ_PAGE_H

#include <stdbool.h>
#include <stddef.h>

#include "geometry.h"

#define TP_SEQ_PAGE    (2)

void tpsp_draw(void * user);                                      // the panel's drawAfter
bool tpsp_press(void * user, tCoord at);                          // its press: false not the page's
bool tpsp_release(void * user, const void * held, tCoord at);
bool tpsp_dragging(void);                                         // a value held by the pointer
void tpsp_drag_to(void * user, tCoord at);
void tpsp_let_go(void);
bool tpsp_drag_out(void * user, tCoord at, char * path, size_t len);

// Shared with the PANEL page - notes §2
bool tpsp_step_on(void * user, int step);                         // a sixteenth of the bar shown
void tpsp_step_press(void * user, int step);
int tpsp_step_playing(void * user);                               // of that bar, -1 none
void tpsp_choose_beat(void * user, int beat);                     // pastes what is being copied
bool tpsp_copying(void);
void tpsp_copy(void * user);
void tpsp_record(void * user);
void tpsp_erase(void * user);                                     // stopped: clears the beat
void tpsp_play(void * user, bool start);

#endif // TP_SEQ_PAGE_H
