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

#ifndef __P2_HARDWARE_H__
#define __P2_HARDWARE_H__

#include <stdint.h>

#include "vyPatch.h"

typedef enum {
    eVyHardwareSent,
    eVyHardwareNotFound,   // notes §1: no MIDI port by the name chosen
    eVyHardwareNoMidi,     // CoreMIDI refused the client, the port or the send
    eVyHardwareBusy,       // notes §3: another instance owns the instrument
    eVyHardwareBadSlot,    // notes §2: a store to a slot outside P001-P499 (P500 is the random-sound generator)
    eVyHardwareNoReply,    // notes §5: the Voyager did not answer a Panel Dump request
} tVyHardwareResult;

#define VY_HARDWARE_LAST_STORE_SLOT    (VY_PATCH_SLOTS - 1)   // notes §2: P500 is never written

// notes §3: one instance on the machine owns the instrument - an exclusive flock() on hardware.lock, released by
// the system if the owner goes. *lock is the instance's descriptor, -1 when it holds nothing
bool vy_hardware_claim(int * lock);
void vy_hardware_release(int * lock);

// notes §1: the MIDI port the Voyager is on, chosen by name in Voyager > MIDI Port and kept in the prefs
#define VY_HARDWARE_PORT_NAME    (64)
const char * vy_hardware_port_name(void);
void vy_hardware_set_port_name(const char * name);
int vy_hardware_ports(char names[][VY_HARDWARE_PORT_NAME], int max);   // the destinations there are now

// notes §5: the Voyager's Panel Dump (its sound as it plays now) asked for, and polled for until it has come;
// a Panel Dump sent replaces that sound and writes nothing to its memory
tVyHardwareResult vy_hardware_panel_request(void);
bool vy_hardware_panel_poll(uint8_t panel[149]);
tVyHardwareResult vy_hardware_send_panel(const uint8_t panel[149]);

// Any message, to the instrument
tVyHardwareResult vy_hardware_send(const uint8_t * data, uint32_t length);

// Readdresses the dump to the edit buffer (7F 00), fixes its checksum and sends it; never writes a slot
tVyHardwareResult vy_hardware_send_to_edit_buffer(uint8_t dump[VY_DUMP_LENGTH]);

// notes §2: Store Sound to Pulse 2 Slot - addresses the dump to slot P<number> (1-499), fixes its checksum and
// sends it: ONE FLASH WRITE on the instrument. P500 and anything out of range are refused, nothing sent
tVyHardwareResult vy_hardware_store_to_slot(uint8_t dump[VY_DUMP_LENGTH], int number);

// notes §4: Backup - every sound read from the instrument, one request at a time on a thread of its own. Only
// requests are sent: nothing on the instrument changes. The caller holds the lock throughout
tVyHardwareResult vy_hardware_backup_start(void);
bool vy_hardware_backup_poll(int * asked, int * found);                     // true once finished (or cancelled)
void vy_hardware_backup_cancel(void);
int vy_hardware_backup_take(uint8_t dumps[VY_PATCH_SLOTS][VY_DUMP_LENGTH]); // after the poll says finished:
                                                                            // the sounds read, INIT elsewhere
                                                                            // (0 if cancelled)

#endif // __P2_HARDWARE_H__
