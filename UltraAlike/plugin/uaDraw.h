/*
 * UltraAlike - the editor panel.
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
// Notes: Docs/code-notes/uaDraw.md - "// notes §k" refers there.

#ifndef __UA_DRAW_H__
#define __UA_DRAW_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "samplerSample.h"
#include "emuBank.h"
#include "synthlibPanelUi.h"

#define UA_CANVAS_W    (860.0)   // notes §8
#define UA_CANVAS_H    (540.0)

// notes §22: a page of sections, one tab each; SynthLib's panel lays out the shown one
typedef struct {
    const char *             title;
    const tSynthLibSection * sections;
    uint32_t                 count;
} tUaPage;

// notes §1: what the panel asks of the plug-in instance it shows
// notes §14: each for one layer, 0..UA_LAYERS-1
typedef struct {
    bool (*load)(void * user, int layer, const char * path, char * error, size_t errorLength); // a sample chosen
    const tSamplerSample * (*sample)(void * user, int layer);                                  // the one loaded, or NULL; main thread
    const char * (*path)(void * user, int layer);                                              // its path, kept even when the file could not be read
    void (*audition)(void * user, int layer, bool stack);                                      // at its root key: that layer alone, or every layer the key reaches
    void (*reset)(void * user, int layer);                                                     // every control to its default, through the host
    void (*clear)(void * user, int layer);                                                     // notes §15: back to empty; its settings kept
    bool (*oversampling)(void * user);                                                         // notes §16: the whole instance's, not a layer's
    void (*setOversampling)(void * user, bool on);
    bool (*tails)(void * user);                                                                // uaPlugin notes §21: the whole instance's
    void (*setTails)(void * user, bool on);
    bool (*stepPreset)(void * user, int layer, int direction);                                 // notes §18: false unless it plays a bank
    bool (*presetText)(void * user, int layer, char * out, size_t size);                       // the bank preset it plays, if it does
    const tEmuPreset * (*bankPreset)(void * user, int layer);                                  // notes §23: its zones, or NULL; main thread
    void (*struck)(void * user, int layer, uint8_t * note, uint8_t * velocity);                // notes §23: the last note it played, C1 at 100 before any
    double (*playhead)(void * user, int layer);                                                // notes §25: the sample alone, frames as played, -1 none
    double (*bankPlayhead)(void * user, int layer, const tEmuSample * sample);                 // notes §25: that bank sample's newest note, -1 none
} tUaSampleHost;

void ua_draw_init(void);                              // SynthLib's panel (synthlibPanelUi), with UltraAlike's part added
void ua_draw_set_pages(const tUaPage * pages, uint32_t count);
int ua_draw_layer(void);                              // the tab shown
void ua_draw_set_mouse(double x, double y);

void ua_draw_set_host(const tUaSampleHost * host);    // static storage
void ua_draw_set_user(void * user);

void ua_draw_open_sample(void);                       // the file browser
void ua_draw_step_sample(int direction);              // notes §2: the previous or next sample in its folder
void ua_draw_audition(bool stack);                    // the tab's layer alone, or the stack
void ua_draw_reset_controls(void);                    // after a confirm
bool ua_draw_oversampling(void);                      // notes §16: Controls > Oversample Saturation 2x
void ua_draw_set_oversampling(bool on);
bool ua_draw_tails(void);                             // uaPlugin notes §21: Controls > Tails
void ua_draw_set_tails(bool on);

#endif // __UA_DRAW_H__
