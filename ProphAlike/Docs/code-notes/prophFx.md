# prophFx.c notes

The program's own effects, read from the instrument's effects program and its words: Wah, then Delay, then Chorus
(the order the program runs them, with the distortion before and the 2-band EQ between Delay and Chorus, neither
built yet). They run at 48 kHz on the voices' sum and make the stereo pair.

## §1
Settings become words through the instrument's level law: a 0..99 setting is setting x 32767 / 99, truncated, over
32768 - except 50, which is exactly a half. Balances are plain fractions of 100, and every Effect Balance is a straight
crossfade: (1 - b) dry + b wet, wet and dry at the same level.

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
across a program change plays dry.

## §5 Wah
With k the resonator's damping, c its frequency word, g its lowpass word, all moved by the sweep s:
- c = cLow + (cHigh - cLow) s, cLow from 0.999023 (Low 0) to 0.953126 (99), cHigh from 0.953125 to 0.875010;
- k = 0.977094 - 0.125 (1 - Resonance) s, Resonance as a fraction - so Resonance acts only as the sweep rises;
- g = gLow + (0.96875 - gLow) s, gLow from 0.09946 to 0.90623 with Low.
The filter is r = 8 (1 - k) g (c x[n-1] - x[n-2]) + c (1 + k) r[n-1] - k r[n-2], a resonator in lattice form, then
two one-pole lowpasses y = g r + (1 - g) y. Its output, times Level (setting / 99, no special 50), is the wet side.
The sweep is the source's size, |value|, or 1 - |value| for Direction -, smoothed over 128 samples - so an LFO
sweeps the wah twice a cycle. Found by fitting the instrument's samples, traced word by word, as a recursion at
four settings, exact to rounding; it matches the measured noise response within half a dB from 50 Hz to 18 kHz.
The instrument's input stage also has a highpass, (1 - z^-1) / (1 - 0.984375 z^-1), but it feeds only the
distortion branch.

## §6 2-band EQ
Two peaking bands in series after the Delay, high then low, read from the instrument's words over every setting:
high at 1000 x 2^(n/12) Hz and low at 50 x 2^(n/7) Hz for Freq n (0-49), Q = 1 + 0.2 n for Q n (0-29), the gain in dB
as set (-18..+18). Each is the usual peaking biquad - A = 10^(gain/40), b = (1 + aA, -2 cos w, 1 - aA),
a = (1 + a/A, -2 cos w, 1 - a/A) - with its bandwidth term a = w / (2Q), not sin(w) / (2Q), so a band near the top
of its range is a little broader than its Q says. The words match this to 0.3%.

## §7 Output pan
Equal power: left and right gains in a quarter circle, with 64 steps from one end to the centre and 63 from there
to the other, times the square root of 2 so the centre keeps the level the rest was calibrated at. The modulation
moves the position by Intensity (as a fraction) times the source times 64 steps, clipped at the ends; it is
streamed like the chorus LFO and smoothed the same way. In the reference, pan 0 is the right side, and the chorus
tap described in §3 as left comes out on the right: both are followed here, so ProphAlike's stereo matches the
reference's.
