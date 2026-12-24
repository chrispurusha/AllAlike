/*
 * Pulse2Alike - the editor panel.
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
// Notes: Docs/code-notes/p2Draw.md - "// notes §k" refers there.

#ifndef __P2_DRAW_H__
#define __P2_DRAW_H__

#include <stdbool.h>
#include <stdint.h>

#include "envelopeView.h"
#include "presetPanel.h"
#include "synthlibTap.h"
#include "synthlibPanelUi.h"

typedef tSynthLibControl   tP2Control; // the tables are SynthLib's panel's
typedef tSynthLibSection   tP2Section;
typedef tSynthLibPage      tP2Page;
#define P2_CANVAS_W    (780.0)
#define P2_CANVAS_H    (320.0)

void p2_draw_set_mouse(double x, double y);

// notes §4: what the patch bar and its menus (SynthLib's presetPanel) ask of the plug-in, and what the instrument's own menu does
typedef struct {
    tPresetPanelHost sound;
    void (*edit)(void * user, uint32_t paramId, double normalized);
    int (*send)(void * user);                                     // notes §8: to the instrument's edit buffer
    int (*backup)(void * user);                                   // notes §11: a tP2HardwareResult
    void (*cancelBackup)(void * user);
    int (*storeToHardware)(void * user, int number);              // notes §13: one flash write; a tP2HardwareResult
} tP2PatchHost;

void p2_draw_set_host(const tP2PatchHost * host); // static storage
typedef bool (*tP2DialDisplay)(uint32_t paramId, const double * values, int32_t * step, char * text, size_t len);
typedef bool (*tP2UnitText)(uint32_t paramId, const double * values, char * text, size_t len);
void p2_draw_init(const tP2Page * pages, uint32_t pageCount, tP2UnitText units, tP2DialDisplay display);
void p2_draw_set_clip(bool on);
void p2_draw_set_taps(const tSynthLibTap * voices, const tSynthLibTap * output); // notes §20: the meters and the oscilloscope

uint8_t p2_draw_preset_class(int number);                                        // notes §4: 0 up
const char * p2_draw_class_name(int kind);
int p2_draw_class_count(void);
const char * p2_draw_step_text(int field, int value); // notes §7: a step's event, time or glide
void p2_draw_backup(void);                            // notes §11: Backup Pulse 2 to Presets, after a confirm
void p2_draw_cancel_backup(void);
bool p2_draw_backing_up(void);
void p2_draw_set_backup(bool running, int asked, int found);
void p2_draw_backup_done(int found, bool stored); // found 0: cancelled
void p2_draw_send_to_hardware(void);
void p2_draw_store_to_hardware_browser(void);     // notes §13: Store Sound to Pulse 2 Slot - choose, then confirm
void p2_draw_set_link_busy(bool busy);            // notes §8: Link on, the instrument another instance's
void p2_draw_set_link_missing(bool missing);
void p2_draw_hardware_problem(int result);        // a tP2HardwareResult that is not eP2HardwareSent
double p2_draw_value(uint32_t paramId);
void p2_draw_edit(uint32_t paramId, double normalized);

#endif // __P2_DRAW_H__
