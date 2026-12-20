# z1Arp.c notes

The Z1's arpeggiator (2026-12-20): its 20 patterns - UP, DOWN, ALT1, ALT2, RANDOM and the 15 user patterns U1-1 to
U3-5 - kept in the Z1's own 256-byte pattern records, and the laws it plays them by. It is polyphonic: a user
pattern's step can play several keys at once. It runs in MIDI clocks (24 a quarter note) and knows nothing of samples:
the plug-in feeds it keys at their clock and takes notes back at theirs (z1Plugin notes §23).

Where the laws come from: the grid, the gate, swing, velocity, Sort, the scan zone and UP over held keys were traced
note by note off the Z1's MIDI output under MIDI clock (§11). The rest is from the owner's manual: DOWN, ALT1, ALT2 and
RANDOM's orders, octaves, the user patterns' Types and Octave Motions, Pitch, legato steps, Flam, the knobs and
Keyboard. Those are marked as such below, to be checked when they can be traced.

Until 2026-12-20 this file described the Prophecy's arpeggiator (ten 128-byte records of 24 one-note steps,
monophonic), which this plug-in had inherited.

## §1 What it is set by
The program's settings (z1Patch notes §20): Arp on/off, the pattern, Resolution, Octaves 1-4, Latch, Key Sync,
Keyboard and the Gate and Velocity knobs. With Prog Arp on, loading a program sets them, as the Z1 does with its
Program Auto Arpeggio setting on. Everything else belongs to the pattern (§2): Sort, the scan zone, Gate, Velocity,
Swing, and for a user pattern its Length, Type, Octave Motion and 36 steps. The ARP page edits the selected pattern in
place; the Step dial picks which step the Pitch, Gate, Velocity, Flam and Tone controls show. The 20 records are saved
with the instance, not as parameters. Speed is not used: the tempo is always the host's.

## §2 The pattern record
256 bytes, as the Z1 stores a pattern: 0-15 its name; 16 its kind (0-4 the fixed patterns, 5 a user pattern); 18 Sort;
19 and 20 the scan zone's top and bottom keys; 21 Velocity (1-127, 128 the key's own, 129 each step's); 24 Gate (0-100
%, 101 each step's); 27 Swing (signed, -50..+50 %); 29 Length (1-36); 30 Type; 31 Octave Motion. From byte 40, six
bytes a step for 36 steps: the Tones it plays (a bit each, tones 8-9 in the first byte, 0-7 in the second), Pitch
(signed semitones, -48..+48), Flam (signed, -99..+99), Velocity (1-127, 128 the key's own) and Gate (0 off, 1-100 %,
101 legato). The factory records are the Z1's own.

## §3 The grid
A step is 4, 6, 8, 12, 16 or 24 MIDI clocks: 16T, 16, 8T, 8, 4T, 4. While the host plays, the steps fall on every
step-length of clocks counted from the song's start, and keys never move them: a key down before a step plays on that
step, and a key down on the very clock plays on it (traced). While the host is stopped the grid runs on at the last
tempo; with Key Sync on, a key after all were let go starts it again there.

## §4 UP, DOWN, ALT1, ALT2
The keys in the order played, or sorted upward with Sort on, then the same an octave up for each further octave: m =
keys x octaves places. A counter moves one place each step: UP plays place p mod m, DOWN m - 1 - (p mod m), ALT1 up and
back without repeating the ends, ALT2 up and back repeating them. Over steps with no keys held the counter alternates
between two places (traced), so after a pause UP's first note is the second key on an odd step from the song's start
and the third on an even one (with two keys: the second, then the first). Where UP goes when keys are added or let go
while it plays is not settled: the counter is the closest model found. DOWN, ALT1 and ALT2 are from the manual.

## §5 User patterns
The step is the grid step counted from the song's start (or from where Key Sync restarted it, §7), modulo the Length.
Each Tone set on the step picks one of the n keys by Type: As Played tone t is key t, or nothing when t >= n; Fill the
last key; Running Up key t mod n; Up & Down the keys up and back. The note is that key plus the step's Pitch plus the
octave: Octave Motion UP moves up one octave each pass of the pattern, DOWN down, BOTH up and back; PARA plays every
octave at once. From the manual; the fixed patterns' octaves are traced only at one octave.

## §6 RANDOM
A 16-bit shift register, x = (x << 1) | parity(x & 0x8805), seeded 0x55AA when the arpeggiator is switched on; each step
shifts it and plays place x mod m of §4. The Z1's own order is not traced.

## §7 Keys, Latch, Key Sync, Keyboard
Keys outside the pattern's scan zone are not taken (traced). With Latch, keys let go stay until a key goes down after
all were let go, which clears them. Key Sync: a key after all were let go starts the pattern from its beginning (the
manual). Under MIDI clock the Z1 itself ignores Key Sync (traced); the plug-in keeps it, as the manual describes it.
Keyboard: the keys the arpeggiator takes sound as played too. Keys held when the arpeggiator is switched on are not
taken. Notes still sounding when the keys go up play out their gates.

## §8 The Gate and Velocity knobs
Each is -127..127, 0 at 12 o'clock, where the pattern's own value plays (the manual). The plug-in moves the value part
of the way to its top or bottom: v + k (top - v) / 127 for k > 0, v + k (v - bottom) / 127 for k < 0, in integers;
gate 0-100, velocity 1-127. The law is not traced. A legato step is left alone.

## §9 Gate and legato
The Z1 counts 96 units a quarter note. A note lasts floor(units to the next step's onset x Gate / 100) units, the next
step's swing included, and ends on the first clock from there (traced at 1-99 %). Gate 0 still sounds a sliver of a
quarter of a clock; 100 is legato, ending just after the next note starts, and the next note at the same pitch carries
it on rather than playing again (traced). Velocity 1-127 plays that velocity, KEY the key's own (traced). In a user
pattern with Gate STEP: a step gate of OFF plays nothing, and LGAT holds the note until the same Tone plays again or
the pattern returns to its beginning (the manual), when it is played again.

## §10 Flam
A step with several Tones plays them one after another, from Tone 0 up for a plus value and from the top down for a
minus one. The manual does not give the spacing: the plug-in delays the j-th note by j x |Flam| % of a step, in
96ths, and keeps each note's length.

## §11 What was traced on the Z1 (2026-12-20)
The Z1 ran on MIDI clock with Start sent, and every note it sent was taken with its clock. Settled: the grid (§3),
the gate law and legato (§9), swing - every second step from the song's start moves by Swing % of a step, in 96ths,
later for a plus value (+25 at eighths: 3 clocks) - Velocity, Sort, the scan zone, and UP over held keys and after a
pause (§4). Under MIDI clock the Z1 took arpeggiator on and off from its NRPN but not the pattern, octave, resolution
or knob controllers, and selecting a program did not apply its arpeggiator settings, so the other patterns, octaves
and user patterns could not be traced: they are built from the manual.

## §12 Timing
The plug-in plays every note exactly on its clock. The Z1 does not: off its MIDI output at 120 BPM, its note-ons come
3.3 ms after the clock, and about a quarter of them 3 ms later still, with no pattern found; its note-offs come 3.1 ms
after; each varies by about +-0.4 ms. Timing (ARP page) adds that back: LATENCY the fixed part, JITTER the varying
part, BOTH the two. EXACT is the default.
