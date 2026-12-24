# kaiserHalf.c notes

Used by OneShot and UltraAlike: the filter by both effects' 2x oversampling, `kaiser_bessel_i0()`, the Kaiser window's
Bessel function, by UltraAlike's interpolation kernels too. SynthLib's `halfband.c` is a different filter (139 taps,
100 dB, decimating only).

## §1 The half-band filter
A 47-tap low-pass at a quarter of the doubled rate, a sinc under a Kaiser window of beta 8. Every other tap is 0 but
the centre, which is 1/2, so only the 24 others are worked out and kept: 24 multiplies a phase, up or down. They are
scaled so that they and the centre sum to 1, unity at DC.
