# pzBrass.c / .h

The brass model behind ProphAlike's and Z1Alike's Brass oscillator: air blown at a lip, the lip opening and closing on
the wave that comes back from the bore, a bore of delay lines and a bell. Each product turns its own controls and the
pitch into a `tPzBrassWords` (prophBrassOsc and z1BrassOsc notes); this file only plays them, a sample a call.

## §1 Numbers
A sample is 24 bits and a coefficient or a filter's state 32, both signed fractions of one. Products and sums are kept
wide (1.0 is 2^47) and clipped only when they are stored. The order of storing, the rounding down and the clipping are
part of the sound: the lip and the bore are one loop, so a difference in a last bit goes round and grows. An edit here is
checked sample for sample against the version before it.

The bore's length is the exception: samples times 65536.

## §2 The air
- **Noise:** white noise (a 32-bit generator, x -> 5x + 1) through a one-pole low-pass, `noiseFilter`.
- **Air:** the breath, plus the noise times its level times the pressure: blowing harder is noisier.
- **Following:** the pressure, breath, lip gain, lip character and the crossfade of §5 each run after their word by a
  one-pole, so a control can jump without a click. The pressure is the slowest, the crossfade the fastest.

## §3 The lip
What reaches the lip is the air plus the wave the bore sends back. It drives a two-pole filter tuned near the note, whose
high-pass is the lip's movement, times the lip gain. A soft bend, x - x|x|/2, times eight times the lip character and
clipped, gives the opening: a half at rest, up to nearly open or nearly shut. The flow into the bore is the opening
times what reached the lip.

The filter is used three times, for the lip, the bore and the bell: `low += tune x band`,
`high = in - low + damping x band`, `band += tune x high`. The damping word is negative; nearer 0 rings longer.

## §4 The sections
Three junctions between the lip and the bore. Each takes the difference between the wave going out and the one coming
back, and adds its share of it to both. The waves coming back are the last sample's, so each junction is a sample long
on the way back. The third adds its share to the flow at the lip rather than to the second's output; this is
deliberate, and evening it out would change the samples.

## §5 The bore
Two delay lines share one memory, half of it each, and both are read at the same length, whole samples and a
fraction between two neighbours. The length glides after its word. `fade` says how much of the wave goes into, and is
heard from, the first line; the second has the rest. Turning it round (`pz_brass_swap_lines()`) moves the sound from
one line to the other, so a new length starts in an empty line while the old one dies away.

`now` steps down a sample at a time, so a read at `now + n` is what was written n samples ago. The length starts from 0
after a reset; while it is under a sample the first line's read falls on the second's oldest sample, silence in an
empty bore.

At the far end a two-pole low-pass, `boreFilter` with `boreDamping`, times `feedback`, sends the wave back into the
third section.

## §6 The bell
The two-pole filter again on the wave at the bore's end: its high-pass for an open bell, its band-pass for a mute. The
output is that at just over full scale (1.01), clipped.

## §7 Checked
Rewritten 2026-12-24 and compared with the version before it, sample for sample: 32 million samples through both
products, with controls changing as it ran, notes from rest and on a sounding bore, and words over their whole range.
Every sample the same, and 25 % quicker.
