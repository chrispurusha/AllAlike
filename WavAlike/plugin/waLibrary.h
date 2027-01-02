/*
 * WavAlike - the user's waves, samples and programs, shared by every copy of the plug-in.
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
#ifndef WA_LIBRARY_H
#define WA_LIBRARY_H

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>

#include "waSample.h"
#include "waWaves.h"
#include "synthlibPresets.h"

#define WA_LIB_SET        (100)                      // an instrument's places for samples, 99 of them used: notes §1
#define WA_LIB_SETS       (2)
#define WA_LIB_SAMPLES    (WA_LIB_SET * WA_LIB_SETS)
#define WA_LIB_BANKS      (31)

typedef enum {
    eWaLibTable,
    eWaLibSwave,
    eWaLibSample
} tWaLibKind;

typedef struct {                                     // one place a sound is wanted: notes §2
    _Atomic int want;                                // the audio thread's: WA_LIB_WANT, or -1
    _Atomic(void *)   box, retired;                  // to the audio thread, and back from it
    void *      now;                                 // the audio thread's
    int         given;                               // the library's
} tWaLibSeat;

#define WA_LIB_WANT(kind, index)    (((int)(kind) * 1000) + (index))

void wa_lib_start(void);                             // the names and the programs; nothing is decoded yet
const char * const * wa_lib_names(tWaLibKind kind);
const tWaTable * wa_lib_table(int index);            // the audio thread: NULL until it is made

// The instrument's own waves, from its OS update: notes §4
bool wa_lib_update(const char * path, const char ** why);   // the file, or a folder it is in
void wa_lib_forget(void);
bool wa_lib_has_update(void);
const char * wa_lib_waves(void);                            // a sentence: whose waves these are

void wa_lib_sit(tWaLibSeat * seat);                         // the main thread, an instance's start and end
void wa_lib_leave(tWaLibSeat * seat);
bool wa_lib_take(tWaLibSeat * seat, const tWaInst ** inst); // the audio thread: true if another came. Never waits

const tWaInst * wa_lib_has(const tWaLibSeat * seat);        // the audio thread: what it wants, if it still sits there

typedef struct {
    char        name[48], file[64];
    uint32_t    count;
    tSlpFactory preset[SLP_SLOTS];
} tWaLibBank;

int wa_lib_banks(void);
const tWaLibBank * wa_lib_bank(int i);

// A backup of the whole instrument, a folder, or one file: copied into the library, its programs a new bank. notes §3
typedef struct {
    int programs, samples, failed;
} tWaLibCount;
bool wa_lib_import(const char * path, tWaLibCount * count);

#endif // WA_LIBRARY_H
