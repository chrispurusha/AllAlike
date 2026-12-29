/*
 * Z1Alike - the arpeggiator, as the instrument plays it.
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
// Notes: Docs/code-notes/z1Arp.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "synthlibSynthParts.h"
#include "z1Arp.h"

#define RANDOM_SEED     (0x1F123BB5u)
#define RANDOM_START    (0x9E37)
#define TIE_TICKS       (0.001)  // a legato note's end, just after the next one starts
#define SLIVER          (0.25)   // notes §9: a gate of nothing still sounds this long
#define EPSILON         (1e-6)
#define FLAM_GAP        (2.0)    // notes §10: clocks between two tones at most, while they are behind
#define FLAM_LEAD       (3.0)    // units
#define CHORD_GAP       (0.25)   // clocks between the notes of a chord with no flam
#define HOLD_LEAD       (0.5)    // clocks
#define UNITS           (4.0)    // notes §9: the instrument counts 96 a quarter note, four a clock
#define TONE_NONE       (-1)
#define GATE_TOP        (200)    // notes §8: the Gate knob lengthens a note to twice its step
#define ON_MS           (3.3)    // notes §12: the instrument's timing off its MIDI output
#define OFF_MS          (3.1)
#define LATE_MS         (3.0)
#define LATE_SHARE      (0.26)
#define SPREAD_MS       (0.8)

#define SOURCE_STEPS    (32)

typedef struct {
    uint16_t tones;   // a bit each
    int8_t   pitch, flam;
    uint8_t  velocity, gate;
} tStep;

typedef struct {
    const char * name;
    uint8_t      sort, top, velocity, gate;
    int8_t       swing;
    uint8_t      type, motion, length;
    tStep        step[SOURCE_STEPS];
} tPattern;

static const char *const kFixed[Z1_ARP_FIRST_USER] = {"UP", "DOWN", "ALTERNATE1", "ALTERNATE2", "RANDOM"};
// *INDENT-OFF*
static const tPattern     kUser[Z1_ARP_PATTERNS - Z1_ARP_FIRST_USER] = {   // notes §13
    {"Blade Runner Arp", 0, 47, 129, 101, 0, 0, 0, 32, {
        {1, 0, 0, 127, 80}, {1, 0, 0, 127, 80}, {1, 2, 0, 127, 80}, {1, 3, 0, 127, 80}, {3, 0, 0, 127, 80}, {1, 0, 0, 127, 80},
        {1, 2, 0, 127, 80}, {1, 3, 0, 127, 80}, {1, 0, 0, 127, 80}, {1, 0, 0, 127, 80}, {1, 2, 0, 127, 80}, {1, 3, 0, 127, 80},
        {3, 0, 0, 127, 80}, {1, 0, 0, 127, 80}, {1, 2, 0, 127, 80}, {1, 3, 0, 127, 80}, {1, 0, 0, 127, 80}, {1, 0, 0, 127, 80},
        {1, 2, 0, 127, 80}, {1, 3, 0, 127, 80}, {3, 0, 0, 127, 80}, {1, 0, 0, 127, 80}, {1, 2, 0, 127, 80}, {1, 3, 0, 127, 80},
        {1, 0, 0, 127, 80}, {1, 0, 0, 127, 80}, {1, 2, 0, 127, 80}, {1, 3, 0, 127, 80}, {3, 0, 0, 127, 80}, {3, 0, 0, 127, 80},
        {1, 2, 0, 127, 80}, {1, 3, 0, 127, 80}}},
    {"Comb & Pipe Arp", 1, 127, 129, 101, 0, 1, 0, 32, {
        {1, 0, 0, 95, 100}, {0, 0, 0, 128, 100}, {1, 12, 0, 96, 100}, {1, 0, 0, 30, 100}, {1, -5, 0, 80, 100}, {1, 25, 0, 75, 100},
        {1, 7, 0, 91, 100}, {0, -3, 0, 78, 100}, {1, 24, 0, 128, 100}, {1, -6, 0, 16, 100}, {1, 15, 0, 91, 100}, {0, 26, 0, 128, 100},
        {1, 4, 0, 128, 100}, {1, 27, 0, 128, 100}, {0, 13, 0, 128, 100}, {1, 19, 0, 107, 101}, {1, 12, 0, 93, 63}, {0, 37, 0, 128, 100},
        {1, 6, 0, 128, 100}, {0, 40, 0, 128, 100}, {1, 0, 0, 128, 100}, {1, 0, 0, 20, 75}, {1, 0, 0, 128, 100}, {0, 0, 0, 128, 100},
        {1, 18, 0, 128, 75}, {0, 0, 0, 128, 100}, {1, 0, 0, 128, 100}, {1, 0, 0, 72, 64}, {1, 0, 0, 23, 100}, {0, 0, 0, 128, 100},
        {1, 6, 0, 84, 101}, {1, 0, 0, 128, 101}}},
    {"M-TeknoShffl 115", 1, 127, 129, 101, 30, 1, 0, 8, {
        {1, 0, 0, 128, 60}, {1, 0, 0, 60, 20}, {1, 0, 0, 60, 60}, {1, 0, 0, 60, 20}, {1, 10, 0, 128, 60}, {1, 0, 0, 60, 20},
        {1, 12, 0, 128, 60}, {1, 0, 0, 60, 60}}},
    {"M-FunkyTekno Bs.", 1, 127, 129, 101, 23, 1, 0, 16, {
        {1, 0, 0, 105, 100}, {1, 7, 0, 127, 62}, {1, 12, 0, 102, 82}, {1, 0, 0, 94, 61}, {1, 0, 0, 56, 72}, {1, 0, 0, 106, 85},
        {1, 0, 0, 66, 58}, {1, 0, 0, 36, 77}, {1, 0, 0, 80, 101}, {1, 0, 0, 116, 64}, {1, 12, 0, 58, 79}, {1, 0, 0, 115, 101},
        {1, 10, 0, 120, 76}, {1, 0, 0, 67, 55}, {1, 12, 0, 66, 75}, {1, 0, 0, 50, 58}}},
    {"P-Music Box", 1, 127, 129, 101, 0, 1, 0, 16, {
        {103, 0, 0, 128, 100}, {0, 0, 0, 128, 80}, {129, 12, 0, 58, 88}, {0, 0, 0, 128, 100}, {36, 0, 0, 99, 74}, {0, 0, 0, 128, 94},
        {0, 0, 0, 103, 92}, {0, 0, 0, 97, 79}, {47, 0, 0, 103, 42}, {0, 0, 0, 102, 100}, {13, 0, 0, 110, 100}, {52, 0, 0, 120, 100},
        {4, 0, 0, 101, 101}, {164, 0, 0, 12, 101}, {0, 0, 0, 128, 101}, {53, 0, 0, 66, 100}}},
    {"Cutting test", 0, 127, 129, 101, 15, 0, 0, 32, {
        {1, -2, 27, 128, 101}, {1, 0, -69, 128, 99}, {126, -1, 46, 128, 101}, {126, 0, -35, 128, 101}, {127, 0, 29, 128, 101}, {126, 0, -32, 128, 66},
        {127, 0, 34, 128, 2}, {127, 0, -20, 128, 40}, {126, 0, 26, 128, 18}, {1, -5, -33, 128, 83}, {1, -2, 23, 128, 61}, {127, 0, -38, 128, 51},
        {1, -2, 27, 128, 101}, {1, -1, -21, 128, 101}, {127, 0, 22, 128, 98}, {126, 0, -33, 128, 38}, {1, 0, 27, 128, 70}, {126, 0, -41, 128, 70},
        {1, -2, -14, 128, 80}, {127, -2, -24, 128, 1}, {125, -1, 37, 128, 101}, {127, 0, -32, 128, 71}, {127, 0, 36, 128, 9}, {126, 0, -31, 128, 9},
        {126, 0, 32, 128, 101}, {127, 0, -31, 128, 101}, {127, 0, 33, 128, 15}, {127, 0, -31, 128, 80}, {1, 3, 29, 128, 80}, {1, 4, -16, 128, 80},
        {126, 0, 30, 128, 92}, {127, 0, -17, 128, 33}}},
    {"robotiK", 0, 127, 129, 101, 0, 0, 0, 32, {
        {11, 0, 0, 128, 10}, {1, 0, 0, 128, 10}, {1, -2, 0, 128, 10}, {1, -2, 0, 128, 10}, {13, 0, 0, 128, 10}, {1, 0, 0, 128, 10},
        {17, -2, 0, 128, 10}, {1, -2, 0, 128, 10}, {35, 0, 0, 128, 10}, {1, 0, 0, 128, 10}, {10, 0, 0, 128, 10}, {0, 0, 0, 128, 0},
        {1, 3, 0, 126, 10}, {1, 3, 0, 126, 10}, {0, 0, 0, 128, 0}, {0, 0, 0, 128, 0}, {35, 0, 0, 128, 10}, {1, 0, 0, 128, 10},
        {1, -2, 0, 128, 10}, {1, -2, 0, 128, 10}, {65, 0, 0, 128, 10}, {1, 0, 0, 128, 10}, {257, -2, 0, 128, 10}, {1, -2, 0, 128, 10},
        {131, 0, 0, 128, 10}, {1, 0, 0, 128, 10}, {1, -12, 0, 128, 10}, {1, -12, 0, 128, 10}, {5, -12, 0, 128, 10}, {1, -12, 0, 128, 10},
        {0, 0, 0, 128, 0}, {0, 0, 0, 128, 0}}},
    {"70's Disco Bass", 1, 127, 128, 100, 0, 0, 0, 8, {
        {3, 0, 0, 128, 100}, {3, 0, 0, 128, 100}, {3, 12, 0, 108, 100}, {3, 0, 0, 128, 100}, {3, 0, 0, 128, 100}, {3, 0, 0, 128, 100},
        {3, 7, 0, 128, 100}, {3, 10, 0, 128, 100}}},
    {"Syncopation", 1, 127, 128, 101, 0, 0, 0, 16, {
        {1, 0, 0, 128, 100}, {1, 0, 0, 128, 100}, {126, 0, 0, 128, 100}, {1, 0, 0, 128, 100}, {126, 0, 0, 128, 100}, {1, 0, 0, 128, 100},
        {1, 0, 0, 128, 100}, {126, 0, 0, 128, 101}, {0, 0, 0, 128, 100}, {1, 0, 0, 128, 100}, {126, 0, 0, 128, 100}, {126, 0, 0, 128, 100},
        {1, 0, 0, 128, 100}, {126, 0, 0, 128, 100}, {1, 0, 0, 128, 100}, {126, 0, 0, 128, 100}}},
    {"Stepping Note", 1, 127, 129, 101, 0, 3, 0, 16, {
        {1, -12, 0, 127, 80}, {2, 24, 0, 128, 5}, {32, 12, 0, 128, 5}, {9, 12, 0, 128, 5}, {1, 0, 0, 128, 80}, {16, 0, 0, 128, 80},
        {32, 0, 0, 128, 50}, {9, 0, 0, 128, 80}, {2, 0, 0, 128, 5}, {4, 24, 0, 128, 100}, {33, 0, 0, 128, 50}, {8, 24, 0, 80, 5},
        {1, 36, 0, 60, 5}, {1, 0, 0, 128, 101}, {32, 0, 0, 128, 50}, {11, 31, 0, 60, 5}}},
    {"Happy Dog", 1, 127, 129, 101, 29, 1, 0, 32, {
        {127, 0, 0, 128, 100}, {1, 24, 0, 128, 20}, {1, 0, 0, 85, 26}, {1, 0, 0, 128, 12}, {1, 12, 0, 128, 100}, {48, 0, 0, 54, 20},
        {1, 0, 0, 128, 82}, {1, 24, 0, 64, 20}, {1, 0, 0, 128, 100}, {1, 0, 0, 64, 100}, {0, 0, 0, 128, 20}, {1, 0, 0, 51, 100},
        {55, 12, 0, 128, 39}, {1, 24, 0, 36, 20}, {1, 0, 0, 128, 20}, {1, 0, 0, 128, 100}, {79, 0, 0, 128, 100}, {0, 0, 0, 128, 20},
        {1, 0, 0, 128, 20}, {1, 24, 0, 128, 20}, {1, 12, 0, 128, 100}, {1, 0, 0, 128, 20}, {0, 0, 0, 128, 20}, {1, 24, 0, 128, 20},
        {15, 0, 0, 128, 100}, {0, 0, 0, 128, 20}, {1, 0, 0, 128, 100}, {107, 0, 0, 128, 100}, {1, 12, 0, 128, 100}, {1, 24, 0, 128, 20},
        {7, 7, 0, 128, 101}, {1, 0, 0, 128, 20}}},
    {"Flashin' Arp", 1, 127, 129, 101, 0, 0, 0, 32, {
        {1, 0, 0, 128, 96}, {2, 0, 0, 128, 40}, {1, -2, 0, 128, 101}, {1, 0, 0, 128, 83}, {148, 12, 0, 128, 10}, {545, 0, 0, 128, 10},
        {260, 0, 0, 128, 10}, {585, 0, 0, 128, 100}, {146, 12, 0, 128, 10}, {292, 0, 0, 128, 30}, {137, 0, 0, 128, 10}, {173, 12, 0, 128, 30},
        {2, 0, 0, 128, 10}, {1, 5, 0, 128, 99}, {341, 0, 0, 128, 20}, {1, 7, 0, 128, 99}, {1, 0, 0, 128, 99}, {2, 0, 0, 128, 40},
        {1, -2, 0, 128, 101}, {1, 0, 0, 128, 83}, {136, 12, 0, 128, 10}, {293, 0, 0, 128, 10}, {584, 0, 0, 128, 10}, {293, 0, 0, 128, 100},
        {146, 12, 0, 128, 10}, {292, 0, 0, 128, 30}, {137, 0, 0, 128, 10}, {1, 12, 0, 128, 99}, {0, 7, 0, 128, 30}, {1, 10, 0, 128, 99},
        {341, 0, 0, 128, 30}, {1, 7, 0, 128, 99}}},
    {"Techno Tonic", 1, 127, 129, 101, 0, 0, 0, 32, {
        {1, 0, 0, 127, 101}, {1, 0, 0, 95, 77}, {1, 10, 0, 97, 67}, {1021, 0, 0, 127, 35}, {1, 12, 0, 115, 101}, {1023, 0, 0, 51, 101},
        {1023, 0, 0, 95, 56}, {1, 17, 0, 108, 101}, {1, 0, 0, 127, 101}, {1, 16, 0, 127, 101}, {1023, 0, 0, 95, 41}, {1, 10, 0, 98, 40},
        {1, 10, 0, 127, 101}, {1023, 12, 0, 98, 101}, {1023, 0, 0, 97, 32}, {1023, 0, 0, 97, 28}, {1, 0, 0, 127, 101}, {1, -2, 0, 95, 77},
        {1021, 0, 0, 116, 67}, {1021, 0, 0, 104, 32}, {1, 12, 0, 115, 101}, {1, 0, 0, 56, 101}, {1, 5, 0, 95, 79}, {1, 7, 0, 108, 101},
        {1, 0, 0, 127, 101}, {1, 12, 0, 105, 101}, {1023, 0, 0, 92, 46}, {1023, 0, 0, 91, 43}, {1, 12, 0, 127, 101}, {1021, 0, 0, 112, 101},
        {1023, 0, 0, 95, 32}, {1021, 0, 0, 127, 28}}},
    {"Bossa Guitar", 1, 127, 129, 101, 0, 0, 0, 16, {
        {1023, 0, 9, 128, 101}, {1022, 0, 0, 52, 5}, {1023, 0, 2, 128, 101}, {1, 7, 0, 128, 80}, {1, 7, 0, 128, 101}, {1022, 0, -3, 128, 101},
        {1022, 0, 0, 47, 5}, {1023, 0, -5, 128, 101}, {0, 0, 0, 128, 63}, {1022, 0, -2, 128, 80}, {3, 0, 0, 128, 14}, {1023, 0, -3, 128, 99},
        {1, 10, 0, 128, 101}, {1022, 0, -4, 128, 101}, {1, 12, 0, 128, 101}, {1022, 0, 0, 41, 8}}},
    {"Slap & Strum", 1, 127, 129, 101, 15, 0, 0, 32, {
        {127, 0, 20, 116, 101}, {0, 0, -19, 110, 80}, {0, 0, 14, 105, 101}, {127, 0, -13, 113, 44}, {1, 0, 15, 99, 13}, {1, 10, -15, 115, 45},
        {1, 0, 15, 97, 10}, {1, 10, -13, 120, 101}, {1, 12, 12, 82, 80}, {31, 0, -8, 98, 9}, {1, 0, 14, 95, 101}, {126, 0, -13, 91, 100},
        {127, 0, 10, 114, 101}, {126, 0, -13, 117, 28}, {30, 0, 4, 80, 1}, {31, 0, -8, 97, 1}, {1, 0, 17, 103, 101}, {30, -1, -18, 98, 2},
        {126, -1, 37, 116, 101}, {127, 0, -13, 108, 96}, {126, 0, 21, 110, 101}, {127, 0, -15, 97, 92}, {1, 10, 23, 117, 101}, {1, 12, -18, 76, 93},
        {127, 0, 21, 113, 100}, {30, 0, -13, 71, 13}, {30, 0, 14, 77, 8}, {126, 0, -18, 117, 60}, {1, 0, 7, 96, 10}, {1, 16, -18, 120, 101},
        {1, 15, -4, 59, 101}, {31, 0, -21, 80, 9}}},
};
// *INDENT-ON*

static void put_name(uint8_t * record, const char * name) {
    size_t n = strlen(name);

    memset(record + kZ1ArpName, ' ', 16);
    memcpy(record + kZ1ArpName, name, (n > 16) ? 16 : n);
}

static void put_step(uint8_t * record, int step, const tStep * s) {
    uint8_t * o = record + kZ1ArpSteps + (step * Z1_ARP_STEP_BYTES);

    o[kZ1ArpStepTonesHigh] = (uint8_t)(s->tones >> 8);
    o[kZ1ArpStepTonesLow]  = (uint8_t)s->tones;
    o[kZ1ArpStepPitch]     = (uint8_t)s->pitch;
    o[kZ1ArpStepFlam]      = (uint8_t)s->flam;
    o[kZ1ArpStepVelocity]  = s->velocity;
    o[kZ1ArpStepGate]      = s->gate;
}

void z1_arp_factory(uint8_t records[Z1_ARP_PATTERNS][Z1_ARP_RECORD]) {
    static const tStep kBlank = {0, 0, 0, Z1_ARP_VELOCITY_KEY, 80};

    memset(records, 0, (size_t)Z1_ARP_PATTERNS * Z1_ARP_RECORD);

    for (int p = 0; p < Z1_ARP_PATTERNS; p++) {
        uint8_t *        r    = records[p];
        const tPattern * user = (p < Z1_ARP_FIRST_USER) ? NULL : &kUser[p - Z1_ARP_FIRST_USER];

        put_name(r, user ? user->name : kFixed[p]);
        r[kZ1ArpKind]     = (uint8_t)(user ? Z1_ARP_FIRST_USER : p);
        r[kZ1ArpSort]     = user ? user->sort : 1;
        r[kZ1ArpTop]      = user ? user->top : 127;
        r[kZ1ArpVelocity] = user ? user->velocity : Z1_ARP_VELOCITY_KEY;
        r[kZ1ArpGate]     = user ? user->gate : 80;
        r[kZ1ArpLength]   = user ? user->length : Z1_ARP_STEPS;

        if (user) {
            r[kZ1ArpSwing]     = (uint8_t)user->swing;
            r[kZ1ArpType]      = user->type;
            r[kZ1ArpOctMotion] = user->motion;
        }

        for (int s = 0; s < Z1_ARP_STEPS; s++) {
            put_step(r, s, (user && (s < user->length)) ? &user->step[s] : &kBlank);
        }
    }
}

static const double kStepClocks[Z1_ARP_RESOLUTIONS] = {4.0, 6.0, 8.0, 12.0, 16.0, 24.0};   // notes §3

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

typedef enum {
    eOctUp = 0,
    eOctDown,
    eOctBoth,
    eOctParallel
} tOctMotion;

static int8_t sbyte(uint8_t b) {
    return (int8_t)b;
}

double z1_arp_step_clocks(int resolution) {
    return kStepClocks[(resolution < 0) ? 0 : ((resolution >= Z1_ARP_RESOLUTIONS) ? (Z1_ARP_RESOLUTIONS - 1) : resolution)];
}

static bool user_pattern(const tZ1ArpSettings * s) {
    return s->pattern >= Z1_ARP_FIRST_USER;
}

static int64_t floor_div(int64_t a, int64_t b) {
    int64_t q = a / b;

    return ((a % b) != 0 && ((a < 0) != (b < 0))) ? (q - 1) : q;
}

static int bounce(int i, int n) {   // 0, 1 .. n-1, n-2 .. 1, 0, ...
    if (n <= 1) {
        return 0;
    }
    int period = 2 * (n - 1);
    int q      = i % period;

    return (q < n) ? q : (period - q);
}

// notes §3, §11: a step's onset - the grid from the origin, every second step moved by the swing
static double onset(const tZ1Arp * a, const tZ1ArpSettings * s, int64_t g) {
    double length = z1_arp_step_clocks(s->resolution);
    int    swing  = sbyte(s->record[kZ1ArpSwing]);
    double moved  = 0.0;

    swing = (swing < -50) ? -50 : ((swing > 50) ? 50 : swing);

    if ((g & 1) != 0) {
        int units = (abs(swing) * (int)(length * UNITS)) / 100;

        moved = ((swing < 0) ? -units : units) / UNITS;
    }
    return a->origin + ((double)g * length) + moved;
}

// the first step not yet played
static int64_t next_step(const tZ1Arp * a, const tZ1ArpSettings * s) {
    double  length = z1_arp_step_clocks(s->resolution);
    int64_t g      = (int64_t)floor((a->cursor - a->origin) / length) - 1;

    while (onset(a, s, g) < a->cursor) {
        g++;
    }
    return g;
}

// notes §4: the keys in play, sorted upward with Sort on, else in the order they came
static int ordered_keys(const tZ1Arp * a, const tZ1ArpSettings * s, uint8_t keys[Z1_ARP_KEYS], uint8_t velocities[Z1_ARP_KEYS]) {
    int n = a->keyCount;

    memcpy(keys, a->key, (size_t)n);
    memcpy(velocities, a->keyVelocity, (size_t)n);

    if (s->record[kZ1ArpSort] != 0) {
        for (int i = 1; i < n; i++) {
            for (int j = i; (j > 0) && (keys[j - 1] > keys[j]); j--) {
                uint8_t k = keys[j], v = velocities[j];

                keys[j]           = keys[j - 1];
                velocities[j]     = velocities[j - 1];
                keys[j - 1]       = k;
                velocities[j - 1] = v;
            }
        }
    }
    return n;
}

// notes §5: a step's tone as one of n keys, -1 for none
static int user_key(int type, int tone, int n) {
    if (n < 1) {
        return -1;
    }

    switch (type) {
        case eAsPlayed:
            return (tone < n) ? tone : -1;

        case eFill:
            return (tone < n) ? tone : (n - 1);

        case eRunningUp:
            return tone % n;

        default:
            return bounce(tone, n);
    }
}

// notes §5: which octave a pass of a user pattern plays in
static int user_octave(int motion, int octaves, int64_t pass) {
    int q = (int)(((pass % octaves) + octaves) % octaves);

    switch (motion) {
        case eOctDown:
            return octaves - 1 - q;

        case eOctBoth:
            return bounce((int)(((pass % (2 * octaves)) + (2 * octaves)) % (2 * octaves)), octaves);

        default:
            return q;
    }
}

// notes §6
static uint16_t random_next(uint16_t last, uint32_t * seed) {   // the draws so far, a bit each: a place goes on to twice itself, or one past it
    return (uint16_t)((last << 1) | ((synthlib_next_random(seed) < 0.0) ? 0u : 1u));
}

// notes §8: the knob moves the value part of the way to its top or its bottom
static int knob(int value, int position, int bottom, int top) {
    position = (position < -127) ? -127 : ((position > 127) ? 127 : position);

    if (position >= 0) {
        return value + ((position * (top - value)) / 127);
    }
    return value + ((position * (value - bottom)) / 127);
}

static void pending_add(tZ1Arp * a, int note, double off, int tone) {
    if (a->pendingCount < Z1_ARP_PENDING) {
        a->pendingNote[a->pendingCount] = note;
        a->pendingOff[a->pendingCount]  = off;
        a->pendingTone[a->pendingCount] = (int8_t)tone;
        a->pendingCount++;
    }
}

static void pending_remove(tZ1Arp * a, int i) {
    a->pendingCount--;
    a->pendingNote[i] = a->pendingNote[a->pendingCount];
    a->pendingOff[i]  = a->pendingOff[a->pendingCount];
    a->pendingTone[i] = a->pendingTone[a->pendingCount];
}

// notes §9: legato notes held for a tone (or all of them, tone < 0) end at at, so the tone is played again
static void end_legato(tZ1Arp * a, int tone, double at) {
    for (int i = 0; i < a->pendingCount; i++) {
        if ((a->pendingTone[i] >= 0) && ((tone < 0) || (a->pendingTone[i] == tone))) {
            a->pendingOff[i]  = fmin(a->pendingOff[i], at);
            a->pendingTone[i] = TONE_NONE;
        }
    }
}

static double noise(tZ1Arp * a) {
    a->noise ^= a->noise << 13;
    a->noise ^= a->noise >> 17;
    a->noise ^= a->noise << 5;
    return a->noise / 4294967296.0;
}

// notes §12: how late the instrument would send it
static double lateness(tZ1Arp * a, const tZ1ArpSettings * s, bool on) {
    double ms     = 0.0;

    double clocks = 0.0;

    if ((s->timing & 1) != 0) {
        ms    += on ? ON_MS : OFF_MS;
        clocks = ((s->pattern == eUp) || (s->pattern == eDown)) ? 1.0 : 0.0;   // UP and DOWN a clock after their step
    }

    if ((s->timing & 2) != 0) {
        ms += (on && (noise(a) < LATE_SHARE)) ? LATE_MS : 0.0;
        ms += (noise(a) - 0.5) * SPREAD_MS;
    }
    return clocks + (fmax(0.0, ms) * s->ticksPerMs);
}

static void schedule(tZ1Arp * a, const tZ1ArpSettings * s, int note, int velocity, int tone, double on, double off) {
    for (int i = 0; i < a->scheduledCount; i++) {
        if ((a->scheduled[i].note == note) && (fabs(a->scheduled[i].at - on) < EPSILON)) {
            return;   // two tones on one key: one note
        }
    }

    if (a->scheduledCount < Z1_ARP_PENDING) {
        double late    = lateness(a, s, true);
        double offLate = lateness(a, s, false);

        a->scheduled[a->scheduledCount++] = (tZ1ArpScheduled){
            note, velocity, tone, on + late, fmax(off + offLate, on + late + SLIVER), on
        };
    }
}

// notes §9: a note at its onset - one at the same pitch still sounding is ended and played again
static void sound_note(tZ1Arp * a, const tZ1ArpScheduled * n, tZ1ArpEmit emit, void * user) {
    for (int i = 0; i < a->pendingCount; i++) {
        if ((a->pendingNote[i] == n->note) && (a->pendingOff[i] > n->on)) {
            emit(user, n->on, n->note, 0);
            pending_remove(a, i);
            break;
        }
    }

    emit(user, n->on, n->note, n->velocity);
    pending_add(a, n->note, n->off, n->tone);
}

// notes §9: when a note with this gate ends - a share of the time to the next onset, in the instrument's units,
// at the first clock from there
static double note_off(const tZ1Arp * a, double on, double next, int gate) {
    if (gate == 100) {
        return next + TIE_TICKS;
    }
    double units = floor(((next - on) * UNITS * gate / 100.0) + EPSILON);
    double off   = a->origin + ceil((on - a->origin) + (units / UNITS) - EPSILON);

    off = (gate < 100) ? fmin(off, next) : off;
    return (off < (on + SLIVER)) ? (on + SLIVER) : off;
}

static int note_velocity(int mode, int keyVelocity, int fixed) {
    return ((mode == Z1_ARP_VELOCITY_KEY) || (mode == Z1_ARP_VELOCITY_STEP)) ? keyVelocity : fixed;
}

// notes §10: the clock the tone at a place sounds on, from the clock its step falls in; late: how far into that
// clock the step is; share: the units of flam to each tone
static double flam_clock(int place, double share, double late) {
    double gap = fmin(share, FLAM_GAP);
    double at  = ceil(late + (place * gap) - EPSILON);

    for (int i = 1; (i <= place) && (share > FLAM_GAP); i++) {
        double due = floor(late + (((i * share) + FLAM_LEAD) / UNITS) + EPSILON) + 1.0;

        at = fmax(at, due + ((place - i) * gap));
    }

    return at;
}

// notes §10: when the next step may sound - every tone the step sets takes its time, silent ones too
static double flam_hold(int tones, double share, double late) {
    double gap  = fmin(fmax(share, CHORD_GAP), FLAM_GAP);
    double hold = ceil(late + (tones * gap) + HOLD_LEAD - EPSILON);

    return (share > FLAM_GAP) ? fmax(hold, flam_clock(tones, share, late) + 1.0) : hold;
}

// notes §5: a user pattern's step g
static void user_step(tZ1Arp * a, const tZ1ArpSettings * s, int64_t g, double on, double next, int n,
                      const uint8_t * keys, const uint8_t * velocities) {
    int             length   = s->record[kZ1ArpLength];
    int64_t         from;

    length = (length < 1) ? 1 : ((length > Z1_ARP_STEPS) ? Z1_ARP_STEPS : length);

    if (a->restart && (n > 0)) {   // notes §7: Key Sync
        a->base    = g;
        a->restart = false;
    }
    from   = g - a->base;
    int             index    = (int)(((from % length) + length) % length);
    int64_t         pass     = floor_div(from, length);

    if (index == 0) {
        end_legato(a, -1, on);   // notes §9: the pattern back at its beginning
    }

    if (n == 0) {
        a->hold = 0.0;
        return;
    }
    const uint8_t * b        = s->record + kZ1ArpSteps + (Z1_ARP_STEP_BYTES * index);
    int             mask     = ((b[kZ1ArpStepTonesHigh] & 3) << 8) | b[kZ1ArpStepTonesLow];
    int             velMode  = s->record[kZ1ArpVelocity];
    int             gateMode = s->record[kZ1ArpGate];
    int             gate     = (gateMode == Z1_ARP_GATE_STEP) ? b[kZ1ArpStepGate] : gateMode;
    int             flam     = sbyte(b[kZ1ArpStepFlam]);
    int             pitch    = sbyte(b[kZ1ArpStepPitch]);
    int             octaves  = (s->octaves < 1) ? 1 : ((s->octaves > 4) ? 4 : s->octaves);
    int             motion   = s->record[kZ1ArpOctMotion];
    bool            legato   = (gateMode == Z1_ARP_GATE_STEP) && (gate >= Z1_ARP_GATE_LEGATO);
    int             setTones = 0, place = 0;

    if ((gateMode == Z1_ARP_GATE_STEP) && (gate == 0)) {
        return;   // notes §9: OFF - the step does not sound
    }

    if (!legato) {
        gate = knob((gate > 100) ? 100 : gate, s->gateKnob, 0, GATE_TOP);
    }

    for (int i = 0; i < Z1_ARP_TONES; i++) {
        setTones += (mask >> i) & 1;
    }

    double          share    = (setTones > 0) ? ((next - on) * UNITS * abs(flam) / (100.0 * setTones)) : 0.0; // notes §10: in units
    double          late     = on - floor(on + EPSILON);

    for (int i = 0; i < Z1_ARP_TONES; i++) {
        int    tone     = (flam < 0) ? (Z1_ARP_TONES - 1 - i) : i; // notes §10: a minus flam from the top

        if (((mask >> tone) & 1) == 0) {
            continue;
        }
        double delay    = ((place > 0) && (share > 0.0)) ? (flam_clock(place, share, late) - late) : 0.0;
        int    k        = user_key(s->record[kZ1ArpType], tone, n);

        place++;   // notes §10: a tone no key supplies keeps its place

        if (k < 0) {
            continue;
        }
        end_legato(a, tone, on);   // notes §9: the tone played again

        int    velocity = (velMode == Z1_ARP_VELOCITY_STEP) ? b[kZ1ArpStepVelocity] : velMode;
        double at       = on + delay;
        double off      = legato ? INFINITY : (note_off(a, on, next, gate) + delay);

        velocity = knob(note_velocity(velocity, velocities[k], velocity), s->velocityKnob, 1, 127);

        for (int o = 0; o < octaves; o++) {
            int octave = (motion == eOctParallel) ? o : user_octave(motion, octaves, pass);
            int note   = keys[k] + pitch + (12 * octave);

            if ((note >= 0) && (note <= 127) && (velocity >= 1)) {
                schedule(a, s, note, (velocity > 127) ? 127 : velocity, legato ? tone : TONE_NONE, at, off);
            }

            if (motion != eOctParallel) {
                break;
            }
        }
    }

    a->hold = on - late + flam_hold(setTones, share, late);
}

// notes §4, §6: a fixed pattern's step - one key of the keys repeated an octave up for each octave
static void preset_step(tZ1Arp * a, const tZ1ArpSettings * s, int64_t g, double on, double next, int n,
                        const uint8_t * keys, const uint8_t * velocities) {
    if (n == 0) {
        a->place = (uint32_t)(g & 1);   // notes §4: over steps with no keys the place alternates
        return;
    }

    if (a->cleared) {
        a->place   = (uint32_t)((g + 1) & 1);
        a->cleared = false;
    }

    if (a->restart) {   // notes §7: Key Sync - the first note is the pattern's first
        a->place   = UINT32_MAX;
        a->restart = false;
    }
    int      octaves   = (s->octaves < 1) ? 1 : ((s->octaves > 4) ? 4 : s->octaves);
    uint32_t m         = (uint32_t)(n * octaves);
    uint32_t cycle     = (s->pattern == eAlt1) ? ((m > 1u) ? (2u * (m - 1u)) : 1u) : ((s->pattern == eAlt2) ? (2u * m) : m);
    uint32_t i;

    bool     wrapsOnce = (s->pattern == eUp) || (s->pattern == eDown);
    uint32_t wrap      = a->fresh ? (uint32_t)n : cycle;

    a->place++;

    if (a->place >= wrap) {   // notes §4: the place is kept within the keys held now
        a->place = 0u;
        a->fresh = false;
    }
    a->fresh = a->fresh && wrapsOnce;

    switch (s->pattern) {
        case eDown:
            i         = m - 1u - a->place;
            break;

        case eAlt1:
            i         = (uint32_t)bounce((int)a->place, (int)m);
            break;

        case eAlt2:
            i         = (a->place < m) ? a->place : ((2u * m) - 1u - a->place);
            break;

        case eRandom:
            a->random = random_next(a->random, &a->randomSeed);
            i         = a->random % m;
            break;

        default:
            i         = a->place;
    }
    int k        = (int)(i % (uint32_t)n);
    int note     = keys[k] + (12 * (int)(i / (uint32_t)n));
    int velMode  = s->record[kZ1ArpVelocity];
    int gate     = s->record[kZ1ArpGate];
    int velocity = knob(note_velocity(velMode, velocities[k], velMode), s->velocityKnob, 1, 127);

    gate = knob((gate > 100) ? 100 : gate, s->gateKnob, 0, GATE_TOP);

    if ((note <= 127) && (velocity >= 1)) {
        schedule(a, s, note, (velocity > 127) ? 127 : velocity, TONE_NONE, on, note_off(a, on, next, gate));
    }
}

static void play_step(tZ1Arp * a, const tZ1ArpSettings * s, int64_t g) {
    uint8_t keys[Z1_ARP_KEYS], velocities[Z1_ARP_KEYS];
    int     n    = ordered_keys(a, s, keys, velocities);
    double  due  = onset(a, s, g);
    double  on   = fmax(due, a->hold);   // notes §10
    double  next = on + (onset(a, s, g + 1) - due);

    if (user_pattern(s)) {
        user_step(a, s, g, on, next, n, keys, velocities);
    } else {
        preset_step(a, s, g, on, next, n, keys, velocities);
    }
    a->cursor = due + EPSILON;
}

void z1_arp_reset(tZ1Arp * a, double now) {
    uint16_t random = a->random;
    uint32_t seed   = a->randomSeed;

    memset(a, 0, sizeof(*a));
    a->random     = seed ? random : RANDOM_START;
    a->randomSeed = seed ? seed : RANDOM_SEED;        // notes §6: seeded once, not again at each switch on
    a->place      = 1u;                               // notes §4
    a->fresh      = true;
    a->noise      = 0x9E3779B9u;
    a->cursor     = now;
}

static void forget_released(tZ1Arp * a) {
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

static bool any_held(const tZ1Arp * a) {
    for (int i = 0; i < a->keyCount; i++) {
        if (a->keyHeld[i]) {
            return true;
        }
    }

    return false;
}

void z1_arp_key(tZ1Arp * a, const tZ1ArpSettings * s, int note, int velocity, bool down, double now, tZ1ArpEmit emit, void * user) {
    int at = -1;

    z1_arp_advance(a, s, now, emit, user);

    if (!down) {
        for (int i = 0; i < a->keyCount; i++) {
            if (a->key[i] == note) {
                a->keyHeld[i] = false;
            }
        }

        if (!s->latch) {
            forget_released(a);
        }

        if (a->keyCount == 0) {
            end_legato(a, -1, onset(a, s, next_step(a, s)));   // notes §9: nothing left to play them again
        }
        return;
    }

    if (!any_held(a)) {   // notes §7: a key after all were let go clears what Latch kept, and Key Sync restarts
        a->cleared  = a->keyCount > 0;
        a->keyCount = 0;

        if (s->keySync) {
            a->restart = true;

            if (!s->synced) {
                a->origin = now;   // notes §3: on its own clock the grid starts at the key
                a->cursor = now;
            }
        }
    }

    for (int i = 0; i < a->keyCount; i++) {
        if (a->key[i] == note) {
            at = i;
        }
    }

    if ((at < 0) && (a->keyCount < Z1_ARP_KEYS)) {
        at = a->keyCount++;
    }

    if (at >= 0) {
        a->key[at]         = (uint8_t)note;
        a->keyVelocity[at] = (uint8_t)velocity;
        a->keyHeld[at]     = true;
    }
}

// Everything due before to, in time order: at one instant, notes ending, then the step, then the notes it starts
void z1_arp_advance(tZ1Arp * a, const tZ1ArpSettings * s, double to, tZ1ArpEmit emit, void * user) {
    if (s->synced) {
        a->origin = 0.0;   // notes §3: the song position
    }

    for ( ; ;) {
        int     firstOff = -1, firstOn = -1;
        double  off = INFINITY, on = INFINITY;
        int64_t g    = next_step(a, s);
        double  step = fmax(onset(a, s, g), a->hold);

        for (int i = 0; i < a->pendingCount; i++) {
            if (a->pendingOff[i] < off) {
                off      = a->pendingOff[i];
                firstOff = i;
            }
        }

        for (int i = 0; i < a->scheduledCount; i++) {
            if (a->scheduled[i].on < on) {
                on      = a->scheduled[i].on;
                firstOn = i;
            }
        }

        if ((firstOff >= 0) && (off < to) && (off <= step) && (off <= on)) {
            emit(user, off, a->pendingNote[firstOff], 0);
            pending_remove(a, firstOff);
        } else if ((step < to) && (step <= on)) {
            play_step(a, s, g);
        } else if ((firstOn >= 0) && (on < to)) {
            tZ1ArpScheduled n = a->scheduled[firstOn];

            a->scheduled[firstOn] = a->scheduled[--a->scheduledCount];
            sound_note(a, &n, emit, user);
        } else {
            break;
        }
    }

    a->cursor = fmax(a->cursor, fmin(to, onset(a, s, next_step(a, s))));   // a step held up is still to play
}

void z1_arp_stop(tZ1Arp * a, double now, tZ1ArpEmit emit, void * user) {
    for (int i = 0; i < a->pendingCount; i++) {
        emit(user, now, a->pendingNote[i], 0);
    }

    a->pendingCount   = 0;
    a->keyCount       = 0;
    a->scheduledCount = 0;
}

// The host's clock jumped (a loop, a locate): what the arpeggiator holds moves with it, the grid stays the song's
void z1_arp_shift(tZ1Arp * a, double ticks) {
    a->cursor += ticks;
    a->hold   += ticks;

    for (int i = 0; i < a->pendingCount; i++) {
        a->pendingOff[i] += ticks;
    }

    for (int i = 0; i < a->scheduledCount; i++) {
        a->scheduled[i].on  += ticks;
        a->scheduled[i].off += ticks;
    }
}

// Latch switched off: the keys let go are let go
void z1_arp_unlatch(tZ1Arp * a) {
    forget_released(a);
}
