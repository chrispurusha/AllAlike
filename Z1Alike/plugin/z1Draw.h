/*
 * Z1Alike - the editor panel.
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
// Notes: Docs/code-notes/z1Draw.md - "// notes §k" refers there.

#ifndef __TI_DRAW_H__
#define __TI_DRAW_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "envelopeView.h"
#include "presetPanel.h"
#include "synthlibTap.h"
#include "synthlibPanelUi.h"

typedef tSynthLibControl   tZ1Control; // the tables are SynthLib's panel's
typedef tSynthLibSection   tZ1Section;
typedef tSynthLibPage      tZ1Page;
#define Z1_CANVAS_W    (860.0)   // z1Draw notes §19: fourteen controls a row, as OneShot and UltraAlike
#define Z1_CANVAS_H    (612.0)

// notes §8: a plug-in may show a dial at another position than its own value, and with its own text (a linked
// control following the one it is linked to). values[] are every parameter as the panel holds them, normalized.
// Returns false to draw the control as usual.
typedef bool (*tZ1DialDisplay)(uint32_t paramId, const double * values, int32_t * step, char * text, size_t len);
typedef bool (*tZ1UnitText)(uint32_t paramId, const double * values, char * text, size_t len);   // a dial's value in its unit
void z1_draw_init(const tZ1Page * pages, uint32_t pageCount, tZ1UnitText units, tZ1DialDisplay display);
void z1_draw_set_clip(bool on);
void z1_draw_set_taps(const tSynthLibTap * voices, const tSynthLibTap * output); // notes §18: the meters and the oscilloscope
void z1_draw_set_link_busy(bool busy);                                           // Link on, the instrument another instance's
void z1_draw_set_mouse(double x, double y);
bool z1_draw_pad_press(void * user, double x, double y);                         // z1Params notes §27: the X-Y pad on the CONTROL page
bool z1_draw_pad_held(void);
void z1_draw_pad_drag(void * user, double x, double y);
void z1_draw_pad_release(void * user);

// the front panel's
void z1_draw_pad_move(void * user, double x, double y, bool letGo);
void z1_draw_play_key(void * user, int note, double velocity);
double z1_draw_tempo(void);

// z1FrontPanel notes §4: the whole panel in a wide window, one instance's choice, given every sync
void z1_draw_set_whole(bool whole);
void z1_draw_toggle_whole(void);     // the Controls menu's

// notes §9: Singles and presets, and what the menus do with them. The host does the work on the sound.
typedef struct {
    tPresetPanelHost sound;                                    // SynthLib's presetPanel: files, presets and the name
    void (*playKey)(void * user, int note, double velocity);   // the front panel's keys; velocity 0 lets go
    double (*tempo)(void * user);
    void (*showWhole)(void * user, bool whole);
} tZ1PatchHost;

void z1_draw_set_host(const tZ1PatchHost * host);     // static storage


#endif // __TI_DRAW_H__
