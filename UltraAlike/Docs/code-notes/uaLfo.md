# uaLfo - notes

A voice's two LFOs as the E5000 runs them, in whole numbers, moving once every 10 ms. Measured against the E5000
(2026-12-13): a triangle at rate 40 on the cutoff matched the instrument's output at its rate (2.96 dB over a swept
sine, against 15 and 17.6 dB at rates 38 and 42), starting at phase 0; 1.8 dB once the 10 ms ticks are lined up with
the take, which they cannot be in general because the instrument's ticks run regardless of when a note starts.

## 1. What it is
A 16-bit phase, a rate 0-127, a shape, a delay and a variation. Its two outputs are E-mu's Lfo~ (the shape's value,
-2048..2048 for most shapes) and Lfo+ (that plus 2048).

## 2. Starting
An LFO that restarts with each note starts at phase 0 with both outputs at 0 until its first tick. A free-running one
starts where it would be had it run since the instrument started: the phase is the ticks since the start times its
step. Variation adds a random 0..variation x 255 / 256 to the rate, held to 127, once a note. A random shape starts
at a random value.

## 3. Each tick
While the delay lasts (`kDelayTicks`, 0 to 2169 ticks, 21.7 s), Lfo~ is 0 and Lfo+ keeps what it started with. After
it, the phase moves by half the rate's step (`kRateStep`): rate 0 is a cycle in 13 s, rate 127 about 18 Hz.

## 4. Its outputs on a cord
Through a cord at 100 % to the cutoff, Lfo~ moves it +-127 steps (uaBankVoice notes §17).

## 5. The shapes
256 points a cycle, E-mu's numbering: 0 triangle, 1 sine, 2 sawtooth (rising, starting just above 0), 3-7 squares and
pulses high for the first 1/2, 1/3, 1/4, 1/6 and 1/8 of the cycle, 8-11 and 15 stepped patterns in semitones (4096
an octave: octaves up and down; root, fifth, octave, fifth; root, fourth, fifth; down 2, 5, 2; the sixteen-step one in
`kHemiquaver`), 12 sine plus its second harmonic, 13 sine with odd harmonics at 1/3 and 1/5, 14 a sine with noise in
it (`kSineNoise`, the one tabulated), -1 random, a new value each cycle. All but 12 and 13 are the instrument's
values exactly; those two are within 1 and 14 of 2048.

## 6. Cords to its rate and trigger (2026-12-22)
A cord to an LFO's rate adds a quarter of its word to the rate, held to 0..127. One to its trigger starts the cycle again
as it rises above 0.
