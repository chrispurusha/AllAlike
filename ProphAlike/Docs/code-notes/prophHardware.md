# prophHardware.c notes

The link to a Korg Prophecy over MIDI, on macOS (CoreMIDI). `prophHardwareWin.c` is the Windows build's inert
counterpart until that build has a MIDI layer. Every message is from the Prophecy's MIDI implementation, the same
Korg SysEx forms the Z1 uses with the Prophecy's model number, 41.

## §1 One instance owns the instrument
Link takes an exclusive `flock()` on `hardware.lock` beside the presets, so two instances with Link on cannot both
send their sound to the same Prophecy. The one that does not get it shows Link as busy, and sends the whole sound as
soon as the lock comes free.

## §2 Sending the sound
The sound goes as the Prophecy's current-program dump (`F0 42 3g 41 40 01`, the program packed seven to eight, `F7`).
That is the form a Single already has (prophPatch notes §1), so the message is the Single itself with `g`, the
Prophecy's global MIDI channel, put into its third byte. The Prophecy takes it into its edit buffer, so no stored
program can change. A Prophecy program is one message, so the extension send does nothing.

The panel's Channel is that global channel (1-16): the channel the Prophecy plays on and the one every Korg SysEx
message is addressed to, so one setting serves both. The notes themselves go to the Prophecy from the host, so its
MIDI track must send on that channel. Until 2026-12-21 the panel had a Channel and a Device ID (0-127) as well, which
does not exist on a Korg; the Device parameter now holds the global channel, and the older Channel parameter, which
nothing read, stays in the list as unused and is off the panel.

## §3 Reading the programs
Read from Hardware asks for every program, A00 to B63, one at a time with the Program Parameter Dump Request
(`F0 42 3g 41 1C <bank> <program> 00 F7`, bank 0 or 1, program 0-63), and asks for the next as each Program
Parameter Dump (`4C <bank> <program> 00`, then the program packed as in §2) arrives. Anything else that comes in is
dropped, so the file holds only the 128 programs. The read is done when the last has come, or when nothing has come
for 3 s; it times out if the first has not come within 5 s, which is what a wrong port or global channel looks like.
Nothing is written to the Prophecy.

## §4 Identifying the instrument
Choosing a MIDI output in the menu sends the universal identity request to every device on that port. The Prophecy
answers `F0 7E 0g 06 02 42 41 ...`, which carries its global channel `g`. The panel's sync polls
`proph_hardware_identified()`, which answers the channel once when it has come and -1 while there is none or after it
has been taken; the channel is then written to the Channel setting and the host told.

## §5 CC In: the instrument's panel moves the plug-in (2026-12-21)
The other Alikes' CC In takes the controllers the instrument's knobs send. The Prophecy's knobs send no controllers: an
edit on its panel goes out as a parameter-change message (`F0 42 3g 41 41 ... F7`, g its global channel), and its
realtime controllers (wheels, ribbon, pedals) already reach the plug-in from the host as modulation sources. So CC In
here, with Link on, listens on the hardware input for those messages. Once the panel has been still for 0.15 s it
asks for the program being edited (`F0 42 3g 41 10 00 F7`, answered by a whole program, `40`) and takes in only the
values that changed, each as an edit the host sees. It is not a program change: the LFOs, the effects and the notes
playing carry on. For a second after, what the host then holds is not sent back to the instrument, which already has
it. A program is never asked for while a bank read is running, and one that does not come within a second is given
up until the next edit. The instrument has to be set to transmit its system-exclusive messages. Not yet tried on the
hardware.
