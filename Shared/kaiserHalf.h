/*
 * AllAlike - the Kaiser window and a half-band filter made with it.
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
// Notes: Docs/code-notes/kaiserHalf.md - "// notes §k" refers there.

#ifndef __KAISER_HALF_H__
#define __KAISER_HALF_H__

#define KAISER_HALF_TAPS    (24)

double kaiser_bessel_i0(double x);

// notes §1: fills KAISER_HALF_TAPS values, the filter's even taps
void kaiser_half_band(double * taps);

#endif // __KAISER_HALF_H__
