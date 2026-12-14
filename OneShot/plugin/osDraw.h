/*
 * OneShot - the editor panel.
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
// Notes: Docs/code-notes/osDraw.md - "// notes §k" refers there.

#ifndef __OS_DRAW_H__
#define __OS_DRAW_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "osSample.h"

#define OS_CANVAS_W    (860.0)   // notes §8
#define OS_CANVAS_H    (584.0)

// notes §1: what the panel asks of the plug-in instance it shows
// notes §14: each for one layer, 0..OS_LAYERS-1
typedef struct {
    bool (*load)(void * user, int layer, const char * path, char * error, size_t errorLength); // a sample chosen
    const tOsSample * (*sample)(void * user, int layer);                                       // the one loaded, or NULL; main thread
    const char * (*path)(void * user, int layer);                                              // its path, kept even when the file could not be read
    void (*audition)(void * user, int layer, bool stack);                                      // at its root key: that layer alone, or every layer the key reaches
    void (*reset)(void * user, int layer);                                                     // every control to its default, through the host
    void (*clear)(void * user, int layer);                                                     // notes §15: back to empty; its settings kept
    bool (*oversampling)(void * user);                                                         // notes §16: the whole instance's, not a layer's
    void (*setOversampling)(void * user, bool on);
    bool (*tails)(void * user);                                                                // osPlugin notes §12: the whole instance's
    void (*setTails)(void * user, bool on);
    bool (*savePreset)(void * user, const char * path, char * error, size_t errorLength);      // osPreset notes
    bool (*loadPreset)(void * user, const char * path, char * error, size_t errorLength);      // every layer; false only when unreadable
} tOsSampleHost;

void os_draw_init(void);                              // SynthLib's panel (synthlibPanelUi), with OneShot's part added
int os_draw_layer(void);                              // the tab shown
void os_draw_set_mouse(double x, double y);

void os_draw_set_host(const tOsSampleHost * host);    // static storage
void os_draw_set_user(void * user);

void os_draw_open_sample(void);                       // the file browser
void os_draw_step_sample(int direction);              // notes §2: the previous or next sample in its folder
void os_draw_audition(bool stack);                    // the tab's layer alone, or the stack
void os_draw_reset_controls(void);                    // after a confirm
void os_draw_save_preset(void);                       // the file browser; the whole instance
void os_draw_load_preset(void);
bool os_draw_oversampling(void);                      // notes §16: Controls > Oversample Saturation 2x
void os_draw_set_oversampling(bool on);
bool os_draw_tails(void);                             // osPlugin notes §12: Controls > Tails
void os_draw_set_tails(bool on);

#endif // __OS_DRAW_H__
