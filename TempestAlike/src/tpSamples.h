/*
 * TempestAlike - Oscillators 3 and 4's samples: numbered files of the user's own.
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
// Notes: Docs/code-notes/tpSamples.md - "// notes §k" refers there.

#ifndef TP_SAMPLES_H
#define TP_SAMPLES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define TP_SAMPLES    (465)   // 0 is Off
#define TP_WAVES      (367)   // single cycles from here on
#define TP_NOISES     (10)    // the first ones: loops, and only 4, 6 and 8 can be tuned - notes §2

typedef struct {              // notes §1
    float * data;
    int64_t frames;
    double  rate;
    bool    looped;
    bool    ours;              // a stand-in, made here: not the instrument's - notes §3
    bool    elsewhere;         // from the other folder - notes §5
    char    name[32];          // a file's, without its number
} tTpSample;

void tps_open(void);                                                 // reads the folder on a thread of its own; again for what is new in it
void tps_data_folder(const char * name, char * out, size_t len);     // a folder in the plug-in's own, by name
void tps_folder(char * out, size_t len);
void tps_set_other(const char * path);                               // notes §5: a second folder, only ever read; "" for none. tps_open() next
void tps_other(char * out, size_t len);
const tTpSample * tps_sample(int number);                            // NULL: no file. Any thread
int tps_found(void);                                                 // files, not stand-ins
int tps_ours(void);                                                  // stand-ins in use
void tps_name(int number, char * out, size_t len);
bool tps_mine(int number);                                           // it plays a file in the plug-in's own folder
bool tps_use(int number, const char * path, char * why, size_t len); // notes §4: a copy of this file from now on; false: why not
bool tps_take_out(int number, char * why, size_t len);               // notes §4: back to the stand-in, or nothing
void tps_wait(void);                                                 // for the tests

#endif // TP_SAMPLES_H
