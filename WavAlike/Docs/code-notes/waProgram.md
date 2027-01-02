# waProgram.c

## 1. A program file

`.nwp`: a header of 24 bytes (44 in files with a 1 in byte 4), then bits, the first the highest. A version, which sound is
shown, whether both play, the chord, the vibrato's rate; then sound A, sound B and the effects. A dial takes 7 bits and, for
each of the three morphs, a signed 8. The order of a sound's values is `tWaValue`'s. Versions 6 to 8 are read.

## 2. Older programs

Before version 8, Triangle and Saw had no Shape, so a value left there meant nothing. It is cleared, with whatever moved it.
