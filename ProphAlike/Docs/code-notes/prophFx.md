# prophFx.c notes

The program's own effects: Distortion, Wah, then Delay, the 2-band EQ and Chorus, or, with Delay/Reverb Select on
REVERB, Distortion, Wah, the EQ and the Reverb. They run at 48 kHz on the voices' sum and make the stereo pair. The
Distortion and the Reverb are integer arithmetic in code ProphAlike and Z1Alike share (§8); the others are floating point.

## §1
Settings become gains through the instrument's level law: a 0..99 setting is setting x 32767 / 99, truncated, over
32768 - except 50, which is exactly a half. Balances are plain fractions of 100, and every Effect Balance is a straight
crossfade: (1 - b) dry + b wet, wet and dry at the same level. A balance moved by its source is no longer a whole
number (prophPlugin §24a), so the gain is taken from the fraction itself.

## §2 Delay
One line, read 576 (n + 1) samples back for Delay Time n (12 ms to 1.2 s). Its feedback is inverted: the line takes
the input minus Feedback (as a fraction) times the damped output, so at 99 the echoes ring on with alternating sign.
High Damp is a one-pole lowpass inside the loop, y = (1 - d) x + d y, d the setting as a fraction, so at 99 nothing
comes back. Its echoes, balance and loop damping were checked with short bursts.

## §3 Chorus/Flanger
One line written with the input plus Feedback (signed fraction) times the left tap, read by two taps with linear
interpolation: left at base + swing x m and right at base + swing x (1 - m), m = (1 + LFO) / 2. Base is 48 (n + 1)
samples for Delay Time n (1-100 ms); swing is 341.3 samples (7.1 ms) times Depth as a fraction. The LFO is the
selected one of LFO 1-4 of the latest voice; the instrument streams it to the effects, which smooth it over 128
samples.

## §4
The program's effects always run; the older effects section's controls no longer reach the sound. A tail kept
across a program change takes these effects with it (prophPlugin notes §18).

## §5 Wah
With k the resonator's damping, c its frequency, g its lowpass gain, all moved by the sweep s:
- c = cLow + (cHigh - cLow) s, cLow from 0.999023 (Low 0) to 0.953126 (99), cHigh from 0.953125 to 0.875010;
- k = 0.977094 - 0.125 (1 - Resonance) s, Resonance as a fraction - so Resonance acts only as the sweep rises;
- g = gLow + (0.96875 - gLow) s, gLow from 0.09946 to 0.90623 with Low.
The filter is r = 8 (1 - k) (c x[n-1] - x[n-2]) + c (1 + k) r[n-1] - k r[n-2], a resonator in lattice form, then
two one-pole lowpasses y = g r + (1 - g) y. Its output, times Level (setting / 99, no special 50), is the wet side.
The sweep is the source's size, |value|, or 1 - |value| for Direction -, smoothed over 128 samples - so an LFO
sweeps the wah twice a cycle. It matches the measured noise response within half a dB from 50 Hz to 18 kHz.
Until 2026-12-22 the input gain had a factor g too many, which made a low sweep up to 20 dB too quiet.
The highpass at the Distortion's input is only in the distorted side.

## §6 2-band EQ
Two peaking bands in series after the Delay, high then low:
high at 1000 x 2^(n/12) Hz and low at 50 x 2^(n/7) Hz for Freq n (0-49), Q = 1 + 0.2 n for Q n (0-29), the gain in dB
as set (-18..+18). Each is the usual peaking biquad - A = 10^(gain/40), b = (1 + aA, -2 cos w, 1 - aA),
a = (1 + a/A, -2 cos w, 1 - a/A) - with its bandwidth term a = w / (2Q), not sin(w) / (2Q), so a band near the top
of its range is a little broader than its Q says. The instrument is within 0.3% of this.

## §7 Output pan
Equal power: left and right gains in a quarter circle, 127 steps from one end to the other, so the centre (64) sits a
third of a degree past 45, times the square root of 2 so the centre keeps
the level the rest was calibrated at. The modulation moves the position by Intensity (as a fraction) times the source times 64 steps, clipped at the ends; it is
streamed like the chorus LFO and smoothed the same way. In the reference, pan 0 is the right side, and the chorus
tap described in §3 as left comes out on the right: both are followed here, so ProphAlike's stereo matches the
reference's.

## §8 The shared Distortion and Reverb
`Shared/pzDistortion.c` and `Shared/pzReverb.c`, with notes of their own. Both work on 24-bit samples with 32-bit gains,
rounding and clipping where the instrument does, because the hard clip, the 16-bit delay lines and the tails can be heard.
This file turns the settings into theirs and scales the sound in and out (§11).

## §9 Distortion
pzDistortion notes. It comes first. While its balance is at rest at 0 it is left out and the sound passes untouched.

## §10 Reverb
pzReverb notes. It takes the EQ's output and makes the stereo pair itself, its dry path, pan and program level
included, in place of the Delay, the Chorus and §7's pan. Selecting it starts it from silence.

## §11 Level and the input scale
The Reverb's pan gains are g sin(angle) and g cos(angle), g = Output Level / 254, times 4 - so the program level is
applied after the effects, where the voices here apply it before them. Matching its dry path to §7's gives the input
as 1.1794 times the voices with their level taken out (127 / (76.14 sqrt 2), voices notes §14); the distortion, the one
effect that cares about level, runs on that and its output is scaled back.

## §12
The settings' own scales are in pzFixed notes §2.

## §13 Pre Delay
Pre Delay n is 96 (n + 1) samples (2 to 200 ms). Time, High Damp and Balance go to the Reverb as they are.
