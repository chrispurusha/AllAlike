/*
 * TempestAlike - drums of our own, in place of samples the user does not have.
 *
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/tpStandInLoops.md - "// notes §k" refers there.

#ifndef TP_STAND_IN_LOOPS_H
#define TP_STAND_IN_LOOPS_H

#include <stdint.h>

float * tpd_loop(int number, int64_t * frames, double * rate);   // a wave's cycle or a noise's turn, room for one more at its end, the caller's to free; NULL: none

#endif // TP_STAND_IN_LOOPS_H
