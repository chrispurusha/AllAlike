# pvDump.c notes

Files of SysEx sound dumps, used by Pulse2Alike and VoyAlike. A dump's bytes 5 and 6 are the slot it is addressed to, 7
bits each; byte 5 is `7F` for the edit buffer. The plug-ins' dumps differ in length only, so the length is passed in.

## §1 Which slot each goes to
Each dump goes to the slot it is addressed to, the first to claim it keeping it. One addressed to the edit buffer, or
past the end, goes to the slot after the last one placed. `out` must start zeroed: a slot is free while its first byte
is 0, as no dump's is. The answer is one more than the highest slot used.

## §2 A sound's name from its file's
The file's name without its folder, `.syx` and a leading `NNN ` (the number an exported folder gives each file), in
capitals, cut to the length the sound has room for; anything outside ASCII becomes a space.
