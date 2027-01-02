/*
 * OneShot - the browser in the panel: a click plays a sound, a double-click or a drag loads it.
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
// Notes: Docs/code-notes/osBrowse.md - "// notes §k" refers there.

#ifndef __OS_BROWSE_H__
#define __OS_BROWSE_H__

#include <stdbool.h>

#include "geometry.h"

typedef struct {
    void (*preview)(const char * path);          // plays a file as it is; NULL stops it
    bool (*previewing)(void);
    bool (*unreadable)(void);                    // the last one asked for could not be read
    void (*load)(const char * path);             // into the shown layer
    bool (*over)(tCoord at, const char * path);  // a file held over the panel: true where a drop would be taken; NULL path, no longer
    void (*drop)(tCoord at, const char * path);
} tOsBrowseActions;

void os_browse_set_actions(const tOsBrowseActions * actions);   // static storage
void os_browse_go(const char * folder);                         // shows a folder; an empty or missing one leaves it where it was
void os_browse_choose(const char * path);                       // marks it, if it is in the folder shown
void os_browse_draw(tRectangle area);                           // notes §1
void os_browse_draw_held(tCoord pointer);                       // over everything: the name of the file being dragged

bool os_browse_press(tCoord at);                                // true when taken; then held until the release
bool os_browse_held(void);
void os_browse_drag_to(tCoord at);
void os_browse_release(tCoord at);
bool os_browse_scroll(tCoord at, double rows);
bool os_browse_key(int glfwKey, unsigned int codepoint);

#endif // __OS_BROWSE_H__
