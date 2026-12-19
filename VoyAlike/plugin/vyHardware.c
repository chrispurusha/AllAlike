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

#include <fcntl.h>
#include <pthread.h>
#include <stdatomic.h>
#include <sys/time.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/file.h>
#include <unistd.h>

#include <CoreMIDI/CoreMIDI.h>

#include "prefs.h"
#include "synthlibMidi.h"
#include "vyHardware.h"
#include "vyPrefs.h"
#include "vyVoyager.h"

static MIDIClientRef gClient = 0;
static MIDIPortRef   gPort   = 0;

// notes §1: the port chosen in Voyager > MIDI Port, by its name
const char * vy_hardware_port_name(void) {
    static char name[128];

    snprintf(name, sizeof(name), "%s", prefs_get_string(VY_PREF_HW_PORT, "Voyager"));
    return name;
}

void vy_hardware_set_port_name(const char * name) {
    prefs_set_string(VY_PREF_HW_PORT, name);
}

int vy_hardware_ports(char names[][VY_HARDWARE_PORT_NAME], int max) {
    int found = 0;

    for (ItemCount i = 0; (i < MIDIGetNumberOfDestinations()) && (found < max); i++) {
        CFStringRef name = NULL;

        if ((MIDIObjectGetStringProperty(MIDIGetDestination(i), kMIDIPropertyDisplayName, &name) == noErr) && (name != NULL)) {
            found += CFStringGetCString(name, names[found], VY_HARDWARE_PORT_NAME, kCFStringEncodingUTF8) ? 1 : 0;
            CFRelease(name);
        }
    }

    return found;
}

// The first destination (or source) whose name contains the chosen port's
static MIDIEndpointRef find_endpoint(bool source) {
    const char * want  = vy_hardware_port_name();
    ItemCount    count = source ? MIDIGetNumberOfSources() : MIDIGetNumberOfDestinations();

    for (ItemCount i = 0; i < count; i++) {
        MIDIEndpointRef endpoint = source ? MIDIGetSource(i) : MIDIGetDestination(i);
        CFStringRef     name     = NULL;
        char            text[256];

        if ((MIDIObjectGetStringProperty(endpoint, kMIDIPropertyDisplayName, &name) != noErr) || (name == NULL)) {
            continue;
        }
        bool            found    = CFStringGetCString(name, text, sizeof(text), kCFStringEncodingUTF8) && (strcasestr(text, want) != NULL);

        CFRelease(name);

        if (found) {
            return endpoint;
        }
    }

    return 0;
}

static MIDIEndpointRef find_instrument(void) {
    return find_endpoint(false);
}

// notes §3
bool vy_hardware_claim(int * lock) {
    char path[1100];

    if (*lock >= 0) {
        return true;
    }
    snprintf(path, sizeof(path), "%s", vy_presets_path());
    snprintf(strrchr(path, '/') + 1, 32, "hardware.lock");
    vy_presets_make_folder();
    *lock = open(path, O_RDWR | O_CREAT, 0644);

    if ((*lock >= 0) && (flock(*lock, LOCK_EX | LOCK_NB) == 0)) {
        return true;
    }

    if (*lock >= 0) {
        close(*lock);
    }
    *lock = -1;
    return false;
}

void vy_hardware_release(int * lock) {
    if (*lock >= 0) {
        close(*lock);      // the lock goes with the descriptor
        *lock = -1;
    }
}

tVyHardwareResult vy_hardware_send(const uint8_t * data, uint32_t length) {
    if (gPort == 0) {
        if (  (MIDIClientCreate(CFSTR("VoyAlike"), NULL, NULL, &gClient) != noErr)
           || (MIDIOutputPortCreate(gClient, CFSTR("to Voyager"), &gPort) != noErr)) {
            gPort = 0;
            return eVyHardwareNoMidi;
        }
        synthlib_midi_set_out_port(gPort);
    }
    MIDIEndpointRef dest = find_instrument();

    if (dest == 0) {
        return eVyHardwareNotFound;
    }
    return synthlib_midi_send_to(data, length, dest) ? eVyHardwareSent : eVyHardwareNoMidi;
}

// notes §2: bytes 5-6 are the address (bank, program; 7F 00 the edit buffer), the checksum the sum of bytes 1-134
static tVyHardwareResult send_addressed(uint8_t dump[VY_DUMP_LENGTH], uint8_t bank, uint8_t program) {
    int sum = 0;
    int i   = 0;

    dump[5]                  = bank;
    dump[6]                  = program;

    for (i = 1; i < (VY_DUMP_LENGTH - 2); i++) {
        sum += dump[i];
    }

    dump[VY_DUMP_LENGTH - 2] = (uint8_t)(sum & 0x7F);
    return vy_hardware_send(dump, VY_DUMP_LENGTH);
}

tVyHardwareResult vy_hardware_send_to_edit_buffer(uint8_t dump[VY_DUMP_LENGTH]) {
    // notes §2: always the edit buffer, whatever slot the dump came from - a slot number would store it to flash
    return send_addressed(dump, 0x7F, 0x00);
}

tVyHardwareResult vy_hardware_store_to_slot(uint8_t dump[VY_DUMP_LENGTH], int number) {
    int sound = number - 1;      // the display's P001 is sound 0, bank 0 program 0

    if ((number < 1) || (number > VY_HARDWARE_LAST_STORE_SLOT)) {
        return eVyHardwareBadSlot;
    }
    return send_addressed(dump, (uint8_t)(sound / 128), (uint8_t)(sound % 128));
}

// ---- Backup - notes §4 ---------------------------------------------------------------------------------------

#define BACKUP_REPLY_TIMEOUT_S    (0.25)    // a reply comes within about 20 ms; a slot that never answers is empty
#define BACKUP_PAUSE_US           (30000)   // after each reply, as Pulse2Alike's tools/p2dump paces it

static MIDIPortRef     gInPort;
static MIDIEndpointRef gInSource;
static pthread_mutex_t gReplyLock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  gReplyCond = PTHREAD_COND_INITIALIZER;
static uint8_t         gSysEx[VY_DUMP_LENGTH + 16];
static size_t          gSysExLen;
static uint8_t         gReply[VY_DUMP_LENGTH];
static uint8_t         gPanel[VY_VOYAGER_PANEL_LENGTH];
static bool            gPanelReady;
static bool            gReplyReady;
static uint8_t         gBackup[VY_PATCH_SLOTS][VY_DUMP_LENGTH];
static bool            gBackupHave[VY_PATCH_SLOTS];
static _Atomic int     gBackupAsked, gBackupFound;
static _Atomic bool    gBackupRunning, gBackupFinished, gBackupCancel;
static pthread_t       gBackupThread;

static void sysex_byte(uint8_t b) {
    if (gSysExLen < sizeof(gSysEx)) {
        gSysEx[gSysExLen++] = b;
    }
}

// A dump arrived whole: a Panel Dump answers vy_hardware_panel_request(), a sound dump the backup thread
static void sysex_done(void) {
    if (vy_voyager_is_panel(gSysEx, gSysExLen)) {
        pthread_mutex_lock(&gReplyLock);
        memcpy(gPanel, gSysEx, VY_VOYAGER_PANEL_LENGTH);
        gPanelReady = true;
        pthread_mutex_unlock(&gReplyLock);
        gSysExLen   = 0;
        return;
    }
    double values[kVyParamCount];
    char   name[VY_SOUND_NAME_LENGTH + 1];

    if ((gSysExLen == VY_DUMP_LENGTH) && vy_patch_from_syx(gSysEx, gSysExLen, values, name)) {
        pthread_mutex_lock(&gReplyLock);
        memcpy(gReply, gSysEx, VY_DUMP_LENGTH);
        gReplyReady = true;
        pthread_cond_signal(&gReplyCond);
        pthread_mutex_unlock(&gReplyLock);
    }
    gSysExLen = 0;
}

// notes §4: MIDI 1.0 SysEx arrives as SysEx7 packets, up to six bytes each, F0 and F7 left out
static void receive(const MIDIEventList * list, void * refCon) {
    const MIDIEventPacket * packet = &list->packet[0];

    (void)refCon;

    for (UInt32 i = 0; i < list->numPackets; i++) {
        for (UInt32 w = 0; (w + 1) < packet->wordCount; w++) {
            UInt32  word0    = packet->words[w];
            UInt32  word1    = packet->words[w + 1];

            if ((word0 >> 28) != 0x3) {
                continue;
            }
            int     status   = (int)((word0 >> 20) & 0xF);
            int     count    = (int)((word0 >> 16) & 0xF);
            uint8_t bytes[6] = {(uint8_t)(word0 >> 8), (uint8_t)word0, (uint8_t)(word1 >> 24), (uint8_t)(word1 >> 16), (uint8_t)(word1 >> 8), (uint8_t)word1};

            if ((status == 0) || (status == 1)) {      // complete in one, or the start
                gSysExLen = 0;
                sysex_byte(0xF0);
            }

            for (int k = 0; (k < count) && (k < 6); k++) {
                sysex_byte(bytes[k] & 0x7F);
            }

            if ((status == 0) || (status == 3)) {      // complete in one, or the end
                sysex_byte(0xF7);
                sysex_done();
            }
            w++;
        }

        packet = MIDIEventPacketNext(packet);
    }
}

static bool wait_reply(int number, uint8_t dump[VY_DUMP_LENGTH]) {
    struct timeval  now;
    struct timespec until;
    bool            got;

    gettimeofday(&now, NULL);
    until.tv_sec  = now.tv_sec;
    until.tv_nsec = (now.tv_usec * 1000L) + (long)(BACKUP_REPLY_TIMEOUT_S * 1e9);
    until.tv_sec += until.tv_nsec / 1000000000L;
    until.tv_nsec = until.tv_nsec % 1000000000L;
    pthread_mutex_lock(&gReplyLock);

    while (!gReplyReady) {
        if (pthread_cond_timedwait(&gReplyCond, &gReplyLock, &until) != 0) {
            break;
        }
    }
    got           = gReplyReady && ((((gReply[5] << 7) | gReply[6]) + 1) == number);
    memcpy(dump, gReply, VY_DUMP_LENGTH);
    gReplyReady   = false;
    pthread_mutex_unlock(&gReplyLock);
    return got;
}

static void * backup_thread(void * unused) {
    (void)unused;

    for (int n = 1; (n <= VY_PATCH_SLOTS) && !atomic_load(&gBackupCancel); n++) {
        uint8_t request[8] = {0xF0, 0x3E, 0x16, 0x7F, 0x00, (uint8_t)((n - 1) >> 7), (uint8_t)((n - 1) & 0x7F), 0xF7};

        pthread_mutex_lock(&gReplyLock);
        gReplyReady        = false;
        pthread_mutex_unlock(&gReplyLock);

        if (vy_hardware_send(request, sizeof(request)) != eVyHardwareSent) {
            break;
        }
        gBackupHave[n - 1] = wait_reply(n, gBackup[n - 1]);

        if (gBackupHave[n - 1]) {
            atomic_fetch_add(&gBackupFound, 1);
            usleep(BACKUP_PAUSE_US);
        }
        atomic_store(&gBackupAsked, n);
    }

    MIDIPortDisconnectSource(gInPort, gInSource);
    atomic_store(&gBackupFinished, true);
    return NULL;
}

tVyHardwareResult vy_hardware_backup_start(void) {
    uint8_t           probe[1] = {0xFE};                    // active sensing: opens the output side, harmless
    tVyHardwareResult result;

    if (atomic_load(&gBackupRunning)) {
        return eVyHardwareBusy;
    }
    result    = vy_hardware_send(probe, 1);

    if (result != eVyHardwareSent) {
        return result;
    }
    gInSource = find_endpoint(true);

    if (gInSource == 0) {
        return eVyHardwareNotFound;
    }

    if (  (gInPort == 0)
       && (MIDIInputPortCreateWithProtocol(gClient, CFSTR("from Voyager"), kMIDIProtocol_1_0, &gInPort,
                                           ^ (const MIDIEventList * list, void * refCon) {
        receive(list, refCon);
    }) != noErr)) {
        gInPort = 0;
        return eVyHardwareNoMidi;
    }

    if (MIDIPortConnectSource(gInPort, gInSource, NULL) != noErr) {
        return eVyHardwareNoMidi;
    }
    memset(gBackupHave, 0, sizeof(gBackupHave));
    atomic_store(&gBackupAsked, 0);
    atomic_store(&gBackupFound, 0);
    atomic_store(&gBackupCancel, false);
    atomic_store(&gBackupFinished, false);
    atomic_store(&gBackupRunning, true);

    if (pthread_create(&gBackupThread, NULL, backup_thread, NULL) != 0) {
        atomic_store(&gBackupRunning, false);
        MIDIPortDisconnectSource(gInPort, gInSource);
        return eVyHardwareNoMidi;
    }
    return eVyHardwareSent;
}

bool vy_hardware_backup_poll(int * asked, int * found) {
    *asked = atomic_load(&gBackupAsked);
    *found = atomic_load(&gBackupFound);
    return atomic_load(&gBackupFinished);
}

void vy_hardware_backup_cancel(void) {
    atomic_store(&gBackupCancel, true);
}

int vy_hardware_backup_take(uint8_t dumps[VY_PATCH_SLOTS][VY_DUMP_LENGTH]) {
    int found = 0;

    if (!atomic_load(&gBackupRunning)) {
        return 0;
    }
    pthread_join(gBackupThread, NULL);
    atomic_store(&gBackupRunning, false);

    if (atomic_load(&gBackupCancel) || (atomic_load(&gBackupAsked) < VY_PATCH_SLOTS)) {
        return 0;
    }

    for (int n = 1; n <= VY_PATCH_SLOTS; n++) {
        if (gBackupHave[n - 1]) {
            memcpy(dumps[n - 1], gBackup[n - 1], VY_DUMP_LENGTH);
            found++;
        } else {
            vy_patch_init_dump(n, dumps[n - 1]);
        }
    }

    return found;
}

// ---- the Voyager's panel - notes §5 ----------------------------------------------------------------------------

static tVyHardwareResult listen(void) {
    MIDIEndpointRef source = find_endpoint(true);

    if (source == 0) {
        return eVyHardwareNotFound;
    }

    if (  (gInPort == 0)
       && (MIDIInputPortCreateWithProtocol(gClient, CFSTR("from Voyager"), kMIDIProtocol_1_0, &gInPort,
                                           ^ (const MIDIEventList * list, void * refCon) {
        receive(list, refCon);
    }) != noErr)) {
        gInPort = 0;
        return eVyHardwareNoMidi;
    }

    if (source != gInSource) {
        if (gInSource != 0) {
            MIDIPortDisconnectSource(gInPort, gInSource);
        }

        if (MIDIPortConnectSource(gInPort, source, NULL) != noErr) {
            gInSource = 0;
            return eVyHardwareNoMidi;
        }
        gInSource = source;
    }
    return eVyHardwareSent;
}

tVyHardwareResult vy_hardware_panel_request(void) {
    static const uint8_t kRequest[6] = {0xF0, 0x04, 0x01, 0x00, 0x05, 0xF7};
    uint8_t              probe[1]    = {0xFE};   // active sensing: opens the output side, harmless
    tVyHardwareResult    result      = vy_hardware_send(probe, 1);

    if (result == eVyHardwareSent) {
        result = listen();
    }

    if (result == eVyHardwareSent) {
        pthread_mutex_lock(&gReplyLock);
        gPanelReady = false;
        pthread_mutex_unlock(&gReplyLock);
        result      = vy_hardware_send(kRequest, sizeof(kRequest));
    }
    return result;
}

bool vy_hardware_panel_poll(uint8_t panel[VY_VOYAGER_PANEL_LENGTH]) {
    bool ready;

    pthread_mutex_lock(&gReplyLock);
    ready       = gPanelReady;

    if (ready) {
        memcpy(panel, gPanel, VY_VOYAGER_PANEL_LENGTH);
    }
    gPanelReady = false;
    pthread_mutex_unlock(&gReplyLock);
    return ready;
}

tVyHardwareResult vy_hardware_send_panel(const uint8_t panel[VY_VOYAGER_PANEL_LENGTH]) {
    return vy_hardware_send(panel, VY_VOYAGER_PANEL_LENGTH);
}
