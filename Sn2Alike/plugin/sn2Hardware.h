/*
 * Sn2Alike - the link to a Supernova II: its messages, over SynthLib's hardwareLink.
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
// Notes: Docs/code-notes/sn2Hardware.md - "// notes §k" refers there.

#ifndef __SN2_HARDWARE_H__
#define __SN2_HARDWARE_H__

#include "hardwareLink.h"
#include "sn2Patch.h"

void sn2_hardware_init(void);    // the instrument's messages, for SynthLib's hardwareLink

#endif // __SN2_HARDWARE_H__
