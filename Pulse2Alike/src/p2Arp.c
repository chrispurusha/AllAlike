/*
 * Pulse2Alike - the arpeggiator.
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
// Notes: Docs/code-notes/p2Arp.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "p2Arp.h"

// notes §1: the panel's clock values as steps in ticks (96 to a quarter), and its Step Durations in 1/32 of a step
static const int kClockTicks[20]   = {384, 288, 256, 192, 144, 128, 96, 72, 64, 48, 36, 32, 24, 18, 16, 12, 9, 8, 6, 4};
static const int kDurationOf32[15] = {4, 6, 8, 12, 16, 24, 32, 48, 64, 96, 128, 192, 256, 384, 512};

// notes §2: a step's byte
#define EVENT(b)    ((b) & 0x0F)
#define TIME(b)     (((b) >> 4) & 0x03)
#define GLIDE(b)    (((b) >> 6) & 0x01)

enum {
    eEvOff = 0,
    eEvSoft,
    eEvNorm,
    eEvHard,
    eEvEven,
    eEvOdd,
    eEvOctUp,
    eEvFirst,
    eEvReset
};
enum {
    eModeUp = 0,
    eModeDown,
    eModeAlt,
    eModeRand,
    eModeUpOrder,
    eModeDownOrder,
    eModeAltOrder
};

#define SOFT_VELOCITY      (-32)
#define HARD_VELOCITY      (64)
#define TICKS_PER_CLOCK    (4.0) // 24 clocks to a quarter

void p2_arp_reset(tP2Arp * a) {
    memset(a, 0, sizeof(*a));
    a->random = 0x6C8E9CF5u;
}

static uint32_t next_random(tP2Arp * a) {
    a->random ^= a->random << 13;
    a->random ^= a->random >> 17;
    a->random ^= a->random << 5;
    return a->random;
}

// notes §3: the key nearest at or above `from` in pitch, or at or below it; false when there is none
static bool nearest_key(tP2Arp * a, int from, bool above) {
    int  best  = 127;
    bool found = false;

    for (int i = 0; i < a->keyCount; i++) {
        int away = above ? (a->key[i] - from) : (from - a->key[i]);

        if ((away >= 0) && (away <= best)) {
            best     = away;
            a->index = i;
            found    = true;
        }
    }

    return found;
}

// notes §3: a step up or down the keys, in the order played or by pitch, and on through the octaves. At the end of
// the last octave it goes round, or without `round` stays and returns false
static bool step_keys(tP2Arp * a, int range, bool byPitch, bool up, bool round) {
    if (byPitch) {
        if (nearest_key(a, a->key[a->index] + (up ? 1 : -1), up)) {
            return true;
        }
    } else if (up && (a->index + 1 < a->keyCount)) {
        a->index++;
        return true;
    } else if (!up && (a->index > 0)) {
        a->index = (a->index <= a->keyCount) ? (a->index - 1) : (a->keyCount - 1);
        return true;
    }
    bool end = up ? (a->octave >= range) : (a->octave <= 0);

    if (end && !round) {
        return false;
    }
    a->octave = end ? (up ? 0 : range) : (a->octave + (up ? 1 : -1));

    if (byPitch) {
        (void)nearest_key(a, up ? 0 : 127, up);
    } else {
        a->index = up ? 0 : (a->keyCount - 1);
    }
    return true;
}

// notes §3, §9: on to the next key
static void next_key(tP2Arp * a, const tP2ArpSettings * s) {
    int  range   = s->octaves - 1;
    bool byPitch = s->mode >= eModeUpOrder;

    if (a->index < 0) {
        a->index   = 0;
        a->octave  = 0;
        a->falling = false;
        return;
    }

    switch (s->mode) {
        case eModeRand:
            a->index  = (int)((next_random(a) >> 8) % (uint32_t)a->keyCount);
            a->octave = (int)((((next_random(a) >> 8) & 0xFF) * (uint32_t)range + 127) >> 8);
            break;

        case eModeAlt:
        case eModeAltOrder:

            if ((range == 0) && (a->keyCount == 1)) {
                a->index = 0;
            } else if (!step_keys(a, range, byPitch, !a->falling, false)) {
                a->falling = !a->falling;
                (void)step_keys(a, range, byPitch, !a->falling, true);

                if (s->quirks && (s->mode == eModeAltOrder)) {
                    a->falling = false;       // notes §9: on the instrument #ALT forgets that it turned
                }
            }
            break;

        default:
            (void)step_keys(a, range, byPitch, (s->mode == eModeUp) || (s->mode == eModeUpOrder), true);
            break;
    }
}

static void end_pending(tP2Arp * a, int i, tP2ArpNote emit, void * user) {
    uint8_t note = a->pending[i];

    memmove(&a->pending[i], &a->pending[i + 1], (size_t)(a->pendingCount - i - 1));
    memmove(&a->pendingOff[i], &a->pendingOff[i + 1], sizeof(double) * (size_t)(a->pendingCount - i - 1));
    a->pendingCount--;
    emit(user, note, 0, false, false);
}

// notes §10: every note whose length is up by `at`
static void end_due(tP2Arp * a, double at, tP2ArpNote emit, void * user) {
    for (int i = 0; i < a->pendingCount;) {
        if (a->pendingOff[i] <= at) {
            end_pending(a, i, emit, user);
        } else {
            i++;
        }
    }
}

static void end_all(tP2Arp * a, tP2ArpNote emit, void * user) {
    while (a->pendingCount > 0) {
        end_pending(a, 0, emit, user);
    }
}

void p2_arp_stop(tP2Arp * a, tP2ArpNote emit, void * user) {
    end_all(a, emit, user);
    a->keyCount = a->keysDown = 0;
    a->running  = false;
}

// notes §11
void p2_arp_forget_released(tP2Arp * a) {
    int kept = 0;

    for (int i = 0; i < a->keyCount; i++) {
        if (a->down[a->key[i]]) {
            a->key[kept]           = a->key[i];
            a->keyVelocity[kept++] = a->keyVelocity[i];
        }
    }

    a->keyCount = kept;
}

void p2_arp_key(tP2Arp * a, const tP2ArpSettings * s, int note, int velocity, bool down) {
    a->down[note & 127] = down;

    if (down) {
        // notes §4: HOLD keeps the chord once the keys are up; a key after that starts a new one
        if ((s->active == eP2ArpHold) && (a->keysDown == 0)) {
            a->keyCount = 0;
            a->index    = -1;
        }
        a->keysDown++;

        for (int i = 0; i < a->keyCount; i++) {
            if (a->key[i] == note) {
                return;
            }
        }

        if (a->keyCount == P2_ARP_NOTES) {     // full: the oldest gives way
            memmove(a->key, a->key + 1, P2_ARP_NOTES - 1);
            memmove(a->keyVelocity, a->keyVelocity + 1, P2_ARP_NOTES - 1);
            a->keyCount--;
        }
        a->key[a->keyCount]           = (uint8_t)note;
        a->keyVelocity[a->keyCount++] = (uint8_t)velocity;
        return;
    }
    a->keysDown -= (a->keysDown > 0) ? 1 : 0;

    if (s->active == eP2ArpHold) {
        return;
    }

    for (int i = 0; i < a->keyCount; i++) {
        if (a->key[i] == note) {
            memmove(&a->key[i], &a->key[i + 1], (size_t)(a->keyCount - i - 1));
            memmove(&a->keyVelocity[i], &a->keyVelocity[i + 1], (size_t)(a->keyCount - i - 1));
            a->keyCount--;
            break;
        }
    }
}

// notes §5: one step - which note, at what velocity, for how long
static void play_step(tP2Arp * a, const tP2ArpSettings * s, double at, double clockTicks, tP2ArpNote emit, void * user) {
    int     pos    = (int)(a->stepCount % (uint32_t)s->length);
    uint8_t b      = s->steps[pos];
    int     event  = EVENT(b);
    int     note, velocity, offset;

    if (pos == 0 && a->stepCount > 0) {
        a->cycle++;
    }

    if (a->keyCount == 0) {
        return;
    }
    next_key(a, s);     // notes §5: every step moves on, even one that plays nothing (measured)

    // notes §2: an event past RESET (9-15, as a random sound can hold) plays as NORM
    if (event > eEvReset) {
        event = eEvNorm;
    }
    bool    silent = (event == eEvOff) || ((event == eEvEven) && (a->cycle & 1)) || ((event == eEvOdd) && !(a->cycle & 1));

    if (event == eEvReset) {
        a->index   = 0;
        a->octave  = 0;
        a->falling = false;
    }

    if (event == eEvFirst) {
        note     = a->key[0];
        velocity = a->keyVelocity[0];
    } else {
        note     = a->key[a->index] + (12 * (a->octave + ((event == eEvOctUp) ? 1 : 0)));
        velocity = a->keyVelocity[a->index];
    }

    if (silent) {
        velocity = 0;                                         // but Accent can still sound it (notes §6)
    }
    offset                           = (event == eEvSoft) ? SOFT_VELOCITY : ((event == eEvHard) ? HARD_VELOCITY : 0);

    if ((s->accent >= 0.0) && (s->accent > velocity)) {       // notes §6
        velocity = (int)s->accent;
    }
    velocity                        += offset;
    velocity                         = (velocity > 127) ? 127 : velocity;

    if ((velocity <= 0) || (note > 127)) {
        return;
    }

    for (int i = 0; i < a->pendingCount; i++) {
        if (a->pending[i] == note) {
            end_pending(a, i, emit, user);                     // the same key again: its old end must not cut it
            break;
        }
    }

    if (a->pendingCount == P2_ARP_PENDING) {
        end_pending(a, 0, emit, user);
    }
    emit(user, note, velocity, true, GLIDE(b) != 0);
    end_due(a, at, emit, user);                                // after the new note, so a step's join is legato
    a->pending[a->pendingCount]      = (uint8_t)note;
    a->pendingOff[a->pendingCount++] = at + (clockTicks * kDurationOf32[s->duration] / 32.0 * (TIME(b) + 1) / 4.0);
}

// notes §8: when the step on the grid sounds: Delay moves every step, Swing those that follow an odd place in the
// pattern (the first, third, ...)
static void time_step(tP2Arp * a, const tP2ArpSettings * s, double step, bool afterOdd) {
    a->nextStep = a->grid + (step * (s->delay + (afterOdd ? ((2.0 * s->swing) - 1.0) : 0.0)));
}

// notes §7: following a host, the step grid is the host's: the first step on or after `now` (Delay moving the grid),
// and the step count from the grid, so a pattern keeps to the host's bars
static void align_to_grid(tP2Arp * a, const tP2ArpSettings * s, double now, double step) {
    double index = fmax(0.0, ceil((now / step) - s->delay));

    a->grid      = index * step;
    a->stepCount = (uint32_t)index;
    a->cycle     = a->stepCount / (uint32_t)s->length;
    time_step(a, s, step, (a->stepCount > 0) && ((((a->stepCount - 1) % (uint32_t)s->length) & 1) == 0));
}

void p2_arp_run(tP2Arp * a, const tP2ArpSettings * s, double now, bool synced, tP2ArpNote emit, void * user) {
    double step = kClockTicks[(s->clock >= 0) && (s->clock < 20) ? s->clock : 12];

    // notes §10: a note whose end the clock has jumped away from would never meet it
    if ((s->active == eP2ArpOff) || (fabs(now - a->last) > (4.0 * step))) {
        end_all(a, emit, user);
    }
    a->last = now;
    end_due(a, now, emit, user);

    if ((a->keyCount == 0) || (s->active == eP2ArpOff)) {
        a->running = false;                        // what is sounding plays out its length (notes §4)
        return;
    }

    if (!a->running) {
        a->running   = true;
        a->stepCount = a->cycle = 0;
        a->index     = -1;
        // notes §7: on its own clock it starts with the key, its steps counted from the clock tick before; following a
        // host, on the next step of its grid
        a->grid      = floor(now / TICKS_PER_CLOCK) * TICKS_PER_CLOCK;
        time_step(a, s, step, false);

        if (synced) {
            align_to_grid(a, s, now, step);
        }
    } else if (synced && (fabs(now - a->nextStep) > (4.0 * step))) {
        align_to_grid(a, s, now, step);            // the host jumped (a loop, a locate)
    }

    while (now >= a->nextStep) {
        play_step(a, s, a->nextStep, step, emit, user);
        a->grid += step;
        time_step(a, s, step, ((a->stepCount % (uint32_t)s->length) & 1) == 0);
        a->stepCount++;
    }
}
