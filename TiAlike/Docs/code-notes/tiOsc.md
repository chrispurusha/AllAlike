# tiOsc.c - the oscillators

## 1. The classic oscillator
Shape crossfades the wave to a saw and the saw to a pulse, each a straight line: the wave's share below the middle is (127 - 2 Shape) / 127, the pulse's above it (2 Shape - 127) / 127, the rest saw - so Shape 64 is 126/127 saw and 1/127 pulse, and no setting is a pure saw (the instrument's law, 2026-11-12; it was Shape / 64 and (Shape - 64) / 63). The saw falls, in phase with the sine and the pulse, so the crossfades add. Pulse width: the part right after the restart lasts 1/2 - width / 254 of the cycle, silent at the far end - high here, low on the instrument, whose oscillators run the other way up (tiVoices notes §7f), so ours is exactly its pulse turned over. Until 2026-12-06 the duty was 1/2 + width / 254, a pulse shifted rather than turned over: a lone free pulse cannot tell, but a synced one restarts in the wrong half, and the ring then adds the wrong way (tiVoices notes §7f). Osc 2 synced at Pulse Width 64, 5 semitones under Osc 1, was 31 dB louder than the instrument and is now 5 dB louder.

## 2. PolyBLEP
Band-limits the saw's and the pulse's steps, over the sample either side of each. Since 2026-12-27 it is used only where
the pitch does not keep still, and in the MPC build; everywhere else it is §2b.

## 2a. A sync restart, corrected
With Sync on, Osc 1 wrapping restarts Osc 2 part-way through a sample: Osc 2 steps from where it had got to back to the
start of its cycle. The step is corrected as PolyBLEP corrects a wrap - with the step's size and its place within the
sample, half the correction on the sample before it and the rest on the sample after (tiVoices). On the sample just after
a restart Osc 2's phase is small without a wrap having happened, so its own wrap correction is left out there, or it
would correct a step that is not there. Against the instrument with Osc 2 a fifth up, the energy between the harmonics
is 9 dB below the instrument's at C6 and C7 (it was 9 dB above). At steady pitches §2c does this instead.

## 2b. The long correction
PolyBLEP folds the partials above half the rate back at up to about -30 dB in the top octave (2026-12-27: a saw at C7 at
48 kHz, -34 dB below 20 kHz). `edge()` spreads each step over 12 samples either side (`EDGE_HALF`), from a table: the
integral of an impulse under a Kaiser window. Its response is PolyBLEP's own, sinc squared, up to half the rate and
nothing above, so every partial keeps its level (within 0.03 dB) and `ti_osc_tone()` (§11) still fits. It keeps no
state: a sample reads its phase and its increment, and adds up every step within reach, before and after.

That holds only while the pitch keeps still from sample to sample, so `steady` is false under FM; there it is §2 as
before. It is false with Anti-alias off too, whose HyperSaw and sub use the short one: that setting's sound is unchanged.

| Saw or pulse at 48 kHz, energy between the partials below 20 kHz | §2 | §2b |
|---|---|---|
| Saw C4 / C6 / C7 / G7 | -44 / -36 / -34 / -28 | -95 / -93 / -94 / -87 |
| Pulse C4 / C6 / C7 / G7 | -46 / -37 / -36 / -31 | -96 / -93 / -94 / -92 |
| HyperSaw C6 | -30 | -91 |

At 44.1 kHz the saw at C7 goes from -31 to -68 dB. It costs about 5% more of the whole voice. The MPC build has
`TI_LONG_EDGES=0` and sounds as it did, sample for sample.

## 2c. Sync at steady pitches
`ti_osc_classic_synced()` does the same for a restarted Osc 2. The restarts come at Osc 1's wraps, so all of them within
12 samples are known from the two phases: each cycle's own wraps and pulse edges, and the restart's step, are added as
§2b adds a wrap. A step's size is read 1e-9 of a cycle to one side of it (`BESIDE`): a restart at phase 0, read exactly
there, counted the wrap twice. Checked against the same oscillator computed at 64 times the rate: within 0.1 dB up to
18 kHz at six ratios, shapes and restart phases. A fifth up at C7, the energy between the partials goes from -33 to
-94 dB. With FM on it is §2a as before.

## 3. The waves
Sine, triangle and 62 spectral waves, the last held as up to 340 partials each and a level offset (`tiWaves.c`, generated; 64 until 2026-12-23, which left the bright waves dull under FM and as LFO shapes), their phases measured against the saw so that a wave blends with it correctly. Tables are built once, each with half the harmonics of the last, and the highest whose top partial stays under Nyquist is read.

## 4. The HyperSaw
Up to nine saws. Density reaches 2, 3, 4, 5, 6, 7, 8 and 9 saws at 32, 64, 80, 96, 104, 112, 120 and 127, and in between the next saw fades in, a little faster than a straight line in the dial, while the stack slides to stay centred. Power stays constant, each saw at 1 / sqrt(n). Spread sets the spacing: a straight line from 0 (all the saws at one pitch) to 1.09 cents at 32, then 3.50 cents at 64 and 1.79 times as much every 16 steps; fewer saws sit further apart (`kHyperWiden`). The stack sits 0.27 cents below the classic oscillator. The saws run free and never restart on a note, whatever Init Phase says (reference renders with the note at different times give different phase patterns), so at small spreads the level of any one note is down to chance. Measured at note 60; a lone saw is 1.066 of a classic one.

## 4a. The HyperSaw's sub
In HyperSaw mode Sub Volume does not add the classic sub: it crossfades every saw of the stack into a square one octave
below that saw, flipping at the saw's wrap, at the saw's own peak level. Two curves over Sub Volume, each a straight
line between its values at every 16 steps: the square's share 0, 1/12, 1/6, 1/4, 2^-1.5, 1/2, 2^-0.5, 0.908, 1, and the
saw's sqrt(1 - square share^2) at the same steps - equal power at each step, but the two are interpolated apart, so at
Sub 127 the saw is 1/16 of its 112 value (about 32 dB down) rather than the 19 dB down equal power would leave. Sub Shape
plays no part (it is a square at either setting). It applies to Osc 1 and Osc 2 alike, whichever is a HyperSaw. Measured
on the reference with one saw at note 48, Sub 0 to 127: the square's line at f/2 and the saw's at f and 3f within
0.5 dB, the saw at Sub 127 within 1.5 dB.

## 5. The Wavetable oscillator
A hundred tables, read with Wave Select choosing the table and Index moving through it. Each table has its own number
of frames, from 2 to 44 (1016 in all), spread evenly over Index: frame k sits at Index k x 127 / (frames - 1).

A frame is one cycle of 512, 256, 128 or 64 samples - its table's own size, the shortest that holds the table's
partials (55 tables at 512, 20 at 256, 18 at 128, 7 at 64) - so up to 256 partials, each an amplitude and a phase
(`tiWavetables.c`, only the partials a frame has). The instrument holds each frame in nine band-limited versions,
256, 128, 64, 32, 16, 8, 4, 2 and 1 partials, in cycles of 512, 256, 128, 64, 64, 64, 32, 32 and 32 samples (none
longer than the table's own). A note plays one version an octave: counting the increment in half-cycles a sample at
the rate the voices run, version v takes over at 2^(v-1)/256 (so 1/256 for version 1).
Each version is read with a straight line between samples whose step is steepened: the line covers the interval in
1/m of its length and then holds, m = the next version's threshold over the increment, in 1/128ths (2.63 at C2 on
a 256-sample table, 1.31 an octave up). The versions below the top up to the 16-partial one are read so, and the top
one on 55 of the 100 tables (`gTiWavetableSharpTop`); the rest are plain straight lines. The phases share one origin, so neighbouring frames add as they should. As stored they have every even partial the wrong way up against the instrument's, and the builder turns those over (2026-12-23): the levels had always matched, but only 0.77 of the waveform did (the median of 100 tables against a Classic Osc 2 an octave down, start phases fixed), and it is 0.999 now. It is heard where a table mixes with another oscillator or modulates one. Inside a grain (§7) the wave runs from its half-way point and the other way up. All
tables are built when the first instance starts (about 0.2 s, off the audio thread). Table 0's two frames are 64
partials as measured. Against the instrument at C1-C6 (11 tables, 2026-11-08): the median partial within about 0.3 dB
and 90% of the partials within about 1.7 dB in the median case, the total level within 1.5 dB in nearly all - see
the todo for the cases still out.

Between two frames the oscillator crossfades, by f, the place between them. **Smooth** (Interpolation) steepens that
crossfade about its middle: the next frame's weight is clamp(1/2 + (f - 1/2) / (1 - Smooth/128)^2, 0, 1). Smooth 0 is
a straight crossfade, 127 steps from frame to frame, and 32, 64 and 96 measure as the law gives (slopes 1.8, 4 and 16).
Against the reference, table 1 at every Index and Smooth is within 0.3% of its spectrum (median). The frame counts
come from where Smooth 127 steps: at (k + 1/2) x 127 / (frames - 1); some tables have two identical neighbouring
frames, so the count is the one whose steps fit, never fewer steps than are seen.

Until 2026-11-02 every table was read as 16 positions at 127/15; between them it drifted from the crossfade (table 1
at Index 13 had the wrong partials).

## 5a. User wavetables
Wave 100 on Osc 1 or Osc 2 is that oscillator's own table, loaded from a file (tiUserTable.md), and every model
that reads a wavetable reads it: Wavetable, Wave PWM, Grain and Formant. It is built as the instrument's tables are:
each frame's cycle turned into its partials (a discrete Fourier transform, below the 512-sample cycle's Nyquist), the
table's cycle the shortest of 64 to 512 that holds them, the same nine band-limited versions, the same reading and the
same crossfade between frames, Index spreading the frames evenly. The loudest frame's peak is set to 1, a sine's level.
Up to 256 frames. With no table loaded Wave 100 plays the sine table rather than silence.

The tables a voice reads are set per thread at the start of each block (`ti_osc_set_user_tables`), so every instance
plays its own.

## 6. Wave PWM
The Wavetable oscillator read twice and subtracted, over the square root of two: (wave(a) - wave(b + offset)) / 1.414,
with the same frames and Smooth as the Wavetable model. Pulse Width sets the offset, (127 - PW) / 254 of a cycle: half
a cycle at 0, which cancels the even harmonics, and none at 127, which is silence. Detune runs the two copies apart, b
up by c cents and a down by c + 0.0018 c^2, with c = 0.0495 x Detune below 32 and 5.04 x 2^((Detune - 64) / 19.3)
above (about 1.8 times every 16 steps; 48 cents at 127). The same in cents at every note. Against the reference: 27
settings of table, Index and Pulse Width within 0.6% of the spectrum (median), the worst 5.6%; the Detune lines
within 0.03 Hz.

## 7. Grain and Formant (Simple)
One grain each period, centred on the period's start: the wave is read k times as fast as the note across the
grain, and a window W fades it from 1 at the centre to 0 half a period either side, W(x) + W(1 - x) = 1 (calculated
as an odd polynomial about x = 1/2). Grain: k = 2^((Formant - 64) / 12), so 64 plays the wave as it is. Formant: k =
2^((Formant - 64 + 60 - note) / 12), the formant held at one pitch, middle C at Formant 64, whatever the key. The
level is the Wavetable model's. Against the reference, median spectrum error 0.8% (Grain) and 0.5% (Formant) over
tables, Index, Formant and two notes. Open: with a rich table and a high Formant the reference keeps fewer of the
partials pushed towards the top, up to 2 dB quieter.

The frames' phases matter here, where the window lines up with the wave's start: they are stored against the
oscillator's own phase origin (fitted on the Grain model at k = 1).

## 8. Grain and Formant (Complex)
Two streams of grains, each grain two periods long and the streams one period apart, crossfading into each other with
the same window. Sync spreads the streams' k, one up and one down by 3/8 of a semitone a step (48 semitones at 127);
Detune drifts their reading apart, evenly up and down by the cents of section 6. Against the reference, median
spectrum error 2.3% (Grain Complex) and 0.3% (Formant Complex); Detune's lines within 0.05 Hz. Open: with Detune on,
a component at half the note's frequency about 24 dB down that the reference does not have; and Sync at 120 is up to
33% out on rich tables.

## 9. Anti-alias off: the instrument's own classic oscillator
The Global Anti-alias switch (On by default) chooses between the band-limited oscillators of §1-§3 and the instrument's
own way of making the classic models, aliases included. Off reproduces it step for step:

1. **Points.** The cycle is made as a whole number N of points, chosen by note: N = base x 2^(10 - octave), counting
   notes and octaves from A (note 9), with base 5, 5, 5, 5, 4, 4, 4, 4, 3.5, 3.5, 3, 3 for A to G sharp. So the points
   come at 70-84 kHz whatever the note (40 a cycle at C7, 32 at C sharp 7, 28 at F7, 24 at G7).
2. **A point's value** is the classic mix of §1 with nothing band-limited: the saw at the point's own place in the
   cycle, the wave and the pulse at the point before (the wave is read in full, every partial).
3. **A short filter** on the points: (p0 + 4 p1 + 5 p2 + 4 p3 + p4) / 15 - unit gain. (It was / 16, as the shape had been read, which left every oscillator with Anti-alias off at 15/16 of its level, 0.56 dB low; against the instrument's oscillators every shape, Osc Volume and Balance now sits within 0.05-0.08 dB.)
4. **Two passes a sample.** Each pass moves the place in the cycle on by half a sample; a pass that crosses a point
   takes it in. The value is the filter's last two outputs interpolated in a straight line by how far the place is past
   the newest point, and the second pass of each sample is the one heard.

The aliases are those of the N-point saw (folding about N/2 harmonics), of the straight-line interpolation (about the
points' rate) and of keeping only every second pass. The same steps also roll the top harmonics off: at C7 harmonics 8
to 10 come out 4-8 dB below the band-limited saw. Against the instrument's oscillator output at C7, every alias
line within about 1 dB. N follows the note the pitch rounds to and is held for a block; FM and sync move the place as
they move the phase. The count in fact changes three quarters of the way to the next note, floor(note + 1/4), and it, like the pitch, is held for a whole cycle and not for a block (tiVoices notes §7j). Osc 1, Osc 2 and Osc 3's classic, saw and square modes use it; HyperSaw has its own way (§11) and the other models are unchanged.

With Sync on, Osc 2 is made on Osc 1's points: the same count per cycle, chosen by Osc 1's note, and clocked by Osc 1's
place in its cycle. Osc 2's place at each point is its own running phase carried to the moment Osc 1 reaches that
point (its phase at the sample's start plus its own step for the fraction of the sample), and after Osc 1 wraps
within the sample, Osc 1's place times the ratio of their frequencies - so FM, which changes that ratio within every
cycle, moves Osc 2 as it moves the phase. (Until 2026-12-02 every point took the ratio times Osc 1's place, which is
only right for a steady ratio: under FM Osc 2 ran in bursts and backwards, and the Eat Bass Single's lowest octaves
came out 7-10 dB short.) Deep FM runs Osc 2 backwards for part of each cycle (FM 127 swings its speed from about -15 to +17 times its own);
the points follow it either way, since the generator is marked synced rather than judged by the ratio's sign (until
2026-12-02 a negative ratio dropped it back to unsynced points for that half, and the backwards stretch came out a slow
forward ramp). Osc 2 restarts at its restart phase, Detune/128 of a cycle (tiVoices notes §7g). The restart goes through the same filter and interpolation as the rest. Against the instrument's
synced oscillator (Osc 2 a fifth up, C6 and C7) the energy between the harmonics is within 0.2 dB, and the lines
themselves within 1-2 dB at C3. The restart is one point late: the point where Osc 1 wraps
repeats the old cycle's last place, and Osc 2 carries on at its exact place from the next point - so the jump at a
restart comes a point after Osc 1's wrap while Osc 2's own wraps in between stay on time (the instrument shows exactly
this). At a whole-number ratio that leaves a faint line at every harmonic of Osc 1:
Osc 2 an octave up at C3 is now within 2 dB rms of the instrument over 16 harmonics (it had none of those lines,
44 dB rms apart). At three times (a twelfth up) the in-between lines are still 6-7 dB weak.

The sub's square, with Anti-alias off, is made on Osc 1's points too: it flips on the point where Osc 1 wraps and goes
through the same filter and interpolation, so its edges always land on Osc 1's points. Against the instrument at C6 and
C7 its aliasing is within 1-2 dB (with the band-limited square it was 4-8 dB cleaner than the instrument). The triangle
sub is unchanged.

### 9a. A point keeps its place
Each point's place in the cycle is worked out once, when it is taken, and kept: the wave reads the point before at the
place that point was given, and with Sync on the wrap's own point repeats it. Until 2026-12-07 both were worked out
again from the current sample's phases, which for a point before Osc 1's wrap meant carrying Osc 2 back almost a whole
cycle at this sample's speed. With a steady speed that lands where Osc 2 was; under Noise FM (FM Mode 3), whose speed
changes every sample, it landed anywhere, and every restart gave a spike of about a tenth of full scale - broadband junk
10-34 dB above the instrument's from 1 kHz up on a synced sine (B092 with Anti-alias off scored 3.3/4.2, now 1.1/1.4;
the band-limited oscillator never had it).

### 9b. Fast oscillators and high rates
A pass takes in one point at most. When FM drives the oscillator so fast that a pass crosses several, only the newest
counts, and the filter then spans five passes, not five points - which is what keeps deep FM's top end down. Taking in
every point left 16 kHz 10 dB hot at FM 80 (48 kHz); now 4, and the average over 27 FM settings went from 4.2 to 2.9 dB
rms. Oscillators at a steady pitch never cross two, so nothing else changes.

Above 50 kHz there are twice as many points in a cycle, so the filter's roll-off moves up an octave with the rate. With
the single count a saw was 11 dB dark at 21.5 kHz at 88.2 and 96 kHz; it is now level with the instrument to there
(2026-12-23).

### 9c. Osc 2 without Sync
Beside a Classic Osc 1 the instrument makes both oscillators in one pass over Osc 1's points. Osc 2 is read once at each
of them, but its own count of points is its own: that of the note five semitones above its pitch. Its phase at a point
moves by its step for that point, cut to a 24-bit word, plus the FM: the step times the swing times the modulator there.
The swing's share is one word too, so no point moves Osc 2 by more than half a cycle through FM - which is what keeps
the brightest hi-hats from turning to noise (Osc 2 three octaves up, FM 127: 13 dB out before, 1 now). Every point a
pass crosses counts towards Osc 2's phase, not only the newest one heard. Without FM a wrap starts Osc 2 again on the
first point exactly; under FM it carries what is left over. Against the instrument's oscillators, FM Modes 0 to 2
and any Osc 1 model follow it sample by sample (correlation 0.99 and better, 2026-12-23).

### 9d. FM Mode 2's modulator
In Mode 2 the modulator is Osc 1's Wave whatever Osc 1's model is: a HyperSaw or Wavetable Osc 1 still modulates a
Classic Osc 2 with the Classic wave its Wave Select and Shape name.

## 10. Anti-alias off: Osc 3
Osc 3 runs at the host's rate, a sample at a time, and each sample is the plain wave's average over the phase that
sample spans - worked exactly from the wave's integral, so a step is spread across the sample it falls in. Saw, square
and the copy of Osc 2's classic mix (its wave read at the middle of the span) are made so. Against the instrument at C6
and C7 the aliasing is within 2-3.5 dB (with the band-limited shapes it was 7-10 dB cleaner).

## 11. The top octave, put right
Two things about the instrument's top end are made by a five-sample symmetrical filter each (`ti_osc_tone`), worked out
for the host's rate by least squares and with its samples further apart at 88.2 kHz and up. Both came from the levels
of the reference's harmonics up to 20 kHz at notes 48 to 84 (2026-12-23).

- **Classic, Anti-alias on.** The points of §9 and their short filter take the instrument's top down: 2.9 dB at 10 kHz,
  7.8 at 16, 13 at 20, before the emphasis (tiVoices notes §7h) gives some back. The band-limited shapes had the emphasis
  without the loss, so with Anti-alias on - the default - every Classic saw and pulse was 2 dB bright at 10 kHz, 4 at 16
  and 7 at 20. Now within 0.4 dB. The curve is x^2 (-3.859 + 1.804 x - 0.776 x^2) dB with x in tens of kilohertz. The
  waves of Shape below 64 take the same filter, though they have no edge correction to make up for: up to 1.5 dB bright
  at 10 kHz.
- **HyperSaw, both settings.** The instrument does not make these saws on points. Averaged over many cycles their edge
  rings evenly on both sides: a band-limited step, flat with a lift of 1.9 dB at 18 kHz and shut by 24. Ours are the
  band-limited saws of §2 with the difference made up, whatever Anti-alias says; on points they had been 12 dB dark at
  20 kHz. Within 0.3 dB now, one saw to nine.
