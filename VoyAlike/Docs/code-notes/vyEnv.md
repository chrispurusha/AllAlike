# vyEnv.c / vyEnv.h - notes

One generator for both envelopes, from the amp-envelope captures (findings 2026-10-17). The filter envelope uses
the same laws until its own session says otherwise.

## 1. The tables
Measured every 8 steps plus 127: attack to −1 dB, decay/release to −40 dB, sustain in dB. Times are interpolated
on a log scale, since they grow by ratios (doubling every 8 steps through the middle); vy_env_decay_value() reads
the decay table backwards the same way, exactly. The 127 entries are
extrapolated from the curve's shape (attack: −12 dB at 34 s; release: −20 dB at 39.8 s); value 0's sustain is
silence.

## 2. Generator and VCA curve
The generator is simple: a linear attack from 0 to 1, then an exponential decay towards the sustain level
(S/127), and an exponential release towards 0. What the ear hears is the VCA's response to it, `vy_env_vca_gain()`.
That response is the measured sustain table read as a curve of the envelope's level. One curve explains three
separate measurements (findings, "one generator, one VCA curve"):
- the sustain levels;
- the amp attack's slow start (−40/−20/−6 dB at E ≈ 0.12/0.38/0.71, against 0.13/0.39/0.73 measured);
- the filter envelope decaying more slowly in log terms than the amp envelope (E's time constant 0.48 s against
  0.53 s measured at decay 64).

The times were measured at the output, so they convert to the generator through where the curve crosses
−1 dB (E = 0.955) and −40 dB (E = 0.124). The filter envelope is the same generator with no curve: it adds
2 × (amount − 64) × E cutoff steps.

## 3. Retriggering
A retrigger starts the linear attack from wherever the level is.

## 5. Loops
Measured on the amp envelope (findings, "envelope loops"). **A-D:** once decay has reached the sustain level,
attack again from there (not from zero); the cycle at A 40, D 50, S 64 was 1.05 s. **D-D:** decay to the sustain
level, then back up to full at the same decay rate, and so on. Sustain sets the lower level; the period hardly
changes with it (1.9 / 1.75 / 1.6 s at S 32 / 64 / 96). The manual's "full scale to zero ... Sustain controls the
speed" is not what the instrument does.
A loop turns when the decay has got exactly there. Since 2026-11-07 the decay moves each step by the exponential's
amount or by the creep (DECAY_CREEP, 1000/65536 of full scale per second), whichever is larger: an exponential until
it is within creep × tau of its target, then a straight line in. So the wait before a turn grows with the decay's
time, not as a fixed fraction (the 1/1024 threshold it replaced). A-D loops at Attack 5, Sustain 28, Decay
10/26/40/56 (P022 taken apart, findings 2026-11-07): 41.2/155/454/1485 ms on the instrument, 37.5/155/466/1528 in the
engine (with the threshold: 25/116/410/1613). P022's filter envelope D-D loop (Decay 24) is 7 % slow with §6's
1.08, 1.5 % with 1.0.

## 6. The filter envelope is slower
Measured on the self-oscillating filter's cutoff (amount full, Sustain 0) at Decay 48, 56, 63 and 72: the filter
envelope's time constant is 1.08 times the engine's at every one, while the amp envelope (times to -20 and -30 dB
at Decay 56 and 63) matches within about 2%. The two share the table, which was measured through the amp envelope;
the filter envelope's decay and release are scaled by 1.08 (timeScale). Its release is assumed to go with its decay.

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

## 7. The Voyager's sustain, decay and VCA (2026-12-17)
Sections 1-6 are the Pulse 2's, from which the generator came. The Voyager's (design §9, `env/` and `buson/`):
- **Sustain is linear in the envelope's level**, read directly (`busshape-2026-12-17`): the filter envelope's reach
  is 3.15, 1.55 and 0.76 octaves at Sustain 16383, 8192 and 4096 (0.49 and 0.24 of full). The 1 - (1 - k)^1.55
  read earlier through the Pedal bus (`buson/pgm-aenv-*`) is the bus's own, for an envelope as its source
  (vyPlugin notes §100); taking it for the envelope's had pushed the VCA law to 1.33.
- **The VCA is close to linear**, amplitude = E^0.97 (VCA_LAW_POWER): amp Sustain 12288, 8192, 4096, 2048, 1024
  sound at -2.1, -5.3, -11.1, -17.3, -24.1 dB; this gives -2.4, -5.8, -11.7, -17.5, -23.4. No floor: the Voyager's
  tails go down to the rig's noise. The Pulse 2's volume table, floor and leak (§4, §4a) and its sustain curve (§2)
  are gone.
- **A decay heads below its target**: towards sustain - 0.04 of full (DECAY_BELOW_TARGET), stopping at the sustain,
  so it speeds up in dB near the end. Fitted to Decay 8192-14336 at the output (free fits 0.025-0.06): time
  constant 0.104 s x 3.3^((v - 8192)/2048) (fits 0.104, 0.319, 1.08, 3.72 s), within 0.3-1.0 dB rms. The release
  has no undershoot: it fits a straight exponential within 0.1-0.4 dB, and the bank's 63 presets with Release on
  fall from -6 to -26 dB within a median 0.9 of the plug-in's time.
- **The attack has no 75 ms floor** in the presets (design §9).
The dial still means the time to -40 dB at the output with sustain 0, so the tables and their readouts stand.
Found by the preset A/B: P020 Velocity Temple Bells fell 38 dB in 1.9 s on the Voyager and 19 dB in the plug-in.

## 8. The attack is an exponential, cut at full (2026-12-21)
The Voyager's attack is not a straight ramp: it is an exponential heading for about 3.7 times the level it stops at
(ATTACK_AIM), cut off at full - so it slows a little towards the top. Fitted to the attack takes in envelope terms
(gain through the inverse of the VCA law, §7; `thump-2026-12-17/g-a-att*`): aimed at 3.64-3.76 at Attack 10240 and
12288 it fits within 0.002 of full rms, where a straight ramp is 0.010 out and a slew aimed just above full (a tanh of
the distance) 0.004. The table still sets the time to -1 dB; the time constant follows from it. Against the takes,
the times to 0.1, 0.25, 0.5 and 0.75 of the held level, as fractions of the time to -1 dB, now agree within 0.004
(0.084/0.235/0.512/0.815 against the Voyager's 0.088/0.241/0.516/0.816 at 12288; the straight ramp gave
0.095/0.262/0.546/0.833). The plug-in's -1 dB lands 2-3% early at 10240 and 12288, as it did before. A retrigger
continues the same curve from wherever the level is.

