/*
 * ProphAlike and Z1Alike - the brass model: a lip, a bore of delay lines and a bell, in fixed point.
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

// Notes: Docs/code-notes/pzBrass.md - "// notes §k" refers there.

#ifndef __PZ_BRASS_H__
#define __PZ_BRASS_H__

#include <stdint.h>

#define PZ_BRASS_MEMORY      (16384)               // notes §5: both delay lines, in samples; a power of two
#define PZ_BRASS_LONGEST     (PZ_BRASS_MEMORY / 2 - 2)
#define PZ_BRASS_SECTIONS    (3)

// notes §1: what the controls and the pitch set; 1.0 is 2^31 but for the length
typedef struct {
    int32_t length;                     // samples x 65536
    int32_t glide;                      // how fast the length follows
    int32_t pressure, breath, noise;    // notes §2: the pressure weighs the noise, the breath is steady
    int32_t noiseFilter;
    int32_t lipDrive, lipFilter, lipDamping, lipGain;
    int32_t lip;                        // the lip character
    int32_t section[PZ_BRASS_SECTIONS]; // the reflections between the lip and the bore
    int32_t boreFilter, boreDamping, feedback;
    int32_t bellFilter, bellDamping;
    int32_t mute;                       // 1 the bell's band-pass, 0 its high-pass
} tPzBrassWords;

// notes §3: a two-pole filter's state
typedef struct {
    int32_t low, band;
} tPzBrassFilter;

// State: 32-bit where it says so, otherwise 24-bit samples
typedef struct {
    uint32_t       seed;                         // 32-bit
    int32_t        noise;
    int32_t        length;                       // samples x 65536, following the words'
    int32_t        pressure, breath, lipGain, lip;
    int32_t        first, fade;                  // notes §5: 1 when the first line is the one in use, and the crossfade following it
    tPzBrassFilter lipFilter, boreFilter, bell;  // 32-bit
    int32_t        returning[PZ_BRASS_SECTIONS]; // notes §4: the wave each section sends back to the lip
    int32_t        reflected;                    // what the bore sent back
    uint32_t       now;                          // notes §5: where this sample goes in the memory
    int32_t        memory[PZ_BRASS_MEMORY];
} tPzBrass;

void pz_brass_reset(tPzBrass * b);                            // an empty bore
void pz_brass_swap_lines(tPzBrass * b);                       // notes §5: the next length plays from the other line
int32_t pz_brass_step(tPzBrass * b, const tPzBrassWords * w); // one sample, 24 bits

#endif // __PZ_BRASS_H__
