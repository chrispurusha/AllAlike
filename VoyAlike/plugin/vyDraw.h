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
#include "synthlibTap.h"
#include "synthlibPanelUi.h"

typedef tSynthLibControl   tVyControl; // the tables are SynthLib's panel's
typedef tSynthLibSection   tVySection;
typedef tSynthLibPage      tVyPage;
#define VY_CANVAS_W    (780.0)
#define VY_CANVAS_H    (320.0)

void vy_draw_set_mouse(double x, double y);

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
    int (*backup)(void * user);                                   // notes §11: a tVyHardwareResult
    void (*cancelBackup)(void * user);
    int (*storeToHardware)(void * user, int number);              // notes §13: one flash write; a tVyHardwareResult
} tVyPatchHost;

void vy_draw_set_host(const tVyPatchHost * host); // static storage
void vy_draw_set_user(void * user);
typedef bool (*tVyDialDisplay)(uint32_t paramId, const double * values, int32_t * step, char * text, size_t len);
typedef bool (*tVyUnitText)(uint32_t paramId, const double * values, char * text, size_t len);
void vy_draw_init(const tVyPage * pages, uint32_t pageCount, tVyUnitText units, tVyDialDisplay display);
void vy_draw_set_clip(bool on);
void vy_draw_set_taps(const tSynthLibTap * voices, const tSynthLibTap * output); // notes §20: the meters and the oscilloscope
void vy_draw_set_patch(const char * path);                                       // the file loaded now, for the label; no '/' = a title
void vy_draw_set_preset(int number, bool edited);                                // notes §4: shown as P012, P012* once edited; 0 none

void vy_draw_open_patch(void);
void vy_draw_store_preset(int number);            // 0: back to the preset it came from; both confirm first
void vy_draw_revert_preset(void);
int vy_draw_preset(void);
void vy_draw_backup(void);                        // notes §11: Backup Pulse 2 to Presets, after a confirm
void vy_draw_cancel_backup(void);
bool vy_draw_backing_up(void);
void vy_draw_set_backup(bool running, int asked, int found);
void vy_draw_backup_done(int found, bool stored); // found 0: cancelled
void vy_draw_load_preset_browser(void);           // notes §4: SynthLib's bank browser, as the siblings pick a slot
void vy_draw_store_preset_browser(void);
void vy_draw_import_presets(bool folder);         // notes §10: all 500, after a confirm
void vy_draw_export_presets(bool folder);
bool vy_draw_has_patch_file(void);
void vy_draw_save_patch(bool chooseFile);                // false: over the current file, after a confirm
void vy_draw_init_patch(void);
bool vy_draw_pad_press(void * user, double x, double y); // notes §21: the touch pad, on the TOUCH page
bool vy_draw_pad_held(void);
void vy_draw_step_preset(int direction);                 // the front panel's
void vy_draw_rest(void * user, char * upper, char * lower, size_t len);
bool vy_draw_clip(void);
void vy_draw_pad_drag(void * user, double x, double y);
void vy_draw_pad_release(void);
void vy_draw_rename(void);                    // the File menu: edit the name, as a press on it does
void vy_draw_send_to_hardware(void);
void vy_draw_store_to_hardware_browser(void); // notes §13: Store Sound to Pulse 2 Slot - choose, then confirm
void vy_draw_set_link_busy(bool busy);        // notes §8: Link on, the instrument another instance's
void vy_draw_hardware_problem(int result);    // a tVyHardwareResult that is not eVyHardwareSent
double vy_draw_value(uint32_t paramId);
void vy_draw_edit(uint32_t paramId, double normalized);

#endif // __P2_DRAW_H__
