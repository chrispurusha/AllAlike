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
// Notes: Docs/code-notes/tiAtomizer.md

#include <math.h>

#include "tiAtomizer.h"

#define KEY_MUTE_A     (37)
#define KEY_TURN       (38)
#define KEY_MUTE_B     (39)
#define KEY_SLICE      (40)
#define KEY_PITCHED    (48)

void ti_atomizer_reset(tTiAtomizer * a) {
    a->slices  = 0u;
    a->muteA   = a->muteB = a->turn = false;
    a->running = false;
}

void ti_atomizer_key(tTiAtomizer * a, uint8_t note, bool on) {
    switch (note) {
        case KEY_MUTE_A: a->muteA = on;
            return;

        case KEY_TURN:   a->turn  = on;
            return;

        case KEY_MUTE_B: a->muteB = on;
            return;

        default:         break;
    }

    if (note < KEY_SLICE) {
        return;
    }
    // notes §4: letting go of the last key pressed ends the slice, whatever else is down
    bool     last = (a->slices > 0u) && (a->slice[a->slices - 1u] == note);
    uint32_t kept = 0u;

    for (uint32_t i = 0; i < a->slices; i++) {
        if (a->slice[i] != note) {
            a->slice[kept++] = a->slice[i];
        }
    }

    a->slices = kept;

    if (on && (a->slices < TI_ATOM_KEYS)) {
        a->slice[a->slices++] = note;

        if (!a->running) {
            a->running = true;
            a->written = 0u;
            a->at      = 0u;
        }
    } else if (!on && last) {
        a->running = false;
        a->slices  = 0u;
    }
}

double ti_atomizer_length(uint8_t note, double bend, double bpm, double rate) {
    static const uint8_t kParts[KEY_PITCHED - KEY_SLICE] = {48, 24, 16, 12, 8, 6, 4, 3};   // notes §2: ninety-sixths of a whole note

    if (note < KEY_PITCHED) {
        return rate * (240.0 / fmax(bpm, 1.0)) * kParts[(note < KEY_SLICE) ? 0 : (note - KEY_SLICE)] / 96.0;
    }
    return rate / (440.0 * pow(2.0, ((double)note + bend - 69.0 - 24.0) / 12.0));   // notes §2: two octaves down
}

void ti_atomizer_render(tTiAtomizer * a, uint8_t again, double bend, double bpm, double rate, const float * inLeft, const float * inRight, float * left, float * right, uint32_t frames) {
    uint32_t length = 1u;
    bool     silent = (a->muteA != a->muteB);   // notes §3: either key alone

    if (a->running) {
        double exact = ti_atomizer_length(a->slice[a->slices - 1u], bend, bpm, rate);

        length = (uint32_t)lround(fmin(fmax(exact, 8.0), (double)TI_ATOM_LINE));
        a->at %= length;
    }

    for (uint32_t f = 0; f < frames; f++) {
        float l = inLeft[f], r = inRight[f];

        if (a->running) {
            if (a->written < length) {   // notes §2: heard live while it is recorded
                a->line[0][a->written] = l;
                a->line[1][a->written] = r;
                a->at                  = a->written;
            } else {
                uint32_t half = length / 2u;
                uint32_t from = (a->turn && (a->at >= half)) ? (length - 1u - a->at) : a->at;   // notes §3: there and back

                l = a->line[0][from];
                r = a->line[1][from];
            }
            a->at      = ((a->at + 1u) >= length) ? 0u : (a->at + 1u);
            a->written = (a->written < UINT32_MAX) ? (a->written + 1u) : a->written;

            if ((again >= 2u) && (a->written >= (again * length))) {   // notes §2
                a->written = 0u;
                a->at      = 0u;
            }
        }
        left[f]  = silent ? 0.0f : l;
        right[f] = silent ? 0.0f : r;
    }
}
