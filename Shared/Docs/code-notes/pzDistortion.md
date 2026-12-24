# pzDistortion.c / .h

The Distortion of a program's effects, one mono sample at a time at 48 kHz, for ProphAlike and Z1Alike. In order:
highpass, gain, hard clip, soft shaper, Level, Tone, a peaking band, and the balance against the dry input. The
arithmetic is pzFixed's. Gain and Balance glide (pzFixed notes §3); the other settings take effect at once.

## §1 Highpass
(1 - z^-1) / (1 - 0.984375 z^-1): a DC blocker, 120 Hz.

## §2 Gain and the clip
Gain n is (1 + 3838 step(n) / 2^23) / 256, step(n) the 16-bit setting (pzFixed notes §2): 1/256 at 0 to 1/16 at 99. Three
stages of x16, each clipped at full scale, bring it to 16..256.

## §3 Shaper
The clipped sample x 0.203125 goes through 4 x (1 - |x|)^3, a soft curve that takes the corners off the clip.

## §4 Level and Tone
Level n is n / 198. The sound is then taken down to a quarter, as headroom for §5, and Tone n is a first-order shelf
that leaves the bass and takes the treble 24 dB down, its corner 100 x 2^(n/14) Hz (100 Hz to 13.4 kHz). By the bilinear
transform, with k = tan(pi f / 48000), the pole is at (1 - k) / (1 + k) and the zero is at the same with k x 10^(24/20); the
gain that keeps the bass level is stored at a quarter and made up after the product.

## §5 Peaking band
A fixed second-order band, 12 dB up at 12.3 kHz and level at both ends. Its gains are over 1, so they are stored at a
quarter and the sum is multiplied by 4. The filter remembers its output as a sample; the balance takes the same output
at 32 bits.

## §6 Balance, and at rest
wet x b + dry x (1 - b). While the setting and the glide are both 0 the caller leaves the block out and the sound passes
untouched. After a reset it runs for one block first, whatever the balance.
