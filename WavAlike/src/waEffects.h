/*
 * WavAlike - the effects: one chorus and equaliser a sound, then amplifier, delay and reverb over both.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If not, see
 * <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/waEffects.md
#ifndef WA_EFFECTS_H
#define WA_EFFECTS_H

#include <stdbool.h>
#include <stdint.h>

#include "waProgram.h"

#define WA_ROOM_LINES     (8)
#define WA_ROOM_SPREAD    (4)

typedef struct {
    float *  data;
    uint32_t mask, at;
} tWaLine;

typedef struct {                        // one sound's
    double  rate;
    float   dcIn[2], dcOut[2];
    float   low[2], high[2], lowGain, highGain;
    tWaLine line[2];
    double  sweep[2];
    float   wet;
    int     kind;                       // the last chorus that was on
} tWaStrip;

typedef struct {
    float hp[3][2], bias[2];            // three high passes: in and out
} tWaTube;

typedef struct {
    double  rate;
    tWaTube tube[2];
    float   tubeWet, drive, push;
    tWaLine echo[2];
    float   echoWet, echoIn, echoFade;
    double  echoTime[2];
    int     echoNow;
    float   dark[2], thin[2][2];
    tWaLine before, spread[WA_ROOM_SPREAD], room[WA_ROOM_LINES];
    float   damp[WA_ROOM_LINES], roomGain[WA_ROOM_LINES], roomLength[WA_ROOM_LINES], spreadLength[WA_ROOM_SPREAD];
    float   roomIn, roomWet, roomOpen, bright, loop, level;
    double  wander;
    int     roomType;
    float   dip;                        // 0 to 1, the reverb's level as it changes type
} tWaDesk;

bool wa_strip_init(tWaStrip * s, double rate);
void wa_strip_free(tWaStrip * s);
void wa_strip_clear(tWaStrip * s);
void wa_strip_run(tWaStrip * s, const tWaSound * v, float * l, float * r, int count);

bool wa_desk_init(tWaDesk * d, double rate);
void wa_desk_free(tWaDesk * d);
void wa_desk_clear(tWaDesk * d);
void wa_desk_run(tWaDesk * d, const tWaFxValues * v, float wheel, float * l, float * r, int count);

double wa_delay_time(double tempo);     // 0 to 1, in seconds
double wa_delay_tempo(double seconds);  // and back

#endif // WA_EFFECTS_H
