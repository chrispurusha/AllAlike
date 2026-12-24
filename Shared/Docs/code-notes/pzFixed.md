# pzFixed.h

The integer arithmetic the Distortion (pzDistortion), the Reverb (pzReverb), the Reed (pzReed) and the Pluck (pzPluck) share.

## §1 Samples, gains and sums
- A sample is 24 bits, 23 of them fraction: full scale is 1.
- A gain is 32 bits, 31 of them fraction, so the largest is just under 1 (`PZ_ALMOST_ONE`). `PZ_UNITY` is exactly 1 and
  is only for lifting a sample into a sum.
- A product is rounded down to 47 fraction bits, and products are added at that precision, with room above full scale.
  A sum is clipped and rounded down once, when it becomes a sample (`pz_sample`) or a gain-sized value (`pz_fine`).

Rounding is always down, never to nearest, so negating a sample by a gain of -(just under 1) gives one less than
`-v` for a negative v: `~v`.

## §2 Settings as gains
Controls are worked out to 16 bits. `pz_spread` turns the 16-bit value h into a gain with h in the top half and 2h in
the bottom, which runs a little past h / 32768 so that the largest h comes nearer to 1; where a control must reach the
end, its last step is `PZ_ALMOST_ONE` itself. A 0..99 setting is n x 32767 / 99, rounded down, except 50, which is
exactly a half. A balance is b x 32767 / 100 of any b, whole or not, since a modulated one falls between the steps.

## §3 Glides
A gain that would click if it jumped moves by 1/128 of the way to its setting each sample, on the top 24 bits of both.
It is 1/128 less the smallest step, so a glide settles a little short of its setting.

## §4 Noise
A 32-bit generator, x -> 5x + 1, through a one-pole low-pass. The Reed's breath and the Pluck's attack take theirs here.
