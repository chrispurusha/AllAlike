# pzPluck.c / .h

The plucked string behind ProphAlike's and Z1Alike's Pluck oscillator: the attack noise's filter, the edge of the push, two
delay lines with their filters, and the output. Each product works its controls out into a `tPzPluckWords` and shapes the
push itself (prophPluckOsc and z1PluckOsc notes), then calls the functions here in the header's order, a sample at a time.

## §1 Numbers
As pzFixed: a sample is 24 bits, a gain or a filter's state 32, a sum clipped only when it is stored. The string is a loop, so
the order of storing and the rounding are part of the sound.

## §2 The string's words
The lengths are samples x 65536. They, the loop's gain and the dispersion run after their words by a one-pole, 1/128 a
sample for the lengths, a little slower for the others; `pz_pluck_start()` puts a voice's first note on its lengths.
`at` steps down a sample at a time, so a read at `at + n` is what was written n samples ago. The string is struck in two
places at once: before line A (`intoA`) and before the dispersion (`intoSpread`).

## §3 The attack
- **Noise:** through a state-variable filter - `low += fc x band`, `high = in - low + damping x band`,
  `band += fc x high` - and the output `noiseType` names, times the noise level.
- **Edge:** a one-pole on the push, `s = s (1 - edge) + 2 edge x push`: a gain of two.

## §4 The loop
1. Line A between two samples by a first-order allpass, coefficient (1 - f/2)(1 - f) for a fraction f.
2. The loss, `y += loss x (x - y)`, and the loop's gain.
3. Four first-order allpasses, `y = -a x + x' + a y'`, a the dispersion.
4. A sign change into line B, read on a line between two samples, one sample further on than its length.

A loss word of -1 makes `keep` wrap to just under 0 in fixed point.

## §5 The output
Half the sum of the two struck places, through a DC block (y = x - x' + 0.977 y'), a first-order shelf,
4 (0.199 x - 0.191 x' + 0.249 y'), and a gain of 1.8.

## §6 Floating point
The same in doubles, clipped to -1..1 where the fixed point stores a sample.
