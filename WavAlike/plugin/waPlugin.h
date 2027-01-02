/*
 * WavAlike - what the plug-in's halves share.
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
#ifndef WA_PLUGIN_H
#define WA_PLUGIN_H

#include "waParams.h"
#include "synthlibLevels.h"
#include "synthlibPlugin.h"
#include "synthlibPresets.h"

#define WA_CANVAS_W    (880.0)
#define WA_CANVAS_H    (520.0)

const tSlpDesc * wa_bank(void * user, int index, const char ** name); // NULL past the last
const tSlpDesc * wa_programs(void * inst);                            // the bank shown
int wa_program_bank(void * inst);
int wa_program_slot(void * inst, const tSlpDesc * list);              // 1-based, 0 none; NULL the bank shown
void wa_set_program_slot(void * inst, const tSlpDesc * list, int slot);
void wa_before_load(void * inst);                                     // the main thread, around a program's values
void wa_after_load(void * inst);
tSlLevels * wa_levels(void * inst);
int wa_focus(void * inst);                                       // the slot the editor shows
void wa_set_focus(void * inst, int slot);
void wa_play_key(void * inst, int note, double velocity);        // the panel's; 0 lets it go
bool wa_key_down(void * inst, int note);
float wa_lfo_now(void * inst, int slot, int lfo);                // -1 to 1
void wa_panic(void * inst);

void * wa_editor_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height);

#endif // WA_PLUGIN_H
