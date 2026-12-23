/*
 * Pulse2Alike - the link to a Pulse 2: its messages and its backup, over SynthLib's hardwareLink.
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

#include <pthread.h>
#include <stdatomic.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

#include "p2Hardware.h"

static const tHardwareLinkDesc kLink = {
    .client      = "Pulse2Alike",
    .presetsPath = p2_presets_path,
    .defaultPort = "Pulse",    // notes §1: matched anywhere in the port's name, any case
    .partOfName  = true,
};

void p2_hardware_init(void) {
    hardware_link_init(&kLink);
}

// notes §2: bytes 5-6 are the address (bank, program; 7F 00 the edit buffer), the checksum the sum of bytes 1-134
static tHardwareResult send_addressed(uint8_t dump[P2_DUMP_LENGTH], uint8_t bank, uint8_t program) {
    int sum = 0;
    int i   = 0;

    dump[5]                  = bank;
    dump[6]                  = program;

    for (i = 1; i < (P2_DUMP_LENGTH - 2); i++) {
        sum += dump[i];
    }

    dump[P2_DUMP_LENGTH - 2] = (uint8_t)(sum & 0x7F);
    return hardware_link_send(dump, P2_DUMP_LENGTH);
}

tHardwareResult p2_hardware_send_to_edit_buffer(uint8_t dump[P2_DUMP_LENGTH]) {
    // notes §2: always the edit buffer, whatever slot the dump came from - a slot number would store it to flash
    return send_addressed(dump, 0x7F, 0x00);
}

tHardwareResult p2_hardware_store_to_slot(uint8_t dump[P2_DUMP_LENGTH], int number) {
    int sound = number - 1;      // the display's P001 is sound 0, bank 0 program 0

    if ((number < 1) || (number > P2_HARDWARE_LAST_STORE_SLOT)) {
        return eHardwareBadSlot;
    }
    return send_addressed(dump, (uint8_t)(sound / 128), (uint8_t)(sound % 128));
}

// ---- Backup - notes §4 ---------------------------------------------------------------------------------------

#define BACKUP_REPLY_TIMEOUT_S    (0.25)    // a reply comes within about 20 ms; a slot that never answers is empty
#define BACKUP_PAUSE_US           (30000)   // after each reply, as tools/p2dump paces it

static pthread_mutex_t gReplyLock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  gReplyCond = PTHREAD_COND_INITIALIZER;
static uint8_t         gReply[P2_DUMP_LENGTH];
static bool            gReplyReady;
static uint8_t         gBackup[P2_PATCH_SLOTS][P2_DUMP_LENGTH];
static bool            gBackupHave[P2_PATCH_SLOTS];
static _Atomic int     gBackupAsked, gBackupFound;
static _Atomic bool    gBackupRunning, gBackupFinished, gBackupCancel;
static pthread_t       gBackupThread;

// A sound dump arrived whole: the backup thread is waiting for it
static void take_message(const uint8_t * m, size_t length) {
    double values[kP2ParamCount];
    char   name[P2_SOUND_NAME_LENGTH + 1];

    if ((length == P2_DUMP_LENGTH) && p2_patch_from_syx(m, length, values, name)) {
        pthread_mutex_lock(&gReplyLock);
        memcpy(gReply, m, P2_DUMP_LENGTH);
        gReplyReady = true;
        pthread_cond_signal(&gReplyCond);
        pthread_mutex_unlock(&gReplyLock);
    }
}

static bool wait_reply(int number, uint8_t dump[P2_DUMP_LENGTH]) {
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
    memcpy(dump, gReply, P2_DUMP_LENGTH);
    gReplyReady   = false;
    pthread_mutex_unlock(&gReplyLock);
    return got;
}

static void * backup_thread(void * unused) {
    (void)unused;

    for (int n = 1; (n <= P2_PATCH_SLOTS) && !atomic_load(&gBackupCancel); n++) {
        uint8_t request[8] = {0xF0, 0x3E, 0x16, 0x7F, 0x00, (uint8_t)((n - 1) >> 7), (uint8_t)((n - 1) & 0x7F), 0xF7};

        pthread_mutex_lock(&gReplyLock);
        gReplyReady        = false;
        pthread_mutex_unlock(&gReplyLock);

        if (hardware_link_send(request, sizeof(request)) != eHardwareSent) {
            break;
        }
        gBackupHave[n - 1] = wait_reply(n, gBackup[n - 1]);

        if (gBackupHave[n - 1]) {
            atomic_fetch_add(&gBackupFound, 1);
            usleep(BACKUP_PAUSE_US);
        }
        atomic_store(&gBackupAsked, n);
    }

    atomic_store(&gBackupFinished, true);
    return NULL;
}

tHardwareResult p2_hardware_backup_start(void) {
    if (atomic_load(&gBackupRunning)) {
        return eHardwareBusy;
    }

    if (hardware_link_port_index() < 0) {
        return eHardwareNotFound;
    }
    tHardwareResult result = hardware_link_listen(take_message);

    if (result != eHardwareSent) {
        return result;
    }
    memset(gBackupHave, 0, sizeof(gBackupHave));
    atomic_store(&gBackupAsked, 0);
    atomic_store(&gBackupFound, 0);
    atomic_store(&gBackupCancel, false);
    atomic_store(&gBackupFinished, false);
    atomic_store(&gBackupRunning, true);

    if (pthread_create(&gBackupThread, NULL, backup_thread, NULL) != 0) {
        atomic_store(&gBackupRunning, false);
        (void)hardware_link_listen(NULL);
        return eHardwareNoMidi;
    }
    return eHardwareSent;
}

bool p2_hardware_backup_poll(int * asked, int * found) {
    *asked = atomic_load(&gBackupAsked);
    *found = atomic_load(&gBackupFound);
    return atomic_load(&gBackupFinished);
}

void p2_hardware_backup_cancel(void) {
    atomic_store(&gBackupCancel, true);
}

int p2_hardware_backup_take(uint8_t dumps[P2_PATCH_SLOTS][P2_DUMP_LENGTH]) {
    int found = 0;

    if (!atomic_load(&gBackupRunning)) {
        return 0;
    }
    pthread_join(gBackupThread, NULL);
    (void)hardware_link_listen(NULL);
    atomic_store(&gBackupRunning, false);

    if (atomic_load(&gBackupCancel) || (atomic_load(&gBackupAsked) < P2_PATCH_SLOTS)) {
        return 0;
    }

    for (int n = 1; n <= P2_PATCH_SLOTS; n++) {
        if (gBackupHave[n - 1]) {
            memcpy(dumps[n - 1], gBackup[n - 1], P2_DUMP_LENGTH);
            found++;
        } else {
            p2_patch_init_dump(n, dumps[n - 1]);
        }
    }

    return found;
}
