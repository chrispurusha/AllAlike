/*
 * PpgAlike - the voice's four-pole low-pass, its converters and its amplifier.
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
// Notes: Docs/code-notes/wvFilter.md - "// notes §k" refers there.

#ifndef WV_FILTER_H
#define WV_FILTER_H

typedef struct {
    float v[4], g, g4, k;
} tWvFilter;

void wv_filter_set(tWvFilter * f, float cutoffHz, float k, float rate);
float wv_filter_run(tWvFilter * f, float volts);    // the last stage's voltage over 2 VT. notes §1
float wv_tanh(float x);
// notes §2: control codes 0-255, fractions between
float wv_cutoff_hz(float code, float openHz);       // inverted: 0 is openHz
float wv_resonance(float code, float trimOhms);     // the loop gain; about 4.12 oscillates
float wv_gain(float code);                          // the amplifier's current gain. notes §3

#endif // WV_FILTER_H
