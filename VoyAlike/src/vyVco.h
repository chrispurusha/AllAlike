/*
 * VoyAlike - the oscillator: the Voyager's Wave as a shape that follows the dial.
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
// Notes: Docs/code-notes/vyVco.md - "// notes §k" refers there.

#ifndef __VY_VCO_H__
#define __VY_VCO_H__

#include <stdbool.h>

#define VY_THIRD_PER_VOLT    (0.8155)    // notes §8: osc 3's sound for each volt it gives a bus

// notes §1: one cycle, worked out again only when the Wave moves
typedef struct {
    bool   third;              // notes §8: osc 3's own cycle; set by the caller, before any Wave
    double wave;               // the 14-bit Wave it was worked out for
    double trough;             // where the fall ends, of the cycle
    double topStart;           // where the flat top begins
    double fall, rise, top;    // levels over the trough
    double round;              // notes §3
    double mean, span, gMean, gain;
    double over;               // the cycle's mean over its trough
    double swing, bow, lean;   // notes §8
    double high;
    double low;                // and the voltage osc 3 gives a bus at its trough

    // notes §6: the Wave pushed below 0 - the fall it has there, the rest being Wave 0's cycle
    bool   below;
    double drop, steep, centre, gFrom, gOver;
} tVyVcoShape;

void vy_vco_shape(tVyVcoShape * s, double wave);          // wave 0-16383
void vy_vco_table_init(void);                             // notes §5: once, before any audio
void vy_vco_shape_fast(tVyVcoShape * s, double wave);     // notes §5: the same from a table, for every sample
double vy_vco_volts(const tVyVcoShape * s, double level); // notes §8: osc 3's voltage on a bus, level over its trough
float vy_vco_sample(const tVyVcoShape * s, double phase, double increment);

// notes §7: the samples either side of a restart, `since` samples (0-1) before the second; *tail is that one's correction
float vy_vco_before_sync(const tVyVcoShape * s, double phase, double increment, double since, double * tail);
float vy_vco_after_sync(const tVyVcoShape * s, double phase, double increment, double since);

#endif // __VY_VCO_H__
