/*
 * TempestAlike - the beat: one sound's part, in steps as the instrument keeps them.
 *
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
// Notes: Docs/code-notes/tpSeq.md - "// notes §k" refers there.

#ifndef TP_SEQ_H
#define TP_SEQ_H

#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "tpControl.h"

#define TSQ_BEATS        (16)
#define TSQ_BARS         (4)
#define TSQ_CELLS        (48) // a 4/4 bar's: twelve a quarter
#define TSQ_ALL          (TSQ_BARS * TSQ_CELLS)
#define TSQ_LISTS        (4)
#define TSQ_STEPS        (99)
#define TSQ_STEP_BARS    (99)
#define TSQ_TICKS        (96)  // a quarter's
#define TSQ_SHIFT        (3)   // ticks either way
#define TSQ_TUNE         (60)  // semitones either way
#define TSQ_EVENTS       (256) // a block's
#define TSQ_VELOCITY     (100) // a step's put in by hand
#define TSQ_LENGTH       (6)   // and its duration, 24 a quarter

enum {                         // the instrument's list: Quantize, the step grid and the Roll's rate
    eTsq4,
    eTsq8,
    eTsq8T,
    eTsq16,
    eTsq16T,
    eTsq32,
    eTsq32T,
    eTsqOff,
    eTsqQuantizes
};

typedef struct {        // notes §1
    uint8_t  velocity;  // 0: no hit here
    uint8_t  length;    // 1..255, 24 a quarter
    int8_t   tune;      // semitones
    int8_t   shift;     // ticks
    bool     half;      // between two cells, for the 32nds
    tTpTouch touch;
} tTsqHit;

typedef struct {
    tTsqHit hit[TSQ_ALL];
    int     bars;
    int     top, unit;  // the time signature: 2..64 over 4, 8 or 16
} tTsqBeat;

typedef struct {        // notes §5
    uint8_t beat[TSQ_STEPS], bars[TSQ_STEPS];
    int     count;
    int     loop;       // the step it goes back to, -1: it stops
} tTsqList;

typedef struct {
    tTsqBeat beats[TSQ_BEATS];
    tTsqList lists[TSQ_LISTS];
} tTsqSong;

enum {                  // when another beat comes in
    eTsqAtEnd,
    eTsqAtBar,
    eTsqAtHalf,
    eTsqAtQuarter,
    eTsqAtEighth,
    eTsqAtSixteenth,
    eTsqAts
};

enum {                  // clicks before it starts
    eTsqCountOff,
    eTsqCountOn,
    eTsqCountRecord,
    eTsqCounts
};

typedef struct {
    int      offset;         // into the block
    int      note, velocity; // velocity 0 lets it go
    tTpTouch touch;
    bool     rolled;
    int      click;          // no note: 1 a beat's click, 2 a bar's
    bool     choke;          // nor this: what sounds is cut off
} tTsqEvent;

typedef struct {                  // notes §2: how the block stands
    double tempo, rate;
    bool   hostPlays, hostKnows;  // knows: at is its place, in quarters
    double at;
    double loopFrom, loopTo;      // the host's, the same for none
    bool   sync;                  // follows the host's transport
    int    beat, quantize, swing; // swing: 0..12 ticks
    bool   roll;
    int    pressure;              // 0..127, a roll's own velocity when there is any
    int    beatAt;                // eTsqAt...
    bool   beatRoll;              // notes §6
    int    beatRollSize;          // eTsq4..eTsq32T
    int    list;                  // -1 none
    bool   mute;                  // the beat's hits, not what is played
    bool   playback;              // what the sliders do now is done to the beat's hits as well
    bool   click;
    int    countIn;               // eTsqCount...
} tTsqBlock;

typedef struct {
    int      note, velocity;
    int      cell, beat; // the hit being recorded, -1 none, and whose
    double   from;       // where it was struck
    tTpTouch touch;
} tTsqKey;

#define TSQ_KEYS    (16)

typedef struct {
    // the editor's side, under the lock - notes §3
    pthread_mutex_t lock;
    tTsqSong        song;
    tTsqBeat        kept;           // before the last change
    int             keptBeat;       // whose, -1 none
    atomic_uint     changes;
    // asked for, and shown
    _Atomic int     play;           // 1 start, 2 stop
    _Atomic bool    record, erase;
    _Atomic bool    running;
    _Atomic bool    listRecord;     // notes §5
    _Atomic int     shownCell, shownBeat, shownStep;
    // the audio thread's
    tTsqSong        mine;                   // its own copy, so it never waits
    unsigned        seen;
    int             beat;                   // of them, the one playing
    double          origin;                 // where that one's first bar is, in quarters
    int             step;                   // of the play list, -1 none
    double          stepFrom;               // and where it began, while one is recorded
    int             listing;                // that list, -1 none
    bool            hostWas, playing, counting;
    double          place;                  // where the next block starts
    double          began;                  // and this one did
    bool            beatRolling;
    double          beatRollFrom;
    bool            late[TSQ_BEATS][TSQ_ALL], lateList[TSQ_LISTS], anyLate;   // written here while the editor had the lock
    tTsqEvent       event[TSQ_EVENTS];
    int             count;
    struct {
        int    note;
        double left;                // samples
    }       off[TSQ_KEYS];
    int     offs;
    tTsqKey key[TSQ_KEYS];
    int     keys;
    double  rollAt;                 // the roll's own clock with nothing playing
    int     skip;                   // just recorded: heard already
    double  skipTo;
} tTpSeq;

void tsq_init(tTpSeq * s);
void tsq_free(tTpSeq * s);

// The audio thread
void tsq_block(tTpSeq * s, const tTsqBlock * b, const tTpTouch * live, int frames);                        // the pattern's events
void tsq_key(tTpSeq * s, const tTsqBlock * b, int offset, int note, int velocity, const tTpTouch * touch); // one played: sounded, recorded, rolled
void tsq_end(tTpSeq * s, int frames);                                                                      // once all are in: in order
void tsq_quiet(tTpSeq * s);
void tsq_choke(tTpSeq * s, int offset);                                                                    // cuts off what sounds, and what is held

// The editor - notes §3
tTsqBeat * tsq_lock(tTpSeq * s, int beat);
void tsq_unlock(tTpSeq * s, bool changed);
void tsq_keep(tTpSeq * s, int beat);                                                // before a change, with the lock held
void tsq_undo(tTpSeq * s);                                                          // and again puts it back
size_t tsq_save(tTpSeq * s, char * out, size_t len);                                // text; the size it takes
void tsq_load(tTpSeq * s, const char * text);                                       // NULL or anything else: empty

tTsqSong * tsq_lock_song(tTpSeq * s);
int tsq_bar_cells(const tTsqBeat * b);                                              // notes §1
int tsq_length_cells(const tTsqBeat * b);
int tsq_bars_max(int top, int unit);
void tsq_set_signature(tTsqBeat * b, int top, int unit, int bars);                                       // a bar added repeats those there, a longer bar ends empty
bool tsq_list_at(const tTsqSong * song, int list, double place, int * step, double * from, double * to); // notes §5; false: it has ended

int tsq_columns(int quantize);                                                                           // four quarters'
int tsq_column_tick(int quantize, int column);
int tsq_cell(int tick, bool * half, int * shift);                                                        // the nearest place to a tick
int tsq_tick(const tTsqHit * h, int cell, int swing);                                                    // where it sounds
void tsq_clear(tTsqBeat * b);
void tsq_put(tTsqHit * h, bool half);                                                                    // a plain hit

#endif // TP_SEQ_H
