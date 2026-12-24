/*
 * AllAlike - the curve that shapes an oscillator edge.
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
// Notes: Docs/code-notes/edgeCurve.md - "// notes §k" refers there.

#ifndef __EDGE_CURVE_H__
#define __EDGE_CURVE_H__

#define EDGE_CURVE_POINTS    (1024)

// notes §1: fills EDGE_CURVE_POINTS values
void edge_curve_build(double * edge);

#endif // __EDGE_CURVE_H__
