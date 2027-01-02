/*
 * Restrike - a recording taken apart into ringing modes and noise.
 *
 * Copyright (C) 2027 Chris Turner <chris_purusha@icloud.com>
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
// Notes: Docs/code-notes/rsLearn.md - "// notes §k" refers there.

#ifndef RS_LEARN_H
#define RS_LEARN_H

#include <stdatomic.h>

#include "rsModel.h"

#define RS_LEARN_SECONDS    (6.0)

typedef struct {
    _Atomic float * done;        // 0..1 as it goes, or NULL
    atomic_bool *   stop;        // or NULL: gives up when it turns true
} tRsLearnWatch;

// right == left for mono. false: why, in error. off: how far the result is from the recording, dB, the mean over bands and time
bool rs_learn(const float * left, const float * right, uint32_t frames, double rate, const char * name, const tRsLearnWatch * watch, tRsModel * out, float * off, char * error, size_t errorLength);

float rs_learn_compare(const float * left, const float * right, uint32_t frames, double rate, const tRsModel * m);

#endif
