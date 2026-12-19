# z1PluckOsc.c

The Pluck oscillator (OSC Set PLUCK, OSC 1), read from the instrument's own DSP program and checked against it
word for word.

## §1 The program
One DSP program runs the whole oscillator once a sample, at the host's rate, and keeps its state in the DSP's own
words: coefficients by address (`c[]`) and 24-bit data words (`d[]`) whose addresses move one place each sample,
so `d[n + 1]` this sample is `d[n]` of the last. The code keeps both, by the same addresses, so each line can be
laid beside the program. The delay memory holds two lines, A at offset 0 and B at offset 0x4000; a read at offset
k returns what was written k samples before. Two rings of 8192 words cover the lowest note with room to spare.

The arithmetic is the DSP's: a 32-bit word times the A port drops its low byte, a word times a 24-bit sample is
exact, the accumulator saturates when it is read out, and a sample is stored as its top 24 bits. Under the
program's `sfai` a data load is halved for `lacd`, `and` and the `,m` forms of add and subtract, and NOT for
`sub d,a` - the edge filter (§6) depends on it. Checked: the fixed-point code against a readable model of the
program, 48000 of 48000 samples equal over a struck and released note; the model against the traced program,
every frame equal except the six where the host's note-on words land part-way through a frame.

## §2 The host's words
The program is fixed; what a program and a note change is a handful of words the host writes: the two line
lengths (C0, C4, samples x 65536), the loop gain (C8, negative, the Decay while the key is held and the Release
after it), the dispersion coefficient (CB), the loss low-pass (E9), the attack levels (D7 noise, D8 pulse), the
noise filter (DA which output, DE frequency, DF damping), the attack pulse (E1 up, E5 down, E6 edge) and the gate
(E0). Unlike the Reed's, they follow the panel live. Their laws: §10.

## §3 Notes and voices
The delay memory is not cleared between notes: a voice struck again while it still sounds keeps its string, and
the new pulse is added to what rings. A voice starting from silence starts with empty lines. The length
smoothers (§4) start a voice's first note on its lengths; after that they glide to each new note's lengths at
1/128 a sample (about 2.7 ms).

## §4 The string
The loop: line A, read at its whole length and one more and joined by a first-order allpass (coefficient
(1 - f/2)(1 - f) for a fraction f, an approximation of (1 - f)/(1 + f)); the loss low-pass,
y += E9 (x - y); the loop gain; the dispersion (§7); a sign change; line B, read at its whole length plus one and
two and joined linearly; and back into line A. The excitation is added before line A and before the dispersion.
Each length is smoothed one-pole from the host's word, and split into a whole number of samples and a 16-bit
fraction. The two lengths together, with the filters' delays, make the period; how they split it is the string
position.

## §5 The attack noise
The mixer's noise (after its own Noise LPF, z1Voices notes §32) times D9, through a Chamberlin state-variable
filter: low-pass += DE x band-pass; high-pass = in - low-pass + DF x band-pass (DF = minus the damping); band-pass
+= DE x high-pass. DA's top byte is the address of the output taken: DD low-pass, DB high-pass, DC band-pass.
That output times D7 is the noise; D8 is the pulse's own level.

## §6 The attack pulse
A ramp E2 runs from E4 (0) up by E1 a sample to the top; the pulse E7 climbs by E1 with it and, once the ramp has
topped out, falls by E5 (negative) a sample to E4. It starts again whenever the gate word E0 rises (the program
compares it with its own copy of last sample's), and a gate of 0 holds it at nothing. The edge is a one-pole on
the pulse, s = s (1 - E6) + 2 E6 x: a gain of two, as the program halves the old value and not the new. The
excitation is the edged pulse times (D8 + D7 x the filtered noise).

## §7 The inharmonicity
Four first-order allpasses in a row, y = -a x + x' + a y', a the smoothed CB. They delay low harmonics more than
high ones, which spreads the partials; the host shortens the lines to keep the pitch.

## §8 The output
Half the sum of the two excitation points (the inputs of line A and of the dispersion), through a DC block
(y = x - x' + 0.977 y'), a first-order shelf, x4 (0.199 x - 0.191 x' + 0.249 y'), and a gain of 1.8.

## §9 Floating point
The same loop in doubles, saturating where the program's 24-bit stores do. It differs from the fixed point by
rounding only: 33-40 dB below the signal over a struck second.

## §10 The words' laws

Each control moves only its own words, read off a sweep of every control at several keys and velocities. A dial's
value `v` reads as `L(v) = v/99`, with 50 exactly a half. A Velocity Control `c` scales its dial by
`1 - L(c)(1 - h)` when positive and `1 - L(|c|)h` when negative, where `h` is the velocity cubed (for Position, to the
sixth power).

| Word | Law |
|---|---|
| D7 attack noise | `L(attack)^2 x vel x L(noise) x vel` |
| D8 attack pulse | `L(attack)^2 x vel x (1 - L(noise)) / 2` |
| D9 noise input | full scale, always |
| DA noise filter | LPF, HPF, BPF select taps DD, DB, DC (§5) |
| DE noise Fc | `L(Fc)^2 x vel` |
| DF damping | `resonance/99 - 1` |
| E1 curve up | `1/2048 + (1/4 - 1/2048) L(up) x vel` |
| E5 curve down | `-(1/4096 + 0.125237 (L(down) x vel)^2)` |
| E6 edge | `1/128 + (3/4 - 1/128) L(edge)^3` |
| E9 loss | `1 - loss`, where loss = `L(loss) + L(track)(pitch - 88)/128 + modulation`, clipped to 0..1 |
| CB dispersion | `L(inharm) + L(track)(pitch - 88)/128`, clipped to 0..0.95 |
| C8 gain | `-(1 - (1 - L(decay))^2 + L(track)(64 - key) x 2/127)` held; `-(L(release)^3 + ...)` released |
| C0, C4 lengths | the period less 3 samples, the loss filter's delay and four allpass delays, split by Position (capped at 255/256) |
| E0 gate | full scale while held, 0 after |

**Two notes, not one.** Loss and Inharmonicity track the sounding pitch: the host rewrites them as the pitch moves,
an octave transposition included. Decay and Release track the key played, and are written once at note-on and once at
note-off. A sweep that only moves the key cannot tell them apart; two programs with OSC1 an octave up and one with a
pitch envelope did.

**The filters' delays are tables.** What the host takes off the period for the loss low-pass and for each dispersion
allpass is not the filters' phase delay at the note, nor at any one frequency (the best single frequency still misses
by 2 samples). `kLossDelay` and `kAllpassDelay` are the host's own values at each dial step, read off the sweep; the
lengths then land within a sample, and within 2 at the top of Inharmonicity.

**The period stops at 5870 samples**, a little below 8 Hz; lower keys play that.

## §11 Held a tick
The host makes the Pluck's words once per control tick, as the instrument's host does, and the program holds them
until the next. The envelopes that move Position and Loss are read where the tick ends, as the host computes them
ahead of the tick it writes for. No program tried changed by more than 0.1 dB against words made every block; it is
the instrument's timing, kept for that.

## §12 The Z1's Decay and line B (2026-12-18)
The Z1's Pluck decays at a rate set in time, not per trip round the string: at Decay 40, 60, 80 and 90 it falls
about 102, 43, 10 and 2 dB a second at every key from 36 to 84, where the program above loses the gain word's
share on every pass and so falls faster the higher the note. The rate is the gain word's loss applied 28.5 times a
second (`GAIN_RATE`, 27-29 from the four settings): the word is raised to the power 28.5 x period / 48000 before it
is written, Release's too. With it the decay at Decay 40-90 lands within 1-3 dB a second of the Z1's on keys 36-96.

At Decay 99 with Damping 0 the Z1's note does not fall at all, at any key. The program's line B read is a linear
interpolation between two samples, which loses at high frequencies - about 0.02 dB a pass at key 84, 20 dB a second,
and most of a high note's level within its first 50 ms. The host here gives line B a whole number of samples and
line A, whose read is an allpass, the whole fraction: the pitch is unchanged and nothing is lost, and the Decay 99
note holds on every key as the Z1's does.

Its start level and harmonics, 12-15 dB and 20-35 dB under the Z1's when this was written, are §13's. 

Damping is set in time too. The Z1's note at Decay 99 falls 0, 0.5, 2 and 5 dB a second at keys 36-72 with Damping
70, and each harmonic's loss a second grows as its frequency to the power 1.1 (Damping 20), 1.5 (40) and about the
same at 70, nearly whatever the key; the program's one-pole low-pass instead loses a share per pass that grows as
the frequency squared, so the same Damping word killed a key 72 note in a second. `damping_by_time()` keeps the
low-pass and sets its word per note: the low-pass's strength `L / (1 - L)^2` (its loss per pass at low frequencies)
is scaled by `kStrength` (read off Damping 20, 40 and 70) and by the period, relative to middle C's, to the power
1.6, and the word solved back from it. Keys 36-72 then land within 1-3 dB a second of the Z1 at Damping 20-70; at
key 84 ours still falls 2-3 times faster (8 against 3 dB a second at Damping 40), as the low-pass's slope is steeper
than the Z1's.


## §13 The Z1's excitation (2026-12-18)
Three of the host's laws differ on the Z1, each read off the instrument's own Pluck with one control moved at a time:

- **No Attack Edge.** The Z1 has no such control, and the pulse reaches the string unsmoothed: with Noise 0 its
  spectrum from 500 Hz to 16 kHz matches the program's with the edge word at its top (`.edge` 99 in the plug-in, and
  no Edge dial on the panel), where
  the bottom of the range, a one-pole near 60 Hz, left the note 12-22 dB quiet.
- **Position** (superseded by §14). On the Z1, String Position 0 and 99 both strike at an end (all harmonics level) and 50 in the middle
  (odd harmonics only, the evens 50-60 dB down); 25 cuts the 4th and 8th. The host's own law put 0 in the middle and
  50 at a quarter. The place is `|2p - 1|`, the program's position, so 0 and 99 are both ends, capped at `END_PLACE`:
  the ends sound 15 dB louder on the Z1 than a strike one sample in would, as if they stop about 1.5% of the string
  short of it. Position 80 cuts the Z1's 4th and 9th, where the linear law cuts the 5th: the law may bend between
  50 and 99.
- **Curve Up.** At Curve Up 30 the Z1's pulse climbs in a straight line for about 100 samples at keys 60 and 84;
  the linear law climbs in 13. The rate goes as Curve Up cubed (137 samples at 30, 4 at 99).

With these, keys 36-72 start within 0-7 dB of the Z1 (they were 12-20 dB short), and across the 14 factory programs
that play the Pluck the mean early level gap fell from 6.0 to 4.7 dB, the late from 5.7 to 5.3, the harmonic one from
13.2 to 9.8. Still apart: from key 84 up, a pulse with no noise reaches the string 25-30 dB under the Z1 (whose level
hardly falls with pitch at any Curve setting), and Curve Up or Down at 99 raise the Z1's mid band 10-16 dB where ours
barely moves; a cubed Curve Down too made it worse. The output's low shelf (§8) is part of the tilt with pitch.

## §14 String Position, measured (2026-12-18)
The Z1 strikes and listens at the same place, so a String Position that sits at a fraction p of the string weights
harmonic n by sin²(π n p): a squared comb. Against the Z1's own Position 50 (odd harmonics only, the evens 60 dB down),
the odd harmonics of Positions 0, 25, 80 and 99 at keys 36 and 48 fit that law to within 1 dB with p 0.050, 0.276,
0.231 and 0.060 (Position 80 counted from the other end); the notches fall where it says (Position 25: harmonics 4, 7
and 11; Position 80: 4, 9 and 13). §13's law, which put 0 and 99 at the very ends (p 0.015), left those positions
20-25 dB quiet and their harmonics rising where the Z1's are level.

Across keys the place is a share of the string's own length, not of the period: line A, the struck side, is
`(0.045 + 0.91 x) x` the lines' length (period less the filters' delays, §10), x the Position as a fraction (50 exactly
a half). It is not mirrored: Position 99 makes line A long and line B short, so 0 and 99 differ by the few samples
of fixed delay on line A's side - on the Z1 Position 99 is 3-5 dB louder than 0 in the fundamental, the same here.
The fit of the odd harmonics relative to Position 50 (keys 36-72) has an rms error of 3.7 dB against 11.1 for §13's law;
what is left is at keys 60-72 and the ends, where the excitation (§13) differs.

The 14 factory programs that play the Pluck, against the Z1 at key 60 (FIXED; FLOAT within 0.3 dB of it): the mean
early level gap went from 5.4 to 4.2 dB, the late from 5.8 to 4.5, the harmonic one from 9.6 to 7.2. Touch FingerBass
(-11.8 to -8.1), Fat Fingers (-11.8 to -7.0), E.&Syn Bass (-11.9 to -7.3) and New Wood Bs (-2.0 to +0.6) moved most.

String Position's mod adds to the Position at its intensity: by a constant source at full, +25 and +50 sound as
Positions 25 and 50, +99 as the far end, and Position 50 with -50 as Position 0, at keys 48, 60 and 72, on the Z1 and
here alike.

Distorted Thang moves its Position 50 by LFO3 at +53, the Z1's Saw Up '180 with Key Sync, which starts at 0 and
rises (z1Modulators notes §4a; it was loaded as the saw that starts at the bottom until 2026-12-18). The Z1's take has
its notches at harmonics 3 and 6, as Position 30 does here with the mod off; its level gap is §17's.

## §15 Harmonics: a second read of line A (2026-12-18)
Harmonics has no amount of its own: Position, then a mod source and intensity. Measured on a plain Pluck (Decay 99,
Damping 0, no noise) with a constant source at keys 48, 60 and 72, at String Positions 0, 25, 50, 75 and 99 and
Harmonics Positions 0-98:
- **Sign.** Intensity -99 sounds the same as +99.
- **Place.** At full intensity the string rings, with no more decay than the free string, on a shorter loop:
  1 / (1 - q) times the pitch, q being the smaller of the strike's place and (99 - Harmonics Position) / 99 of the
  string, counted from the struck end. At String Position 50, Harmonics Positions 0-50 ring at 1.955 (the strike,
  0.49), 64 at 1.529, 75 at 1.310 and 90 at 1.103; String Positions 75 and 99 at Harmonics 64 ring at 1.529 too; at
  String Position 0 every Harmonics Position up to 90 rings at 1.050 (the strike, 0.046), and 98 (q 0.01) acts like a
  fifth of the intensity. 99 does nothing.
- **Intensity.** The pitch rises by the intensity's square: at String Position 0, +1, +5, +20, +47, +68 and +82 cents
  at 10, 25, 50, 75, 90 and 99 (key 48). Below full the harmonics are damped, the more the higher, and at full the
  ring sits 26, 20 and 14 dB under the free string at keys 48, 60 and 72 when the place is the strike itself, near
  the free string's level when it is well short of it.

All of that is what a second read of line A gives - line A being the strike's side, out to the end and back. The read
sits short of line A's end by q of the string's length and cannot reach past its start, which is why the place stops
at the strike; it is blended with the line's own read by (intensity / 99)^2. At full the loop is shortened by line A's
remaining part, keeping the loss and the gain, so the ring decays as the string does; at the strike the push meets
itself on the way back and only its change gets through, which is the 6 dB per octave. A touch modelled as a junction
in the string (rigid, a spring and damper, or only absorbing) left the cut-off part ringing without any loss and
could not give Position 50's 1.529.

Against the takes at String Position 0 the pitch is within 2 cents at keys 48 and 60 at every intensity, the
fundamental within 1-3 dB, harmonics 2-6 within 2-6 dB early; ours damps them faster late (the takes' floor is near
-70 dB). At key 72 ours is up to 30 cents sharp at full and damps more, because line A at String Position 0 is about
1.5 samples longer than the Z1's at that key (§14). Where the place is short of the strike the ring's pitch is within
0.7% at all three keys (String Position 50 with Harmonics 75, 75 with 64); at the strike within 1-2%, as §14's place is.

In the bank, Touch FingerBass (EG4 +50), Fat Fingers (EG1 +60), Twin Peaks, Harmonic Comp2 and Wave Drum drive it
from short envelopes; none of their measures moved by 0.1 dB.

## §16 Pickup Position, measured (2026-12-18)
With the pickup on, Position 0 is the velocity pickup alone (z1Voices notes §60). Above 0 the Z1 adds a comb fixed
in samples, not in the period: `(1 + 0.95 z^-d) / 1.95`, d = 1 + 384 x Position / 99 samples at 48 kHz. Fitted
jointly at keys 48, 60 and 72, Positions 5, 10, 25, 40, 50, 60, 75 and 99 give d 20.3, 39.8, 98.2, 156.2, 193.1, 233.7,
291.9 and 385.1 (the echo 0.91-1.0), 0.7-1.2 dB rms each. Three keys an octave apart cannot tell d from the period
less d, which is why each key fitted alone pointed at a different delay; unfolded, every position lands on the line
but 50, 1.9 samples short of it. Ours reads it between samples at the host's rate, the mod added to the Position as a
level (its law unmeasured). Against the takes the harmonics now sit within 0.8-2.8 dB rms of the Z1's (Position 50
6.6, from those 1.9 samples), where they were 8-11 dB without the comb.

In the bank, Digital Dulcimer (Position 72) moved from -8.4 to +0.1 dB in its harmonic level; Twin Peaks (13, velocity
+45) became 1.8 dB quieter (-5.4 early); Plink (31, its mod source unheld) did not change.

## §17 Excitation, measured (2026-12-18) - not modelled
On a Pluck with no noise, the Z1's push lasts about 4.7 ms at Curve Up 30 (ours 2.3), starting softly and then
straight; during it the string seems held - no echo of the string shows until it ends - and afterwards it rings at a
level nearly independent of the key. Curve Down sets how fast the push lets go: at 0 it never lets go sharply. Ours has
a fixed hole near 1050 Hz (harmonic 8-9 at key 48, 4 at 60, 2 at 72) that a Curve Down word 7-10 times larger removes
(the level by key then within 2.4 dB, from 8.7) but that does not lift the bass programs. With Noise 99 ours is 13 dB
too loud at key 48 and 5 dB at 72.

Taken at Curve Up and Down 0, 10, 60 and 99 (the other at 30) and Noise 50 and 99, keys 48, 60 and 72, the early
level in dBFS, Z1 against ours:

| | Z1 | ours |
|---|---|---|
| Up 30, Down 30 | -42.1 -46.9 -52.0 | -45.5 -51.3 -54.3 |
| Up 0 (10 the same) | -47.5 -52.2 -57.0 | -42.0 -42.6 -42.7 |
| Up 60 | -33.6 -35.8 -40.0 | -42.6 -47.4 -57.4 |
| Up 99 | -31.6 -31.5 -32.0 | -42.4 -46.8 -55.8 |
| Down 0 (10 the same) | -47.4 -52.0 -56.2 | -46.1 -47.9 -48.4 |
| Down 60 | -32.4 -35.0 -39.2 | -42.1 -45.9 -52.1 |
| Down 99 | -31.3 -31.3 -31.7 | -41.5 -44.1 -48.2 |
| Noise 50 | -40.5 -37.0 -36.6 | -34.4 -33.8 -34.2 |
| Noise 99 | -34.9 -32.7 -28.6 | -29.5 -28.9 -29.3 |

On the Z1 Up and Down act alike and the louder for being higher; at 99 either one gives a level flat across the keys.
Ours runs the other way at 0 and 10 (loudest there, flat across keys) and falls with the key at 60 and 99. In the
waveform the Z1's push at Up 30 is a ramp of about 4.8 ms that starts softly, the output following it with no echo
of the string until it ends, then a short drop whose size follows how fast it lets go; at Up 99 it rises at once,
holds about 0.8 ms and drops; at Down 0 it falls over about 0.8 ms. So the Curves seem to shape a push whose length
is nearly fixed, where ours turns them into its speed, and while it pushes the string is held at the push - a push
holding the struck place, tried here on one take, matched Down 99's onset and its pair of echoes (0.35 of the level
off) but none of the others. Neither that nor a push that is the slope of ours reproduced the table, so the
excitation is unchanged; a finer sweep of both Curves (0-99 in steps of about 10) at one key would give the law.
Distorted Thang (Up 99, Down 0, Noise 20) is about 8 dB too loud wherever its String Position is set, which is this.

**The Curves' law, from that sweep (2026-12-18).** At String Position 0 the output before the string's first echo
is the excitation itself; undoing the output's DC block and shelf and summing it gives the push. The push rises by a
fixed amount and falls back by it - its size does not move with either Curve (peak within 10% over the sweep) - and
the Curves set only how fast. Rise time (10-90%) against Curve Up: 20 5.1 ms, 30 1.7, 40 0.77, 50 0.46, 60 and up
0.3 (where the reading is limited by the string's own first echo); Curve Down the same for the fall. At 0 and 10
there is no edge at all: Down 0 rises and holds, Up 0 never rises and falls at once - the two mirror one another, and
their levels agree to 0.8 dB at every key. Up 30 rises with a slope that grows steadily (the push goes as t
squared), Down 30 falls with one that shrinks; the Z1's "about 4.7 ms" is Up 30 plus Down 30, not a fixed length.

Early level against the Curves at keys 48/60/72, Z1: Up 0-10 -47 -52 -57; 20 -45.5 -50 -54; 30 -42 -47 -52;
40 -38 -43 -48; 50 -35 -39 -44; 60 -34 -36 -40; 99 -31.6 -31.5 -32.0; Down the same within 1.5 dB.

Tried in a copy of the program: the string fed the push's slope (the excitation's area then fixed and its band set
by the edges), rate `0.0017 (Curve - 10)^2` per ms with nothing below 10, the rise `t^2` and the fall `(1 - t)^2`,
the noise times the push, and eight times the headroom in the lines (the Z1's fastest edge reaches 0.13 at the
output where the lines here clip at 0.04). Against the sweep that took the early level's rms error from 9.3 to
2.5 dB, and the noise takes from up to +9 to within 5 dB. On the bank's 14 Plucks it doubled the error (4.2 to
8.7 dB): Distorted Thang and Harmonic Comp2 (Up 99, Down 0) went 10-20 dB too loud. A push that rises and never
lets go is quiet on the Z1, which a slope fed into a free string cannot give - it fits the string being held while
the push lasts. So the program is unchanged; the next try is the push as a moving clamp at the strike, with these
rates. The noise is 7-9 dB too dark from key 48 to 72 in every noise take, which the noise filter's settings do not
move.

## §18 Inharmonicity's mod (2026-12-18)
Its mod source and intensity add to the Amount in its own units, as the key track does: by a constant source at
full, +50 sounds as Amount 50 and +99 as 99, partial for partial at keys 48 and 60, on the Z1 and here alike. In the
bank the programs that use it drive it from Portamento, and none moves by more than 0.4 dB.

## §19 Line A's share of the fraction (2026-12-18)
At full Harmonics, with its place at the strike, the ring's period is the loop less line A, so it reads line A's
length on the Z1 to a fraction of a sample. At String Positions 0, 25 and 50 and keys 48, 60 and 72 the Z1's is
16.9, 7.9, 3.2; 98.1, 48.6, 22.8; 179.2, 87.8, 41.9 samples at 48 kHz - within 0.8 of §14's law, half a sample under
it on average. The host used to give line B the whole samples below the law's share and line A the rest, so line A
sat up to a sample over the law (4.7 at key 72, Position 0: 30 cents sharp at full Harmonics). Now line B takes the
whole samples above it and line A sits up to a sample under, never below one; the ring's pitch at the strike is
within 0-8 cents of the Z1's (rms over the takes 3.2 cents, from 11.8), and line B stays whole, so §12 holds.

Short of the strike the ring was flat by about q x 1.1 samples of period: the touch's place is q of the lines'
length and a sample more (`TOUCH_EXTRA`). The rings there are now within 2 cents at keys 48-72.

In the bank the harmonics' pattern against the Z1 improved (mean shape error 7.6 to 6.5 dB, Touch FingerBass 26.3 to
11.1), the harmonics' median level moved 0.4 dB the other way (7.4 to 7.8), the levels did not move.

## §20 The quiet bass programs (2026-12-18)
Twin Peaks, Touch FingerBass and Fat Fingers (and E.&Syn Bass, FingerBass's twin) are 5-8 dB quiet in the bank's
0.05-0.5 s window. Taken again on the Z1 with one setting off at a time (key 60, velocity 100), the first quarter
second is closer (-2.3, -1.2, -3.9 dB) and the gap grows after it, so most of it is how the note decays. At velocity
127 all three are within 0.5 dB early (Twin Peaks +3.3), so velocity carries the rest:

- **Touch FingerBass** (Position 99, Inharmonicity 67): on the Z1 its Inharmonicity makes it 7 dB louder, early and
  late alike (Inharmonicity 0: -29.0 and -34.0 dBFS; as set: -21.9 and -26.6). Here it adds 1 dB, so with it off
  this one is 5 dB too loud early and right late, and as set 6 dB quiet late. Fat Fingers (50) gains 1.5 dB on the
  Z1 and 0.7 here, Twin Peaks (30) nothing on either: the effect grows steeply with the amount, at a strike at the
  end. Taking the allpasses' delay into the length the strike is placed on made it worse; not found yet.
- **Twin Peaks**: from velocity 100 to 127 the Z1 rises 3.9 dB and this one 9.6, through the voice's own velocity
  paths (Amp EG velocity 45, a velocity-driven Feedback Mixer level and cutoff, EG4's velocity 84) - the Pluck's own
  Attack Level velocity moves it 0.4 dB here and 2.1 on the Z1. A gentler velocity curve in the Pluck (squared or
  1.5 in place of cubed) closes 0.4-1.2 dB.
- **Fat Fingers**: Curve velocity (Up 50, Down 90) - with both off its late level moves 5 dB, past the Z1's; the
  Curves' law (§17) is the place to fix it.

Position mod, Harmonics mod and the Attack Noise each move these by under 1 dB.
