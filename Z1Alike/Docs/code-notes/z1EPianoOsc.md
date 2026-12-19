# z1EPianoOsc.c

The E.Piano model, fitted to the Z1 itself (2026-12-18): one control changed at a time from a plain program, notes 48,
60 and 72 played and compared partial by partial. A first form - it plays, and at keys 48 and 60 its harmonics land
within about 2 dB of the Z1's for most settings; what it does not yet match is listed in §8.

## §1 A tine and a magnetic pickup

A struck tine swings as a sine at the note's frequency, its overtone as a second sine riding on it (§4). The pickup
sees the flux of a pole beside the tine, a Gaussian `exp(-x^2)` of the tine's place `x` in the pickup's widths, and
puts out how fast that flux changes - the difference from one sample to the next, taken at 48 kHz and scaled to the
host's rate. With the pickup centred the output is mostly the note's octave and its even harmonics, the more of them
the wider the swing; set to one side it gains the odd ones (§5). With the overtone off, this form lands within 0.3-0.5
dB of the Z1 at every harmonic at all three keys. `PICKUP_GAIN` brings the output to the Z1's level, the same at
every key.

The level constants (§1, §3, §5) were refitted together on 2026-12-18 against 21 E.Piano settings (Korg's own
programs' E.Piano parts, each alone on the plain program) at keys 36-96 and velocities 60 and 120, harmonics 1-8 in
the first 0.35 s: the rms gap fell from 11 dB to 5. The earlier per-octave rise of the output went (the fit put it at
0.01 dB an octave); what it had stood in for was the low keys' swing and the Force law. Most settings now land within
3 dB at every key, and the full programs within 3 dB in 34 of 45 key-program pairs, a little loud on the whole
(the gain splits the difference between the two sets, 1.3 dB each way). Still off: Width 3 (Neon Piano, 15-35 dB
quiet at keys 36-60, where the overtone, scaled by 1/Width, outweighs the tine), a Force Velocity Curve other than
50 (16 and 99 are 5-14 dB out at velocity 60), and an overtone of Freq 26 at key 84 (Whirly, 15-20 dB loud in the
first 0.35 s).

## §2 The strike

A note strikes its voice's tine: the tine's and the overtone's amplitudes go back to 1, their phases run on, so a
sounding tine struck again does not jump. A voice from silence starts with its flux as it stands, so the first
sample is not a step.

## §3 Force, Width and the key

The swing is `SWING_C4` at C4, Force 61 and Width 23, and changes by `SWING_OCTAVE` octaves an octave (it halves a
little faster than an octave a key-octave, so the top of the keyboard is cleaner). Force scales both the swing and the
output, the swing as (Force/61)^`FORCE_SWING` (0.86) and the output as (Force/61)^`FORCE_GAIN` (0.53): in proportion,
as first fitted from three Forces, the low Forces were 5-11 dB quiet. Force 0 is silent, as on the Z1. Width scales only the swing, rising
fast and levelling off - 1.6 at 50 and about 1.9 at 99 against 23, with the output unchanged.

A Force Velocity Curve of "--" plays the Force alone. With a curve, velocity acts unlike Force: halving it takes
the swing to 0.38 (velocity^`VELOCITY_SWING`, fitted at keys 48-72 within 0.6 dB) and the output down about 3 dB
(velocity^`VELOCITY_GAIN`). Measured with curve 50 at velocities 60 and 120; the other curves' shapes are not.

## §4 The overtone

The overtone adds to the tine's swing, `OVERTONE_SWING` of it at Level 99 (scaled by the level law), so it dies with
the tine: at Decay 30 the Z1 falls silent within 0.3 s, overtone and all. Width does not move it.

Its frequency is a multiple of the note's, read from where its sidebands sit: with the pickup centred only the
overtone's frequency plus and minus odd multiples of the note's come through, so the overtone itself is the gap in
the middle of each family. At Overtone Freq 0 it is 15.0, 11.0 and 8.1 times the note at keys 48, 60 and 72
(`RATIO_C4`, falling `RATIO_OCTAVE` octaves an octave), and Freq adds `RATIO_FREQ` x (2^(Freq/10) - 1), the same at
every key: 0.79 at 39 and 1.76 at 50. At 99 the overtone stands at 8000 Hz at all three keys, so it is capped there.

Above C5 the overtone fades, `OVERTONE_FADE` dB a key from `OVERTONE_FADE_KEY`: the plain program's sidebands are
strong at key 72 and below -60 dB at 84, though its overtone there is at 7 kHz, under the cap, while a bell-like
program keeps an 8 kHz one at key 72 - so it goes by key, not frequency. Where between 72 and 84 is not measured; at
96 the Z1 keeps a trace (-45 dB) in some programs.

## §5 Pickup Position

The pickup's offset from the tine, in its widths: `OFFSET_FLOOR` at 0, `OFFSET_STEP` more each step. At 0 and 2
the odd harmonics are 35-45 dB down; at 25 the fundamental is 10 dB under the octave, at 50 above it. Fitted at key
60 from the fundamental's level; past 50 it is not well settled. Its Mod Source and Intensity move it, +-99 a full
source.

## §6 Low EQ

The same first-order low shelf as the Pluck's (z1Voices notes §60): Gain in dB, the corner 50 x 2^(Freq/12) Hz. The
+12 take lands within 0.6 dB.

## §7 Decay and Release

Each amplitude falls at a steady rate in dB a second, twice as fast an octave up. The tine's at C4 is
`TINE_FALL_70` (4.5 dB/s) at Decay 70 and follows one curve over the whole range,
rate = 2^(-Decay/9.7) - 2^(-99/9.7), so that it reaches nothing at 99 and doubles about every 10 steps below the
80s. Measured on Korg's 21 E.Piano settings each played alone (keys 72-96, 2026-12-18), Decay 66 to 94: within 3%
at every setting. The two slopes it replaced (`TINE_STEPS_LOW` 8.6 below 70, `TINE_STEPS_HIGH` 6.1 above) ran up to
1.35x fast in the 70s and 1.5x at 94. Below key 60 the Z1 falls a little slower than the doubling gives (under
1 dB/s apart). The overtone's is `OVERTONE_FALL_20` at Overtone Decay 20 (16 dB/s), doubling every 10 steps, not
measured by key. 99 holds.

After the key is let go the faster of Decay and Release applies, Release on the same curve. On the factory-like
programs (Release 12-25) the first 100 ms after the note-off now land within 2-3 dB of the Z1 at keys 36-72;
with the old two-slope law the mid keys fell twice as far.

## §8 Not yet matched

- Wurlitzer- and bell-like settings sit a few dB off (§1).
- At key 72 the Z1's overtone sidebands sit at the overtone plus and minus even multiples of the note, this model's at
  odd multiples; no form tried (the overtone added to the tine, multiplied, or added after the pickup) gives both keys.
- Width 0 is about 11 dB too loud and too clean: the Z1 keeps a strong overtone there.
- Force 99 is 3 dB too quiet and its upper harmonics wrong.
- Click at key 36: the Z1's tine seems to leave the pole slowly after the strike (§9).
- Click at Width 99: the Z1 rings at a high frequency for about a millisecond where the tine passes the pickup, about
  7 times the note's own level; §9's noise gives 24 dB less.

## §9 The Click (2026-12-18)
The Click is noise added to the tine's place before the pickup, for a few milliseconds after the strike. The pickup
then hears it only where the tine passes near its pole, so it comes out as bursts of spikes at the tine's crossings,
dense at a high key and a few isolated clusters at a low one, as the Z1's does. Measured as the difference between
strikes at Click 99 (or 50, 25) and at Click 0, six strikes each, which repeat to a correlation of 0.99-1.00 at one key
and differ between keys; here the noise starts from the same seed for each key.

- Level: the square of Click (Click 50 is 11.3 dB under 99 on the Z1, 25 a further 11.9), as the Force to the 1.6 (21
  dB from Force 20 to 99) and the tine's swing to the 0.45, which gives both the fall with key and the rise with
  Width. `CLICK_LEVEL` sets it against the Z1's at Click 99, Force 47, Width 72, key 60.
- Length: 35 ms at Width 0, half that at Width 58, falling over about 12 steps there (Z1: 33, 25, 10 and 3 ms at Width
  20, 50, 72 and 99), and a fifth of an octave longer an octave up; it stops dead, after a 0.3 ms rise.
- Colour: white noise through three poles at 2.5 kHz; the pickup's difference and its spikes brighten it again.

With these, Width 20, 50 and 72, keys 36, 60, 84 and 96, Force 20 and 99 and Click 25 and 50 land within 1.5 dB of the
Z1's level within about 2.5 dB, the length within 0.9 to 1.2 times, the shape over the 0.5-16 kHz octaves within 3-6
dB. Width 99 is §8's. Key 36 is not settled: its tine sweeps past the pole within about 0.2 ms of the strike, so its
click rests on a handful of noise samples and moves from -1.5 to -16 dB with the seed alone, while the Z1's is a
cluster lasting 5 ms - as if the Z1's tine left the pole more slowly at a low key (§8). Force, Width and key were measured with no velocity curve; the
click follows velocity through the swing alone, unmeasured.

