/*
 * ProphAlike - the link to a Korg Prophecy: its messages, over SynthLib's hardwareLink.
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
// Notes: Docs/code-notes/prophHardware.md - "// notes §k" refers there.

#ifndef __PROPH_HARDWARE_H__
#define __PROPH_HARDWARE_H__

#include "hardwareLink.h"
#include "prophPatch.h"

void proph_hardware_init(void);    // the instrument's messages, for SynthLib's hardwareLink

// notes §5: CC In - true with the instrument's program once its panel has been edited and has settled
bool proph_hardware_follow(uint8_t device, bool on, uint8_t single[PROPH_SINGLE_LENGTH]);

#endif // __PROPH_HARDWARE_H__
