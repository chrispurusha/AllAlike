/*
 * 101Alike - the arpeggio: the keys held, played in turn on the host's beat.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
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
// Notes: Docs/code-notes/a101Arp.md - "// notes §k" refers there.

#ifndef A101_ARP_H
#define A101_ARP_H

#include <stdbool.h>
#include <stdint.h>

#include "synthlibPlugin.h"

enum {   // notes §1: the ARPEGGIO switch, and ours for off
    eArpOff,
    eArpUp,
    eArpUpDown,
    eArpDown,
    eArpModes
};

enum {   // notes §2: a step's length
    eArpRate4,
    eArpRate8,
    eArpRate8T,
    eArpRate16,
    eArpRate16T,
    eArpRate32,
    eArpRates
};

enum {   // notes §5: ours, a rhythm laid over the order
    eScatterOff,
    eScatterRests,
    eScatterOctaves,
    eScatterRatchet,
    eScatterAccents,
    eScatterLong,
    eScatters
};

#define ARP_KEYS      (16)
#define ARP_EVENTS    (128)

typedef struct {
    uint32_t offset;
    uint8_t  note, velocity;
    bool     on;
} tArpEvent;

typedef struct {
    uint8_t   key[ARP_KEYS], vel[ARP_KEYS];   // the notes it plays, in the order pressed
    bool      down[ARP_KEYS];                 // and whether each is still held
    int       keyCount;
    int       mode;
    double    beats;                          // a step, in quarter notes
    bool      hold;
    int       step;                           // the next in the order
    bool      sounding;
    uint8_t   note;
    double    nextAt, offAt;                  // in the clock's quarter notes
    double    retrigAt;                       // notes §5: a ratchet's second note, INFINITY none
    uint8_t   retrigVel;
    int       octaves;                        // notes §1: 1 or 2
    int       scatter;                        // eScatter*
    int       scatterSteps;                   // notes §5: of every eight, how many it touches
    double    tempo, bps;                     // quarter notes a sample
    bool      hostWas;
    double    expect;                         // the clock at the block's end
    uint32_t  segFrom[2];                     // notes §3: the clock's segments in the block
    double    segPpq[2];
    int       segCount;
    uint32_t  cursor;
    uint32_t  startAt;                        // notes §2: the sample the first note began on, this block
    int       startEv;                        // its event, -1 none
    tArpEvent ev[ARP_EVENTS];
    int       evCount;
} tArp;

extern const char *const kArpModeNames[eArpModes];
extern const char *const kArpRateNames[eArpRates];
extern const char *const kScatterNames[eScatters];

void arp_init(tArp * a);
void arp_begin(tArp * a, int mode, int rate, bool hold, const tSynthLibTransport * tr, double sampleRate, uint32_t frames);
void arp_shape(tArp * a, int octaves, int scatter, double depth); // notes §1, §5: before arp_begin
void arp_key(tArp * a, uint8_t note, uint8_t velocity, bool on, uint32_t sample);
void arp_end(tArp * a, uint32_t frames);                          // ev[] are the block's notes
void arp_reset(tArp * a);

#endif // A101_ARP_H
