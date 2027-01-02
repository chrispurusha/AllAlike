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

#include "samplerSample.h"
#include "meterView.h"

#define OS_CANVAS_W    (860.0)   // notes §8
#define OS_CANVAS_H    (718.0)

// notes §1: what the panel asks of the plug-in instance it shows
// notes §14: each for one layer, 0..OS_LAYERS-1
typedef struct {
    bool (*load)(void * user, int layer, const char * path, char * error, size_t errorLength); // a sample chosen
    const tSamplerSample * (*sample)(void * user, int layer);                                  // the one loaded, or NULL; main thread
    const char * (*path)(void * user, int layer);                                              // its path, kept even when the file could not be read
    void (*audition)(void * user, int layer, bool stack);                                      // at its root key: that layer alone, or every layer the key reaches
    void (*auditionWhenMade)(void * user, int layer);                                          // the stack, once a preset's made layers are made
    void (*reset)(void * user, int layer);                                                     // every control to its default, through the host
    void (*init)(void * user);                                                                 // osPlugin notes §24: the whole instance as new
    void (*clear)(void * user, int layer);                                                     // notes §15: back to empty; its settings kept
    bool (*oversampling)(void * user);                                                         // notes §16: the whole instance's, not a layer's
    void (*setOversampling)(void * user, bool on);
    const char * (*wavePath)(void * user, int layer);                                          // osPlugin notes §19: a Body layer's Drive wave, "" for none
    bool (*loadWave)(void * user, int layer, const char * path, char * error, size_t errorLength);
    bool (*minimumPhase)(void * user);                                                         // osPlugin notes §18
    void (*setMinimumPhase)(void * user, bool on);
    bool (*tails)(void * user);                                                                // osPlugin notes §12: the whole instance's
    void (*setTails)(void * user, bool on);
    void (*presetPath)(void * user, char * out, size_t len);                                   // notes §22: the instance's, saved with the project
    void (*setPresetPath)(void * user, const char * path);
    bool (*making)(void * user, int layer);                                                    // osPlugin notes §23: its Body or Drum sample is being made
    int (*tab)(void * user);                                                                   // notes §28: the tab shown: a layer, or OS_LAYERS for Global
    void (*setTab)(void * user, int tab);
    bool (*savePreset)(void * user, const char * path, char * error, size_t errorLength);      // osPreset notes
    bool (*loadPreset)(void * user, const char * path, char * error, size_t errorLength);      // every layer; false only when unreadable
    double (*playhead)(void * user, int layer);                                                // samplerVoice notes §15: frames as played, -1 none
    void (*preview)(void * user, const char * path);                                           // osPlugin notes §28: a file as it is; NULL stops
    bool (*previewing)(void * user);
    bool (*previewFailed)(void * user);
    bool (*browsing)(void * user);                                                             // osBrowse notes §1: the browser is in the page's place
    void (*setBrowsing)(void * user, bool on);
} tOsSampleHost;

void os_draw_init(void);                              // SynthLib's panel (synthlibPanelUi), with OneShot's part added
int os_draw_layer(void);                              // the tab shown
void os_draw_set_mouse(double x, double y);

// osDraw notes §33: files dropped on the panel, from the system or the browser in it; tSynthLibPanel's calls
bool os_draw_drop_over(void * user, double x, double y, bool inside);
bool os_draw_drop(void * user, double x, double y, const char *const * paths, int count);
bool os_draw_browsing(void);

void os_draw_set_host(const tOsSampleHost * host);    // static storage
void os_draw_set_user(void * user);

void os_draw_open_sample(void);                               // the file browser
void os_draw_step_sample(int direction);                      // notes §2: the previous or next sample in its folder
void os_draw_set_levels(tSynthLibLevels * levels, bool clip); // notes §29: what leaves the plug-in, for the scope and meters
void os_draw_init_preset(void);                               // notes §31: asks first
void os_draw_audition(bool stack);                            // the tab's layer alone, or the stack
void os_draw_reset_controls(void);                            // after a confirm
void os_draw_save_preset(void);                               // the file browser; the whole instance
void os_draw_load_preset(void);
void os_draw_step_preset(int direction);                      // notes §21: the previous or next preset in its folder
bool os_draw_oversampling(void);                              // notes §16: Controls > Oversample Saturation 2x
void os_draw_set_oversampling(bool on);
bool os_draw_minimum_phase(void);                             // notes §25: Controls > Minimum Phase Oversampling
void os_draw_set_minimum_phase(bool on);
bool os_draw_tails(void);                                     // osPlugin notes §12: Controls > Tails
void os_draw_set_tails(bool on);

#endif // __OS_DRAW_H__
