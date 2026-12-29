/*
 * ProphAlike - the arpeggiator, as the instrument plays it.
 *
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
// Notes: Docs/code-notes/prophArp.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "prophArp.h"
#include "synthlibSynthParts.h"

#define RANDOM_SEED       (0x1F123BB5u)
#define RANDOM_START      (0x9E37)
#define PROPH_ARP_KIND    (16)       // notes §2
#define TIE_TICKS         (0.001)    // a legato note's end, just after the next one starts
#define SHORTEST          (0.05)     // notes §9: a gate controlled down to nothing still sounds this long

#define SOURCE_STEPS      (16)

typedef struct {
    uint8_t tone, velocity, gate;
} tStep;

typedef struct {
    const char * name;
    uint8_t      type, motion, length;
    tStep        step[SOURCE_STEPS];
} tPattern;

static const char *const kFixed[PROPH_ARP_FIRST_USER] = {"UP", "DOWN", "ALT 1", "ALT 2", "RANDOM"};
// *INDENT-OFF*
static const tPattern     kUser[PROPH_ARP_PATTERNS - PROPH_ARP_FIRST_USER] = {   // notes §11: type, octave motion, length, steps
    {"PAT 1", 2, 0, 16, {
        {1, 127, 99}, {2, 80, 81}, {3, 100, 71}, {4, 90, 76}, {8, 117, 93}, {7, 90, 74}, {6, 107, 81}, {4, 85, 65},
        {9, 117, 94}, {10, 75, 72}, {11, 100, 76}, {12, 90, 70}, {3, 117, 95}, {2, 70, 77}, {3, 90, 86}, {4, 107, 81}}},
    {"PAT 2", 2, 1, 8, {
        {1, 100, 5}, {1, 50, 10}, {1, 60, 10}, {1, 30, 10}, {1, 80, 100}, {4, 127, 50}, {3, 80, 10}, {2, 40, 30}}},
    {"PAT 3", 3, 2, 16, {
        {1, 120, 80}, {1, 49, 80}, {3, 68, 80}, {1, 25, 80}, {2, 100, 80}, {3, 58, 50}, {3, 75, 50}, {4, 33, 80},
        {5, 127, 80}, {4, 87, 80}, {3, 50, 100}, {1, 24, 80}, {2, 12, 80}, {3, 38, 50}, {3, 61, 50}, {4, 98, 80}}},
    {"PAT 4", 1, 2, 16, {
        {1, 106, 100}, {1, 106, 80}, {3, 42, 100}, {3, 42, 80}, {1, 78, 100}, {1, 78, 80}, {2, 39, 80}, {1, 99, 100},
        {1, 99, 80}, {3, 53, 100}, {3, 53, 80}, {4, 83, 80}, {1, 42, 100}, {1, 42, 80}, {3, 29, 80}, {2, 64, 80}}},
    {"PAT 5", 2, 2, 16, {
        {1, 58, 80}, {4, 97, 80}, {4, 97, 80}, {1, 52, 80}, {3, 127, 80}, {2, 97, 80}, {3, 53, 80}, {4, 97, 80},
        {1, 97, 100}, {4, 97, 80}, {4, 57, 80}, {1, 97, 80}, {3, 127, 80}, {2, 97, 80}, {2, 97, 80}, {4, 97, 80}}},
};
// *INDENT-ON*

static void put_name(uint8_t * record, const char * name) {
    size_t n = strlen(name);

    memset(record + kProphArpName, ' ', 16);
    memcpy(record + kProphArpName, name, (n > 16) ? 16 : n);
}

static void put_step(uint8_t * record, int step, tStep s) {
    uint8_t * o = record + kProphArpSteps + (step * 4);

    o[1] = s.tone;
    o[2] = s.velocity;
    o[3] = s.gate;
}

void proph_arp_factory(uint8_t records[PROPH_ARP_PATTERNS][PROPH_ARP_RECORD]) {
    static const tStep kBlank = {1, 100, 80}, kLoop = {PROPH_ARP_TONE_LOOP, 100, 80}, kRest = {0, 100, 80};

    memset(records, 0, (size_t)PROPH_ARP_PATTERNS * PROPH_ARP_RECORD);

    for (int p = 0; p < PROPH_ARP_PATTERNS; p++) {
        uint8_t *        r    = records[p];
        const tPattern * user = (p < PROPH_ARP_FIRST_USER) ? NULL : &kUser[p - PROPH_ARP_FIRST_USER];

        put_name(r, user ? user->name : kFixed[p]);
        r[PROPH_ARP_KIND]    = (uint8_t)(user ? PROPH_ARP_FIRST_USER : p);
        r[kProphArpStepBase] = 2;   // eighths
        r[kProphArpSort]     = 1;
        r[kProphArpTop]      = 127;
        r[kProphArpVelocity] = user ? PROPH_ARP_VELOCITY_STEP : PROPH_ARP_VELOCITY_KEY;
        r[kProphArpVelInt]   = 99;
        r[kProphArpGate]     = user ? PROPH_ARP_GATE_STEP : 80;
        r[kProphArpGateInt]  = 99;

        if (!user) {
            continue;
        }
        r[kProphArpType]     = user->type;
        r[kProphArpOctAlt]   = user->motion;

        for (int s = 0; s < PROPH_ARP_STEPS; s++) {
            put_step(r, s, (s > user->length) ? kBlank : ((s == user->length) ? kLoop : ((user->step[s].tone == 0) ? kRest : user->step[s])));
        }
    }
}

static const double kStepClocks[6] = {24.0, 16.0, 12.0, 8.0, 6.0, 4.0};   // notes §3

typedef enum {
    eUp = 0,
    eDown,
    eAlt1,
    eAlt2,
    eRandom
} tPreset;

typedef enum {
    eAsPlayed = 0,
    eFill,
    eRunningUp,
    eUpDown
} tUserType;

static int8_t sbyte(uint8_t b) {
    return (int8_t)b;
}

static double step_length(const tProphArpSettings * s) {
    int base = s->record[kProphArpStepBase];

    return kStepClocks[(base < 0) ? 0 : ((base > 5) ? 5 : base)];
}

static bool user_pattern(const tProphArpSettings * s) {
    return s->pattern >= PROPH_ARP_FIRST_USER;
}

static const uint8_t * step_bytes(const tProphArpSettings * s, int step) {
    return s->record + kProphArpSteps + (4 * step);
}

// notes §4: the keys in play order, or sorted when Sort is on
static int ordered_keys(const tProphArp * a, const tProphArpSettings * s, uint8_t * keys, uint8_t * velocities) {
    int n = a->keyCount;

    memcpy(keys, a->key, (size_t)n);
    memcpy(velocities, a->keyVelocity, (size_t)n);

    if (s->record[kProphArpSort] != 0) {
        for (int i = 1; i < n; i++) {
            for (int j = i; (j > 0) && (keys[j - 1] > keys[j]); j--) {
                uint8_t k = keys[j];
                uint8_t v = velocities[j];

                keys[j]           = keys[j - 1];
                velocities[j]     = velocities[j - 1];
                keys[j - 1]       = k;
                velocities[j - 1] = v;
            }
        }
    }
    return n;
}

// notes §5: the step after this one - the loop marker or the 24th step takes the pattern round
static void next_step(const tProphArpSettings * s, int step, uint32_t pass, int * nextStep, uint32_t * nextPass) {
    int following = step + 1;

    if ((following >= PROPH_ARP_STEPS) || (step_bytes(s, following)[1] == PROPH_ARP_TONE_LOOP)) {
        *nextStep = 0;
        *nextPass = pass + 1;
    } else {
        *nextStep = following;
        *nextPass = pass;
    }
}

static double step_offset(const tProphArpSettings * s, int step) {
    if (!user_pattern(s)) {
        return 0.0;
    }
    int offset = sbyte(step_bytes(s, step)[0]);

    return ((offset < -49) ? -49 : ((offset > 49) ? 49 : offset)) / 100.0;
}

// notes §5: which octave a pass of a user pattern plays in
static int user_octave(const tProphArpSettings * s, uint32_t pass) {
    int octaves = s->octaves;

    if (octaves <= 1) {
        return 0;
    }

    switch (s->record[kProphArpOctAlt]) {
        case 1:
            return octaves - 1 - (int)(pass % (uint32_t)octaves);

        case 2:
        {
            uint32_t period = 2u * (uint32_t)(octaves - 1);
            int      q      = (int)(pass % period);

            return (q < octaves) ? q : ((int)period - q);
        }
        default:
            return (int)(pass % (uint32_t)octaves);
    }
}

// notes §5: a step's tone (1..12) as one of n keys, -1 for none
static int user_key(int type, int tone, int n) {
    if ((tone < 1) || (tone > 12) || (n < 1)) {
        return -1;
    }
    int i = tone - 1;

    switch (type) {
        case eAsPlayed:
            return (i < n) ? i : -1;

        case eFill:
            return (i < n) ? i : (n - 1);

        case eRunningUp:
            return i % n;

        default:
        {
            if (n == 1) {
                return 0;
            }
            int period = 2 * (n - 1);
            int q      = i % period;

            return (q < n) ? q : (period - q);
        }
    }
}

// notes §4: the next place in UP, DOWN or ALT - an octave and a key, each counted from its own end. A step moves on
// one key, wrapping to the next octave and back to the first when it runs past the keys held then; ALT turns round
// right after it plays its last note, judged by the keys held at that moment.
static void preset_next(tProphArp * a, int pattern, int n, int octaves) {
    if (!a->played) {
        a->played = true;
    } else if (a->turn) {
        a->turn   = false;
        a->down   = !a->down;
        a->octave = 0;
        a->place  = ((pattern == eAlt1) && ((n * octaves) > 1)) ? 1 : 0;   // ALT1 does not repeat the end
    } else {
        a->place++;
    }

    if (a->place >= n) {
        a->place = 0;
        a->octave++;
    }

    if (a->octave >= octaves) {
        a->octave = 0;
    }
}

static void preset_played(tProphArp * a, int pattern, int n, int octaves) {
    if (((pattern == eAlt1) || (pattern == eAlt2)) && (a->place == (n - 1)) && (a->octave == (octaves - 1))) {
        a->turn = true;
    }
}

// notes §6
static uint16_t random_next(uint16_t last, uint32_t * seed) {   // the draws so far, a bit each: a place goes on to twice itself, or one past it
    return (uint16_t)((last << 1) | ((synthlib_next_random(seed) < 0.0) ? 0u : 1u));
}

// notes §8: a controller moves the velocity or gate part of the way to its top or bottom
static int controlled(int base, int intensity, double control, int top) {
    int amount = (int)((control * intensity) / 127.0);   // -99..99, towards zero

    if (amount >= 0) {
        return base + ((amount * (top - base)) / 99);
    }
    return base + ((amount * base) / 99);
}

static void pending_add(tProphArp * a, int note, double off) {
    if (a->pendingCount < PROPH_ARP_PENDING) {
        a->pendingNote[a->pendingCount] = note;
        a->pendingOff[a->pendingCount]  = off;
        a->pendingCount++;
    }
}

static void pending_remove(tProphArp * a, int i) {
    a->pendingCount--;
    a->pendingNote[i] = a->pendingNote[a->pendingCount];
    a->pendingOff[i]  = a->pendingOff[a->pendingCount];
}

// notes §9: one note of a step, from onset for length ticks; a note still sounding at the same pitch is tied
static void sound_note(tProphArp * a, int note, int velocity, double onset, double length, tProphArpEmit emit, void * user) {
    for (int i = 0; i < a->pendingCount; i++) {
        if ((a->pendingNote[i] == note) && (a->pendingOff[i] >= onset)) {
            a->pendingOff[i] = fmax(a->pendingOff[i], onset + length);
            return;
        }
    }

    emit(user, onset, note, velocity);
    pending_add(a, note, onset + length);
}

// The step at a->onset: what it plays, then where the next one falls
static void play_step(tProphArp * a, const tProphArpSettings * s, tProphArpEmit emit, void * user) {
    uint8_t  keys[PROPH_ARP_KEYS], velocities[PROPH_ARP_KEYS];
    int      n            = ordered_keys(a, s, keys, velocities);
    double   length       = step_length(s);
    int      note = -1, velocity = 0, gate = 0;
    int      nextStep     = 0;
    uint32_t nextPass     = 0;
    int      velocityMode = s->record[kProphArpVelocity];
    int      gateMode     = s->record[kProphArpGate];

    if (user_pattern(s)) {
        const uint8_t * b = step_bytes(s, a->step);
        int             k = user_key(s->record[kProphArpType], b[1], n);

        if ((b[1] != PROPH_ARP_TONE_LOOP) && (k >= 0)) {
            note     = keys[k] + (12 * user_octave(s, a->pass));
            velocity = (velocityMode == PROPH_ARP_VELOCITY_STEP) ? b[2] : ((velocityMode == PROPH_ARP_VELOCITY_KEY) ? velocities[k] : velocityMode);
            gate     = (gateMode == PROPH_ARP_GATE_STEP) ? b[3] : gateMode;
        }
        next_step(s, a->step, a->pass, &nextStep, &nextPass);
    } else if (n > 0) {
        int total = n * s->octaves;
        int k, octave;

        if (s->pattern == eRandom) {
            a->random = random_next(a->random, &a->randomSeed);
            k         = (int)(a->random % (uint32_t)total) % n;
            octave    = (int)(a->random % (uint32_t)total) / n;
        } else {
            preset_next(a, s->pattern, n, s->octaves);
            bool fromTop = (s->pattern == eDown) || a->down;

            k      = fromTop ? (n - 1 - a->place) : a->place;
            octave = fromTop ? (s->octaves - 1 - a->octave) : a->octave;
            preset_played(a, s->pattern, n, s->octaves);
        }
        note     = keys[k] + (12 * octave);
        velocity = ((velocityMode == PROPH_ARP_VELOCITY_KEY) || (velocityMode == PROPH_ARP_VELOCITY_STEP)) ? velocities[k] : velocityMode;
        gate     = (gateMode == PROPH_ARP_GATE_STEP) ? 100 : gateMode;
    }
    // notes §9: the gate is a share of the time to the next step's onset, its offset included
    double nextNominal = a->nominal + length;
    double nextOnset   = nextNominal + (step_offset(s, user_pattern(s) ? nextStep : 0) * length);

    if ((note >= 0) && (note <= 127) && (gate > 0)) {
        velocity = controlled(velocity, sbyte(s->record[kProphArpVelInt]), s->velocityControl, 127);
        gate     = controlled(gate, sbyte(s->record[kProphArpGateInt]), s->gateControl, 100);

        if (velocity > 0) {
            double span = nextOnset - a->onset;
            double held = (gate >= 100) ? (span + TIE_TICKS) : fmax(SHORTEST, span * gate / 100.0);

            sound_note(a, note, (velocity > 127) ? 127 : velocity, a->onset, held, emit, user);
        }
    }

    if (user_pattern(s)) {
        a->step = nextStep;
        a->pass = nextPass;
    }
    a->nominal = nextNominal;
    a->onset   = fmax(nextOnset, a->onset);
}

void proph_arp_reset(tProphArp * a) {
    memset(a, 0, sizeof(*a));
    a->random     = RANDOM_START;
    a->randomSeed = RANDOM_SEED;   // notes §6: once, when the arpeggiator is switched on - a restart carries on
}

static void forget_released(tProphArp * a) {
    int kept = 0;

    for (int i = 0; i < a->keyCount; i++) {
        if (a->keyHeld[i]) {
            a->key[kept]         = a->key[i];
            a->keyVelocity[kept] = a->keyVelocity[i];
            a->keyHeld[kept]     = true;
            kept++;
        }
    }

    a->keyCount = kept;
}

// notes §7: a start, from no keys - the pattern from its top, the grid the host's or (Key Sync) from now
static void start(tProphArp * a, const tProphArpSettings * s, double now) {
    double length = step_length(s);

    a->running = true;
    a->played  = false;
    a->turn    = false;
    a->down    = false;
    a->octave  = 0;
    a->place   = 0;
    a->step    = 0;
    a->pass    = 0;
    a->nominal = s->keySync ? now : (ceil((now / length) - 1e-9) * length);

    if (user_pattern(s) && (step_bytes(s, 0)[1] == PROPH_ARP_TONE_LOOP)) {
        a->running = false;   // an empty pattern plays nothing
    }
    a->onset   = fmax(now, a->nominal + (step_offset(s, 0) * length));
}

void proph_arp_key(tProphArp * a, const tProphArpSettings * s, int note, int velocity, bool down, double now, tProphArpEmit emit, void * user) {
    int at = -1;

    proph_arp_advance(a, s, now, emit, user);

    for (int i = 0; i < a->keyCount; i++) {
        if (a->key[i] == note) {
            at = i;
        }
    }

    if (!down) {
        if (at >= 0) {
            a->keyHeld[at] = false;

            if (!s->latch) {
                forget_released(a);
            }
        }

        if (a->keyCount == 0) {
            a->running = false;   // notes §7: what sounds plays out its gate
        }
        return;
    }
    forget_released(a);   // notes §7: a new key clears what Latch kept
    at = -1;

    for (int i = 0; i < a->keyCount; i++) {
        if (a->key[i] == note) {
            at = i;
        }
    }

    if ((at < 0) && (a->keyCount < PROPH_ARP_KEYS)) {
        at = a->keyCount++;
    }

    if (at >= 0) {
        a->key[at]         = (uint8_t)note;
        a->keyVelocity[at] = (uint8_t)velocity;
        a->keyHeld[at]     = true;
    }

    if (!a->running && (a->keyCount > 0)) {
        start(a, s, now);
        proph_arp_advance(a, s, now, emit, user);
    }
}

void proph_arp_advance(tProphArp * a, const tProphArpSettings * s, double to, tProphArpEmit emit, void * user) {
    for ( ; ;) {
        int    first  = -1;
        double off    = INFINITY;

        for (int i = 0; i < a->pendingCount; i++) {
            if (a->pendingOff[i] < off) {
                off   = a->pendingOff[i];
                first = i;
            }
        }

        bool   onDue  = a->running && (a->onset <= to);
        bool   offDue = (first >= 0) && (off <= to);

        if (onDue && (!offDue || (a->onset <= off))) {
            play_step(a, s, emit, user);
        } else if (offDue) {
            emit(user, off, a->pendingNote[first], 0);
            pending_remove(a, first);
        } else {
            return;
        }
    }
}

void proph_arp_stop(tProphArp * a, double now, tProphArpEmit emit, void * user) {
    for (int i = 0; i < a->pendingCount; i++) {
        emit(user, now, a->pendingNote[i], 0);
    }

    a->pendingCount = 0;
    a->keyCount     = 0;
    a->running      = false;
}

// The host's clock jumped (a loop, a locate): every time the arpeggiator holds moves with it
void proph_arp_shift(tProphArp * a, double ticks) {
    a->nominal += ticks;
    a->onset   += ticks;

    for (int i = 0; i < a->pendingCount; i++) {
        a->pendingOff[i] += ticks;
    }
}

// Latch switched off: the keys let go are let go
void proph_arp_unlatch(tProphArp * a) {
    forget_released(a);

    if (a->keyCount == 0) {
        a->running = false;
    }
}
