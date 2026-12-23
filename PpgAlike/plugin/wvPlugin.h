/*
 * PpgAlike - the parameters, and what the panel asks of an instance.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If not, see
 * <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/wvPlugin.md - "// notes §k" refers there.

#ifndef WV_PLUGIN_H
#define WV_PLUGIN_H

#include "synthlibLevels.h"
#include "synthlibPresets.h"
#include "wvBanks.h"
#include "wvEngine.h"

enum {   // the engine's own settings first, by the same numbers. Ids are kept: a new one goes at the end
    kTable = eWvSettings,
    kKeyb,
    kSemi1,
    kSemi8 = kSemi1 + 7,
    kVolume,
    kTune,
    kHeadroom,
    kBleed,
    kOpen,
    kResTrim,
    kPitchBend,
    kPressure,
    kPedal,
    kProgram,
    kAntiAlias,
    kSmoothScan,
    kBank,
    kTails,
    kParamCount
};

#define WV_CANVAS_W    (880.0)
#define WV_CANVAS_H    (572.0)   // PANEL's

extern const char *const wvOffOn[2];

const char * const * wv_names(uint32_t id);                          // a list's entries, NULL for a dial
bool wv_text(uint32_t id, int value, char * out, size_t len);        // a value in its unit; false: the number is all there is
void wv_cutoff_text(int value, double open, char * out, size_t len); // open: kOpen, normalized
tSlLevels * wv_levels(void * inst);
const char * const * wv_bank_names(int * count);                     // WV_BANKS of them, count in use, NULL not asked
const tSlpDesc * wv_bank_at(int index);
int wv_bank_index(const tSlpDesc * bank);
const tSlpDesc * wv_bank(void * inst);                               // the one chosen
int wv_preset_slot(void * inst, const tSlpDesc * bank);              // 1-based, 0 none of this bank's
void wv_set_preset_slot(void * inst, const tSlpDesc * bank, int slot);
void wv_before_load(void * inst, const tSlpDesc * list);             // the main thread, around a preset's values. notes §4
void wv_after_load(void * inst, const tSlpDesc * list);
bool wv_has_rom(void);
const char * wv_rom_path(void);
bool wv_choose_rom(const char * path, const char ** why);      // for every instance, and kept in the preferences. notes §2

int wv_param_steps(uint32_t id);
void wv_play_key(void * inst, int note, double velocity);      // the front panel's; 0 lets it go. notes §5

void * wv_editor_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height);

#endif // WV_PLUGIN_H
