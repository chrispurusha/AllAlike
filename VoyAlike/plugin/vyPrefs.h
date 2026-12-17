/*
 * VoyAlike - the plug-in's settings file.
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
// Notes: Docs/code-notes/vyPrefs.md - "// notes §k" refers there.

#ifndef __P2_PREFS_H__
#define __P2_PREFS_H__

#define VY_PREF_HW_CHANNEL    "voyagerChannel"   // 1-16, vyPlugin notes §46
#define VY_PREF_HW_PORT       "voyagerPort"      // vyHardware notes §1

#include "synthlibTypes.h"
#include "utilsGraphics.h"

void vy_prefs_init(void);    // notes §1: once per process; SynthLib's panel restores the drag mode and look

#endif // __P2_PREFS_H__
