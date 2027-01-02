/*
 * OneShot - a one-sample player, as a VST3 and Audio Unit instrument.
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
// Notes: Docs/code-notes/osMaster.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "osMaster.h"

#define TWO_PI          (6.283185307179586)
#define PUNCH_MS        (18.0)     // notes §2
#define PUNCH_FLOOR     (0.3)
#define SHELF_HZ        (2000.0)   // notes §4
#define SHELF_Q         (2.0)
#define BELL_OCTAVES    (2.0)

void os_master_reset(tOsMasterState * s) {
    memset(s, 0, sizeof(*s));
    s->punchFrame = -1;
    s->rate       = -1.0;   // works the filters out at the first block
}

void os_master_trigger(tOsMasterState * s) {
    s->punchFrame = 0;
}

bool os_master_is_neutral(const tOsMaster * m) {
    return (m->punch == 0.0) && (m->clip <= 0.0) && (m->shelfDb == 0.0) && (m->eqDb == 0.0) && (m->level == 1.0);
}

// notes §4: the cookbook high shelf, its Q fixed
static tOsBiquad high_shelf(double hz, double db, double rate) {
    double A = pow(10.0, db / 40.0), w = TWO_PI * hz / rate, c = cos(w), alpha = sin(w) / (2.0 * SHELF_Q);
    double sa = 2.0 * sqrt(A) * alpha;
    double a0 = (A + 1.0) - ((A - 1.0) * c) + sa;

    return (tOsBiquad){
        (A * ((A + 1.0) + ((A - 1.0) * c) + sa)) / a0, (-2.0 * A * ((A - 1.0) + ((A + 1.0) * c))) / a0,
        (A * ((A + 1.0) + ((A - 1.0) * c) - sa)) / a0, (2.0 * ((A - 1.0) - ((A + 1.0) * c))) / a0,
        ((A + 1.0) - ((A - 1.0) * c) - sa) / a0
    };
}

// notes §4: the cookbook peaking bell, its width in octaves
static tOsBiquad bell(double hz, double db, double rate) {
    double A = pow(10.0, db / 40.0), w = TWO_PI * fmin(hz, rate * 0.45) / rate, c = cos(w), sn = sin(w);
    double alpha = sn * sinh((log(2.0) / 2.0) * BELL_OCTAVES * w / sn);
    double a0    = 1.0 + (alpha / A);

    return (tOsBiquad){
        (1.0 + (alpha * A)) / a0, (-2.0 * c) / a0, (1.0 - (alpha * A)) / a0, (-2.0 * c) / a0, (1.0 - (alpha / A)) / a0
    };
}

static double run(const tOsBiquad * q, tOsBiquadState * z, double x) {
    double y = (q->b0 * x) + (q->b1 * z->x1) + (q->b2 * z->x2) - (q->a1 * z->y1) - (q->a2 * z->y2);

    z->x2 = z->x1;
    z->x1 = x;
    z->y2 = z->y1;
    z->y1 = y;
    return y;
}

static void follow(tOsBiquadState * z, double x) {   // at 0 dB it gives what it takes
    z->x2 = z->x1;
    z->x1 = x;
    z->y2 = z->y1;
    z->y1 = x;
}

void os_master_process(tOsMasterState * s, const tOsMaster * m, double rate, float * left, float * right, uint32_t frames) {
    if ((s->rate != rate) || (s->shelfDb != m->shelfDb) || (s->eqDb != m->eqDb) || (s->eqHz != m->eqHz)) {
        s->shelf   = high_shelf(SHELF_HZ, m->shelfDb, rate);
        s->bell    = bell(m->eqHz, m->eqDb, rate);
        s->rate    = rate;
        s->shelfDb = m->shelfDb;
        s->eqDb    = m->eqDb;
        s->eqHz    = m->eqHz;
    }
    int64_t punchFrames = (int64_t)(rate * PUNCH_MS / 1000.0);
    double  punchStep   = pow(PUNCH_FLOOR, 1.0 / (double)((punchFrames > 0) ? punchFrames : 1));
    double  punchA      = m->punch / (1.0 - PUNCH_FLOOR);
    double  ceiling     = 1.0 - (m->clip / 8.0);

    for (uint32_t n = 0; n < frames; n++) {
        double punch = 1.0;

        if ((s->punchFrame >= 0) && (s->punchFrame < punchFrames)) {   // notes §2
            s->punchFrame++;
            punch = 1.0 + (punchA * (pow(punchStep, (double)s->punchFrame) - PUNCH_FLOOR));
        }

        for (int ch = 0; ch < 2; ch++) {
            float * buffer = (ch == 0) ? left : right;

            if (buffer == NULL) {
                continue;
            }
            double  x      = buffer[n] * punch;

            if (m->clip > 0.0) {   // notes §3
                x = fmax(-ceiling, fmin(ceiling, x));
            }

            if (m->shelfDb != 0.0) {
                x = run(&s->shelf, &s->shelfState[ch], x);
            } else {
                follow(&s->shelfState[ch], x);
            }

            if (m->eqDb != 0.0) {
                x = run(&s->bell, &s->bellState[ch], x);
            } else {
                follow(&s->bellState[ch], x);
            }
            buffer[n] = (float)(x * m->level);
        }
    }
}
