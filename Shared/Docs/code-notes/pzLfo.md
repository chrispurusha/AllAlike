# pzLfo.c / .h notes

The LFO both products use: 32 waves, delay, fade and offset. It moves in ticks, which each product times (its
Modulators notes §3), and holds its value between them.

## §1 The waves
Each is worked out from the phase, 0 to 1.
- The sines, triangles, saws and squares, at up to four starting points.
- The steps: a triangle or saw read in three, four or six equal levels.
- The cubes: a rising or falling saw cubed, a triangle cubed (Exp Tri), and one low for most of its cycle with a sharp peak.
- Growl: a raised cosine squared and turned over. Guitar: a string bent up slowly and let go.
- The random waves draw values that wander (pzParts notes §8), at the start of a cycle or at both its halves: a triangle of random
  height, a square of random height, a held value, a triangle whose peaks come early or late, a line from each value to the next,
  and a plain triangle with a random start.
A voice seeds its draws once and they go on from note to note.

## §2 Delay, fade and offset
Delay holds the wave where it stands, 30 s at 99. Fade In then brings it up from nothing; a Fade
below 0 runs at full depth through the Delay and fades out after it. A fade of 1 to 50 grows evenly to about a second; 51
starts a second, slower scale at about 0.6 s and 99 is about 5 s, so 51 really is faster than 50. Offset makes room for itself:
`wave (1 - |offset|) + offset`.

## §3 Moving the rate
A rate is a whole number of 65536ths of a cycle a tick, rounded down, so that a wave with jumps makes them on the right tick.
A modulation of 0..1 takes the rate towards eight times itself, or the fastest setting if that is nearer; 0..-1 slows it to a stop.

## §4 Pitch intensity
An intensity of -99..99 is semitones along straight lines, fine at first for vibrato: 0.19 at 6, 1 at 19, 4 at 43,
12 at 75, 24 at 99.
