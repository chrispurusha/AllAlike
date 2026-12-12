/*
 * TiAlike - the editor panel.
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
// Notes: Docs/code-notes/tiDraw.md - "// notes §k" refers there.

#ifndef __TI_DRAW_H__
#define __TI_DRAW_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "envelopeView.h"
#include "synthlibTap.h"
#define TI_CANVAS_W    (810.0)   // notes §16: wide enough for each oscillator's table buttons beside its Wave
#define TI_CANVAS_H    (440.0)

typedef enum {
    eTiControlDial = 0,
    eTiControlChoice,       // a button that opens a list of its values
    eTiControlTableStep     // notes §16: Prev above Next through the user wavetable's folder; paramId is the Wave
} tTiControlKind;

typedef struct {
    uint32_t            paramId;
    const char *        label;
    tTiControlKind      kind;
    int32_t             steps;    // plain range is 0..steps for a dial, entries - 1 for a choice
    double              plainMin;
    const char *const * names;    // a choice's entries
} tTiControl;

typedef struct {
    uint32_t            paramId;
    uint32_t            modelParam;
    const char *const * tables;   // its list in place of the control's own, once the model reads a table
} tTiTableNames;

typedef struct {
    const char *       title;
    double             colour[3];
    const tTiControl * controls;
    uint32_t           count;
    const tEnvelope *  envelope;    // notes §22: drawn in columns at the section's start; NULL for none
} tTiSection;

typedef struct {
    const char *       title;
    const tTiSection * sections;
    uint32_t           count;
} tTiPage;

// What a click or drag asked for: one parameter, its new normalized value.
typedef struct {
    uint32_t paramId;
    double   normalized;
    uint32_t paramId2;      // an envelope's point moves two; UINT32_MAX when not
    double   normalized2;
} tTiEdit;

void ti_draw_init(void);
void ti_draw_set_pages(const tTiPage * pages, uint32_t count);
void ti_draw_set_value(uint32_t paramId, double normalized);
void ti_draw_set_default(uint32_t paramId, double normalized);   // notes §17: a double-click goes back to it

// notes §8: a plug-in may show a dial at another position than its own value, and with its own text (a linked
// control following the one it is linked to). values[] are every parameter as the panel holds them, normalized.
// Returns false to draw the control as usual.
typedef bool (*tTiDialDisplay)(uint32_t paramId, const double * values, int32_t * step, char * text, size_t len);
void ti_draw_set_display(tTiDialDisplay display);
// a dial's value in its unit
typedef bool (*tTiUnitText)(uint32_t paramId, const double * values, char * text, size_t len);
void ti_draw_set_units(tTiUnitText units);
void ti_draw_set_clip(bool on);
void ti_draw_set_taps(const tSynthLibTap * voices, const tSynthLibTap * output);   // notes §23: the meters and the oscilloscope
void ti_draw_set_mouse(double x, double y);
void ti_draw_frame(int pixelWidth, int pixelHeight);
bool ti_draw_menu_active(void);

// A press: opens a list control's menu, takes a choice from an open one (edit->paramId is UINT32_MAX when
// nothing was set), or grabs a dial (*grabbed, and the pointer is then held while dragBy moves it).
bool ti_draw_press(double x, double y, tTiEdit * edit, bool * grabbed);
bool ti_draw_drag_by(double dx, double dy, tTiEdit * edit);
bool ti_draw_drag_to(double x, double y, tTiEdit * edit); // Rotary: the pointer's own position
void ti_draw_release(double x, double y, tTiEdit * edit);
bool ti_draw_keeps_pointer(void);                         // notes §22: an envelope's point is held   // a menu choice is taken here
bool ti_draw_key(int glfwKey, unsigned int codepoint, bool isRepeat);
void ti_draw_scroll(double dy);

// notes §9: Singles and presets, and what the menus do with them. The host does the work on the sound.
typedef struct {
    // a Single chosen: from a file (path, its index there) or a preset (path "", preset 1..TI_PRESETS)
    void (*load)(void * user, const uint8_t * single, const char * path, int index, int preset);
    bool (*save)(void * user, const char * path);               // the sound as it is now; false if not written
    bool (*storePreset)(void * user, int number);               // the same, into a preset
    void (*init)(void * user);                                  // every sound parameter to its default
    const char * (*name)(void * user);
    void (*rename)(void * user, const char * name);             // notes §10: an edited name, on commit
    bool (*loadTable)(void * user, int osc, const char * path); // notes §16: a user wavetable for Osc 1 (0) or 2 (1)
    const char * (*tableName)(void * user, int osc);            // "" none loaded
    const char * (*tablePath)(void * user, int osc);
} tTiPatchHost;

void ti_draw_set_host(const tTiPatchHost * host);     // static storage
void ti_draw_set_user(void * user);
void ti_draw_set_patch(const char * path, int index); // this instance's file and its place in it; "" none
void ti_draw_set_preset(int number, bool edited);     // shown as A012, A012* once edited; 0 none

void ti_draw_open_patch(void);
bool ti_draw_has_patch_file(void);                  // a file of one Single, which Save may overwrite
void ti_draw_save_patch(bool chooseFile);           // false: over the current file, after a confirm
void ti_draw_init_patch(void);
int ti_draw_preset(void);
void ti_draw_load_preset_browser(void);             // notes §11: SynthLib's bank browser, A-D of 128
void ti_draw_store_preset_browser(void);
void ti_draw_store_preset(int number);              // 0: back to the preset it came from; confirmed first
void ti_draw_revert_preset(void);
void ti_draw_import_presets(bool folder);           // notes §12: all 512, after a confirm
void ti_draw_export_presets(void);
void ti_draw_read_hardware(bool all);               // notes §14: A-D, or every bank A-W; then the import's confirm
void ti_draw_write_hardware(int bank);              // notes §14: a RAM bank 1-4 from the presets, after a confirm
void ti_draw_transfer_tick(void);
void ti_draw_load_table(int osc);                   // notes §16: a file browser; the file's folder is then the one
void ti_draw_step_table(int osc, int direction);    // the next (+1) or previous (-1) table file in that folder, wrapping                   // on the editor's frame

#endif // __TI_DRAW_H__
