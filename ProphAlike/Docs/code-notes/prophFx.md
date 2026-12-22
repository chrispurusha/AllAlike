# prophFx.c notes

The program's own effects, read from the instrument's effects program and its words: Distortion, Wah, then Delay,
the 2-band EQ and Chorus - the order the program runs them - or, with Delay/Reverb Select on REVERB, Distortion, Wah,
the EQ and the Reverb. They run at 48 kHz on the voices' sum and make the stereo pair. The Distortion and the Reverb
are the instrument's own program run word for word (§8); the others are models of it.

## §1
Settings become words through the instrument's level law: a 0..99 setting is setting x 32767 / 99, truncated, over
32768 - except 50, which is exactly a half. Balances are plain fractions of 100, and every Effect Balance is a straight
crossfade: (1 - b) dry + b wet, wet and dry at the same level. A balance moved by its source is no longer a whole
number (prophPlugin §24a), so the word is taken from the fraction itself.

## §2 Delay
One line, read 576 (n + 1) samples back for Delay Time n (12 ms to 1.2 s). Its feedback is inverted: the line takes
the input minus Feedback (as a fraction) times the damped output, so at 99 the echoes ring on with alternating sign.
High Damp is a one-pole lowpass inside the loop, y = (1 - d) x + d y, d the setting as a fraction, so at 99 nothing
comes back. Checked against the instrument's words for every time, and its echoes, balance and loop damping by
short bursts.

## §3 Chorus/Flanger
One line written with the input plus Feedback (signed fraction) times the left tap, read by two taps with linear
interpolation: left at base + swing x m and right at base + swing x (1 - m), m = (1 + LFO) / 2. Base is 48 (n + 1)
samples for Delay Time n (1-100 ms); swing is 341.3 samples (7.1 ms) times Depth as a fraction. The LFO is the
selected one of LFO 1-4 of the latest voice; the instrument streams it to the effects, which smooth it over 128
samples. The taps were read from the instrument's delay-memory addresses sample by sample.

## §4
The program's effects always run; the older effects section's controls no longer reach the sound. A tail kept
across a program change takes these effects with it (prophPlugin notes §18).

## §5 Wah
With k the resonator's damping, c its frequency word, g its lowpass word, all moved by the sweep s:
- c = cLow + (cHigh - cLow) s, cLow from 0.999023 (Low 0) to 0.953126 (99), cHigh from 0.953125 to 0.875010;
- k = 0.977094 - 0.125 (1 - Resonance) s, Resonance as a fraction - so Resonance acts only as the sweep rises;
- g = gLow + (0.96875 - gLow) s, gLow from 0.09946 to 0.90623 with Low.
The filter is r = 8 (1 - k) (c x[n-1] - x[n-2]) + c (1 + k) r[n-1] - k r[n-2], a resonator in lattice form, then
two one-pole lowpasses y = g r + (1 - g) y. Its output, times Level (setting / 99, no special 50), is the wet side.
The sweep is the source's size, |value|, or 1 - |value| for Direction -, smoothed over 128 samples - so an LFO
sweeps the wah twice a cycle. Found by fitting the instrument's samples, traced word by word, as a recursion at
four settings, exact to rounding; it matches the measured noise response within half a dB from 50 Hz to 18 kHz.
Until 2026-12-22 the input gain had a factor g too many, which made a low sweep up to 20 dB too quiet.
The instrument's input stage also has a highpass, (1 - z^-1) / (1 - 0.984375 z^-1), but it feeds only the
distortion branch.

## §6 2-band EQ
Two peaking bands in series after the Delay, high then low, read from the instrument's words over every setting:
high at 1000 x 2^(n/12) Hz and low at 50 x 2^(n/7) Hz for Freq n (0-49), Q = 1 + 0.2 n for Q n (0-29), the gain in dB
as set (-18..+18). Each is the usual peaking biquad - A = 10^(gain/40), b = (1 + aA, -2 cos w, 1 - aA),
a = (1 + a/A, -2 cos w, 1 - a/A) - with its bandwidth term a = w / (2Q), not sin(w) / (2Q), so a band near the top
of its range is a little broader than its Q says. The words match this to 0.3%.

## §7 Output pan
Equal power: left and right gains in a quarter circle, 127 steps from one end to the other, so the centre (64) sits a
third of a degree past 45 - the host's pan words say so (§11) - times the square root of 2 so the centre keeps the
level the rest was calibrated at. The modulation
moves the position by Intensity (as a fraction) times the source times 64 steps, clipped at the ends; it is
streamed like the chorus LFO and smoothed the same way. In the reference, pan 0 is the right side, and the chorus
tap described in §3 as left comes out on the right: both are followed here, so ProphAlike's stereo matches the
reference's.

## §8 The program, run word for word
Selecting REVERB loads a second program into the effects processor; CHORUS&DELAY loads the first. Both start with
the same input stage and distortion, then the wah and the EQ; the REVERB program then has the reverb, its own dry
path and the output pan. `prophFxProgram.inc` is that program translated instruction by instruction, the way the
Brass is (prophBrassOsc notes §1): the multiplier's read lag, the product register's saturation (the host starts
the processor with it on), and the delay memory in 16-bit words, whose accesses take six steps and whose writes keep
the top 16 bits. Checked against the instrument's own run sample by sample: every register, coefficient and data
word and every delay write agreed in 1160 of 1170 frames, and the other ten are frames where the host rewrote the pan
words partway through. `kFxImage` is the coefficient memory as the host loads it; §9 and §13 rewrite the words the
controls move, and the program computes the rest of what changes (the smoothed balances and pan) itself.

## §9 Distortion
The program's first 85 instructions, run alone with their delay accesses left out (those belong to the reverb):
a highpass at the input, the gain, three saturating x16 stages (a hard clip), a cubic soft shaper, Level, the Tone
shelf and a lowpass, then the balance against the dry input. Its words:
- Gain n: 0x800000 + 3838 x step(n), step(n) = n x 32767 / 99 truncated, 50 exactly 16384 (1/256 to 1/16);
- Level n: n / 198 as a 32-bit fraction;
- Tone n: a first-order low shelf, -24 dB at the top, its corner 100 x 2^(n/14) Hz (100 Hz to 13.4 kHz), made with the
  bilinear transform: pole (1 - k) / (1 + k), zero at the same with k x 10^(24/20), k = tan(pi f / 48000), and a
  gain word of 0.25 (1 - pole) / (1 + zero word) - within a bit of every word the host writes for 0-99;
- Balance b: b x 32767 / 100 spread over the word (§12), 100 the largest word.
The program smooths Gain and Balance itself. While the balance and its smoothed value are both zero the block passes
its input untouched, so it is not run.

## §10 Reverb
The whole REVERB program, with the 2-band EQ's output written over its own at pc 8E: everything after that point -
a DC-blocking highpass, a pre-delay line, two input allpasses, four damped combs and two output allpasses, the
balance, the pan and the program level - is the instrument's. The front of the program runs on silence, since the
distortion, wah and EQ before it are run separately. Selecting REVERB clears its delay memory, as loading the program
does on the instrument.

## §11 Level and the input scale
The host writes the pan as two words, -g sin(angle) and -g cos(angle) (§12's spread, negated), with g = Output Level /
254 - so the program level is applied after the effects, where the voices here apply it before them. The left output
is 4 g sin(angle) times the input word, the right 4 g cos(angle). Matching the dry path to §7's gives the input word
as 1.1794 times the voices with their level taken out (127 / (76.14 sqrt 2), voices notes §14); the distortion, the one
effect that cares about level, runs on that and its output is scaled back.

## §12 The host's words
Most words are a 16-bit value h spread over 32 bits: h in the top half and 2h in the bottom (0x3FFF -> 0x3FFF7FFE).
A full-scale value is written as 0x7FFFFFFF instead, and a negative one as the negated spread of its magnitude.

## §13 Reverb words
- Pre Delay n: the pre-delay tap at 96 (n + 1) samples (2 to 200 ms);
- Time n: each comb's feedback 10^(-3 L / (4800 (n + 1))), truncated to 16 bits, for loops of L = 5453, 5281, 4849 and
  4801 samples - a decay of 0.1 (n + 1) s (0.1 to 10 s) - within 2 in the 16-bit value of every word written;
- High Damp n: each comb's lowpass coefficient d = step(n) x s / 32768, with s = 32768, 31735, 29138 and 28850 for the
  four combs (their lengths over the first's, so every comb damps alike in time), written as d and -(1 - d); within a
  bit of every word;
- Balance b: as the Distortion's.
