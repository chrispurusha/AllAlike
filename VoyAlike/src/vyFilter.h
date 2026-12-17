/*
 * VoyAlike - the filter: the Voyager's four-pole transistor ladder.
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
// Notes: Docs/code-notes/vyFilter.md - "// notes §k" refers there.

#ifndef __VY_FILTER_H__
#define __VY_FILTER_H__

#include <stdbool.h>

typedef enum {
    eVyFilterLp24 = 0,
    eVyFilterLp12,
    eVyFilterBp12,
    eVyFilterHp12,
    eVyFilterCount
} tVyFilterMode;

typedef struct {
    double sampleRate;

    // coefficients, from vy_filter_set()
    double G;               // one stage's TPT gain
    double k;               // loop feedback
    double mix[6];          // input, loop input, stages 1-4
    double gFrom, kFrom;    // notes §6: the cutoff and resonance G and k were worked out from
    int    poles;           // notes §10: the stage the low-pass is taken from, 1-4
    double hzScale;         // notes §11a: DUAL LP's second side, its corner times this

    // state
    double stage[4];

    // notes §9: HP/LP's high-pass, ahead of the ladder
    bool   hpOn;
    double spacing, hpFrom[2], hpG, hpS[4];
} tVyFilter;

double vy_filter_oscillation_hz(double cutoff);
double vy_filter_feedback(double resonance);

void vy_filter_init(tVyFilter * f, double sampleRate);
void vy_filter_reset(tVyFilter * f);
void vy_filter_set(tVyFilter * f, double cutoff, double resonance, tVyFilterMode mode);
double vy_filter_process(tVyFilter * f, double x);
void vy_filter_set_poles(tVyFilter * f, int poles);                         // 1-4
void vy_filter_set_scale(tVyFilter * f, double hzScale);                    // notes §11a
void vy_filter_set_spacing(tVyFilter * f, double spacing, bool highPass);   // spacing 0-16383

#endif // __VY_FILTER_H__
