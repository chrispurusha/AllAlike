# edgeCurve.c notes

## §1 The edge table
A saw's ramp is not read straight: `ramp()` (`pz_osc_sample()`'s in pzOsc.c, or the product's own) looks up how far the sample is from the saw's jump, in table places
stretched by the note's pitch and Soften, and multiplies the phase by the interpolated table value. The table is
`EDGE_CURVE_POINTS` (1024) values, built once at start by `edge_curve_build()` in edgeCurve.c from three fitted curves joined
at fixed places: places 0-127, the foot of the edge, are a constant, a slope and ten sine harmonics of the span, held
at zero or above; places 128-767 are a plateau plus a ripple, a cosine and sine of 64 places to the cycle (`RIPPLE_POINTS`)
with terms in 1 over the place to settle it; places 768-1023 run on from there as a cosine and sine ripple of the same
period whose size is a short polynomial in the distance travelled through that last span. The curves are a closed
description of the table's shape, evaluated rather than stored, and their constants are fitted ones, not derived.

Used by Sn2Alike, Nl3Alike, ProphAlike and Z1Alike.
