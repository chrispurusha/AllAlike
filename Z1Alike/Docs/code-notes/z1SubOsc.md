# z1SubOsc.c / .h

The sub oscillator's Saw and Square with their edges softened, as on the Z1. Its Sine and Triangle, its phase and its
pitch are `pzSubOsc`'s (Shared), which match the Z1 as they are. Measured 2026-12-29 on a plain program, the Sub alone,
keys 36 to 96.

## §1 The saw

The oscillators' own saw (pzOsc) at its softest-allowed edge for the pitch. At key 60 the Z1's Sub and its OSC 1 are the same
saw on every partial. Before, the Sub was the bare phase, which folded back. Left: from key 72 up the Z1's is
duller above 8 kHz (key 84: 3 dB at 8.4 kHz, 16 at 16.7).

## §2 The square

Each edge leaves its level along a parabola and meets the other in a sharp corner:
`2(1 - d/width)^2 - 1`, d the way still to go to the corner. The width is `SQUARE_WIDTH` x the root of the pitch in
hertz, in cycles (0.036 at key 36, 0.072 at 60, 0.144 at 84), and never more than `SQUARE_MOST` (key 96 reads 0.16). Before, it was a triangle
times 256, 13 to 15 dB too bright from the 33rd harmonic at key 48. Now the odd harmonics up to the 129th are within 1 dB
of the Z1's at keys 36 to 84, and within 4 at 96.
