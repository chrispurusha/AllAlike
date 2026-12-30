/*
 * 909Alike - hats and cymbals of our own, for the sample memories a user has no samples for.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If not, see
 * <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/x9Metal.md - "// notes §k" refers there.
#ifndef X9_METAL_H
#define X9_METAL_H

#include <stdbool.h>
#include <stdint.h>

#define X9M_BANDS      (24)
#define X9M_MOMENTS    (16)
#define X9M_TONES      (240)

typedef struct {                                // notes §2: a cymbal's dials
    uint8_t level[X9M_BANDS][X9M_MOMENTS];      // each band's level at each moment, in half dB over -90
    struct {
        uint16_t hz;                            // in halves of one
        uint8_t  level, time;                   // half dB over -45, against the band's other modes; 2 ms x 2^(time / 8) to fall 60 dB
    }        tone[X9M_TONES];                   // by pitch; hz 0 ends them
    uint8_t  hiss[X9M_BANDS];                   // the time each band's other modes take to fall 60 dB under its tones, as time
    uint8_t  stray;                             // how unsteady the modes are
    uint16_t seed;                              // the modes' places and phases
    uint16_t start;                             // the tones' phases
} tX9Metal;

// Drum 0 the closed hat, 1 the open, 2 the crash, 3 the ride: length 6-bit codes, 0..63 about 32, to be read at clock.
// The same every time. Not on the audio thread. False: no memory, and code is as it was.
bool x9_metal_make(int drum, double clock, uint8_t * code, int length);
bool x9_metal_from(const tX9Metal * dials, int drum, double clock, uint8_t * code, int length);

#endif // X9_METAL_H
