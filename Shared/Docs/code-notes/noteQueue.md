# noteQueue.h notes

Used by Pulse2Alike and VoyAlike, which until 2026-12-29 played every note at the start of its block: up to a block early, by a different
amount each time (10.7 ms at 512 frames and 48 kHz). TiAlike, Sn2Alike, Nl3Alike and the others have queues of their own.

## §1 Notes in a block
The host hands over a block's notes before the block, each with its sample offset, in time order. They are queued, and the block is
rendered in pieces: up to a note, then the note, so it starts at its own sample whatever the host's block size. A block without notes is
one piece, as before.

## §2 A full queue
Holds 256 a block; past that a note plays at once.

## §3 The song position
A host gives the position of the block's start. Each piece is told its own, or the arpeggiator and the synced LFOs would step back at
every note.
