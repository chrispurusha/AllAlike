# z1Hardware.h notes

This source is temporary scaffold inherited from an AllAlike instrument template. The sections below preserve its code-comment references only; its behaviour has not been measured against or validated on the Korg Prophecy. Replace each section with Prophecy-specific findings as the corresponding code is implemented.

## §1

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §4 Identifying the instrument
Choosing a MIDI output in the menu starts an identification (`z1_hardware_identify_start()`), asking whatever is on
that port to say who it is; the reply carries the SysEx device ID the program messages need. The panel's sync (about
thirty times a second) polls `z1_hardware_identified()`, which answers the ID once when it has come and -1 while there
is none or after it has been taken; an ID is then written to the HW Device parameter (0..127) and the host told, so
the setting follows the instrument rather than being typed in. The interface is in place and the hardware layer behind it
is inert for now: identification never answers and HW Device stays as the user set it.
