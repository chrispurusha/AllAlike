/*
 * TempestAlike - the plug-in: parameters, notes, presets.
 *
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/tpEditor.md - "// notes §k" refers there.

#ifndef TP_EDITOR_H
#define TP_EDITOR_H

#include "synthlibPlugin.h"

#define TP_CANVAS_W    (1280.0)
#define TP_CANVAS_H    (625.0)

void * tp_editor_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height);

#endif // TP_EDITOR_H
