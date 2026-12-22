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
// Notes: Docs/code-notes/osPerc.md - "// notes §k" refers there.

#ifndef __OS_PERC_H__
#define __OS_PERC_H__

#include <stdint.h>

#define OS_PERC_PARTIALS    (8)
#define OS_PERC_BURSTS      (5)

// notes §1: a hat, snare, clap or tom in plain units - tuned partials and shaped noise, rendered once into a sample
typedef struct {
    double   mix;                          // 0 all tone .. 1 all noise
    double   toneHz;                       // notes §2: the lowest partial, where it settles
    uint32_t partials;                     // 1..OS_PERC_PARTIALS
    double   stretch;                      // partial k sits at toneHz x k^stretch; 1 is harmonic
    double   brightness;                   // dB each partial is above (or below) the one before
    double   sweep, sweepMs;               // notes §3: semitones above, and the time constant it falls with
    double   toneDecayMs;                  // to -60 dB
    double   damping;                      // 0..1: how much sooner the higher partials die
    double   lowHz, highHz;                // notes §4: the noise's band
    double   ring;                         // 0..1: a peak at lowHz
    double   darken;                       // octaves highHz falls over Decay
    double   attackMs, decayMs;            // notes §5
    double   tail, tailMs;                 // 0..1: a second, slower decay under the first
    uint32_t bursts;                       // notes §6: 1..OS_PERC_BURSTS, a clap's
    double   burstMs;
    uint32_t seed;                         // notes §7
} tOsPerc;

uint32_t os_perc_frames(const tOsPerc * p, double rate);
void os_perc_render(const tOsPerc * p, double rate, float * out, uint32_t frames);   // mono, peak 0.707

#endif // __OS_PERC_H__
