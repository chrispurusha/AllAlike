# z1Arp.c notes

The Z1's arpeggiator (2026-12-20): its 20 patterns - UP, DOWN, ALT1, ALT2, RANDOM and the 15 user patterns U1-1 to
U3-5 - kept in 256-byte records laid out as the Z1's, and the laws it plays them by. It is polyphonic: a user
pattern's step can play several keys at once. It runs in MIDI clocks (24 a quarter note) and knows nothing of samples:
the plug-in feeds it keys at their clock and takes notes back at theirs (z1Plugin notes §23).

Where the laws come from: the grid, the gate, swing, velocity, Sort, the scan zone and UP over held keys were measured
note by note from the Z1's MIDI output under MIDI clock (§11). The rest is from the owner's manual: DOWN, ALT1, ALT2 and
RANDOM's orders, octaves, the user patterns' Types and Octave Motions, Pitch, legato steps, Flam, the knobs and
Keyboard. Those are marked as such below, to be checked when they can be measured.

Until 2026-12-20 this file described the Prophecy's arpeggiator (ten 128-byte records of 24 one-note steps,
monophonic), which this plug-in had inherited.

## §1 What it is set by
The program's settings (z1Patch notes §20): Arp on/off, the pattern, Resolution, Octaves 1-4, Latch, Key Sync,
Keyboard and the Gate and Velocity knobs. With Prog Arp on, loading a program sets them, as the manual says the Z1
does with its Program Auto Arpeggio setting on (selected over MIDI, it did not: §11). Everything else belongs to the pattern (§2): Sort, the scan zone, Gate, Velocity,
Swing, and for a user pattern its Length, Type, Octave Motion and 36 steps. The ARP page edits the selected pattern in
place; the Step dial picks which step the Pitch, Gate, Velocity, Flam and Tone controls show. The 20 records are saved
with the instance, not as parameters. Speed is not used: the tempo is always the host's.

## §2 The pattern record
256 bytes, as the Z1 stores a pattern: 0-15 its name; 16 its kind (0-4 the fixed patterns, 5 a user pattern); 18 Sort;
19 and 20 the scan zone's top and bottom keys; 21 Velocity (1-127, 128 the key's own, 129 each step's); 24 Gate (0-100
%, 101 each step's); 27 Swing (signed, -50..+50 %); 29 Length (1-36); 30 Type; 31 Octave Motion. From byte 40, six
bytes a step for 36 steps: the Tones it plays (a bit each, tones 8-9 in the first byte, 0-7 in the second), Pitch
(signed semitones, -48..+48), Flam (signed, -99..+99), Velocity (1-127, 128 the key's own) and Gate (0 off, 1-100 %,
101 legato). The factory patterns are §13.

## §3 The grid
A step is 4, 6, 8, 12, 16 or 24 MIDI clocks: 16T, 16, 8T, 8, 4T, 4. While the host plays, the steps fall on every
step-length of clocks counted from the song's start, and keys never move them: a key down before a step plays on that
step, and a key down on the very clock plays on it (measured). While the host is stopped the grid runs on at the last
tempo; with Key Sync on, a key after all were let go starts it again there.

## §4 UP, DOWN, ALT1, ALT2
The keys in the order played, or sorted upward with Sort on, then the same an octave up for each further octave: m =
keys x octaves places. A place p moves one each step and wraps to 0 at the end of the pattern's cycle - m places for
UP and DOWN, 2(m - 1) for ALT1, 2m for ALT2 - counted over the keys held at that step, so when keys are added or let go
the pattern carries on from the same place in the new list. UP plays place p, DOWN m - 1 - p, ALT1 up and back without
repeating the ends, ALT2 up and back repeating them. Over steps with no keys held p is the step's parity from the
song's start, so after a pause UP's first note is the second key on an odd step and the third on an even one (with
two keys: the second, then the first). New keys that clear the latched ones start it the same way. Just switched on,
the first keys wrap at the number of keys rather than at m: UP and DOWN play within their first octave (DOWN its top
one) until p first wraps, then over every octave; ALT1 and ALT2 only on their first step. All measured on the Z1, at one
to four octaves and with two to four keys (§11).

## §5 User patterns
The step is the grid step counted from the song's start (or from where Key Sync restarted it, §7), modulo the Length.
Each Tone set on the step picks one of the n keys by Type: As Played tone t is key t, or nothing when t >= n; Fill the
last key; Running Up key t mod n; Up & Down the keys up and back. The note is that key plus the step's Pitch plus the
octave: Octave Motion UP moves up one octave each pass of the pattern, DOWN down, BOTH up and back; PARA plays every
octave at once. From the manual; the fixed patterns' octaves are measured only at one octave.

## §6 RANDOM
Each step plays one place of §4, picked by a number that is a history of coin draws: it is doubled and a 0 or a 1 is added, so
near neighbours are related. Repeats are allowed. It starts from the same place when the arpeggiator is switched on. The Z1 plays a
different order each time it is switched on (measured), so it cannot be compared note for note.

## §7 Keys, Latch, Key Sync, Keyboard
Keys outside the pattern's scan zone are not taken (measured). With Latch, keys let go stay until a key goes down after
all were let go, which clears them. Key Sync: a key after all were let go starts the pattern from its beginning (the
manual). Under MIDI clock the Z1 itself ignores Key Sync (measured); the plug-in keeps it, as the manual describes it.
Keyboard: the keys the arpeggiator takes sound as played too. Keys held when the arpeggiator is switched on are not
taken. Notes still sounding when the keys go up play out their gates.

## §8 The Gate and Velocity knobs
Each is -127..127, 0 at 12 o'clock, where the pattern's own value plays (the manual). The value moves part of the way
to its top or bottom: v + k (top - v) / 127 for k > 0, v + k (v - bottom) / 127 for k < 0, in integers; velocity 1-127,
gate 0-200 %: turned up, the Gate knob lengthens a note to twice its step. Measured through the Z1's CC 15 and 14, where
64 is 12 o'clock and k = (CC - 64) x 127 / 63: the gate at every point of a sweep, the velocity within one. A legato
step is left alone.

## §9 Gate and legato
The Z1 counts 96 units a quarter note. A note lasts floor(units to the next step's onset x Gate / 100) units, the next
step's swing included, and ends on the first clock from there (measured at 1-99 %). Gate 0 still sounds a sliver of a
quarter of a clock; 100 is legato, ending just after the next note starts; over 100 (the Gate knob, §8) the note runs
on past the next onset. A note at the pitch of one still sounding plays again: the Z1 sends the new note-on, then the
old note's note-off; the plug-in ends the old note at the onset and plays the new one (measured, fixed and step gates).
Velocity 1-127 plays that velocity, KEY the key's own (measured). In a user
pattern with Gate STEP: a step gate of OFF plays nothing, and LGAT holds the note until the same Tone plays again or
the pattern returns to its beginning (the manual), when it is played again.

## §10 Flam (settled on the Z1 2026-12-22)
A step with several Tones plays them one after another, from Tone 0 up for a plus value and from the top down for a
minus one. Each Tone the step sets gets an equal share of Flam % of the time to the next onset, in 96ths of a quarter
note. A Tone that no held key supplies keeps its place, silent: that is why a minus Flam seems to delay the first note.
The notes sound on clocks. The Tone at place p comes p shares late, and never less than two clocks after the one before;
when a share is under two 96ths, that many clocks take the place of the two. So at sixteenths, where most Flams are
used, the notes run on well past their share of the step, and only long steps with a large Flam follow the share.
The arpeggiator plays one step at a time: the next one waits until every Tone of this one, silent ones too, has had
its turn, and then all that follow are late in turn until they catch up. A chord with no Flam takes a quarter of a clock
a Tone. The tempo changes nothing.
Read off 33 made-up patterns (Flam 20 to 99 %, every resolution, 60 to 200 BPM, two to eight Tones, swing) and the
factory's. The two leads (`FLAM_LEAD`, `HOLD_LEAD`) are fitted to those, not explained.

## §11 What was measured on the Z1 (2026-12-20)
The Z1 ran on MIDI clock with Start sent, and every note it sent was taken with its clock. Under MIDI clock it takes
its arpeggiator NRPNs (on and off, pattern, octaves, latch) - the pattern and octaves from the next time it is
switched on - and CC 9, 14 and 15 at once; selecting a program does not apply the program's arpeggiator settings, even
with Program Auto Arpeggio on. Settled before: the grid (§3), the gate law and legato (§9), swing - every second step
from the song's start moves by Swing % of a step, in 96ths, later for a plus value (+25 at eighths: 3 clocks) -
Velocity, Sort, the scan zone, and UP over held keys and after a pause (§4). Then 150 runs played the same keys into
the Z1 and into this arpeggiator: UP, DOWN, ALT1 and ALT2 at one to four octaves with two to four keys, every
resolution, both knob laws, Latch, keys added and let go while UP plays, and the 15 factory user patterns with one,
three and five keys and at two octaves. All play the Z1's notes at its velocities, but RANDOM (§6), within one for a
few velocity knob settings (§8), and the factory pattern Cutting test, whose large
flams hold its steps up (§10): the same notes in the same order, within 4 clocks of the Z1 over 400. The rest is the Z1's MIDI clock: it sounds a note only on a
clock, so a swung step or a flammed note between clocks sounds on the next one (§10); the notes of a chord go out one
after another over up to a clock; and UP and DOWN sound a clock after their step (§12).

## §12 Timing
The plug-in plays every note exactly on its clock. The Z1 does not: off its MIDI output at 120 BPM, its note-ons come
3.3 ms after the clock, and about a quarter of them 3 ms later still, with no pattern found; its note-offs come 3.1 ms
after; each varies by about +-0.4 ms. UP and DOWN come a whole clock later than that, at 60 BPM as at 120 (§11).
Timing (ARP page) adds that back: LATENCY the fixed part, UP and DOWN's clock included, JITTER the varying part, BOTH
the two. EXACT is the default.

## §13 The patterns
The fixed patterns do what their names say. The 15 user patterns are ours, not the Z1's: Root and Octave, Off the Beat, Swung Bass, Rolling Sixteens,
Falling Bells, Strummed Eights, Two Against 3, Octave Bass Line, Held and Struck, Climbing Fourths, Quick Answer, Pulsing Chord, Low and
High, Latin Strum and Long Way Round. A program made for one of the Z1's therefore plays another figure here. Every pattern can be edited on
the ARP page, and the project keeps the edits; there is no way yet to load a pattern dump.
