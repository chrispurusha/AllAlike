/*
 * ProphAlike, Z1Alike and Nl3Alike - the output's ceiling.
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

#ifndef __PZ_CEILING_H__
#define __PZ_CEILING_H__

#include <math.h>
#include <stdbool.h>
#include <stdint.h>

// In place; true when anything was over it
static inline bool pz_ceiling(float * left, float * right, uint32_t frames, double ceiling) {
    bool clipped = false;

    for (uint32_t f = 0; f < frames; f++) {
        clipped  = clipped || (fabs((double)left[f]) > ceiling) || (fabs((double)right[f]) > ceiling);
        left[f]  = (float)fmin(ceiling, fmax(-ceiling, (double)left[f]));
        right[f] = (float)fmin(ceiling, fmax(-ceiling, (double)right[f]));
    }

    return clipped;
}

#endif // __PZ_CEILING_H__
