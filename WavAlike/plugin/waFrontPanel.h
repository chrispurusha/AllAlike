/*
 * WavAlike - the instrument's own front panel, a tab of the editor.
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
#ifndef WA_FRONT_PANEL_H
#define WA_FRONT_PANEL_H

#include "synthlibFrontPanel.h"

typedef struct {              // what the editor does for it
    int (*slot)(void * user); // the program's, from 1; 0 none
    int (*slots)(void * user);
    int (*bank)(void * user); // from 0
    void (*nextBank)(void * user, int by);
    void (*load)(void * user, int slot);
    void (*store)(void * user);
    void (*name)(void * user, char * out, size_t len);
    void (*init)(void * user, int slot);
    int (*focus)(void * user);                      // the slot the panel shows
    void (*setFocus)(void * user, int slot);
    void (*key)(void * user, int note, double velocity);
    void (*panic)(void * user);
    void (*takeChord)(void * user);                 // the keys held now, for Chord Memory
    float (*lfo)(void * user, int slot, int lfo);   // -1 to 1
} tWaFrontHost;

extern const tSynthLibFrontPanel gWaFrontPanel;

void wa_front_panel_init(const tWaFrontHost * host);
#endif // WA_FRONT_PANEL_H
