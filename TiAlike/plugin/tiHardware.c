/*
 * TiAlike - the link to a Virus TI: its messages and its bank transfers, over SynthLib's hardwareLink.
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

// Notes: Docs/code-notes/tiHardware.md - "// notes §k" refers there.

#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tiHardware.h"

#define DEVICE_PORT    "Virus TI USB Plugin"   // notes §1
#define PAGE_C_AT      (266)
#define PAGE_D_AT      (394)
#define PAGE_B_AT      (137)
#define PAGE_A_AT      (9)
#define SINGLE_PART    (0x40)
#define OMNI           (0x10)

static const tHardwareLinkDesc kLink = {
    .client      = "TiAlike",
    .presetsPath = ti_presets_path,
    .defaultPort = DEVICE_PORT,    // notes §1: its own port, unless the MIDI menu chose another
    .inputPort   = DEVICE_PORT,
    .partOfName  = true,
};

void ti_hardware_init(void) {
    hardware_link_init(&kLink);
}

// notes §3: ti_patch_to_single addressed it to the edit buffer
tHardwareResult ti_hardware_send_sound(uint8_t single[TI_SINGLE_LENGTH]) {
    return hardware_link_send(single, TI_SINGLE_LENGTH);
}

// notes §3: one byte of the edit buffer
tHardwareResult ti_hardware_send_byte(int at, uint8_t value) {
    int     page  = (at >= PAGE_D_AT) ? 0x6F : ((at >= PAGE_C_AT) ? 0x6E : ((at >= PAGE_B_AT) ? 0x71 : 0x70));
    int     from  = (at >= PAGE_D_AT) ? PAGE_D_AT : ((at >= PAGE_C_AT) ? PAGE_C_AT : ((at >= PAGE_B_AT) ? PAGE_B_AT : PAGE_A_AT));
    uint8_t m[11] = {0xF0, 0x00, 0x20, 0x33, 0x01, OMNI, (uint8_t)page, SINGLE_PART, (uint8_t)(at - from), value, 0xF7};

    return hardware_link_send(m, sizeof(m));
}

// ---- whole banks - notes §4, §5 ---------------------------------------------------------------------------

#define BANKS           (23)
#define BANK_SIZE       (128)
#define BANK_REQUEST    (0x32)
#define SINGLE_DUMP     (0x10)
#define QUIET_S         (6.0)       // notes §4: no Single for this long and the bank is asked for again
#define TRIES           (3)
#define WRITE_GAP_S     (1.0)       // notes §5: a Single takes 0.9 s over this port
#define SETTLE_S        (3.0)       // after the last write, before reading back

typedef enum {
    ePhaseIdle,
    ePhaseReading,
    ePhaseWriting,
    ePhaseSettling,
    ePhaseDone,
    ePhaseFailed,
} tPhase;

static int          gLock  = -1;
static uint8_t(*gGot)[BANK_SIZE][TI_SINGLE_LENGTH];      // [bank - 1][program]
static _Atomic bool gHave[BANKS][BANK_SIZE];
static _Atomic int  gHaveCount[BANKS];

static tPhase       gPhase = ePhaseIdle;
static int          gFirst, gLast, gBank, gTries;
static double       gAskedAt, gNextWriteAt, gSettleUntil;
static int          gWriteBank, gWritten, gMismatches;
static uint8_t(*gWrite)[TI_SINGLE_LENGTH];
static char         gStatus[160];

// MIDI thread: a Single dump to a bank, kept by its bank and program bytes
static void take_message(const uint8_t * m, size_t length) {
    if ((length != TI_SINGLE_LENGTH) || (m[6] != SINGLE_DUMP) || (m[1] != 0x00) || (m[2] != 0x20) || (m[3] != 0x33)) {
        return;
    }
    int bank = m[7], program = m[8];

    if ((bank < 1) || (bank > BANKS) || (program >= BANK_SIZE) || (gGot == NULL)) {
        return;
    }
    memcpy(gGot[bank - 1][program], m, TI_SINGLE_LENGTH);

    if (!atomic_exchange(&gHave[bank - 1][program], true)) {
        atomic_fetch_add(&gHaveCount[bank - 1], 1);
    }
}

// the input, the store and the machine-wide lock a transfer needs
static tHardwareResult transfer_open(void) {
    if (gPhase != ePhaseIdle) {
        ti_hardware_transfer_stop();
    }

    if (!hardware_link_claim(&gLock)) {
        return eHardwareBusy;
    }

    if (gGot == NULL) {
        gGot = calloc(BANKS, sizeof(*gGot));
    }

    if (gGot == NULL) {
        return eHardwareNoMidi;
    }
    return hardware_link_listen(take_message);
}

static void forget_bank(int bank) {
    for (int p = 0; p < BANK_SIZE; p++) {
        atomic_store(&gHave[bank - 1][p], false);
    }

    atomic_store(&gHaveCount[bank - 1], 0);
}

static tHardwareResult ask_for_bank(int bank) {
    uint8_t m[9] = {0xF0, 0x00, 0x20, 0x33, 0x01, OMNI, BANK_REQUEST, (uint8_t)bank, 0xF7};

    gAskedAt = hardware_link_seconds();
    return hardware_link_send(m, sizeof(m));
}

static void fail(const char * why) {
    snprintf(gStatus, sizeof(gStatus), "%s", why);
    gPhase = ePhaseFailed;
}

// notes §4
tHardwareResult ti_hardware_read_start(int firstBank, int lastBank) {
    tHardwareResult r = transfer_open();

    if (r != eHardwareSent) {
        ti_hardware_transfer_stop();
        return r;
    }

    for (int b = 1; b <= BANKS; b++) {
        forget_bank(b);
    }

    gFirst = firstBank;
    gLast  = lastBank;
    gBank  = firstBank;
    gTries = 1;
    gPhase = ePhaseReading;
    snprintf(gStatus, sizeof(gStatus), "Asking for bank %c...", 'A' + gBank - 1);
    return ask_for_bank(gBank);
}

// notes §5
tHardwareResult ti_hardware_write_start(int bank, const uint8_t(*singles)[TI_SINGLE_LENGTH]) {
    if ((bank < 1) || (bank > TI_HW_RAM_BANKS)) {
        return eHardwareNotFound;   // a ROM bank: never
    }
    tHardwareResult r = transfer_open();

    if (r != eHardwareSent) {
        ti_hardware_transfer_stop();
        return r;
    }

    if ((gWrite == NULL) && ((gWrite = malloc(BANK_SIZE * TI_SINGLE_LENGTH)) == NULL)) {
        ti_hardware_transfer_stop();
        return eHardwareNoMidi;
    }

    for (int p = 0; p < BANK_SIZE; p++) {
        memcpy(gWrite[p], singles[p], TI_SINGLE_LENGTH);
        ti_patch_address(gWrite[p], ((bank - 1) * BANK_SIZE) + p + 1);
    }

    gWriteBank   = bank;
    gWritten     = 0;
    gMismatches  = 0;
    gNextWriteAt = hardware_link_seconds();
    gPhase       = ePhaseWriting;
    snprintf(gStatus, sizeof(gStatus), "Writing bank %c...", 'A' + bank - 1);
    return eHardwareSent;
}

// notes §5: what a read-back may differ in - the device byte, A1-A3 and the checksums
static bool same_single(const uint8_t * a, const uint8_t * b) {
    for (int i = 6; i < TI_SINGLE_LENGTH - 1; i++) {
        if ((i != 10) && (i != 11) && (i != 12) && (i != 265) && (i != TI_SINGLE_LENGTH - 2) && (a[i] != b[i])) {
            return false;
        }
    }

    return true;
}

static void reading_tick(void) {
    int    have = atomic_load(&gHaveCount[gBank - 1]);
    double last = fmax(hardware_link_heard(), gAskedAt);

    snprintf(gStatus, sizeof(gStatus), "Bank %c: %d of %d Singles%s", 'A' + gBank - 1, have, BANK_SIZE, (gTries > 1) ? " (asked again)" : "");

    if (have == BANK_SIZE) {
        if (gBank == gLast) {
            if (gWriteBank != 0) {
                for (int p = 0; p < BANK_SIZE; p++) {
                    gMismatches += !same_single(gWrite[p], gGot[gWriteBank - 1][p]);
                }
            }
            gPhase = ePhaseDone;
            return;
        }
        gBank++;
        gTries = 1;
        (void)ask_for_bank(gBank);
        return;
    }

    if ((hardware_link_seconds() - last) < QUIET_S) {
        return;
    }

    if (gTries >= TRIES) {
        char why[160];

        snprintf(why, sizeof(why), (have == 0) ? "Nothing came back for bank %c. Is the Virus TI on, and connected over USB?"
                 : "Bank %c stopped short, %d of 128 Singles, after three tries.", 'A' + gBank - 1, have);
        fail(why);
        return;
    }
    gTries++;
    (void)ask_for_bank(gBank);   // notes §4: only once it has gone quiet - a new request aborts a dump
}

tTiTransferState ti_hardware_tick(void) {
    switch (gPhase) {
        case ePhaseIdle:
            return eTiTransferIdle;

        case ePhaseReading:
            reading_tick();
            break;

        case ePhaseWriting:

            if (hardware_link_seconds() >= gNextWriteAt) {
                if (hardware_link_send(gWrite[gWritten], TI_SINGLE_LENGTH) != eHardwareSent) {
                    fail("The Virus TI went away during the write.");
                    break;
                }
                gNextWriteAt = hardware_link_seconds() + WRITE_GAP_S;
                gWritten++;
                snprintf(gStatus, sizeof(gStatus), "Writing bank %c: %d of %d", 'A' + gWriteBank - 1, gWritten, BANK_SIZE);

                if (gWritten == BANK_SIZE) {
                    gSettleUntil = hardware_link_seconds() + SETTLE_S;
                    gPhase       = ePhaseSettling;
                }
            }
            break;

        case ePhaseSettling:

            if (hardware_link_seconds() >= gSettleUntil) {
                forget_bank(gWriteBank);
                gFirst = gLast = gBank = gWriteBank;
                gTries = 1;
                gPhase = ePhaseReading;
                (void)ask_for_bank(gBank);
            }
            break;

        case ePhaseDone:
            return eTiTransferDone;

        case ePhaseFailed:
            return eTiTransferFailed;
    }
    return eTiTransferRunning;
}

const char * ti_hardware_transfer_status(void) {
    return gStatus;
}

double ti_hardware_transfer_progress(void) {
    if (gPhase == ePhaseWriting) {
        return 0.5 * gWritten / BANK_SIZE;
    }
    int    done = 0;

    for (int b = gFirst; (b >= 1) && (b <= gLast); b++) {
        done += atomic_load(&gHaveCount[b - 1]);
    }

    double read = (gLast >= gFirst) ? ((double)done / ((gLast - gFirst + 1) * BANK_SIZE)) : 0.0;

    return (gWriteBank != 0) ? (0.5 + (0.5 * read)) : read;
}

const uint8_t * ti_hardware_read_single(int bank, int program) {
    return ((gGot != NULL) && (bank >= 1) && (bank <= BANKS) && (program >= 0) && (program < BANK_SIZE) && atomic_load(&gHave[bank - 1][program]))
           ? gGot[bank - 1][program] : NULL;
}

int ti_hardware_verify_mismatches(void) {
    return gMismatches;
}

void ti_hardware_transfer_stop(void) {
    (void)hardware_link_listen(NULL);
    gPhase     = ePhaseIdle;
    gWriteBank = 0;
    hardware_link_release(&gLock);
}
