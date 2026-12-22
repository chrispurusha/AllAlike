/*
 * TiAlike - the Atomizer: the live input cut into slices.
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
// Notes: Docs/code-notes/tiAtomizer.md - "// notes §k" refers there.
#ifndef __TI_ATOMIZER_H__
#define __TI_ATOMIZER_H__

#include <stdbool.h>
#include <stdint.h>

#define TI_ATOM_LINE    (262144u)   // notes §2: the longest slice
#define TI_ATOM_KEYS    (32)

// notes §1: the live input cut into slices from the keyboard
typedef struct {
    float    line[2][TI_ATOM_LINE];
    uint8_t  slice[TI_ATOM_KEYS]; // the slice keys down, oldest first
    uint32_t slices;
    bool     muteA, muteB, turn;  // notes §3: the three keys that change what is heard
    bool     running;
    uint32_t written;             // samples since the slice was started, wrapped at each new recording
    uint32_t at;                  // where in the slice
} tTiAtomizer;

void ti_atomizer_reset(tTiAtomizer * a);
void ti_atomizer_key(tTiAtomizer * a, uint8_t note, bool on);
// notes §2: a slice key's length in samples; bend in semitones
double ti_atomizer_length(uint8_t note, double bend, double bpm, double rate);
// again: 1 keeps the first recording, n records afresh every n slices
void ti_atomizer_render(tTiAtomizer * a, uint8_t again, double bend, double bpm, double rate, const float * inLeft, const float * inRight, float * left, float * right, uint32_t frames);

#endif // __TI_ATOMIZER_H__
