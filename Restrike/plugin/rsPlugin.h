/*
 * Restrike - what the panel asks of an instance.
 *
 * Copyright (C) 2027 Chris Turner <chris_purusha@icloud.com>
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

#ifndef RS_PLUGIN_H
#define RS_PLUGIN_H

#include "synthlibLevels.h"
#include "rsParams.h"

#define RS_PATH         (1024)
#define RS_KIT_EXT      ".restrike"
#define RS_SOUND_EXT    ".rsound"

typedef enum {
    eRsNone = 0,
    eRsFactory,
    eRsLearned
} tRsKind;

typedef struct {
    tRsKind  kind;
    tRsModel model;              // its name too
    float    off;                // a learned one: dB from its recording
    char     path[RS_PATH];      // that recording
} tRsSlotView;

typedef struct {
    bool  on;                    // something is being learned
    int   pad, side;
    float done;                  // 0..1
    int   waiting;               // after it
    char  name[RS_NAME];
} tRsLearning;

// Main thread, all of these. side: 0 sound A, 1 sound B
void rs_inst_strike(void * inst, int pad);
uint32_t rs_inst_hits(void * inst, int pad);                                     // counts up
void rs_inst_view(void * inst, int pad, int side, tRsSlotView * out);
void rs_inst_factory(void * inst, int pad, int side, int sound);                 // -1: none
void rs_inst_learn(void * inst, int pad, int side, const char * path);           // queued: notes §3
void rs_inst_learning(void * inst, tRsLearning * out);
void rs_inst_stop_learning(void * inst);
bool rs_inst_failure(void * inst, char * out, size_t len);                       // once each
void rs_inst_original(void * inst, const char * path);                           // plays the recording
void rs_inst_kit(void * inst, int kit);
bool rs_inst_save_kit(void * inst, const char * path);
bool rs_inst_open_kit(void * inst, const char * path, char * error, size_t len);
bool rs_inst_save_sound(void * inst, int pad, int side, const char * path);
bool rs_inst_open_sound(void * inst, int pad, int side, const char * path, char * error, size_t len);
int rs_inst_shown(void * inst);                                                  // the pad on the panel
void rs_inst_show(void * inst, int pad);
const char * rs_inst_kit_name(void * inst);
tSlLevels * rs_inst_levels(void * inst);

#endif
