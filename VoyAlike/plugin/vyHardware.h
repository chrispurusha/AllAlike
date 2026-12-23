/*
 * VoyAlike - the sound, sent to the instrument's edit buffer over USB MIDI.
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
// Notes: Docs/code-notes/vyHardware.md - "// notes §k" refers there.

#ifndef __VY_HARDWARE_H__
#define __VY_HARDWARE_H__

#include "hardwareLink.h"
#include "vyPatch.h"

void vy_hardware_init(void);    // notes §1: the instrument's port, for SynthLib's hardwareLink

// notes §5: the Voyager's Panel Dump (its sound as it plays now) asked for, and polled for until it has come;
// a Panel Dump sent replaces that sound and writes nothing to its memory
tHardwareResult vy_hardware_panel_request(void);
bool vy_hardware_panel_poll(uint8_t panel[149]);
tHardwareResult vy_hardware_send_panel(const uint8_t panel[149]);

#endif // __VY_HARDWARE_H__
