/*
 * ProphAlike - the editor panel.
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
// Notes: Docs/code-notes/prophDraw.md - "// notes §k" refers there.

#ifndef __TI_DRAW_H__
#define __TI_DRAW_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "envelopeView.h"
#include "presetPanel.h"
#include "synthlibTap.h"
#include "synthlibPanelUi.h"

typedef tSynthLibControl   tProphControl; // the tables are SynthLib's panel's
typedef tSynthLibSection   tProphSection;
typedef tSynthLibPage      tProphPage;
#define PROPH_CANVAS_W    (860.0)   // prophDraw notes §19: fourteen controls a row, as OneShot and UltraAlike
#define PROPH_CANVAS_H    (612.0)

// notes §8: a plug-in may show a dial at another position than its own value, and with its own text (a linked
// control following the one it is linked to). values[] are every parameter as the panel holds them, normalized.
// Returns false to draw the control as usual.
typedef bool (*tProphDialDisplay)(uint32_t paramId, const double * values, int32_t * step, char * text, size_t len);
typedef bool (*tProphUnitText)(uint32_t paramId, const double * values, char * text, size_t len);   // a dial's value in its unit
void proph_draw_init(const tProphPage * pages, uint32_t pageCount, tProphUnitText units, tProphDialDisplay display);
void proph_draw_set_clip(bool on);
void proph_draw_set_taps(const tSynthLibTap * voices, const tSynthLibTap * output); // notes §18: the meters and the oscilloscope
void proph_draw_set_link_busy(bool busy);                                           // Link on, the instrument another instance's
void proph_draw_set_mouse(double x, double y);

// notes §9: Singles and presets, and what the menus do with them. The host does the work on the sound.
typedef struct {
    tPresetPanelHost sound;                                    // SynthLib's presetPanel: files, presets and the name
    void (*playKey)(void * user, int note, double velocity);   // the front panel's keys; velocity 0 lets go
    double (*tempo)(void * user);                              // the host's, beats a minute
} tProphPatchHost;

void proph_draw_set_host(const tProphPatchHost * host);  // static storage


// for the front panel
void proph_draw_step_category(int direction);                             // to the next of the same Program Category
void proph_draw_play_key(void * user, int note, double velocity);
double proph_draw_tempo(void);

#endif // __TI_DRAW_H__
