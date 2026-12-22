/*
 * UltraAlike - a sampler (a placeholder on a sample player's engine), as a VST3 and Audio Unit instrument.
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
// Notes: Docs/code-notes/uaModEnv.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "uaModEnv.h"

#define LEVEL_SHIFT      (9)
#define OUTPUT_SHIFT     (4)
#define HOLD_STAGES      ((1 << 3) | (1 << 5))  // Decay 2 holds, Release 2 ends
#define RELEASE_STAGE    (4)

// notes §3: how far a stage moves in one tick, by its rate
static const uint16_t kStep[128] = {
    65535, 54613, 27306, 18204, 13653, 12136, 10922, 9929, 9102, 8402, 7801, 7281, 6068, 5748, 5201, 4964,
    4748,   4369,  3900,  3766,  3413,  3309,  3034, 2874, 2664, 2540, 2323, 2229, 2060, 1950, 1820, 1706,
    1606,   1517,  1437,  1348,  1270,  1187,  1126, 1060, 1002,  941,  888,  833,  785,  748,  704,  666,
    627,     593,   560,   530,   498,   470,   445,  420,  397,  376,  355,  336,  317,  300,  283,  268,
    253,     240,   226,   214,   202,   191,   181,  171,  162,  153,  145,  137,  129,  122,  116,  109,
    103,      98,    92,    87,    82,    78,    74,   70,   66,   62,   59,   56,   52,   49,   47,   44,
    42,       39,    37,    35,    33,    31,    29,   27,   26,   24,   23,   21,   20,   19,   17,   16,
    15,       14,    13,    12,    11,    10,    10,    9,    8,    7,    7,    6,    5,    5,    4,    4,
};

void ua_mod_env_from_bank(const tEmuEnvelope * stored, tUaModEnvelope * out) {
    memset(out, 0, sizeof(*out));

    if ((stored == NULL) || !stored->present || stored->seconds) {
        return;
    }

    for (int s = 0; s < UA_MOD_ENV_STAGES; s++) {
        out->rate[s]  = (uint8_t)lround(fmin(127.0, fmax(0.0, stored->time[s] * 254.0)));
        out->level[s] = (int8_t)lround(fmin(100.0, fmax(-100.0, stored->level[s])) * 127.0 / 100.0);
    }
}

static void enter(tUaModEnvState * s, const tUaModEnvelope * e, int stage) {
    s->stage   = stage;
    s->target  = (int32_t)e->level[stage] << LEVEL_SHIFT;
    s->running = true;
}

void ua_mod_env_start(tUaModEnvState * s, const tUaModEnvelope * e) {
    s->value = 0;
    enter(s, e, 0);
}

void ua_mod_env_retrigger(tUaModEnvState * s, const tUaModEnvelope * e) {
    enter(s, e, 0);
}

void ua_mod_env_release(tUaModEnvState * s, const tUaModEnvelope * e) {
    if (s->stage < RELEASE_STAGE) {
        enter(s, e, RELEASE_STAGE);
    }
}

void ua_mod_env_tick(tUaModEnvState * s, const tUaModEnvelope * e) {
    while (s->running) {
        int32_t step = kStep[e->rate[s->stage]];
        bool    reached;

        if (s->target >= s->value) {
            s->value += step;
            reached   = (s->value >= s->target);
        } else {
            s->value -= step;
            reached   = (s->value <= s->target);
        }

        if (!reached) {
            return;
        }
        s->value = s->target;   // notes §3: each stage after it moves a whole step in the same tick

        if ((HOLD_STAGES >> s->stage) & 1) {
            s->running = false;
        } else {
            enter(s, e, s->stage + 1);
        }
    }
}

int ua_mod_env_step(int rate) {
    return kStep[(rate < 0) ? 0 : (rate > 127) ? 127 : rate];
}

int ua_mod_env_output(const tUaModEnvState * s) {
    return s->value >> OUTPUT_SHIFT;
}
