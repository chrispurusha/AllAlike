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

// Placeholder interface only: these methods are inert until Prophecy hardware control is implemented.
tZ1HardwareResult z1_hardware_send_main(const uint8_t single[Z1_SINGLE_LENGTH], const char * port, uint8_t device);
tZ1HardwareResult z1_hardware_send_extension(const uint8_t single[Z1_SINGLE_LENGTH], const char * port, uint8_t device);

// Placeholder interface for future hardware backup support.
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

// Placeholder interface for future instrument identification.
tZ1HardwareResult z1_hardware_identify_start(const char * port);
int z1_hardware_identified(void);   // the ID once it has come (then -1 again), -1 meanwhile

#endif // __Z1_HARDWARE_H__
