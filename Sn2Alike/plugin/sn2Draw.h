/*
 * Sn2Alike - the editor panel.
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
// Notes: Docs/code-notes/sn2Draw.md - "// notes §k" refers there.

#ifndef __TI_DRAW_H__
#define __TI_DRAW_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "envelopeView.h"
#include "presetPanel.h"
#include "synthlibTap.h"
#include "synthlibPanelUi.h"

typedef tSynthLibControl   tSn2Control; // the tables are SynthLib's panel's
typedef tSynthLibSection   tSn2Section;
typedef tSynthLibPage      tSn2Page;
#define SN2_CANVAS_W    (780.0)
#define SN2_CANVAS_H    (560.0)   // four rows of controls under the tabs, as Nl3Alike

// notes §8: a plug-in may show a dial at another position than its own value, and with its own text (a linked
// control following the one it is linked to). values[] are every parameter as the panel holds them, normalized.
// Returns false to draw the control as usual.
typedef bool (*tSn2DialDisplay)(uint32_t paramId, const double * values, int32_t * step, char * text, size_t len);
// a dial's value in its unit
typedef bool (*tSn2UnitText)(uint32_t paramId, const double * values, char * text, size_t len);
void sn2_draw_init(const tSn2Page * pages, uint32_t pageCount, tSn2UnitText units, tSn2DialDisplay display);
void sn2_draw_set_clip(bool on);
void sn2_draw_set_taps(const tSynthLibTap * voices, const tSynthLibTap * output); // notes §18: the meters and the oscilloscope
void sn2_draw_set_link_busy(bool busy);                                           // Link on, the instrument another instance's
void sn2_draw_set_mouse(double x, double y);

// notes §9: Singles and presets, and what the menus do with them. The host does the work on the sound.
typedef struct {
    tPresetPanelHost sound;                                    // SynthLib's presetPanel: files, presets and the name
} tSn2PatchHost;

void sn2_draw_set_host(const tSn2PatchHost * host);    // static storage


// for the front panel, sn2FrontPanel.c
bool sn2_draw_clip(void);
void sn2_draw_rest(void * user, char * upper, char * lower, size_t len);

#endif // __TI_DRAW_H__
