# p2Env.c / p2Env.h - notes

One generator for both envelopes: the instrument's two run the same laws (findings 2026-12-23).

## 1. The times
The generator steps once a millisecond; the engine works out the same step for whatever time has passed.
- **Attack** adds the same amount each step. From nothing to full takes (v + 6)^3 / 268 ms below 57, never less than
  1 ms, and 65535 / (128 - v) ms from there.
- **Decay and release** cover a share of the way still to go each step: from 10 to 84 one over
  1.91285 e^(0.0873388 v) - 0.50664 ms; from 85 (264.74 - 2.0876 v) / 262144; below 10 a quadratic in the exponent,
  and at 0 the whole way at once.
All within 1% of the instrument's steps, attacks under 10 ms apart, and in line with the October captures the earlier tables came from
(attack to -1 dB, release to -40 dB, every eight steps). `kSustainDb` remains the measured sustain table (§2).

## 1a. Where a decay settles
At (256 S + 255) / 32767 of full: Sustain 0 rests just above nothing (0.8%), not at it.

## 2. Generator and VCA curve
The generator is simple: a linear attack from 0 to 1, then an exponential decay towards the sustain level
(§1a), and an exponential release towards 0. What the ear hears is the VCA's response to it, `p2_env_vca_gain()`.
That response is the measured sustain table read as a curve of the envelope's level. One curve explains three
separate measurements (findings, "one generator, one VCA curve"):
- the sustain levels;
- the amp attack's slow start (−40/−20/−6 dB at E ≈ 0.12/0.38/0.71, against 0.13/0.39/0.73 measured);
- the filter envelope decaying more slowly in log terms than the amp envelope (E's time constant 0.48 s against
  0.53 s measured at decay 64).

The times were measured at the output, so they convert to the generator through where the curve crosses
−1 dB (E = 0.916) and −40 dB (E = 0.138). The filter envelope is the same generator with no curve: it adds
2 × (amount − 64) × E cutoff steps.

## 3. Retriggering
A retrigger starts the linear attack from wherever the level is.

## 5. Loops
Measured on the amp envelope (findings, "envelope loops"). **A-D:** once decay has reached the sustain level,
attack again from there (not from zero); the cycle at A 40, D 50, S 64 was 1.05 s. **D-D:** decay to the sustain
level, then back up to full at the same decay rate, and so on. Sustain sets the lower level; the period hardly
changes with it (1.9 / 1.75 / 1.6 s at S 32 / 64 / 96). The manual's "full scale to zero ... Sustain controls the
speed" is not what the instrument does.
A loop turns when the decay has got exactly there. Each step is the exponential's amount rounded up to a whole unit,
1/65535 of full, so it never stops short: an exponential, then a straight line in at a unit a millisecond. The release
does the same down to nothing.

## 6. The filter envelope is not slower
It was run 1.08 times slower than the amp envelope until 2026-12-23, to fit four captures of the singing filter. With
the times of §1 and the level of §1a the two are the same, and the factor is gone.

## 4. The volume law (remeasured 2026-12-07)
`kVcaDb` is the level at Volume 0, 8, 16 ... 120, 127, in dB relative to 127, of a steady saw through the open filter
with the amp envelope as a gate, at velocity 100 and Amp Velocity 64 (findings 2026-12-07). Volume, the amp
envelope's level and Amp Velocity all go through this one curve, as effective volume x envelope: on the instrument
that holds to 0.3 dB for Sustain 16-127 at Volume 127, 100 and 40, down to a product of about 30. Below that the
instrument is up to 5 dB louder than the product predicts (Volume 40 with Sustain 16), which only the near-silent
end of a sound reaches. The October table came from Fireface takes whose loud end clipped, and read 0.2-3 dB high
everywhere below 127.

## 4a. The VCA's floor and its leak below the knee
On the instrument a release does not fall away to nothing: a saw through the open filter, amp envelope 0/39/63/50, at
Volume 48 and at Volume 100 (and at Volume 0 with Amp Velocity 95 at velocity 100, which plays exactly as Volume 48)
flattens out at the same absolute level, about -65.5 dBFS, whatever the volume, holds it until the envelope is
nearly done, then steps down to about -77 dBFS until it ends (`vca_env/`, 2026-10-25). The tail is the saw's own
harmonics, not the thump. So the VCA's gain never falls below VCA_FLOOR (-64.3 dB of full) while envelope x volume
is above VCA_KNEE (0.0029), and between there and zero it passes VCA_LEAK_BELOW_KNEE (-76.3 dB); at exactly zero
(the envelope idle) it is silent. The release tails now land within 0.1-2.4 dB of the instrument's (they were 6-34 dB
short); 3-4 dB low remains 0.2-0.3 s into a release at low volume, and the engine's envelope reaches the knee a
little before the instrument's (P006: its tail steps down at 0.6 s where the instrument's holds).
