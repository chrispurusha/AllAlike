/*
 * UltraAlike - a sampler (a placeholder on a sample player's engine), as a VST3 and Audio Unit instrument.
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
// Notes: Docs/code-notes/uaFilter.md - "// notes §k" refers there.

#ifndef __UA_FILTER_H__
#define __UA_FILTER_H__

#include <stdbool.h>
#include <stdint.h>

#define UA_FILTER_MAX_STAGES    (3)

// notes §1: a voice's filter - up to three two-pole stages, each the same
typedef struct {
    int    stages;                                                   // 0: none (open, or a type not modelled yet)
    double a1, a2, g0;                                               // notes §3: every stage's coefficients
    double gain;                                                     // notes §5: the level the resonance takes off
    double step[4];                                                  // notes §6: a1, a2, g0 and gain moved each frame of a glide
    int    glide;                                                    // frames of it left
    double y1[2][UA_FILTER_MAX_STAGES], y2[2][UA_FILTER_MAX_STAGES]; // per channel, per stage
} tUaFilter;

bool ua_filter_modelled(uint8_t type);                                          // notes §1
int ua_filter_stages(uint8_t type);                                             // notes §1: 0 when not a lowpass
// notes §2: the stages' coefficients at a frequency of 0..255 (fractional, for modulation) and a Q of 0..127
void ua_filter_set(tUaFilter * f, uint8_t type, double freq, int q, double rate);
void ua_filter_glide(tUaFilter * f, uint8_t type, double freq, int q, double rate, int frames); // notes §6: there over frames
void ua_filter_reset(tUaFilter * f);
void ua_filter_process(tUaFilter * f, float * l, float * r);                                    // one frame, r may be NULL

#endif // __UA_FILTER_H__
