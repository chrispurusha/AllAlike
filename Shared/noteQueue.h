/*
 * AllAlike - the notes a host hands over before a block, each played at its own sample.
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
// Notes: Docs/code-notes/noteQueue.md - "// notes §k" refers there.

#ifndef __NOTE_QUEUE_H__
#define __NOTE_QUEUE_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "synthlibThrough.h"

#define NOTE_QUEUE_MAX         (256)
#define NOTE_QUEUE_CONTROLS    (128)   // notes §4: the rest is the notes'
#define NOTE_QUEUE_CHANNELS    (2)

typedef enum {
    eNoteOn,
    eNoteOff,
    eNotePressure,
    eNoteControl         // notes §4: a performance controller's value
} tNoteKind;

typedef struct {
    tNoteKind kind;
    uint8_t   note;
    float     value;     // the velocity, or the pressure
    uint32_t  offset;    // frames into the block
    uint32_t  id;        // eNoteControl: its parameter
} tNoteEvent;

typedef struct {
    tNoteEvent event[NOTE_QUEUE_MAX];
    uint32_t   count;
} tNoteQueue;

typedef void (*tNotePlay)(void * inst, const tNoteEvent * e);

// notes §2: a full queue plays the note at once rather than lose it
static inline void note_queue_add(tNoteQueue * q, void * inst, tNotePlay play, tNoteEvent e) {
    uint32_t at = q->count;

    if (q->count >= NOTE_QUEUE_MAX) {
        play(inst, &e);
        return;
    }

    while ((at > 0u) && (q->event[at - 1u].offset > e.offset)) {   // notes §4: in frame order, whoever brought it
        q->event[at] = q->event[at - 1u];
        at--;
    }

    q->event[at] = e;
    q->count++;
}

// notes §4: every value a block brings for one controller, each at its own frame
static inline void note_queue_points(tNoteQueue * q, void * inst, tNotePlay play, uint32_t id, const tSynthLibParamPoint * points, uint32_t count) {
    for (uint32_t k = 0; k < count; k++) {
        tNoteEvent e    = {.kind = eNoteControl, .value = (float)points[k].value, .offset = points[k].sampleOffset, .id = id};
        uint32_t   last = q->count;

        while ((q->count >= NOTE_QUEUE_CONTROLS) && (last > 0u) && ((q->event[last - 1u].kind != eNoteControl) || (q->event[last - 1u].id != id))) {
            last--;
        }

        if ((q->count >= NOTE_QUEUE_CONTROLS) && (last > 0u)) {   // full: the last one takes every later value
            q->event[last - 1u].value = e.value;
        } else {
            note_queue_add(q, inst, play, e);
        }
    }
}

// notes §1: up to each note, then the note
static inline void note_queue_process(tNoteQueue * q, tNotePlay play, tSynthLibProcess render, void * inst, double sampleRate, const float *const * in,
                                      uint32_t numIn, float ** out, uint32_t numOut, uint32_t frames, const tSynthLibTransport * t) {
    tSynthLibTransport now  = {0};
    const float *      from[NOTE_QUEUE_CHANNELS];
    float *            to[NOTE_QUEUE_CHANNELS];
    uint32_t           done = 0;

    numIn  = (numIn < NOTE_QUEUE_CHANNELS) ? numIn : NOTE_QUEUE_CHANNELS;
    numOut = (numOut < NOTE_QUEUE_CHANNELS) ? numOut : NOTE_QUEUE_CHANNELS;

    if (t != NULL) {
        now = *t;
    }

    for (uint32_t i = 0; i <= q->count; i++) {
        uint32_t at = ((i < q->count) && (q->event[i].offset < frames)) ? q->event[i].offset : frames;

        if (at > done) {
            for (uint32_t ch = 0; (in != NULL) && (ch < numIn); ch++) {
                from[ch] = (in[ch] != NULL) ? (in[ch] + done) : NULL;
            }

            for (uint32_t ch = 0; (out != NULL) && (ch < numOut); ch++) {
                to[ch] = (out[ch] != NULL) ? (out[ch] + done) : NULL;
            }

            if (t != NULL) {   // notes §3
                now.projectTimeMusic = t->projectTimeMusic + (done / sampleRate * t->tempo / 60.0);
            }
            render(inst, (in != NULL) ? from : NULL, numIn, (out != NULL) ? to : NULL, numOut, at - done, (t != NULL) ? &now : NULL);
            done = at;
        }

        if (i < q->count) {
            play(inst, &q->event[i]);
        }
    }

    q->count = 0;
}

#endif // __NOTE_QUEUE_H__
