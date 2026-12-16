# prophArp.c notes

The arpeggiator as the instrument plays it: its ten patterns (UP, DOWN, ALT 1, ALT 2, RANDOM and the five step
patterns PAT 1-5), kept in the instrument's own 128-byte pattern records, and the laws it plays them by - each one
traced on the reference note by note (onset, pitch, velocity, length) and checked against it in 124 of 133 traced
cases; the nine left are explained in §10. It runs in MIDI clocks (24 a quarter note) and knows nothing of samples:
the plug-in feeds it keys at their clock and takes notes back at theirs (prophPlugin notes §23).

## §1 What it is set by
The plug-in's settings, which the sound does not carry (on the instrument they are global): Arp on/off, the pattern,
Octave 1-4, Latch and Key Sync, and the controllers that move velocity and gate (§8). Everything else belongs to the
pattern: Resolution, Sort, the scan zone, Velocity and Gate with their intensities, and for PAT 1-5 the Type, the
octave motion and the 24 steps. The ARP page edits the selected pattern in place; the Step dial picks which step the
Tone, Velocity, Gate and Offset dials show. The ten records are saved with the instance, not as parameters. It plays only while the plug-in is mono (prophPlugin notes §23).

## §2 The pattern record
128 bytes, as the instrument stores a pattern: 0-15 its name, 16 its kind (0-4 the five fixed patterns, 5 a step
pattern), 17 Resolution, 18 Sort, 19-20 the scan zone's bottom and top keys, 21 Velocity (1-127, 128 the key's own,
129 each step's), 23 Velocity Intensity (signed), 24 Gate (0-100 %, 101 each step's), 26 Gate Intensity (signed),
27 Type, 28 octave motion; from 32, four bytes a step for 24 steps: offset (signed %), tone (0 off, 1-12, 13 the loop
marker), velocity, gate (%). The factory records are the instrument's own.

## §3 Resolution
A step is 24, 16, 12, 8, 6 or 4 MIDI clocks: a quarter, a quarter triplet, an eighth, an eighth triplet, a
sixteenth, a sixteenth triplet. The clock is the host's: its tempo always, and its song position while it plays.

## §4 UP, DOWN, ALT 1, ALT 2
The keys in the order they were played, or sorted upward with Sort on, repeated an octave higher for each octave
above the first. The place played is an octave and a key, each counted from its own end - from the bottom going up,
from the top going down. A step moves one key on; past the last key it goes to the next octave, past the last octave
back to the first. UP only goes up, DOWN only down. ALT turns round right after it plays its last note: ALT 2
repeats the end notes, ALT 1 does not. Because the place is a count and not a note, a key let go below the one
playing shifts what comes next, and a key added below repeats a note - as the instrument does.

## §5 PAT 1-5
The step pointer runs from step 1 to the loop marker (which takes no time) or to step 24, then round. A step's tone
picks one of n keys, by Type: AS PLAYED tone t is key t, or a rest when t > n; FILL key min(t, n); RUN UP key
(t - 1) mod n; UP&DOWN the keys up and back without repeating the ends. Tone 0 is a rest; a rest keeps its time. The
octave moves once per pass of the pattern: UP 1, 2, .. O, DOWN from O, UP&DOWN up and back without repeating the ends.
A loop marker at step 1 plays nothing.

## §6 RANDOM
A 16-bit shift register, x = (x << 1) | parity(x & 0x8805), seeded 0x55AA once when the arpeggiator is switched on;
each step shifts first and plays key (x mod keys) of the list of §4. A restart after every key is up carries on from
where it was.

## §7 Keys, Latch, starting
A key down while none were takes the pattern from its start; keys added while it plays join it without a restart.
With Key Sync off the first note waits for the next step on the grid; with it on, it plays at once and the grid
starts there. With Latch, keys let go stay in play until the next key goes down, which first clears them. Keys held
when the arpeggiator is switched on are not taken. The notes sounding when the last key goes up play out their gates.

## §8 The velocity and gate controllers
Each is OFF, the bender, aftertouch or CC#0-95 (the plug-in reads those it has: the wheels, the ribbon, the pedal,
the sustain pedal and the host CCs it listens to; the others are at rest). With c the controller 0-127 and i the
intensity, the amount is a = trunc(c x i / 127), -99..99, and it moves the value part of the way to its top or to
zero: v + trunc(a x (top - v) / 99) for a > 0, v + trunc(a x v / 99) for a < 0, all in integers. A velocity that
comes to 0 plays no note.

## §9 Gate, offset, ties
A step sounds for gate % of the time from its onset to the next step's onset, the next step's offset included, even
when the next step is a rest. A step's offset moves its onset by offset % of a step. Gate 0 plays nothing; a gate
controlled down to nothing still plays a sliver (SHORTEST). At 100 % a note is legato: it ends just after the next
note starts, and the next step at the same pitch extends it rather than playing it again.

## §10 Where the traces differ
Nine of the 133 traced cases do not match, and none is a law: two use out-of-range values the panel cannot set (step
velocities above 127, offsets of +-100 %); five are the reference's latency (its first note with Key Sync 2 ms late,
its octave wrap 2.6 ms late); one is the plug-in's (keys held before the arpeggiator is switched on); and the
reference takes a controller move about a clock late, which the comparison allows.
