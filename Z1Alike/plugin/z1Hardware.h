#ifndef __Z1_HARDWARE_H__
#define __Z1_HARDWARE_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "z1Patch.h"

#define Z1_HARDWARE_MAX_PORTS    (32)

typedef enum {
    eZ1HardwareSent,
    eZ1HardwareNotFound,   // the chosen output is not there
    eZ1HardwareNoMidi,     // CoreMIDI refused the client, the port or the send
} tZ1HardwareResult;

// notes §1: one instance on the machine owns the instrument, by flock(); *lock is -1 when it holds nothing
bool z1_hardware_claim(int * lock);
void z1_hardware_release(int * lock);

// The machine's MIDI outputs, for the menu; main thread
int z1_hardware_port_count(void);
bool z1_hardware_port_name(int index, char * out, size_t len);

// notes §2: only the edit buffer is ever addressed, so no stored program can change. device is the Z1's global
// MIDI channel, 0..15.
tZ1HardwareResult z1_hardware_send_main(const uint8_t single[Z1_SINGLE_LENGTH], const char * port, uint8_t device);
tZ1HardwareResult z1_hardware_send_extension(const uint8_t single[Z1_SINGLE_LENGTH], const char * port, uint8_t device);

// notes §3: every program, A000 to B127, asked for one at a time; done when the last has come.
typedef enum {
    eZ1ReadIdle,
    eZ1ReadWaiting,      // asked, nothing yet
    eZ1ReadReceiving,
    eZ1ReadDone,
    eZ1ReadTimedOut,     // nothing came
} tZ1ReadState;

tZ1HardwareResult z1_hardware_read_start(const char * port, uint8_t device);
tZ1ReadState z1_hardware_read_state(void);
int z1_hardware_read_programs(void);                   // complete so far
bool z1_hardware_read_save(const char * path);         // what came, as a .syx file
void z1_hardware_read_stop(void);

// Any thread. channel 0..15
void z1_hardware_short(const char * port, uint8_t status, uint8_t data1, uint8_t data2);

// notes §4: ask the instrument on this port who it is; its global channel arrives through z1_hardware_identified()
tZ1HardwareResult z1_hardware_identify_start(const char * port);
int z1_hardware_identified(void);   // the ID once it has come (then -1 again), -1 meanwhile

#endif // __Z1_HARDWARE_H__
