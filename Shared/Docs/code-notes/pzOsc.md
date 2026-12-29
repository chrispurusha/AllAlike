# pzOsc.c / .h notes

A band-softened saw, square and double saw, read through the shared edge table (edgeCurve notes). The Z1's sub oscillator
plays its saw through it.

## §1 A sample
A saw is its phase, bent towards 0 near its jump: how far the phase is from the jump, times `stretch`, is a place in the edge
table, and the table's value there scales the phase. A square is one such saw less another half a cycle or
so along; a double saw is two added.

## §2 The stretch
The higher the note, the wider the softened part, so the corner keeps its size in time. Soften narrows the stretch further, in
sixteenths of an octave.
