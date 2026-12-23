/*
 * Pulse2Alike - the sound, sent to the instrument's edit buffer over USB MIDI.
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
// Notes: Docs/code-notes/p2Hardware.md - "// notes §k" refers there.

#ifndef __P2_HARDWARE_H__
#define __P2_HARDWARE_H__

#include "hardwareLink.h"
#include "p2Patch.h"

void p2_hardware_init(void);    // notes §1: the instrument's port, for SynthLib's hardwareLink

#define P2_HARDWARE_LAST_STORE_SLOT    (P2_PATCH_SLOTS - 1)   // notes §2: P500 is never written

// Readdresses the dump to the edit buffer (7F 00), fixes its checksum and sends it; never writes a slot
tHardwareResult p2_hardware_send_to_edit_buffer(uint8_t dump[P2_DUMP_LENGTH]);

// notes §2: Store Sound to Pulse 2 Slot - addresses the dump to slot P<number> (1-499), fixes its checksum and
// sends it: ONE FLASH WRITE on the instrument. P500 and anything out of range are refused, nothing sent
tHardwareResult p2_hardware_store_to_slot(uint8_t dump[P2_DUMP_LENGTH], int number);

// notes §4: Backup - every sound read from the instrument, one request at a time on a thread of its own. Only
// requests are sent: nothing on the instrument changes. The caller holds the lock throughout
tHardwareResult p2_hardware_backup_start(void);
bool p2_hardware_backup_poll(int * asked, int * found);                     // true once finished (or cancelled)
void p2_hardware_backup_cancel(void);
int p2_hardware_backup_take(uint8_t dumps[P2_PATCH_SLOTS][P2_DUMP_LENGTH]); // after the poll says finished:
                                                                            // the sounds read, INIT elsewhere
                                                                            // (0 if cancelled)

#endif // __P2_HARDWARE_H__
