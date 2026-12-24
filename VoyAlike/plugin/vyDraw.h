/*
 * VoyAlike - the editor panel.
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
// Notes: Docs/code-notes/vyDraw.md - "// notes §k" refers there.

#ifndef __P2_DRAW_H__
#define __P2_DRAW_H__

#include <stdbool.h>
#include <stdint.h>

#include "envelopeView.h"
#include "presetPanel.h"
#include "synthlibTap.h"
#include "synthlibPanelUi.h"

typedef tSynthLibControl   tVyControl; // the tables are SynthLib's panel's
typedef tSynthLibSection   tVySection;
typedef tSynthLibPage      tVyPage;
#define VY_CANVAS_W    (780.0)
#define VY_CANVAS_H    (320.0)

void vy_draw_set_mouse(double x, double y);

// notes §4: what the patch bar and its menus (SynthLib's presetPanel) ask of the plug-in, and what the instrument's own menu does
typedef struct {
    tPresetPanelHost sound;
    void (*edit)(void * user, uint32_t paramId, double normalized);
    int (*send)(void * user);                                     // notes §8: to the instrument's edit buffer
} tVyPatchHost;

void vy_draw_set_host(const tVyPatchHost * host); // static storage
typedef bool (*tVyDialDisplay)(uint32_t paramId, const double * values, int32_t * step, char * text, size_t len);
typedef bool (*tVyUnitText)(uint32_t paramId, const double * values, char * text, size_t len);
void vy_draw_init(const tVyPage * pages, uint32_t pageCount, tVyUnitText units, tVyDialDisplay display);
void vy_draw_set_clip(bool on);
void vy_draw_set_taps(const tSynthLibTap * voices, const tSynthLibTap * output); // notes §20: the meters and the oscilloscope

bool vy_draw_pad_press(void * user, double x, double y);                         // notes §21: the touch pad, on the TOUCH page
bool vy_draw_pad_held(void);
void vy_draw_rest(void * user, char * upper, char * lower, size_t len);
bool vy_draw_clip(void);
void vy_draw_pad_drag(void * user, double x, double y);
void vy_draw_pad_release(void);
void vy_draw_send_to_hardware(void);
void vy_draw_set_link_busy(bool busy);        // notes §8: Link on, the instrument another instance's
void vy_draw_set_link_missing(bool missing);
void vy_draw_hardware_problem(int result);    // a tVyHardwareResult that is not eVyHardwareSent
double vy_draw_value(uint32_t paramId);
void vy_draw_edit(uint32_t paramId, double normalized);

#endif // __P2_DRAW_H__
