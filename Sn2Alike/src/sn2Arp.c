/*
 * Sn2Alike - the arpeggiator.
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
// Notes: Docs/code-notes/sn2Arp.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "sn2Arp.h"

#define TICKS_PER_BEAT    (24)
#define RANDOM_START      (10)          // notes §3
#define STEP_REST         (0x00)
#define STEP_TIE          (0x80)
#define ALGORITHMS        (11)          // notes §3: Mono 000-010
#define CONSTANT_KEY      (60)          // notes §7
#define NO_STEP           (1u << 30)    // notes §1: Sync Off - the clock never moves

// notes §1: a step in ticks, from the Sync list
static const uint32_t kSyncTicks[35] = {
    NO_STEP,   2,   3,   4,   6,    8,    9, 12, 16, 18, 24, 32, 36, 48, 64, 72, 96, 128, 144, 192, 256, 288, 320, 384, 432, 448, 480, 512,
    576,     672, 720, 768, 864, 1008, 1152,
};
static const double   kGate[4]       = {0.25, 0.50, 0.75, 0.99};

typedef struct {
    int  count;
    int  note[SN2_ARP_KEYS];
    int  velocity[SN2_ARP_KEYS];
    bool tie;
    bool hold;    // notes §1: sounds on into the next step (a tie or a glide follows)
    bool glide;   // notes §2: slides from the note before
} tChoice;

typedef struct {
    int8_t key;   // into the keys as played
    int8_t octave;
} tPlace;

void sn2_arp_reset(tSn2Arp * a) {
    uint16_t random = a->random;
    bool     seeded = a->running || (a->random != 0);
    double   clock  = a->clock;

    memset(a, 0, sizeof(*a));
    a->random   = seeded ? random : RANDOM_START;   // notes §3: set once, never again
    a->clock    = clock;
    a->lastKey  = -1;
    a->lastPick = -1;
    a->offTick  = -1.0;
}

// notes §3: the instrument's generator, high byte of a 16-bit state
static int next_random(tSn2Arp * a) {
    a->random = (uint16_t)((a->random * 0xE9u) + 0x0Du);
    return a->random >> 8;
}

static int clampi(int v, int lo, int hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

static const tSn2ArpPattern * stored(const tSn2ArpSettings * s, bool * poly) {
    int p = clampi(s->pattern, 0, 127);

    *poly = false;

    if (s->bank == 0) {
        return (p < ALGORITHMS) ? NULL : &gSn2ArpMono[p - ALGORITHMS];
    }

    if (s->bank == 1) {
        *poly = true;
        return &gSn2ArpPoly[p];
    }

    if (p < 64) {   // notes §2: User 000-063 mono, 064-127 poly
        return &gSn2ArpMono[(SN2_ARP_MONO - 64) + p];
    }
    *poly = true;
    return &gSn2ArpPoly[(SN2_ARP_POLY - 64) + (p - 64)];
}

// the keys as played, in the order the setting wants (notes §4)
static void ordered(const tSn2Arp * a, int order, int * out) {
    for (uint32_t i = 0; i < a->keys; i++) {
        out[i] = (int)i;
    }

    if (order == 2) {
        return;
    }

    for (uint32_t i = 1; i < a->keys; i++) {
        for (uint32_t j = i; (j > 0) && ((order == 0) ? (a->key[out[j]] < a->key[out[j - 1]]) : (a->key[out[j]] > a->key[out[j - 1]])); j--) {
            int t = out[j];

            out[j]     = out[j - 1];
            out[j - 1] = t;
        }
    }
}

// notes §3: an algorithm's whole cycle for the keys down now, octaves included
static uint32_t build_cycle(const tSn2Arp * a, const tSn2ArpSettings * s, tPlace * c) {
    int  up[SN2_ARP_KEYS], k = (int)a->keys, n = 0, oct = clampi(s->octaves, 1, 4);
    bool onePass = (s->fill & 1) != 0;
    int  p       = s->pattern;

    ordered(a, 0, up);

#define PUT(kk, oo)    do {c[n].key = (int8_t)(kk); c[n].octave = (int8_t)(oo); n++;} while (0)

    if (p <= 3) {   // Up, Down, Up/Down 1, Up/Down 2
        int passes = onePass ? 1 : oct;

        for (int pass = 0; pass < passes; pass++) {
            int lo = onePass ? 0 : pass, hi = onePass ? (oct - 1) : pass;
            int m = (hi - lo + 1) * k;
            int seq[SN2_ARP_KEYS * 4][2], w = 0;

            for (int o = lo; o <= hi; o++) {
                for (int i = 0; i < k; i++) {
                    seq[w][0]   = up[i];
                    seq[w++][1] = o;
                }
            }

            if (p == 0) {
                for (int i = 0; i < m; i++) {
                    PUT(seq[i][0], seq[i][1]);
                }
            } else if (p == 1) {
                for (int i = m - 1; i >= 0; i--) {
                    PUT(seq[i][0], seq[i][1]);
                }
            } else {
                for (int i = 0; i < m; i++) {
                    PUT(seq[i][0], seq[i][1]);
                }

                for (int i = m - ((p == 2) ? 2 : 1); i >= ((p == 2) ? 1 : 0); i--) {
                    PUT(seq[i][0], seq[i][1]);
                }
            }
        }

        return (uint32_t)n;
    }

    for (int o = 0; o < oct; o++) {
        if (p == 4) {   // as played
            for (int i = 0; i < k; i++) {
                PUT(i, o);
            }
        } else if (k == 1) {
            PUT(0, o);
        } else {
            int pedal = (p == 5) ? up[0] : ((p == 6) ? up[k - 1] : 0);   // lowest, highest, first played

            for (int i = 0; i < k; i++) {
                int other = (p == 5) ? up[i] : ((p == 6) ? up[k - 1 - i] : i);

                if (other != pedal) {
                    PUT(pedal, o);
                    PUT(other, o);
                }
            }
        }
    }

#undef PUT
    return (uint32_t)n;
}

static int velocity_of(const tSn2ArpSettings * s, int played, int programmed) {
    static const int kFixed[3] = {0, 127, 63};

    return (s->velocity == 0) ? played : ((s->velocity == 3) ? programmed : kFixed[s->velocity]);
}

// notes §3: Mono 000-010
static void choose_algorithm(tSn2Arp * a, const tSn2ArpSettings * s, tChoice * c) {
    int k   = (int)a->keys;
    int oct = clampi(s->octaves, 1, 4);
    int key, octave;
    int accent;

    if (s->pattern >= 8) {   // random, random with no repeat, every key once
        int pick = 1;

        if (s->pattern == 10) {
            if (a->poolCount == 0) {
                for (int i = 0; i < k; i++) {
                    a->pool[i] = (uint8_t)(k - 1 - i);   // notes §3: last played first
                }

                a->poolCount = (uint32_t)k;
            }
            int j = (a->poolCount == 1) ? 0 : (next_random(a) % (int)a->poolCount);

            key = a->pool[j];
            memmove(&a->pool[j], &a->pool[j + 1], (a->poolCount - (uint32_t)j - 1) * sizeof(a->pool[0]));
            a->poolCount--;
        } else {
            do {
                pick = (k <= 1) ? 1 : ((next_random(a) % k) + 1);
            } while ((s->pattern == 9) && (k > 1) && (pick == a->lastPick));

            a->lastPick = pick;
            key         = pick - 1;
        }
        octave = (int)((a->picks / (uint32_t)k) % (uint32_t)oct);
        accent = (a->picks % (uint32_t)k) == 0;
        a->picks++;
    } else {
        tPlace   cyc[SN2_ARP_CYCLE];
        uint32_t n = build_cycle(a, s, cyc);

        if (a->fresh) {   // notes §3: from the first key played, wherever the cycle has it first
            a->step = 0;

            for (uint32_t i = 0; i < n; i++) {
                if (cyc[i].key == 0) {
                    a->step = i;
                    break;
                }
            }
        } else if (a->changed) {   // notes §3: on from the note last played, in the new cycle
            uint32_t found = n;

            for (uint32_t i = 0; i < n; i++) {
                if ((a->key[cyc[i].key] == a->lastKey) && (cyc[i].octave == a->lastOctave)) {
                    found = i;
                    break;
                }
            }

            a->step = (found < n) ? ((found + 1) % n) : 0;
        } else {
            a->step = (a->step + 1) % n;
        }
        key    = cyc[a->step].key;
        octave = cyc[a->step].octave;
        accent = a->step == 0;
    }
    a->lastKey     = a->key[key];
    a->lastOctave  = octave;
    c->count       = 1;
    c->note[0]     = a->key[key] + (12 * octave);
    c->velocity[0] = velocity_of(s, (int)lround(a->keyVelocity[key] * 127.0f), accent ? 127 : 63);
}

// notes §4: a stored pattern's step - which keys, at what velocity
static void choose_stored(tSn2Arp * a, const tSn2ArpSettings * s, const tSn2ArpPattern * pat, bool poly, tChoice * c) {
    if (a->fresh) {
        a->step  = 0;
        a->cycle = 0;
    }
    a->step %= pat->steps;
    tSn2ArpStep st   = gSn2ArpSteps[pat->first + a->step];
    tSn2ArpStep next = gSn2ArpSteps[pat->first + ((a->step + 1) % pat->steps)];
    int         oct  = (int)(a->cycle % (uint32_t)clampi(s->octaves, 1, 4));
    int         vel  = st.step & 0x7F;

    c->tie   = st.step == STEP_TIE;
    c->glide = (st.step & 0x80) && (vel != 0);
    c->hold  = (next.step == STEP_TIE) || ((next.step & 0x80) && ((next.step & 0x7F) != 0));   // notes §2: on into a glide

    if ((st.step == STEP_REST) || c->tie) {
        c->count = 0;
        return;
    }

    if (poly && s->constant) {   // notes §7
        c->count       = 1;
        c->note[0]     = CONSTANT_KEY + st.note + (12 * oct);
        c->velocity[0] = velocity_of(s, (int)lround(a->keyVelocity[0] * 127.0f), vel);
        return;
    }

    if (poly) {
        c->count = (int)a->keys;

        for (uint32_t i = 0; i < a->keys; i++) {
            c->note[i]     = a->key[i] + st.note + (12 * oct);
            c->velocity[i] = velocity_of(s, (int)lround(a->keyVelocity[i] * 127.0f), vel);
        }

        return;
    }
    int  order[SN2_ARP_KEYS];
    int  k = (int)a->keys, n = pat->notes, p = st.note, idx = p;
    bool on = (s->fill & 1) != 0;

    ordered(a, s->fill / 2, order);

    if (k < p) {
        idx = on ? (((p % k) == 0) ? k : (p % k)) : k;
    } else if (on && (a->cycle & 1u) && (k > n) && ((p + k - n) > n)) {
        idx = p + (k - n);   // notes §4: the keys beyond the pattern's, every other cycle
    }
    idx            = clampi(idx, 1, k);
    c->count       = 1;
    c->note[0]     = a->key[order[idx - 1]] + (12 * oct);
    c->velocity[0] = velocity_of(s, (int)lround(a->keyVelocity[order[idx - 1]] * 127.0f), vel);
}

static uint32_t emit(tSn2ArpEvent * events, uint32_t n, uint32_t frame, int note, int velocity, bool on) {
    if ((n < SN2_ARP_EVENTS) && (note >= 0) && (note <= 127)) {
        events[n] = (tSn2ArpEvent){
            frame, (uint8_t)note, (float)clampi(velocity, 1, 127) / 127.0f, on
        };
        return n + 1;
    }
    return n;
}

static uint32_t stop_sounding(tSn2Arp * a, uint32_t frame, tSn2ArpEvent * events, uint32_t n) {
    for (uint32_t i = 0; i < a->soundingCount; i++) {
        n = emit(events, n, frame, a->sounding[i], 0, false);
    }

    a->soundingCount = 0;
    a->offTick       = -1.0;
    return n;
}

static bool sounding(const tSn2Arp * a, int note) {
    for (uint32_t i = 0; i < a->soundingCount; i++) {
        if (a->sounding[i] == note) {
            return true;
        }
    }

    return false;
}

// notes §1: a step begins - the notes it starts, the ones it stops, and when its own stop
static uint32_t start_notes(tSn2Arp * a, const tChoice * c, uint32_t frame, tSn2ArpEvent * events, uint32_t n) {
    for (int j = 0; j < c->count; j++) {
        if (!sounding(a, c->note[j])) {
            n = emit(events, n, frame, c->note[j], c->velocity[j], true);

            if ((a->soundingCount < SN2_ARP_KEYS) && (c->note[j] >= 0) && (c->note[j] <= 127)) {
                a->sounding[a->soundingCount++] = (uint8_t)c->note[j];
            }
        }
    }

    return n;
}

static uint32_t fire_step(tSn2Arp * a, const tSn2ArpSettings * s, uint32_t frame, tSn2ArpEvent * events, uint32_t n) {
    bool                   poly;
    const tSn2ArpPattern * pat = stored(s, &poly);
    tChoice                c   = {0};

    if (a->keys == 0) {
        return stop_sounding(a, frame, events, n);
    }

    if (pat == NULL) {
        choose_algorithm(a, s, &c);
    } else {
        choose_stored(a, s, pat, poly, &c);
    }
    a->fresh   = false;
    a->changed = false;

    if (s->mute) {
        return stop_sounding(a, frame, events, n);
    }

    for (int j = 0; j < c.count; j++) {
        c.note[j] += s->transpose;
    }

    uint32_t gate = (uint32_t)floor(kGate[clampi(s->gate, 0, 3)] * a->stepTicks);

    gate       = (gate < 1u) ? 1u : gate;

    if (c.tie) {
        a->offTick = c.hold ? -1.0 : (double)gate;
        return n;
    }

    if (c.glide) {   // notes §2: the new note before the old one stops, so a mono voice slides
        n = start_notes(a, &c, frame, events, n);
    }

    for (uint32_t i = 0; i < a->soundingCount;) {   // what stops now: anything this step does not sound again
        bool kept = false;

        for (int j = 0; j < c.count; j++) {
            kept = kept || (c.note[j] == a->sounding[i]);
        }

        if (kept) {
            i++;
            continue;
        }
        n              = emit(events, n, frame, a->sounding[i], 0, false);
        a->sounding[i] = a->sounding[--a->soundingCount];
    }

    if (!c.glide) {
        n = start_notes(a, &c, frame, events, n);
    }
    a->offTick = c.hold ? -1.0 : (double)gate;
    return n;
}

static uint32_t step_ticks(const tSn2ArpSettings * s) {
    return kSyncTicks[clampi(s->sync, 0, 34)];
}

// notes §1: the next step begins, the pattern's end looked after
static uint32_t advance_step(tSn2Arp * a, const tSn2ArpSettings * s, uint32_t frame, tSn2ArpEvent * events, uint32_t n) {
    bool                   poly;
    const tSn2ArpPattern * pat = stored(s, &poly);

    a->tick     -= a->stepTicks;
    a->stepTicks = step_ticks(s);

    if (a->starting) {   // notes §5: the first step, on the tick after the first key
        a->starting = false;
        a->tick     = 0.0;
        return fire_step(a, s, frame, events, n);
    }

    if (a->restart) {
        a->restart = false;
        a->fresh   = true;
    } else if (pat != NULL) {
        a->step++;

        if (a->step >= pat->steps) {
            a->step = 0;
            a->cycle++;

            if (a->stopAtEnd) {   // notes §6
                a->running = false;
                return stop_sounding(a, frame, events, n);
            }
        }
    }
    return fire_step(a, s, frame, events, n);
}

static void forget(tSn2Arp * a, uint32_t i) {
    memmove(&a->key[i], &a->key[i + 1], (a->keys - i - 1) * sizeof(a->key[0]));
    memmove(&a->keyVelocity[i], &a->keyVelocity[i + 1], (a->keys - i - 1) * sizeof(a->keyVelocity[0]));
    memmove(&a->keyDown[i], &a->keyDown[i + 1], (a->keys - i - 1) * sizeof(a->keyDown[0]));
    a->keys--;
}

static uint32_t keys_down(const tSn2Arp * a) {
    uint32_t d = 0;

    for (uint32_t i = 0; i < a->keys; i++) {
        d += a->keyDown[i] ? 1u : 0u;
    }

    return d;
}

uint32_t sn2_arp_key(tSn2Arp * a, const tSn2ArpSettings * s, uint8_t note, float velocity, bool down, tSn2ArpEvent * events) {
    uint32_t n = 0;
    uint32_t i;

    for (i = 0; (i < a->keys) && (a->key[i] != note); i++) {
    }

    if (!down) {
        if (i == a->keys) {
            return 0;
        }
        a->keyDown[i] = false;

        if (s->latch) {   // notes §6: the keys stay until a new set begins
            if (keys_down(a) == 0) {
                a->replace   = true;
                a->stopAtEnd = s->latchPattern;
            }
            return 0;
        }
        forget(a, i);
        a->changed    = true;
        a->poolCount  = 0;

        if (a->keys == 0) {   // notes §5: the last key up stops it
            a->running = false;
            return stop_sounding(a, 0, events, 0);
        }
        return 0;
    }

    if (a->replace) {   // notes §6: a key after a latched set starts the next one
        a->replace   = false;
        a->stopAtEnd = false;
        a->keys      = 0;
        i            = 0;
        a->fresh     = true;
    }

    if (i == a->keys) {
        if (a->keys == SN2_ARP_KEYS) {
            return 0;
        }
        a->key[a->keys]         = note;
        a->keyVelocity[a->keys] = velocity;
        a->keyDown[a->keys]     = true;
        a->keys++;
    } else {
        a->keyVelocity[i] = velocity;
        a->keyDown[i]     = true;
    }
    a->changed   = true;
    a->poolCount = 0;

    if (!a->running) {   // notes §5: the first key starts it on the clock's next tick, with any key down by then
        a->running   = true;
        a->starting  = true;
        a->fresh     = true;
        a->cycle     = 0;
        a->picks     = 0;
        a->tick      = a->clock;
        a->stepTicks = 1;
        return n;
    }

    if (a->starting) {
        return n;
    }

    if (!s->keysync || a->fresh) {
        return n;
    }

    if ((s->quantise == 0) || (((s->quantise == 2) || (s->quantise == 4)) && (a->tick <= (a->stepTicks / 4.0)))) {
        a->cycle = 0;   // notes §5: at once - unquantised from here, intelligent in the step just begun
        a->picks = 0;
        a->fresh = true;

        if (s->quantise == 0) {   // unquantised, the new pattern too begins on the clock's next tick
            a->starting  = true;
            a->tick      = a->clock;
            a->stepTicks = 1;
            return n;
        }
        return fire_step(a, s, 0, events, n);
    }
    a->restart = true;
    a->cycle   = 0;
    a->picks   = 0;
    return n;
}

uint32_t sn2_arp_run(tSn2Arp * a, const tSn2ArpSettings * s, uint32_t frames, double rate, double bpm, tSn2ArpEvent * events) {
    uint32_t n        = 0;
    double   perFrame = ((bpm > 0.0) ? bpm : 120.0) * TICKS_PER_BEAT / (60.0 * rate);
    uint32_t frame    = 0;

    a->clock = fmod(a->clock + (frames * perFrame), 1.0);   // notes §5: runs whether or not a pattern does

    if (!a->running) {
        return 0;
    }

    while (frame < frames) {
        double   toStep = (a->stepTicks - a->tick) / perFrame;
        double   toOff  = (a->offTick > a->tick) ? ((a->offTick - a->tick) / perFrame) : INFINITY;
        double   next   = fmin(toStep, toOff);

        if (frame + next >= frames) {
            a->tick += (frames - frame) * perFrame;
            break;
        }
        uint32_t at     = frame + (uint32_t)ceil(next);

        at       = (at >= frames) ? (frames - 1) : at;
        a->tick += (at - frame) * perFrame;
        frame    = at;

        if (toOff <= toStep) {
            a->tick = fmax(a->tick, a->offTick);
            n       = stop_sounding(a, frame, events, n);
        }

        if ((toStep <= toOff) || (a->tick >= a->stepTicks)) {
            a->tick = fmax(a->tick, (double)a->stepTicks);
            n       = advance_step(a, s, frame, events, n);

            if (!a->running) {
                break;
            }
        }
    }
    return n;
}

// notes §6: the pedal up - the keys it alone held go, and with none left it stops
uint32_t sn2_arp_let_go(tSn2Arp * a, tSn2ArpEvent * events) {
    for (uint32_t i = a->keys; i-- > 0;) {
        if (!a->keyDown[i]) {
            forget(a, i);
            a->changed   = true;
            a->poolCount = 0;
        }
    }

    a->replace   = false;
    a->stopAtEnd = false;

    if ((a->keys == 0) && a->running) {
        a->running = false;
        return stop_sounding(a, 0, events, 0);
    }
    return 0;
}

uint32_t sn2_arp_stop(tSn2Arp * a, tSn2ArpEvent * events) {
    uint32_t n = stop_sounding(a, 0, events, 0);

    a->running = false;
    a->keys    = 0;
    return n;
}
