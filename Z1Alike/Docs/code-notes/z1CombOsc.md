# z1CombOsc - notes

The Comb Filter oscillator: OSC 1 whenever the OSC Set puts a Comb in slot 1 (Sets 5-7: Comb+Comb, Comb+VPM,
Comb+MOD), OSC 2 whenever it puts one in slot 2 (Sets 2 and 5: Std+Comb, Comb+Comb). Written 2026-12-15 on the
Prophecy's Comb; since 2026-12-17 it is the Z1's, which has its own controls (z1Params §26). The delay structure
(§1, §3) is the Prophecy's arithmetic; the Z1's laws on top of it (§11-§15) were measured on a Z1, its outputs
against settings swept one at a time, so they are fits, not the instrument's own words. The floating-point half is
the same structure in doubles.

## §1 The structure

An input and a noise are mixed into the first of **two comb filters in series** (one, for a Pulse Noise or an
Impulse - §13). Each comb is a delay line of
8192 24-bit words with:

- a read at the delay's whole samples and one sample further;
- a first-order allpass between those two reads for the fraction of a sample, its coefficient
  `k = (1 - f/2)(1 - f)` for a fraction `f` (an approximation of the textbook `(1 - f)/(1 + f)`);
- a symmetric three-tap low-pass on the allpass's last three outputs (the Loop LPF);
- feedback of that low-pass into the line, with the excitation scaled by the Input Gain.

The second comb is excited by the first's line input, through the same Input Gain, and its output is the
oscillator's. A read `d` samples back returns the word written `d` samples earlier; both lines are read before this
sample's words are written. The arithmetic helpers (`times`, `times24`, `high`, `sample24`) are the Standard
oscillator's (z1StdOsc §3), with the accumulator wrapped at 52 bits.

## §2 The words

`v` is a dial 0..99, and `t(v) = v x 32767 / 99`, except that 50 is exactly a half (0x4000).

| Word | Law |
|---|---|
| Feedback | §11 (OSC, Sub, Filter inputs), §13 (Pulse Noise, Impulse) |
| Input Gain | §11 |
| Wave Level, Noise Level | §11 |
| Loop LPF | High Damp, §14 |
| Delay length | one period less one sample, in samples x 2^16: `floor(2^48 / inc) - 2^16` |

A 15-bit fraction `h` is the word `h x 0x10002`, and a whole `0x7FFF` is `0x7FFFFFFF`. The length's last bit can
differ by one from the instrument's own, which derives it from the note by another route: 1/65536 of a sample.
The length is held between 1 and 8190 samples so both reads stay in the line.

The Prophecy's Comb had a wave of its own (Saw, Square, Triangle); the Z1's takes another oscillator instead (§11).

## §3 The glides

Feedback and delay length are not taken at once: each moves toward its new word by a fixed share a sample,
0x880000 / 2^31 for the feedback and 0x500000 / 2^31 for the length (about 5 ms and 9 ms at 48 kHz). A note's
pitch change therefore slides the comb a little, as on the instrument.

## §4 The noise

The Prophecy's note-following one-pole noise; the Z1's is §12.

## §5 Keeping the level with the feedback

The Prophecy's level terms; the Z1 holds its level with the Input Gain instead (§11).

## §6 Floating point

The same structure in doubles, the allpass coefficient from the same polynomial, the line words as floats clipped to
-1..1 where the fixed point saturates. Checked against the fixed point: within 0.7 dB in every band in five settings.

## §7 Starting

A voice taken from silence starts with empty lines and its glides at the note's words. The Prophecy's Comb, whose
Input Gain closes at the top of its Feedback, was run for a tenth of a second before such a note so its lines held
what the instrument's would; the Z1's never closes its input (§11), and a Z1 Comb builds up from empty lines in a few
tens of milliseconds as the instrument's does (§11), so it is not. Every note, whether or not it takes a silent
voice, fires a Pulse Noise or an Impulse (§13). A note that retriggers a playing voice keeps both lines and glides.

## §8 The rates

The Comb runs at the host's rate in both Anti-alias modes: its lines are sized for the instrument's rate, and four
times the rate would need four times the line for the same lowest note. Its input wave aliases as the instrument's
does. The glides and the noise's low-pass are per sample, as at 48 kHz; at other rates they are a little faster or
slower.

## §9 Feedback modulation (2026-12-15)

The Z1's two Feedback Mods, and its High Damp Mod, move their dial's 15-bit value before its law (§11, §13, §14), as
the Prophecy's Feedback Mod EG and Mod Source did; checked on the Z1 with an EG held at 50 and 99 against intensities
-50 to 99 (2026-12-17), each within a dB of the same Feedback or High Damp set on its dial:

`t' = t(Feedback) + floor(t(EG Intensity) x e / 32768) + floor(t(Intensity) x s / 32768)`, held to 0..32767,

where an intensity is `t` of its size with its sign, and `e` and `s` are the EG's and the source's values as 15-bit
signed numbers. The Input Gain's cap follows the moved feedback. Checked against the instrument at 33 points.

The sources' values: Velocity `velocity x 258` (127 is 32766), taken as the note begins; Note No.
`(note - 63) x 516`, so 63 is the centre; an EG at level `L` gives `t(L)`; the wheel (CC#1) `value x 258`; the
others full scale at 32767. The engine has two envelopes and two LFOs so far: EG1 and EG2 are those envelopes, A.EG
the amp envelope, LFO1 and LFO2 those LFOs; EG3, EG4, P.EG, LFO3, LFO4, Portamento, After Touch and the other
controllers give nothing until the engine has them. The words are made once a sub-block, as the instrument's are
made at its control rate.

A Mod.EG selector is stored 1-6, not 0-5 (z1Patch §9).

## §10 Two at once

Both slots run the same program, each with its own lines and glides; in the instrument they share one noise
generator (and its note-following low-pass). Here each Comb has its own, started alike.

## §11 The Z1's inputs, Feedback and level (2026-12-17)

Input Select: 0 OSC - the other oscillator (OSC 2 for OSC 1's Comb, OSC 1 for OSC 2's), 1 Sub (with its own pitch,
z1Voices §57), 2 Filter 1, 3 Filter 2, each with the noise beside it; 4 Pulse Noise, 5 Impulse (§13). The filter
inputs take the voice's output a sample late. Width does nothing for inputs 0-3.

For inputs 0-3, with `t` the Feedback dial (and its mods, §9) as a fraction:

- **Feedback** `g = min(1 - (1 - t)^2, 0.88)`: the Prophecy's curve, held at 0.88. The level stops rising from
  Feedback 57-70 up and Feedback 65, 75 and 99 sound alike; a saw's harmonics grow to within 1 dB of full in 21-27
  ms at 60, 90 and 99; a noise's harmonic peaks have the shape of a comb at 0.85-0.9.
- **Input Gain** `min(0.31 x cuberoot(1 - g), 1 - g)`, both combs: it holds the output within 0.4 dB of the measured
  level over the whole sweep. A saw's first harmonic rises about 20 dB from Feedback 0 to the top.
- **Wave Level** and **Noise Level** scale the input and the noise linearly (Wave 25, 50, 99 at -39.0, -33.1, -27.1
  dB; Noise 25 to 50 +6 dB), and the Comb is linear in them: two inputs together are the sum of each alone.
- **Input Level Mod** scales both levels, and the Pulse Noise's and Impulse's heights, by the Amp's mod law
  (z1Voices §24): `1 - c(1 - s)` for an intensity `c >= 0`, `1 - |c| s` for `c < 0`, held to 0..1, `s` the source.
  An EG at full with a positive intensity leaves the level as set; -50 took 4.3 dB off on the Z1 (6 here), -99
  silence. A positive intensity therefore lets the level follow the EG down from the dial.

The input wave is the other oscillator's own word; the Z1 sounds only its even harmonics when OSC 2 plays a saw an
octave up, and a square's odd ones with the fundamental 6 dB up, as here. Checked against the Z1 in fixed and floating
point at Feedback 0-99, High Damp 0-99, keys 36-108, each input, and the levels and their mod: within 1.4 dB in level
and 0.2 dB in shape. `OUTPUT_GAIN` sets its level against the engine's other oscillators (the same note's Standard
saw), not against the Z1's absolute level.

## §12 The noise (2026-12-17, 2026-12-18)

The Comb's noise is the voice's Noise Generator after its own filter (z1Voices notes §51) - the same noise the mixer
and the physical models hear - not a noise of its own. With the Noise Generator's filter at Thru the Z1's Comb noise
is flat from 200 Hz to 18 kHz (within 1.2 dB); with a Low Pass at cutoff 99 and Resonance 74 it rises 10 dB at 5-8
kHz and falls 8 dB above 12 kHz. That second program was the one the noise was first measured on, and its colour was
built here as a filter of the Comb's own (a state-variable low-pass at 6805 Hz, damping 0.277); taken on a program
with the filter at Thru the same noise read 7 dB loud and the wrong colour, while the sub-oscillator input stayed
within 1 dB.

`NOISE_LEVEL` sets the noise against the input wave. Measured at keys 48-84, Feedback 0, 50, 60, 70 and 90, Noise
Level 25, 50 and 99: with the filter at Thru within 0.6 dB in every band (2.1 dB with Feedback 70); with the Low
Pass and Resonance 74 within 0.5-2 dB (z1Voices notes §51 for that filter). The Pulse Noise (§13) is the same noise.

## §13 Pulse Noise and Impulse (2026-12-17)

Inputs 4 and 5 fire once as a note starts and leave the comb ringing; nothing feeds it after. The ring decays at the
same rate at every harmonic and in dB a period, the same at keys 48, 60 and 84, so it is one comb, unfiltered at
High Damp 0, with its own Feedback law:

- loss a period `0.219 x ((1 - t) / t)^1.467` dB: no ring at 0, 0.25 dB a period at 50, 0.12 at 60, 0.022 at 80,
  0.008 at 90, none at 99. Within about 20% of the Z1's decay from 30 to 95.
- Input Gain fixed at 0.31.
- **Impulse**: a shape `0.13 - u^2.8` drawn over a span of `1.3 x 2^(5.3 w^0.75)` samples (u running 0 to 1 across
  it, w = Width / 99): a short rise, a plateau, a ramp down to its negative peak, then straight back to nothing - one
  cycle of a saw, about 1.3 samples at Width 0 (a single negative sample) and 50 at 99. Its height grows as
  `1 + 2.8 w^4`, scaled by Wave Level. Read off the Z1's output at 192 kHz at Feedback 0, where the comb passes the
  kick through untouched: fitted per Width within 3.4-4.8% of the peak (8% at 99, where the Z1 clips the ramp's end).
- **Pulse Noise**: the voice's Noise Generator after its filter (§12) under an envelope `1 - u^1.75`, over `2^(2.6 + 8.5 w)` samples (about 6 at Width 0,
  2200 at 99), its height rising 21 dB along `min(1, w / 0.75)^1.6`, scaled by Wave Level alone. The span and the envelope are read off the energy each burst has delivered by a given time, at Feedback 0.

Until 2026-12-22 the Pulse Noise was a white noise of its own, started from one seed at every note, and scaled by the
mean of Wave Level and Noise Level. So every note of Digi Glass Vibe (143) had one and the same harmonic balance, a poor
one, 7 dB quiet. On the Z1 the burst changes by up to 35 dB with the Noise Generator's filter (its Low Pass at 30, its
High Pass at 80, with and without Resonance), Noise Level 0 leaves it as it was, Wave Level 50 takes 6 dB off and Wave
Level 0 silences it. With the generator's own noise the harmonics follow the Z1's under every one of those filters.
`PULSE_HEIGHT` is set over eight notes a take at Width 50, 75 and 99 and Feedback 0, 60 and 93: the burst's first period
and the ring from 30 to 90 ms land within 2 dB once the rig's own 2.4 dB is counted, but for Width 50 at Feedback 0
(5 dB quiet).

With Feedback the ring after an Impulse matches the Z1's period by period: at High Damp 0 its decay is the same at
every harmonic (0.12 dB a period at Feedback 60), and at High Damp 50 and 99 the decay at each harmonic up to 12 kHz is
within about 0.3 dB a period of the Z1's (§14). The kicks' levels against the Z1's, from their onset to where each
falls into the noise: within 2-4 dB at every Width and Feedback taken, in both arithmetics.

Not reproduced:
- A long burst leaves a little low-frequency residue - the sum of its random values - that the output's coupling lets
  down slowly. On the Z1 it is 14 dB under this one at Width 99; it is whatever the draw gives, here and there, and in
  a program with Feedback near 99 it rings on below the note (Chronos Pad, 100-200 Hz).

A burst a few samples long at narrow Width is a few random values, so its level at the harmonics differs from note to
note by several dB, on the Z1 as here. The voice opens at once (z1Voices §24) and Attack 0 is a step (z1Modulators §1):
a kick a sample long is heard in full only so.

## §14 High Damp (2026-12-17)

High Damp is the loop's three-tap low-pass (§1), centre tap `b = 1 - 0.94 (v / 99)^2.25` and outer taps `(1 - b) / 2`:
open at 0, very nearly `(x[n] + x[n-2]) / 2` at 99. Fitted to the noise's harmonic peaks at 10, 25, 50, 75 and 99 and
to a saw's harmonics at 50 and 99 (0.2 dB rms). Its mod moves the dial (§9).

The three-tap filter is the right shape, not only the right magnitudes: at 99 it is very nearly `(x[n] + x[n-2]) / 2`,
which spreads a pulse onto every other sample with binomial weights after a few passes, and the Z1's ring after an
Impulse does exactly that. It also loses least near a quarter of the rate and most near a sixth and near the top, as
the Z1 does (decay a period, harmonic by harmonic, within 0.3 dB to 12 kHz at 50 and 99).

## §15 Level inside the Comb

The lines run `COMB_SCALE` (4) under the words they are held in: the Z1's output does not saturate where a hot Pulse
Noise drives a high Feedback here, and at 4 the lines do not either. The Comb enters the voice's shapers divided by
`COMB_HEADROOM` (z1Voices §56). The fixed-point filter's 24-bit input still clips a Pulse Noise at Width 99 with
Feedback 60 about 3 dB under where the Z1 does, so the ring after it lasts longer; where the Z1's Comb meets its
filter is not known yet.
