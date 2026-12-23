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
#include "synthlibTap.h"
#include "synthlibPanelUi.h"

typedef tSynthLibControl   tP2Control; // the tables are SynthLib's panel's
typedef tSynthLibSection   tP2Section;
typedef tSynthLibPage      tP2Page;
#define P2_CANVAS_W    (780.0)
#define P2_CANVAS_H    (320.0)

void p2_draw_set_mouse(double x, double y);

// notes §4: patches, and what the menus do with them (notes §5). The host does the work on the sound.
typedef struct {
    void (*load)(void * user, const char * path);                 // a .syx chosen (Open, Prev/Next, by number)
    bool (*save)(void * user, const char * path);                 // the sound as it is now; false if not written
    void (*init)(void * user);                                    // every sound parameter to its default
    void (*edit)(void * user, uint32_t paramId, double normalized);
    const char * (*name)(void * user);                            // the sound's name, as shown
    void (*rename)(void * user, const char * name);               // notes §6: an edited name, on commit
    int (*send)(void * user);                                     // notes §8: to the instrument's edit buffer
    void (*loadPreset)(void * user, int number);                  // notes §4: P001..P500 from the presets file
    bool (*storePreset)(void * user, int number);                 // the sound as it is now; false if not written
    int (*preset)(void * user);                                   // the preset the sound came from, 0 none
    int (*backup)(void * user);                                   // notes §11: a tP2HardwareResult
    void (*cancelBackup)(void * user);
    int (*storeToHardware)(void * user, int number);              // notes §13: one flash write; a tP2HardwareResult
} tP2PatchHost;

void p2_draw_set_host(const tP2PatchHost * host); // static storage
void p2_draw_set_user(void * user);
typedef bool (*tP2DialDisplay)(uint32_t paramId, const double * values, int32_t * step, char * text, size_t len);
typedef bool (*tP2UnitText)(uint32_t paramId, const double * values, char * text, size_t len);
void p2_draw_init(const tP2Page * pages, uint32_t pageCount, tP2UnitText units, tP2DialDisplay display);
void p2_draw_set_clip(bool on);
void p2_draw_set_taps(const tSynthLibTap * voices, const tSynthLibTap * output); // notes §20: the meters and the oscilloscope
void p2_draw_set_patch(const char * path);                                       // the file loaded now, for the label; no '/' = a title
void p2_draw_set_preset(int number, bool edited);                                // notes §4: shown as P012, P012* once edited; 0 none

void p2_draw_open_patch(void);
void p2_draw_store_preset(int number);            // 0: back to the preset it came from; both confirm first
void p2_draw_revert_preset(void);
int p2_draw_preset(void);
bool p2_draw_preset_edited(void);
void p2_draw_load_preset(int number);
const char * p2_draw_name(void);                          // the sound's, as it is now
int p2_draw_preset_class(int number);                     // notes §4: 0 up
const char * p2_draw_class_name(int kind);
int p2_draw_class_count(void);
const char * p2_draw_step_text(int field, int value); // notes §7: a step's event, time or glide
void p2_draw_backup(void);                            // notes §11: Backup Pulse 2 to Presets, after a confirm
void p2_draw_cancel_backup(void);
bool p2_draw_backing_up(void);
void p2_draw_set_backup(bool running, int asked, int found);
void p2_draw_backup_done(int found, bool stored); // found 0: cancelled
void p2_draw_load_preset_browser(void);           // notes §4: SynthLib's bank browser, as the siblings pick a slot
void p2_draw_store_preset_browser(void);
void p2_draw_import_presets(bool folder);         // notes §10: all 500, after a confirm
void p2_draw_export_presets(bool folder);
bool p2_draw_has_patch_file(void);
void p2_draw_save_patch(bool chooseFile);     // false: over the current file, after a confirm
void p2_draw_init_patch(void);
void p2_draw_rename(void);                    // the File menu: edit the name, as a press on it does
void p2_draw_send_to_hardware(void);
void p2_draw_store_to_hardware_browser(void); // notes §13: Store Sound to Pulse 2 Slot - choose, then confirm
void p2_draw_set_link_busy(bool busy);        // notes §8: Link on, the instrument another instance's
void p2_draw_hardware_problem(int result);    // a tP2HardwareResult that is not eP2HardwareSent
double p2_draw_value(uint32_t paramId);
void p2_draw_edit(uint32_t paramId, double normalized);

#endif // __P2_DRAW_H__
