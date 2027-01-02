# waWaves.c

## 1. Tables

62 tables under the numbers and kinds the instrument has: organs, electric pianos, bells, bright and resonant ones. **Ours
are made from a few numbers each** (`kTable`): bars, a digit a harmonic in 3 dB steps, or a slope in dB an octave with up to
three peaks. A table has a cycle every quarter octave, each with only the harmonics that fit it. All are equally loud.

## 2. Tables from elsewhere

A cycle is stored at four readings to each of its own, interpolated once as it is made, so that the voice reads between
neighbours cheaply.

## 3. Sampled waves

22 single waves, a recording every four keys, 0.35 s long and looped, from a slope and peaks that stay at their own
frequencies as the key changes. The harmonics are slightly out of tune with one another, so that the wave moves.
