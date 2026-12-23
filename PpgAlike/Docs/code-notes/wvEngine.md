# wvEngine

## 1. The oscillators
25 MHz / 136 = 183823.5 Hz, 20-bit phase, 15-bit increment, the top seven bits addressing the wave with no interpolation. Both oscillators of a voice share a converter,
which holds the main one 8 slots of 17 and the sub 9: inferred, the logic that decides it is not printed. They run freely, so with no detune their phase, and the tone, differs from
note to note. **Compare sounds with the sub off.**
A new wave takes over when the cycle ends, never in the middle of one: inferred. There is no blend between waves.
Voices start as if already used, since turns are 20% quicker on an instrument just switched on.

## 2. Notes
KEYB stacks 1, 2, 4 or 8 voices on a note; each voice has its own semitones.

## 3. The output rate
A 128-tap windowed sinc from the oscillators' rate, 256 phases with interpolation; the latency is half of it.

## 4. Idle bleed
Kept as a parameter for saved projects, off the panel since the measured amplifier curve: at loudness 0 nothing audible passes.

## 5. Level
Volts to full scale: a level of ours, so that a loud eight-note chord comes to about full scale before Headroom.

## 6. Anti-alias
Each edge of the staircase is spread over the two samples round it (a two-point polyBLEP), one sample late. The steps themselves stay: their images are harmonics and part of the tone. Measured with the filter open, held notes from 65 Hz to
2 kHz on tables 0, 8, 28 and 29: sound between the harmonics falls from -24 to -55 dB to -60 dB or lower. Off is the instrument's own output, the same samples as before the switch existed.

## 7. Smooth Scan
Not the instrument's: a voice's wave number is whole and moves once a turn, 37 ms. On, the place in the table glides to each new number in the time since the last one, 37 to 250 ms (37 at most for a jump of over 4 waves),
and neighbouring waves are blended; it does not wait for the cycle's end. A table built in blocks (20: groups of four alike) still changes quickly between them.

## 8. How a note starts
Each turn the program first sets the smoothing its last step chose, takes the new voltages for 0.44 ms, and only then sets the smoothing of the step it has just made. A new note's first smoothing comes from a table by attack; at attack 0 it is the
fastest (73 us), so the note is open within the 0.44 ms, whatever the decay. Until 2026-12-22 ours went straight to the later smoothing: a note with a long decay took 41 ms to open at attack 0 instead of under 1.
The oscillators run freely, so such a start catches the wave anywhere in its cycle: **a tick there is the instrument's**, and differs from note to note. Attack 8 and up softens it.
Two that were ours, gone since: the gain moved in steps of 16 samples (now a straight line between them), and a silent voice's filter stood still, so that the next note began with what was left in it. It now runs on for 0.25 s after the
voice falls silent or its cutoff moves, which leaves it at rest where its cutoff is.
**Not modelled: thump.** The filter chip leaks some of its cutoff voltage into its output, typically 36 dB under its largest signal over a 1000:1 sweep, 26 dB at worst (its data sheet); after the 7 Hz coupling that is a dull bump, not a tick.

## 9. Handing over
`wv_engine_hand_over()` copies the instrument, about 170 KB, then puts the new copy's voices to rest. The oscillators keep their places and pitches, as they run all the time; the LFO goes on where it was; the output converter starts empty, as
the old copy still plays what was in it. `wv_engine_done()` says when the old one can stop.
