/*
 * TiAlike - the one-pole low and high pass the instrument uses throughout.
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

#ifndef __TI_TONE_H__
#define __TI_TONE_H__

#define TI_TONE_HALF_RATE    (3.0 / 32.0)    // notes §1: what a stage at half the rate adds to its place

// notes §1: b0 of the low pass at a place 0..1 - y = b0 (x + x1) + (1 - 2 b0) y1, or as a high pass (1 - b0) (x - x1) + (1 - 2 b0) y1
double ti_tone_b0(double place, double rate);
// notes §1: the grid's frequency at a point, in cycles per sample of 44.1 kHz
double ti_tone_point(int point);
// notes §1: how far the rate moves a place
double ti_tone_rate_shift(double rate);

#endif // __TI_TONE_H__
