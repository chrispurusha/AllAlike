/*
 * OneShot - a one-sample player, as a VST3 and Audio Unit instrument.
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
// Notes: Docs/code-notes/osDrum.md - "// notes §k" refers there.

#ifndef __OS_DRUM_H__
#define __OS_DRUM_H__

#include <stdint.h>

// notes §1: an analogue drum voice, simulated part by part and rendered once into a sample
typedef enum {
    eOsDrum808Kick = 0,
    eOsDrum909Kick,   // not built yet: renders nothing
    eOsDrumModels
} tOsDrumModel;

typedef struct {
    tOsDrumModel model;
    double       tuneHz;   // notes §4: the pitch it settles at; 0 for the circuit's own
    double       sweepHz;  // notes §6: how far above that it starts
    double       sweepMs;  // and the time constant it falls with
    double       tone;     // 0..1, the Tone pot
    double       decay;    // 0..1, the Decay pot
    double       accent;   // 0..1, how hard the trigger strikes
} tOsDrum;

uint32_t os_drum_frames(const tOsDrum * drum, double rate);                               // the most a render can need
uint32_t os_drum_render(const tOsDrum * drum, double rate, float * out, uint32_t frames); // frames used; 0 if not built

#endif // __OS_DRUM_H__
