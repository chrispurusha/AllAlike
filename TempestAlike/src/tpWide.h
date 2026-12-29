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
// Notes: Docs/code-notes/tpWide.md - "// notes §k" refers there.

#ifndef TP_WIDE_H
#define TP_WIDE_H

#include <stdbool.h>
#include <stdint.h>

#include "tpControl.h"

enum {   // what alters a whole beat, in the order the instrument's sliders name them
    eTpWidePitch,
    eTpWideFeedback,
    eTpWideCutoff,
    eTpWideResonance,
    eTpWideAudioMod,
    eTpWideHighpass,
    eTpWideAttack,
    eTpWideDecay,
    eTpWides
};

#define TP_WIDE_TOP     (254)
#define TP_WIDE_REST    (127)

typedef struct {
    int at[eTpWides];              // 0..TP_WIDE_TOP
    int attack[TP_ENVELOPES];      // the sound's own
    int decay[TP_ENVELOPES];
} tTpWide;

bool tpw_touches(uint32_t id);                              // a sound's value this can alter
int tpw_value(const tTpWide * w, uint32_t id, int value);   // notes §1
int tpw_moved(int at, int slider, int amount);              // notes §2: slider -128..127, amount 0..254

#endif // TP_WIDE_H
