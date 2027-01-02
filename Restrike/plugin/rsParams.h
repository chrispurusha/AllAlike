/*
 * Restrike - the plug-in's parameters: a pad's, eight times over, and the whole's.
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

#ifndef RS_PARAMS_H
#define RS_PARAMS_H

#include <stdbool.h>
#include <stddef.h>

#include "synthlibPlugin.h"
#include "rsSounds.h"
#include "rsVoice.h"

#define RS_STRIDE         (32)       // a pad's ids from the next pad's
#define RS_GLOBAL_BASE    (RS_PADS * RS_STRIDE)

// A pad's, in the order of their ids: saved in projects, so new ones go at the end
enum {
    kRsMorph = 0,
    kRsTune,
    kRsBend,
    kRsBendTime,
    kRsSpread,
    kRsDecay,
    kRsNoiseDecay,
    kRsBody,
    kRsNoise,
    kRsSnap,
    kRsTone,
    kRsVelocity,
    kRsHuman,
    kRsPan,
    kRsLevel,
    kRsChoke,
    kRsPadCount
};

enum {
    kRsVolume = 0,
    kRsKeysPad,
    kRsGlobalCount
};

#define RS_PARAMS    ((RS_PADS * kRsPadCount) + kRsGlobalCount)

const tSynthLibParam * rs_params(void);                                         // RS_PARAMS of them, in no order of ids that matters
bool rs_param_known(uint32_t id);
double rs_param_default(uint32_t id);                                           // normalized
double rs_param_plain(uint32_t id, double normalized);
double rs_param_normal(uint32_t id, double plain);
void rs_param_text(uint32_t id, double normalized, char * out, size_t len);
int rs_param_steps(uint32_t id);                                                // of its control
void rs_param_hit(const double values[kRsPadCount], tRsHit * hit);              // all of a hit but the sounds, the velocity and the time

#endif
