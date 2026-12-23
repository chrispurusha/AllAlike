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
void z1_draw_read_hardware(void);                                                // Presets > Read from Hardware
void z1_draw_read_tick(void);                                                    // from the panel's sync
void z1_draw_set_mouse(double x, double y);
bool z1_draw_pad_press(void * user, double x, double y);                         // z1Params notes §27: the X-Y pad on the CONTROL page
bool z1_draw_pad_held(void);
void z1_draw_pad_drag(void * user, double x, double y);
void z1_draw_pad_release(void * user);

// the front panel's
void z1_draw_pad_move(void * user, double x, double y, bool letGo);
void z1_draw_step_preset(int way);                                               // as Prev and Next
void z1_draw_load_number(int number);
void z1_draw_rest(char * label, char * name, size_t len);                        // "A012*" and the sound's name
void z1_draw_play_key(void * user, int note, double velocity);
double z1_draw_tempo(void);

// notes §9: Singles and presets, and what the menus do with them. The host does the work on the sound.
typedef struct {
    // a Single chosen: from a file (path, its index there) or a preset (path "", preset 1..Z1_PRESETS)
    void (*load)(void * user, const uint8_t * single, const char * path, int index, int preset);
    bool (*save)(void * user, const char * path);              // the sound as it is now; false if not written
    bool (*storePreset)(void * user, int number);              // the same, into a preset
    void (*init)(void * user);                                 // every sound parameter to its default
    const char * (*name)(void * user);
    void (*rename)(void * user, const char * name);            // notes §10: an edited name, on commit
    void (*playKey)(void * user, int note, double velocity);   // the front panel's keys; velocity 0 lets go
    double (*tempo)(void * user);
} tZ1PatchHost;

void z1_draw_set_host(const tZ1PatchHost * host);     // static storage
void z1_draw_set_user(void * user);
void z1_draw_set_patch(const char * path, int index); // this instance's file and its place in it; "" none
void z1_draw_set_preset(int number, bool edited);     // shown as A012, A012* once edited; 0 none

void z1_draw_open_patch(void);
bool z1_draw_has_patch_file(void);        // a file of one Single, which Save may overwrite
void z1_draw_save_patch(bool chooseFile); // false: over the current file, after a confirm
void z1_draw_init_patch(void);
void z1_draw_rename(void);                // the File menu: edit the name, as a press on it does
int z1_draw_preset(void);
void z1_draw_load_preset_browser(void);   // notes §11: SynthLib's bank browser, A-D of 128
void z1_draw_store_preset_browser(void);
void z1_draw_store_preset(int number);    // 0: back to the preset it came from; confirmed first
void z1_draw_compare(void);
void z1_draw_revert_preset(void);
void z1_draw_import_presets(bool folder); // notes §12: all 512, after a confirm
void z1_draw_export_presets(void);

#endif // __TI_DRAW_H__
