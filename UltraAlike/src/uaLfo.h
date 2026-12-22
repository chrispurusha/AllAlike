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
// Notes: Docs/code-notes/uaLfo.md - "// notes §k" refers there.

#ifndef __UA_LFO_H__
#define __UA_LFO_H__

#include <stdbool.h>
#include <stdint.h>

#include "emuBank.h"

// notes §1: one of a voice's two LFOs, moving once every 10 ms like the filter envelope
typedef struct {
    int      minus;    // notes §4: E-mu's Lfo~, -2048..2048 for most shapes
    int      plus;     // Lfo+, minus + 2048
    uint16_t phase;
    int      rate;
    int      delay;     // ticks still to wait
    int      shape;     // -1 random
    bool     triggered; // notes §6: its trigger was above 0 at the last tick
} tUaLfoState;

void ua_lfo_start(tUaLfoState * s, const tEmuLfo * l, uint64_t clockTicks, uint32_t * seed);   // notes §2
// notes §3, §6: the cords' words to its rate and its trigger
void ua_lfo_tick(tUaLfoState * s, int rateWord, int triggerWord, uint32_t * seed);
int ua_random_word(uint32_t * seed);                                                           // notes §5: -2048..2047

#endif // __UA_LFO_H__
