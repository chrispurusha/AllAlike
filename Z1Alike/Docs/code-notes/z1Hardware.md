# z1Hardware.c notes

The link to a Korg Z1 over MIDI, on macOS (CoreMIDI). `z1HardwareWin.c` is the Windows build's inert counterpart
until that build has a MIDI layer. Every message is from the Z1's published MIDI implementation.

## §1 One instance owns the instrument
Link takes an exclusive `flock()` on `hardware.lock` beside the presets, so two instances with Link on cannot both
send their sound to the same Z1. The one that does not get it shows Link as busy, and sends the whole sound as soon as
the lock comes free.

## §2 Sending the sound
The sound goes as the Z1's current-program dump (`F0 42 3g 46 40 01`, 576 bytes packed seven to eight, `F7`). That is
the same form a Single already has (z1Patch notes §1), so the message is the Single itself with `g`, the Z1's global MIDI
channel, put into its third byte. The Z1 takes it into its edit buffer, so no stored program can change; the Z1 answers
with Data Load Completed, which nothing waits for. A Z1 program is one message, so the extension send does nothing.

The panel's Channel is that global channel (1-16): the channel the Z1 plays on and the one every Korg SysEx message
is addressed to, so one setting serves both, as for the Pulse 2 and the Voyager. The notes themselves go to the Z1
from the host, so its MIDI track must send on that channel. The parameter was called Device until 2026-12-20; the
older Channel parameter, which nothing read, stays in the list as unused and is off the panel.

## §3 Reading the programs
Read from Hardware asks for every program, A000 to B127, one at a time with the Program Data Dump Request
(`F0 42 3g 46 1C <bank> <program> 00 F7`), and asks for the next as each Program Data Dump (`4C`) arrives. Anything
else that comes in is dropped, so the file holds only the 256 programs, which the file reader splits as it would any
dump (z1Patch notes §2). The read is done when the last has come, or when nothing has come for 3 s; it times out if
the first has not come within 5 s, which is what a wrong port or global channel looks like. Nothing is written to the
Z1.

## §4 Identifying the instrument
Choosing a MIDI output in the menu sends the universal identity request to every device on that port. The Z1 answers
`F0 7E 0g 06 02 42 46 ...`, which carries its global channel `g`. The panel's sync (about thirty times a second) polls
`z1_hardware_identified()`, which answers the channel once when it has come and -1 while there is none or after it has
been taken; the channel is then written to the Channel setting and the host told, so the setting follows the
instrument rather than being typed in.
