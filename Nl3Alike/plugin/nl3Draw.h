/*
 * Nl3Alike - the editor panel.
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
// Notes: Docs/code-notes/nl3Draw.md - "// notes §k" refers there.

#ifndef __TI_DRAW_H__
#define __TI_DRAW_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "envelopeView.h"
#include "presetPanel.h"
#include "synthlibTap.h"
#include "synthlibPanelUi.h"

typedef tSynthLibControl   tNl3Control; // the tables are SynthLib's panel's
typedef tSynthLibSection   tNl3Section;
typedef tSynthLibPage      tNl3Page;

#define NL3_CANVAS_W    (780.0)
#define NL3_CANVAS_H    (560.0)   // four rows of controls under the tabs

// notes §8: a plug-in may show a dial at another position than its own value, and with its own text (a linked
// control following the one it is linked to). values[] are every parameter as the panel holds them, normalized.
// Returns false to draw the control as usual.
typedef bool (*tNl3DialDisplay)(uint32_t paramId, const double * values, int32_t * step, char * text, size_t len);
// a dial's value in its unit
typedef bool (*tNl3UnitText)(uint32_t paramId, const double * values, char * text, size_t len);
void nl3_draw_init(const tNl3Page * pages, uint32_t pageCount, tNl3UnitText units, tNl3DialDisplay display);
void nl3_draw_set_clip(bool on);
void nl3_draw_set_link_busy(bool busy);                                           // Link on, but another instance has the instrument
void nl3_draw_set_taps(const tSynthLibTap * voices, const tSynthLibTap * output); // notes §20: the meters and the oscilloscope
void nl3_draw_set_mouse(double x, double y);

// notes §9: Singles and presets, and what the menus do with them. The host does the work on the sound.
typedef struct {
    tPresetPanelHost sound;                                    // SynthLib's presetPanel: files, presets and the name
    void (*playKey)(void * user, int note, double velocity);   // the front panel's keys; velocity 0 lets go
    void (*panic)(void * user);
    double (*tempo)(void * user);
} tNl3PatchHost;

void nl3_draw_set_host(const tNl3PatchHost * host);    // static storage


// for the front panel
void nl3_draw_step_sort(void);
const char * nl3_draw_category(void);
void nl3_draw_play_key(void * user, int note, double velocity);
void nl3_draw_panic(void * user);
double nl3_draw_tempo(void);

#endif // __TI_DRAW_H__
