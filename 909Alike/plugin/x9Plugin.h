/*
 * 909Alike - the plug-in: its parameters, shared by the plug-in and its panel.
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
// Notes: Docs/code-notes/x9Plugin.md - "// notes §k" refers there.

#ifndef X9_PLUGIN_H
#define X9_PLUGIN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "synthlibPlugin.h"

enum {   // new ones at the end: a saved project names them by number
    kBdTune,
    kBdAttack,
    kBdDecay,
    kBdLevel,
    kBdPan,
    kSdTune,
    kSdTone,
    kSdSnappy,
    kSdLevel,
    kSdPan,
    kLtTune,
    kLtDecay,
    kLtLevel,
    kLtPan,
    kMtTune,
    kMtDecay,
    kMtLevel,
    kMtPan,
    kHtTune,
    kHtDecay,
    kHtLevel,
    kHtPan,
    kRsLevel,
    kRsPan,
    kCpLevel,
    kCpPan,
    kChDecay,
    kChLevel,
    kChPan,
    kOhDecay,
    kOhLevel,
    kOhPan,
    kCrTune,
    kCrLevel,
    kCrPan,
    kRdTune,
    kRdLevel,
    kRdPan,
    kAccent,
    kVolume,
    kBdOut,
    kSdOut,
    kLtOut,
    kMtOut,
    kHtOut,
    kRsOut,
    kCpOut,
    kChOut,
    kOhOut,
    kCrOut,
    kRdOut,
    kHeadroom,
    kSampleSets,
    kParamCount
};

#define X9_CANVAS_W    (1220.0)
#define X9_CANVAS_H    (470.0)

bool x9_dial_text(uint32_t id, double normalized, char * out, size_t len);   // notes §2
void * x9_editor_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height);

#endif // X9_PLUGIN_H
