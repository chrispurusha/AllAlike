# sn2Arp.c - the arpeggiator

The arpeggiator sits between the keys and the voices (sn2Plugin notes §19). It knows nothing of the sound. It turns
the keys held into notes, at frames inside the block it is run over.

## 1. Settings, clock and gate
The settings are the program's own: Bank (Mono, Poly, User), Pattern 0-127, Sync, Gate, Octaves 1-4, Fill-in/note
ordering, Velocity, Keysync, Quantise, Latch and Latch type. There is no speed setting. The clock is the host's tempo,
24 ticks a beat. Sync gives a step in ticks: 32nd triplet = 2, 32nd = 3, 16th triplet = 4, and so on up to 8 bars
dotted. At Sync Off the clock never steps.

A step's notes stop after floor(gate x step ticks) ticks, at least 1, where the gate is 25, 50, 75 or 99%. A note
followed by a tie or a glide does not stop at its gate. A tie carries it on to the gate of the last tied step, so one
note tied over two steps at 50% sounds for 2.5 steps.

## 2. Stored patterns
`sn2ArpPatterns.c` holds the instrument's stored patterns, generated from it. Do not edit it by hand. Each step is a
note and a step byte:

| Step byte | Meaning |
|---|---|
| 0 | a rest |
| 0x80 | a tie |
| bit 7 set, with a velocity | a glide |
| anything else | a velocity |

Mono patterns (Mono 011-127 and User 000-063) name keys 1-12 and how many keys they use. Poly patterns (Poly 000-127
and User 064-127) give every key held, transposed by a signed number of semitones.

A glide step's note starts before the note before it stops, so a mono voice slides into it without retriggering. The
note before a glide therefore holds into it, past its own gate. The glide step's own note then stops at its gate.

## 3. The algorithms (Mono 000-010) and the random generator
Patterns 0-7 build one cycle with the octaves in it:

| Pattern | Order |
|---|---|
| 0 | Up |
| 1 | Down |
| 2 | Up/down, the ends sounded once |
| 3 | Up/down, the ends repeated |
| 4 | As played |
| 5 | Pedal on the lowest key: s1 s2 s1 s3 ... |
| 6 | Pedal on the highest key, descending |
| 7 | Pedal on the first key played |

With Fill On, a cycle makes one pass across the octaves. With Fill Off, it plays each octave in turn.

A new pattern starts at the cycle's first occurrence of the first key played, in any octave. When the keys change,
the next step relocates to the key and octave of the note just played in the new cycle, and goes on one past it.

Patterns 8-10 are random, and the octave moves up every k picks for k keys:
- 8 picks key (r mod k) + 1, in the order played.
- 9 does the same, but rolls again rather than repeat a key.
- 10 draws from a pool without replacement. The pool is the keys in reverse order of playing.

The generator is the instrument's own: s = s x 0xE9 + 0xD, 16 bits, and r is the high byte. It starts at 10 when the
instance is made and is never reset. Only the arpeggiator uses it.

Programmed velocity on an algorithm accents the first step of a cycle at 127 and plays the rest at 63.

## 4. Stored mono patterns with more or fewer keys
For pattern key p, k keys held and N keys the pattern uses:
- Fill Off: the key is min(p, k).
- Fill On, when k < p: the key is p mod k, where 0 means k.
- Fill On, when k > N: on every other cycle, if p + k - N > N, the key is p + (k - N). That brings in the keys beyond
  the pattern's.

The keys are counted Up, Down or As played, as Fill-in/note ordering says. The octave is the cycle number mod Octaves.

## 5. Start, Keysync and Quantise
The clock runs all the time. The first key starts the arpeggiator on the clock's next tick, so a chord played together
is all in the first step. When the last key goes up, the arpeggiator stops. The next key starts the pattern again
from its first step.

With Keysync On, a key added while playing restarts the pattern:

| Quantise | Restart |
|---|---|
| Off | on the next tick |
| Mode 1 or 3 | at the next step |
| Mode 2 or 4 | at once as the first step, if the key came within a quarter of a step after a step began; otherwise at the next step |

## 6. Latch and the pedal
With Latch on, the keys stay after they go up. The next key played after all were up starts a new set. Latch type
Pattern lets the pattern play to its end once the keys are up, and then stops.

While the arpeggiator is on, the sustain pedal latches it in the same way. Letting the pedal up lets go of the keys
only it held. With none left, the arpeggiator stops.

## 7. Constant Pitch and Mute (2026-12-22)
Constant Pitch affects poly patterns only: they play as if middle C (60) alone were held, one note a step, whatever keys
are down. The octaves still move it. Mute lets the arpeggiator run on with nothing reaching the voices; a sounding note
stops at the next step.

The instrument's fourth setting, Output Ranging, holds the notes inside a performance part's key range. A program has no
such range, so it has no control here; its bit is kept when a program is saved.

## 8. Real-time transpose (2026-12-22)
A program allows it (Transp), and on the instrument a button on the panel then turns a zone of the keyboard into
transpose keys. Zone is that button here: it belongs to the plug-in and not the sound, off by default, because more than a
quarter of the factory programs allow transposing and would otherwise lose those keys. With both on, a key from Low to
High joins no chord. It moves the whole arpeggio by its distance from middle C, plus Tune, from the next step, and the
transposition stays when the key is let go. Switching either off returns the arpeggio to its own pitch.

The zone is C1 to C3 with a Tune of +12, as in every program of the factory set, so C2 plays the arpeggio unmoved.
