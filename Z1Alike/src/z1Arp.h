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

#ifndef __Z1_ARP_H__
#define __Z1_ARP_H__

#include <stdbool.h>
#include <stdint.h>

#define Z1_ARP_PATTERNS             (10)  // UP, DOWN, ALT1, ALT2, RAND, PAT1-PAT5
#define Z1_ARP_FIRST_USER           (5)
#define Z1_ARP_RECORD               (128) // notes §2: one pattern, as the instrument stores it
#define Z1_ARP_STEPS                (24)
#define Z1_ARP_KEYS                 (32)
#define Z1_ARP_PENDING              (64)
#define Z1_ARP_TICKS_PER_QUARTER    (24.0)

// notes §2: where each setting sits in a record
enum {
    kZ1ArpName     = 0,  // 16 characters
    kZ1ArpStepBase = 17, // 0..5: 1/4, 1/4 triplet, 1/8, 1/8 triplet, 1/16, 1/16 triplet (notes §3)
    kZ1ArpSort     = 18,
    kZ1ArpBottom   = 19,
    kZ1ArpTop      = 20,
    kZ1ArpVelocity = 21, // 1..127, 128 the key's own, 129 each step's
    kZ1ArpVelInt   = 23, // signed
    kZ1ArpGate     = 24, // 0..100 %, 101 each step's
    kZ1ArpGateInt  = 26, // signed
    kZ1ArpType     = 27, // user patterns: As Played, As Played (Fill), Running Up, Up & Down
    kZ1ArpOctAlt   = 28, // user patterns: Up, Down, Up & Down
    kZ1ArpSteps    = 32  // 24 x (offset signed %, tone 0 off / 1..12 / 13 loop, velocity, gate %)
};
#define Z1_ARP_VELOCITY_KEY     (128)
#define Z1_ARP_VELOCITY_STEP    (129)
#define Z1_ARP_GATE_STEP        (101)
#define Z1_ARP_TONE_LOOP        (13)

extern const uint8_t gZ1ArpFactory[Z1_ARP_PATTERNS][Z1_ARP_RECORD];

// What the arpeggiator plays from, this block
typedef struct {
    bool            on;
    int             pattern;   // 0..9
    const uint8_t * record;    // that pattern's record
    int             octaves;   // 1..4
    bool            latch;
    bool            keySync;
    double          velocityControl;   // the assigned controllers, 0..127 (notes §8)
    double          gateControl;
} tZ1ArpSettings;

// tick: when, on the caller's clock; velocity 1..127, 0 for a note-off
typedef void (*tZ1ArpEmit)(void * user, double tick, int note, int velocity);

typedef struct {
    uint8_t  key[Z1_ARP_KEYS];   // in the order they came
    uint8_t  keyVelocity[Z1_ARP_KEYS];
    bool     keyHeld[Z1_ARP_KEYS];
    int      keyCount;
    bool     running;
    double   nominal;    // the next step's place on the grid, in ticks
    double   onset;      // and when it sounds, its offset applied
    bool     played;     // preset patterns: the place last played (notes §4)
    bool     down;       //   ALT: going down, counted from the top
    bool     turn;       //   ALT: its last note played, the next step turns round
    int      octave;
    int      place;      //   the key counted from that end
    int      step;       // user patterns: the step, and how many passes made (notes §5)
    uint32_t pass;
    uint16_t random;     // notes §6
    int      pendingNote[Z1_ARP_PENDING];
    double   pendingOff[Z1_ARP_PENDING];
    int      pendingCount;
} tZ1Arp;

void z1_arp_reset(tZ1Arp * a);
// A key the arpeggiator takes, at tick now (notes §7)
void z1_arp_key(tZ1Arp * a, const tZ1ArpSettings * s, int note, int velocity, bool down, double now, tZ1ArpEmit emit, void * user);
// Plays everything due before tick to
void z1_arp_advance(tZ1Arp * a, const tZ1ArpSettings * s, double to, tZ1ArpEmit emit, void * user);
// Ends whatever is sounding, at tick now, and forgets the keys
void z1_arp_stop(tZ1Arp * a, double now, tZ1ArpEmit emit, void * user);
void z1_arp_shift(tZ1Arp * a, double ticks);
void z1_arp_unlatch(tZ1Arp * a);

#endif // __Z1_ARP_H__
