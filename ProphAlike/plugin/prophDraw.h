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
void proph_draw_read_hardware(void);                                                // Presets > Read from Hardware
void proph_draw_read_tick(void);                                                    // from the panel's sync
void proph_draw_set_mouse(double x, double y);

// notes §9: Singles and presets, and what the menus do with them. The host does the work on the sound.
typedef struct {
    // a Single chosen: from a file (path, its index there) or a preset (path "", preset 1..PROPH_PRESETS)
    void (*load)(void * user, const uint8_t * single, const char * path, int index, int preset);
    bool (*save)(void * user, const char * path);              // the sound as it is now; false if not written
    bool (*storePreset)(void * user, int number);              // the same, into a preset
    void (*init)(void * user);                                 // every sound parameter to its default
    const char * (*name)(void * user);
    void (*rename)(void * user, const char * name);            // notes §10: an edited name, on commit
    void (*playKey)(void * user, int note, double velocity);   // the front panel's keys; velocity 0 lets go
    double (*tempo)(void * user);                              // the host's, beats a minute
} tProphPatchHost;

void proph_draw_set_host(const tProphPatchHost * host);  // static storage
void proph_draw_set_user(void * user);
void proph_draw_set_patch(const char * path, int index); // this instance's file and its place in it; "" none
void proph_draw_set_preset(int number, bool edited);     // shown as A012, A012* once edited; 0 none

void proph_draw_open_patch(void);
bool proph_draw_has_patch_file(void);        // a file of one Single, which Save may overwrite
void proph_draw_save_patch(bool chooseFile); // false: over the current file, after a confirm
void proph_draw_init_patch(void);
void proph_draw_rename(void);                // the File menu: edit the name, as a press on it does
int proph_draw_preset(void);
void proph_draw_load_preset_browser(void);   // notes §11: SynthLib's bank browser, A, B and any added, of 64
void proph_draw_store_preset_browser(void);
void proph_draw_store_preset(int number);    // 0: back to the preset it came from; confirmed first
void proph_draw_compare(void);
void proph_draw_revert_preset(void);
void proph_draw_import_presets(bool folder); // notes §12: all 512, after a confirm
void proph_draw_export_presets(void);

// for the front panel
void proph_draw_step_preset(int direction);
void proph_draw_step_category(int direction);                             // to the next of the same Program Category
void proph_draw_load_number(int number);
void proph_draw_rest(void * user, char * label, char * name, size_t len); // "A012", NULL to leave it, and the sound's name
void proph_draw_play_key(void * user, int note, double velocity);
double proph_draw_tempo(void);

#endif // __TI_DRAW_H__
