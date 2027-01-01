/*
 * TempestAlike - the instrument's front panel, as a page of the editor.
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

#ifndef TP_FRONT_PANEL_H
#define TP_FRONT_PANEL_H

#include "synthlibFrontPanel.h"

#define TP_FRONT_PAGE    (4)

typedef struct {
    void (*key)(void * user, int note, double velocity);     // 0 lets it go
    const char * (*sound)(void * user);                      // the preset's name
    void (*step)(void * user, int direction);                // to the next one, or the one before
    void (*files)(void * user, bool store, tCoord anchor);
    // notes §5: the sounds by folder. A place is 1-based, 0 for a sound that is not from the folder shown
    int (*folder)(void * user, int * count, char * name, size_t len);
    void (*chooseFolder)(void * user, int folder);
    int (*place)(void * user, int * count);
    void (*load)(void * user, int place);
    bool (*changed)(void * user);                            // there is a sound to go back to
    void (*revert)(void * user);
} tTpFrontHost;

extern const tSynthLibFrontPanel gTpFrontPanel;


void tp_front_panel_init(const tTpFrontHost * host);

#endif // TP_FRONT_PANEL_H
