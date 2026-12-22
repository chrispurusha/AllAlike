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

#define UA_FILTER_SECTIONS      (3)     // notes §7: a pole pair alone, then two with a pair of zeros each
#define UA_FILTER_MORPHS        (6)     // notes §9: the morphing types' own settings
#define UA_FILTER_NUMBERS       (12)    // notes §7: everything a glide moves

// notes §7: one section, (1 + b1 z^-1 + b2 z^-2) / (1 + a1 z^-1 + a2 z^-2)
typedef struct {
    double a1, a2, b1, b2;
} tUaFilterSection;

typedef union {
    struct {
        tUaFilterSection section[UA_FILTER_SECTIONS - 1]; // the two with zeros
        double           a1, a2;                          // the pole pair alone; for a lowpass, every stage
        double           g0;                              // notes §3, §7: the level going in
        double           gain;                            // notes §5: the level coming out
    };
    double number[UA_FILTER_NUMBERS];
} tUaFilterSet;

// notes §1: a voice's filter - up to three two-pole stages, each the same, or the three sections of notes §7
typedef struct {
    int          stages;                                                   // 0: none (open, or not a type of the instrument's)
    bool         sections;                                                 // notes §7: not a lowpass
    uint8_t      used;                                                     // notes §7: a bit a section that does anything
    tUaFilterSet now, step;                                                // notes §6: and what each frame of a glide adds
    int          glide;                                                    // frames of it left
    double       y1[2][UA_FILTER_MAX_STAGES], y2[2][UA_FILTER_MAX_STAGES]; // per channel, per stage
} tUaFilter;

bool ua_filter_modelled(uint8_t type);                                          // notes §1
int ua_filter_stages(uint8_t type);                                             // notes §1: 0 when it does nothing
bool ua_filter_morphs(uint8_t type);                                            // notes §9: whether the six settings act
// notes §2: the stages' coefficients at a frequency of 0..255 (fractional, for modulation) and a Q of 0..127; the six
// morph settings of 0..127 (notes §9) may be NULL
void ua_filter_set(tUaFilter * f, uint8_t type, double freq, int q, const uint8_t * morph, double rate);
void ua_filter_glide(tUaFilter * f, uint8_t type, double freq, int q, const uint8_t * morph, double rate, int frames); // notes §6: there over frames
void ua_filter_reset(tUaFilter * f);
void ua_filter_process(tUaFilter * f, float * l, float * r);                                                           // one frame, r may be NULL
double ua_filter_response(const tUaFilter * f, double hz, double rate);                                                // notes §10: its level at a frequency

#endif // __UA_FILTER_H__
