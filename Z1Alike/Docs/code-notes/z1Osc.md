# z1Osc.c notes

This source is temporary scaffold inherited from an AllAlike instrument template. The sections below preserve its code-comment references only; its behaviour has not been measured against or validated on the Korg Prophecy. Replace each section with Prophecy-specific findings as the corresponding code is implemented.

## §1

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §2

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §4 The edge table
A saw's ramp is not read straight: `ramp()` (§1) looks up how far the sample is from the saw's jump, in table places
stretched by the note's pitch and Soften (§2), and multiplies the phase by the interpolated table value. The table is
`Z1_EDGE_POINTS` (1024) values, built once at start by `z1_edge_build()` in z1Edge.c from three fitted curves joined
at fixed places: places 0-127, the foot of the edge, are a constant, a slope and ten sine harmonics of the span, held
at zero or above; places 128-767 are a plateau plus a ripple, a cosine and sine of 64 places to the cycle (`RIPPLE_POINTS`)
with terms in 1 over the place to settle it; places 768-1023 run on from there as a cosine and sine ripple of the same
period whose size is a short polynomial in the distance travelled through that last span. The curves are a closed
description of the table's shape, evaluated rather than stored, and their constants are fitted ones, not derived.
