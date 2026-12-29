# pzReverb.c / .h notes

The Reverb both products share, at 48 kHz: one input, a stereo pair out, its dry path, pan and level included.

## §1 The input
A high-pass at a few hertz, a gain that leaves the lines headroom, and the Pre Delay.

## §2 Spreading
Two all-passes in a row turn each sound into a burst of small ones. Every delay here is a prime number of samples,
so that no two lines repeat together.

## §3 The combs
Four, side by side, 100 to 113 ms long. Each is heard twice, part of the way along on one side and at its end on the
other, which gives the two sides different echoes of the same room.

## §4 Decay and damping
Time 0..99 is 0.1 to 10 s for the sound to fall 60 dB. Each comb's feedback comes from its own length, so all four fall
together. High Damp is a one-pole in each loop, scaled by the length for the same reason.

## §5 The sides
One more all-pass on each side, then the Balance, the pan and the level.

## §6 Upside down
The instruments' reverb turns the whole sound over, the direct part with it. Alone it cannot be heard; it is kept so that a
recording lines up with an instrument's.
