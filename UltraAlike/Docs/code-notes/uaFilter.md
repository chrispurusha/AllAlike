# uaFilter.c notes

## 1. What it is
A voice's filter, as an EOS bank sets it: E-mu's filter id, a frequency 0..255 and a Q 0..127. The 2-, 4- and 6-pole
lowpasses (ids 0x01, 0x00, 0x02) are about 80% of the voices in a hundred banks across the owner's library (4-pole
47%, 2-pole 31%, 6-pole 2%); §2 to §5 are about them. Since 2026-12-22 the rest of the E5000's types play too (§7):
highpasses, bandpasses, swept EQs, phasers, the flanger, the vocal formants and the four morphing types. An id that is
none of them plays unfiltered.

The three lowpasses are the same two-pole stage, once, twice or three times. The E5000's filters are Z-plane filters: a stage
is a pair of poles described by two frames, one for the frequency at its bottom and one at its top, and it moves
between them as the frequency moves.

Measured against the E5000 on 2026-12-13 (a 20 Hz - 20 kHz sweep through every type at frequencies 96..255 and
Q 0, 32, 64, 96 and 127, 101 takes): the filter's response, passband level included, is within 0.24 dB RMS of the
instrument's in the median take and within 0.7 dB in nine takes of ten.

## 2. The frames
Each frame is a pair of bytes: X sets how near the poles are to the unit circle and F, mostly, their angle (§3). The lowpass has one pair of frames
for every step of eight in Q (`kLowpassFrames`); a higher Q lowers X in both frames, so the poles sit nearer the unit circle, and raises the top frame's F a little. The stage moves between the frames on a straight line in X and F as
the frequency goes from 0 to 255, plus the small measured offsets of §4.

Q acts in those steps and nothing between: measured on the E5000 (2026-12-13, 4-pole, frequency 128), Q 2, 4 and 6
differ from Q 0 by no more than take-to-take noise (0.6 dB), and Q 8 and 12 are identical (+2.95 dB at 800 Hz). The
offsets of §4 are read at the step's own Q for the same reason, so the model is stepped exactly as the instrument is.
Rows for Q 8, 16 and 24 were measured for it (§4); the 4-pole's step at Q 8 is now +3.1 dB at 800 Hz against the
E5000's +2.95, and at Q 16 +4.4 against +4.3.

The 6-pole's three stages all take their frames from three quarters of the Q, not the Q itself: that is what makes
its resonance at Q 127 about 42 dB over the passband rather than the 52 three full-Q stages would give.

## 3. The stage
A stage is a two-pole recursion with unity gain at DC: `y = (1 + a1 + a2) x - a1 y[-1] - a2 y[-2]`. Its two
coefficients are kept the way E-mu's dynamic-filter patent (US 5,170,369, D. Rossum, 1992, now expired) describes, so
that a straight line between frames sweeps the filter evenly to the ear:
- X is `1 - a2` - for a pole pair near the unit circle, twice its distance from it - logarithmically encoded;
- F is the difference `(2 + a1) - (1 - a2)` - about twice the square of the poles' angle - encoded the same way.
An 8-bit code (`decode`) is a 4-bit exponent and a 4-bit mantissa: `(16 + mantissa) x 2^exponent / 16`, a doubling
every 16 steps, straight in between; a code between two whole ones, as the line between frames gives, decodes the
same way. The decoded values are scaled by `B2_SCALE` and `DIFF_SCALE`, the two constants fitted to the fifty 2-pole
takes (0.34 dB RMS with nothing else). `1 - a2` is held at 1 at most, which keeps the poles real near fully open.

The coefficients are those of a 44.1 kHz stage, which fitted the captures a little better than 48 or 39 kHz. At
another host rate the same poles are kept: each is raised to the power `44100 / rate` and the coefficients rebuilt.

A lowpass made this way is not an analogue one near the top: there the poles move into the middle of the unit circle,
and the stage opens out to nothing - fully open, all three lowpasses are flat to 18 kHz on the E5000.

## 4. The offsets
What the law of §3 misses, measured: for each of Q 0, 8, 16, 24, 32, 64, 96 and 127 and each of frequency 64, 96, 128, 160, 192,
208, 224, 240, 248 and 255, the X and F that make the stage match that take exactly (`kCorrection`), interpolated in
between. F needs almost none (within half a step nearly everywhere). X is about 1.7 steps high throughout, and at low
Q near the top of the range it rises less steeply than the straight line between the frames (up to 12 steps less at
Q 0, frequency 248). Below frequency 64 the offset at 64 is held.

Q 8, 16 and 24 were added on 2026-12-13 from 2-pole takes at the same ten frequencies, the passband level left free
(§5 fits it on its own): from frequency 160 up each take is matched within 0.03 dB, where interpolating between Q 0
and 32 was 0.2-0.7 dB out. At 64 and 96 the filter is nearly closed and the takes hold too little above it to settle
the offsets - very different values fit equally well - so those cells keep the line between Q 0 and 32. The same fit
reproduces the Q 0, 32 and 64 rows within 0.15 steps from frequency 160 up, and replaced the Q 32 cell at frequency
128, which had been left at zero (0.37 dB against 0.45).

## 5. The passband's level
Resonance costs level. In dB a Q step (`kLossDb`), for the 4-pole: 0, 1, 2, 3, 5, 6, 7, 9, 10, 12, 13, 15, 17, 19,
21, 21. The 2-pole loses half of it, rounded up; the 6-pole twice it, at its own three-quarter Q (§2). Measured:
3.7, 5.3, 9.4 and 11.2 dB for the 2-pole at Q 32, 64, 96 and 127; 21.2 for the 4-pole and 33.5 for the 6-pole at
Q 127, all at frequency 192. The fall is about 7% more at the bottom of the range and 5% less at the top, which is
taken as a straight line through frequency 96..255 (12.3% across it).

## 6. Gliding between settings
A voice's filter is set at each 10 ms modulation tick. Set at once, every change of frequency or Q stepped the
coefficients and the passband level (§5: 1-2 dB a Q step) in one frame, and a Q dial turned on a held note zippered
(owner, 2026-12-13). From a note's second tick on, `ua_filter_glide` moves a1, a2, g0 and the level in a straight
line over the tick to the new setting; a note's first setting, and a change of type, are taken at once. The
coefficients in between stay stable, the stable pairs (a1, a2) being a convex region. A filter-envelope sweep is
unchanged by it within 1% (OBe Lead's spectral centroid, 0.02 to 0.9 s), and the jump the first tick made shrinks
to under half. Q still moves in the E5000's steps of eight (§2), only now smoothly from one to the next.

## 7. The other types: three sections
Every type but the lowpasses is a pole pair followed by two sections of a pole pair and a zero pair each. A pair is
two frames, one for the frequency's bottom and one for its top, in the same 8-bit codes as a lowpass stage (§3), and
moves between them with the frequency; Q moves the frames. A section whose poles and zeros sit on each other does
nothing and is skipped, and starts empty when it begins to act.

The coefficients belong to 44.1 kHz. At another host rate every root is raised to 44100/rate, as §3 does, and each
section's level is matched at DC. At 48 kHz the response stays within 0.4 dB of the 44.1 kHz one. At 96 kHz it is
within about 2 dB, except Phaser 2 (5 dB) and 2EQ+Lowpass (7 dB) near the top of the band.

Checked by calculation, not yet against captures: each type's response agrees with the design it comes from within
0.05 dB over 14 types, every third Q and six frequencies. Only the lowpasses have been measured on the hardware.

## 8. Levels and the clip
The first pole pair has unity gain at DC; the sections with zeros run at the level their coefficients give, except the
vocal types, where every pair is at unity. A type then has a level of its own, in dB, some falling with Q. A sample past
7.0 on its way through is clipped hard, which keeps a high-Q peak bounded (random jumps between types, frequencies and
Q stayed below 8.7).

## 9. The morphing types' settings
Six numbers of 0..127 beside frequency and Q, where the frequency is the morph's position.
- Dual EQ Morph, 2EQ+Lowpass and 2EQ Morph+Expression: for each of two EQs its frequency at the bottom, its frequency at
  the top, and its gain (64 flat, about 0.75 dB every two steps). Q raises both gains in the first, is the lowpass's
  resonance in the second and a lowpass's cutoff in the third.
- Peak/Shelf Morph: a frequency, a shelf and a peak at the bottom, and the same at the top. Q raises both peaks.

## 10. The response
`ua_filter_response` gives the level at a frequency from the coefficients as they stand, for drawing and for tests.
