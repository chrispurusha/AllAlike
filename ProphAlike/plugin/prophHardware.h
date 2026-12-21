#ifndef __PROPH_HARDWARE_H__
#define __PROPH_HARDWARE_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "prophPatch.h"

#define PROPH_HARDWARE_MAX_PORTS    (32)

typedef enum {
    eProphHardwareSent,
    eProphHardwareNotFound,   // the chosen output is not there
    eProphHardwareNoMidi,     // CoreMIDI refused the client, the port or the send
} tProphHardwareResult;

// notes §1: one instance on the machine owns the instrument, by flock(); *lock is -1 when it holds nothing
bool proph_hardware_claim(int * lock);
void proph_hardware_release(int * lock);

// The machine's MIDI outputs, for the menu; main thread
int proph_hardware_port_count(void);
bool proph_hardware_port_name(int index, char * out, size_t len);

// notes §2: only the edit buffer is ever addressed, so no stored program can change. device is the Prophecy's global
// MIDI channel, 0..15.
tProphHardwareResult proph_hardware_send_main(const uint8_t single[PROPH_SINGLE_LENGTH], const char * port, uint8_t device);
tProphHardwareResult proph_hardware_send_extension(const uint8_t single[PROPH_SINGLE_LENGTH], const char * port, uint8_t device);

// notes §3: every program, A00 to B63, asked for one at a time; done when the last has come.
typedef enum {
    eProphReadIdle,
    eProphReadWaiting,      // asked, nothing yet
    eProphReadReceiving,
    eProphReadDone,
    eProphReadTimedOut,     // nothing came
} tProphReadState;

tProphHardwareResult proph_hardware_read_start(const char * port, uint8_t device);
tProphReadState proph_hardware_read_state(void);
int proph_hardware_read_programs(void);                   // complete so far
bool proph_hardware_read_save(const char * path);         // what came, as a .syx file
void proph_hardware_read_stop(void);

// Any thread. channel 0..15
// notes §5: CC In - true with the instrument's program once its panel has been edited and has settled
bool proph_hardware_follow(const char * port, uint8_t device, bool on, uint8_t single[PROPH_SINGLE_LENGTH]);

void proph_hardware_short(const char * port, uint8_t status, uint8_t data1, uint8_t data2);

// notes §4: ask the instrument on this port who it is; its global channel arrives through proph_hardware_identified()
tProphHardwareResult proph_hardware_identify_start(const char * port);
int proph_hardware_identified(void);   // the ID once it has come (then -1 again), -1 meanwhile

#endif // __PROPH_HARDWARE_H__
