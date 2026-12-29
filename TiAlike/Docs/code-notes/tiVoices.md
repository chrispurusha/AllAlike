# tiVoices.c - the voices

## 1. A voice
Oscillator, the two filters and the amplifier envelope (tiEnvelope.md), per voice. The oscillator is still a
placeholder; the filter envelope, modulation and the rest come section by section. A voice is free once its amplifier
envelope has finished its release.

## 2. The voice limit
The instance's voice limit (design §1), 1 to 32. A note takes the voice already playing its key, else a free
voice, else the oldest. Lowering the limit releases the voices above it rather than cutting them.

## 3. A Single is the sound
The voices read a Single's pages directly (`tTiSound`), so every byte of a loaded patch reaches the engine whether or not the panel has a control for it. The panel's parameters are written over those bytes when they change.

## 4. Filter coefficients every 32 samples
The filter's coefficients are worked out every 32 samples and shared by every voice: nothing per voice moves the
cutoff yet. Every 32 rather than once a host block so that a glide (§5) is not stepped by a host's block size, which
can be 1024 samples. Keyfollow and the filter envelope will make them per voice.

## 5. Smoothing a control change: none, or held to the tempo
Parameter Smooth Mode never glides. Off, On, Auto and Note: a changed control takes effect at once. The seventeen
Quantise values (1/64 .. 1/1, the triplet and dotted ones too): the change is held until the next division of the
tempo, then lands as a step. Measured on the hardware TI with Cutoff (findings 2026-11-06: every mode a step within
2-15 ms; Quantise 1/16, 1/4, 1/1 held 28, 245-305, 590-1340 ms, each under one division at 120 bpm; the reference
renders likewise jump). It used to glide in a straight line over 43.7 ms with Smooth On, read from an early comparison
of the Init Single - wrong.

What is held: the continuous controls of page A (`kQuantiseHeld`) - the oscillators' shape, pulse width, semitone,
detune, keyfollow and FM, the mixer levels, Noise Color, Cutoff, Resonance, Balance, envelope amounts and keyfollow,
the LFO rates, symmetries, keyfollows and amounts, the amp and filter envelopes' Sustain and Sustain Time, Portamento,
Patch Volume, Panorama and the chorus and delay dials. Switches, modes, shapes, the wavetable selects, Saturation Curve,
the filter modes and routing, and the amp envelope's Attack, Decay and Release land at once. Only Cutoff has been
measured held; the rest follow it as controls of the same kind.

The voices play `v->sound`, not the Single they are handed: `hear()` copies the Single in, keeping a held byte's old
value while a Quantise mode is on, and the block the division passes takes the whole Single. Everything that reaches
the voices goes through it - the plug-in's host edits (`ti_voices_hear()`) as well as the render.

The divisions are the clock's. While the host plays they are the host's own beats (`projectTimeMusic`, advanced
through the block at the tempo), so a held change lands on the host's 1/4 or 1/16 grid, as on an instrument following
MIDI clock; starting the transport restarts the clock and lands anything held at once. Stopped, they run on the
engine's own clock (`seconds` since the instance started) at the host's tempo, or the sound's Clock Tempo (63 + B16)
with none - the instrument's clock runs free of the note too, so where its boundaries fall against a note differs
take to take there as here. A block early at most. Loading a Single is not a control change: all of it lands at once
and a change held from the old sound is dropped (`ti_voices_new_sound()`). A short treble spike at some jumps comes
with Off as well - the filter's own response to an instant change, not a smoothing.


## 5a. A new sound stops the notes
Loading a sound stops every voice at once, inside the swap's silence (tiPlugin notes §12): no note of the old sound
carries on with the new sound's settings. The keys still down are kept, so their releases land as usual. Analog Boost's
smoothed copy of the output is emptied too: it held the old sound and, scaled by the new sound's boost, put a
clipping-loud transient into the first block (A061 to A112, CT).


## 5b. Releasing every note
For Tails (tiPlugin notes §19): every gated voice goes into its release, whatever holds it - the sustain pedal, Key
Mode Hold, the keys still down - and the arpeggiator stops, so the old sound plays out and starts nothing new.
## 6. The two filters: routing, Balance, Link
Filter 2 has the digital modes only (low, high, band pass, band stop). Balance runs through a centre-detented curve,
bal = -1, -0.6875, -0.375, -0.125, 0, then the mirror up to +1, at dial 0, 16, 32 ... 112, 127 and straight between
(the top two dial steps stretched to reach +1). With F1, F2 the filters, x the oscillator, and g2 a gain on Filter 2:

- **Serial 4.** bal < 0: out = g2 F2(F1(x)) + 0.707 |bal| F1(x), g2 = 0.707 (1 - |bal|) - at Balance 0 Filter 1 alone at
  0.707, and Filter 2 fades in towards the centre. bal = 0: out = 0.707 F2(F1(x)). bal > 0: out = 0.707 F2(u), with
  Filter 2 fed u = (1 - bal) F1(x) + bal x - at Balance 127 Filter 2 alone on the oscillator.
- **Parallel 4.** Both filters on the oscillator: out = g2 F2(x) + m F1(x); bal < 0: m = 0.3535 + 0.1465 |bal|,
  g2 = 0.3535 (1 - |bal|); bal >= 0: m = 0.3535 (1 - bal), g2 = 0.3535 + 0.1465 bal. Each 0.3535 at the centre, 0.5
  alone at either end.
- **Serial 6.** Filter 1 is two identical sections in series (four poles in a digital mode). Their poles take 5/8 of
  the resonance; the output gain is the mode's row gain at the WHOLE resonance, on the first section only, the second
  at unity. Band pass has its own gains for this (5, 6, 8, 12, 16, 24, 32, 48, 64 of 64 by row, x 1/4 overall in unit-peak
  terms). Against reference renders, noise through every digital mode at Resonance 0-127 and two cutoffs: all within
  0.4-0.6 dB rms, as at Resonance 0. With an analog Filter 1, Serial 6 is exactly Serial 4 (reference renders of all four analog modes, Resonance 0 and
  80: identical to 0.1 dB); it used to add a resonance-free section after the ladder, which took 9-30 dB off the top
  octaves (bank C's analog patches, e.g. C007).
- **Split** balances the filters as Parallel 4 does, with its own levels (0.707 at the centre), and sends each to its own side (§13a).
- **Close cutoffs.** In the serial routings with a digital Filter 1, when Filter 2's cutoff is within 2.13 dial steps of Filter 1's (4.27 in
  Serial 6), Filter 2's resonance is taken down: res2 x (1 - 0.375 (1 - apart/limit) res1/128) - to 0.625 x res2 at
  full Filter 1 resonance and the same cutoff. Its output gain stays that of the resonance before the cut (band pass
  excepted, which takes the cut one).
- **Link.** On (the default), Filter 2's cutoff is Filter 1's plus Cutoff 2 through a second curve: -1, -0.5, -0.25,
  -0.0625, 0 ... +1 of the whole dial range at the same nine points; off, Cutoff 2 is Filter 2's cutoff itself.

Cutoff 2, Resonance 2 and Balance glide as §5. Checked against reference renders (saw at C1, harmonics against the
open filter at Balance 0): Serial 4 at Balance 0, 1, 32, 64, 96, 127, with Filter 2 offset in high and band pass, and
at close cutoffs with resonance; Parallel 4 at Balance 0, 32, 64, 127; Link off - all within 0.3 dB rms below 3 kHz,
most within 0.05.



**After an analog Filter 1**, in any routing, Filter 2 has unit output gain: the mode's row gain is taken out again, band
pass included (until 2026-12-23 band pass kept it and came out 6 dB hot at Resonance 2 32, 24 at 100). In the serial
routings its resonance also stops at 100, and is scaled by how far apart the cutoffs are over 4.27 dial steps, whatever
Filter 1's resonance: where the two meet it has none at all. (Ours used the digital filters' milder rule there and rang
up to 18 dB too loud: EmKayEss, Monterey.) Found by which Filter 2 resonance gives the reference's spectrum at each
distance; exact to a tenth of a dB in all three modes.

A linked Filter 2 follows Filter 1's cutoff with its modulation, not only the dial. Its cutoff is one sum - Filter 1's cutoff, the link's offset, Filter 2's own modulation, envelope and keyfollow - limited once at the end: limited after the offset, as it was, a link far down left Filter 2 sitting on its keyfollow above the bottom where the reference stays on it (D025 Explora, Cutoff 2 at 0 and Keyfollow 2 at 127: up to 3.3 index points high, 2026-12-01).

In Split, Filter 1 takes Osc 1 and the sub, Filter 2 takes Osc 2, Osc 3 and the noise, and the ring modulator is left
out (2026-11-12, against reference renders with each source alone: Osc 3 and the noise had gone to Filter 1, and the
ring was heard where the reference has none - Filter 2 modes 1-3 under Split were up to 48 dB out on noise).

## 7. The oscillator section's levels and tuning
Against a sine of 1, a triangle is 1, a saw 2/3 and a pulse 1/2. Measured with Analog Boost off, because Init has it on.

- Osc Balance: two straight lines meeting at the centre, each oscillator at 0.8 there.
- Osc Volume, up to 64: the amplifier's sustain curve read at twice the dial. Above 64 it no longer changes the level, only the drive. It also scales the sub and Osc 3, which sit in the same group; noise and ring do not.
- Osc 3's Volume is a straight line, 1.69 of a sine at full, inside Osc Volume and outside Osc Balance. Its Slave mode is a second Osc 2 (§7k). It takes Osc 2's keyfollow and Detune's curve, but not Osc 2's Semitone.
- Sub, noise and ring share one mix curve, the sustain curve to the power 1.25.
- Patch Volume: 0.2513 dB a step down to 48, then steeper (the table), and below 8 a straight line in level down to nothing at 0 - 6 dB for each halving (against the reference at 8, 2 and 1 within 0.3 dB, 2026-11-12; the table ran on towards -90 dB there, 18 dB too low at 2, and N031 Donky, its volume raised from 0 by an LFO, was silent).
- Patch Volume's modulation belongs to the part, not to each voice: the newest voice's matrix sets it for every voice (§22), and it is applied with the static volume after the distortion, sliding across the block. Measured 2026-12-07 against reference renders, with Velocity On to Patch Volume at full and Patch Volume 17: a soft note then a hard one both sound at the hard note's level, and the other way round both at the soft one's; and with the distortion on, the shape of the partials does not change with the static volume or its modulation. Ours had applied the modulation per voice, before the distortion, as a ratio to the static volume, which drove A049 Donut's Saffron curve hard: thinner, 2-11 dB short on its sub's partials.
- Panorama: two straight lines; a hard pan is 1.585 of the centre. The dial is (byte - 64) / 64, except 127, which is fully right (the reference silent on the left there, 126 still 34 dB under the right; 2026-12-01).
- Osc 2 Detune is piecewise and shrinks with pitch, by 1.393 per two octaves - the sounding pitch, Transpose included.
  Its table above the drift (93-127) is read off reference renders at C4 (17.7 cents at 92, 49.1 at 127); the drifting
  range below is the earlier table x 1.158, the factor the old one read low by. The table is the centre of the drift
  below (§7a); measured on single notes, it read low by whatever the drift happened to be.
- Oscillator keyfollow: 96 tracks, 64 is fixed, centred on note 60.
- Tuning: with Osc Init Phase at 0 the oscillators sit 1.12 cents flat at C4, 1.55 times less every two octaves up
  the keyboard (the key and Transpose, not the oscillator's own Semitone); above 0 they sit 0.31 cents sharp. That is a
  Classic oscillator or a HyperSaw; every other model sits 0.27 cents lower, and Osc 3's own waves 0.42 lower. Checked
  against long reference renders, notes 36 to 84, within 0.07 cents (2026-12-23).
- A fixed Init Phase restarts the oscillators on every new note, but not on a legato one in a mono mode: there the
  reference keeps the phase running (a Mono 1 glide shows no restart).
- DC is taken out on the summed voices, not in each voice: a one-pole DC blocker on each side before the effects, y[n] = g (x[n] - x[n-1]) + p y[n-1] with p = 0.998058 at 44.1 kHz (a corner of 13.6 Hz) and g = (1 + p) / 2, the instrument's own coefficients; at other rates p is p^(44100 / rate). The oscillators' DC goes through the filters, as the instrument's words show (a synced saw at Osc 2 +7 holds -0.30 of its rms as DC there on both sides), and is gone on the summed bus. The old 15 Hz high pass ahead of the filters is gone (2026-12-06). Not yet certain: only checked at 44.1 kHz.
- The Classic oscillators are emphasised before the filters (§7h).
- The output is inverted against the oscillators.
- Noise is white at Color 64, a low pass below it and a high pass above it (§7i).


Init Phase sets Osc 2's phase against Osc 1, value/128 of a cycle, and above 0 every note starts its oscillators from there, so a run of notes is identical from one to the next. The DC block and the emphasis start clean on such a note: a voice left to keep its own would bring back whatever DC its last note ended on, and a run of notes would drift. At 0 the oscillators run free, so two at the same pitch sit at a different phase on every note, and their sum and ring product change from note to note.

What cannot be heard is not computed: an oscillator with no level unless ring or FM needs it, the FM modulator with no FM, Osc 3 with no level, Filter 1 in Parallel with no share. Phases run on regardless, so the sound is byte for byte the same.

## 7f. Which way up the oscillators are
Checked 2026-12-02 against the instrument at the oscillators' output (each voice's samples into the
filter): every Classic shape from sine to pulse, and the sub, correlate -1.000 with ours, one sample apart. Ours run
the other way up, and the output's inversion (above) turns it back - an asymmetric pulse at the output correlates
+0.98 with the reference - so nothing linear hears it. Turning the mix over (and the output with it) broke every
asymmetric curve fitted since (Saturation curves 1-4: Trumps HS G119 went 0.2 -> 14 and 14 dB quiet), and turning the
ring alone against the oscillators broke A116 (7.7 -> 23.5) while helping Riptide HS held-still - so neither is in;
the ring's own way up had not been checked against the instrument. Found 2026-12-06 (R034 Fingers, 4.6 dB loud): the
pulse was the one shape not turned over. Away from Pulse Width 0 the
instrument's pulse is low right after its restart and ours was high, which a free pulse cannot show and a synced one
can. With the duty mirrored (tiOsc notes §1) every Classic shape is the instrument's exactly turned over, and so the
Classic ring is subtracted: a product of two turned-over oscillators does not turn over with them. With Sync the ring
correlates with Osc 1 through the synced Osc 2's DC, which is how it showed. Ring against Osc 1 in the instrument's
stream and ours, Init with Sync and Ring 127: saws at +5, +7 and +12 semitones and pulses at +5 now agree in sign and
in how the ring adds to Osc 1 (within 0.4 dB); R034 7.8 -> 4.3 and +4.6 -> -0.8 dB, Riptide HS 5.8 -> 1.6. The earlier
trial (ring alone turned over) broke A116 because its synced pulse was still restarting in the wrong half; A116's
stream now matches, its remaining error comes after the oscillators. The other ring path (§7d, either oscillator off
Classic) keeps its old sign: turned over, W114, W105, B070 and B099 got worse. Its own way up is still unread.

The other models, 2026-12-06: each alone (fixed start phase, open filter), the reference's output against ours,
best correlation within 12 ms either way. Classic, HyperSaw, Wave PWM and Osc 3 (saw, pulse, waves) came out the
instrument's way up (+1.00 against -0.5 to -0.9 the other way); Wavetable, Grain Simple and Complex and Formant Simple
and Complex came out upside down (-1.00 against +0.4 to +0.9), on Osc 1 and Osc 2 alike. Those five are now turned over
where they join the mix (and in Punch's sign), so all of them reach the output the instrument's way up. What they feed
elsewhere is left as it was: Osc 1 as the phase or FM modulator of Osc 2, and the ring's product, whose signs were
set against reference renders with these models as they had been.

Corrected the same day against the instrument's oscillators themselves (each model alone on Osc 1, Init, note 48, waves
0, 10 and 61), where the lag is fixed to a few samples as for Classic: Grain Simple and Complex and Formant Simple and
Complex correlate -0.99 to -1.000 with ours turned over, like Classic, but Wavetable correlates +0.84 to +1.000 turned
over - it was already the right way up. The output test above searched 12 ms, more than half a cycle at these
pitches, and found the opposite sign half a period away. So only Grain and Formant are turned over. Turning Wavetable
too had made B094 (wavetable 61 into Distortion curve 4, which clips its two sides at different levels) 9.6 dB loud
and 2.4 -> 21.2. Grain Simple and Formant Simple also start half a cycle away from the instrument's.

## 7g. Sync: Osc 2's restart phase, and where a note starts it
With Sync on, Osc 2 restarts at Detune/128 of its cycle, not at its start: Detune 8 restarts it at 0.0625, 64 at
half a cycle, 96 at three quarters (measured on the instrument's oscillators, folded against Osc 1's own phase,
Detune 1 to 127; within 0.007 of a cycle). Detune still detunes it too, but under sync that only bends the shape a
little. And a note starts Osc 2 where a restart would put it - at that same phase against Osc 1 - whatever Init
Phase says: with Sync on, Init Phase 1, 33 and 65 all start it at 0 with Detune 0, and Detune 32 starts it at a
quarter. Without Sync, Init Phase places Osc 2 as §7 says. Both apply to the band-limited oscillator, its restart step
and the Anti-alias off points (tiOsc notes §9). The owner's Eat Bass (Sync, Detune 32, FM 127) was a quarter cycle
off at every turnaround before, its h5/h8/h9 13-22 dB low; now within about 1 dB over the first ten harmonics.

Sync is a Classic Osc 2's alone (2026-12-23): a Wavetable, Wave PWM, Grain or Formant Osc 2 runs free whatever the switch says
(`osc2_synced()`), and a HyperSaw has its own (§21). 39 factory Singles have it on with one of those; ours had synced them,
19 dB out on a bare patch and 0.4 now.

## 7h. The Classic oscillators' emphasis
The instrument rewrites the Classic oscillators' sum in place before the filters, two taps a sample:

y[n] = (1 + max(0, 0.5 - d)) x[n] - min(1, 0.5 + d) x[n-1],  d = 1 - max(f1, f2)

where f is each oscillator's reach, clamp((128.77 - s) / 32, 0, 1), s its pitch in semitones as the oscillator plays it (note 60 = C4, Transpose, Semitone, keyfollow and pitch modulation included), and the larger of the two oscillators' reaches decides. Up to s = 96.8 (about 2.2 kHz) it is 1.5 x[n] - 0.5 x[n-1], a lift of the top octave; it fades to x[n] - x[n-1] by s = 128.8 (about 13.9 kHz). The 0.5 is constant; the min(1, ...) is a saturation. Checked against the instrument at notes 48, 100, 104, 108 and 112 and with the two oscillators at different pitches: exact to the word on its input.

What it covers: Osc 1 and Osc 2 when Classic, the sub, and the Classic ring product. Wavetable, Wave PWM, HyperSaw, Grain and Formant are added after the emphasis and are not touched; neither is noise, which has its own pass after it. In ours Punch's click joins the unemphasised part (§15).

Not yet certain:
- The rate. The instrument runs at its own rate; ours applies the same two taps at the host's rate, so above 48 kHz the lift moves up in frequency. The threshold is in pitch, not hertz, and is kept as such.
- The tuning the threshold is measured against: master tune was at its default throughout.
- Which pitch modulation enters s. The instrument's pitch sums the keyboard and the modulation terms; ours takes the oscillator's pitch at the block's start. Only static pitches were checked.
- How often it updates: per voice update in the instrument, per block in ours.
- Osc 3: placement not seen (never audible in the checks); ours leaves it out of the emphasis.
- The sub when neither oscillator is Classic, the ring with an oscillator off Classic (§7d), Punch, and Split's second side: ours places each by analogy, not checked.
- An extra pass the instrument makes on some blocks with Classic Osc 1 at Balance 0 is not understood.

The emphasis does not explain all of the top end: above about note 100 the instrument's Classic saw is already darker before the emphasis (15 dB down at note 120 against note 48, where ours is flat). That is the oscillator's own band limit, open in the todo.

## 7i. Noise Color
With t = 1.5 (Color/128 - 1/2): above 64 a high pass at place t, below it a low pass at place t + 127/128 (tiTone notes
§1) with a make-up gain, 8 times 1, 1, 0.40625, 0.203125, 0.125 over quarter steps of the place. The result is held to
full scale. At every block of 64 samples the low pass starts again from b0/2 instead of where it had got to: the
instrument loses the memory there, and it is heard, since a dark setting has not settled within a block.

The noise is not plain random numbers either. It comes from adding along a ring of 64 words, each sum turned one bit
to the left with its carry, and the filtered noise is written over the same ring - so the colour feeds back into the
generator. Neighbouring samples then lean against each other (correlation -0.19 at Color 0, -0.14 at 32) and the lows
come out 2 to 3 dB weaker than the same filter gives on white noise. Rebuilt from its law, 15552 samples at Color 0 and
110 match the instrument's exactly. Ours stirs the first four words from the voice's own generator each block, so voices
differ. Levels against Color 64 are within 0.3 dB of the instrument's at 44.1 and 48 kHz and 0.8 at 96 (they were up to
4.7 dB loud at Color 0).

## 7j. A pitch is held for a cycle
An oscillator takes a new pitch only when its cycle starts again: Osc 1 at its own wrap, Osc 2 at its own without Sync
and at Osc 1's with it. So a glide, an LFO or an envelope moves the pitch in steps of a cycle, and two oscillators
gliding together drift apart by a phase that depends on where each wrapped. Below 30.65 Hz the pitch follows every
block, and so does an oscillator whose *held* pitch is that low: §7l can drop a pulse to a few hertz for one update, and held
there for a cycle it went silent for up to half a second. Osc 3 is not held. Checked against the instrument: with it both oscillators' frequencies
under a glide, an LFO and an envelope are the instrument's to 0.1 Hz and their phase to about a point (2026-12-23).

## 7k. Osc 3 as Slave
Slave is a second plain Classic Osc 2: the same Wave, Shape and Pulse Width and Osc 2's pitch, but detuned as far below
Osc 2's undetuned pitch as Osc 2 is above it, and 0.48 cents flat of that. It starts at minus Init Phase and takes
neither FM nor Sync. Its level is Osc 2's times 16/15, so Osc Balance and Osc Volume move it; Osc 3's own Volume,
Semitone and Detune do nothing. Found by adding and removing it with everything else held still (2026-12-23); 278 of
the 2944 factory Singles use it, and it had been silent here.

## 7l. LFO 1 on the pulse width moves the pulse too
When LFO 1 moves the width of a Classic pulse, the instrument also shifts the oscillator's pitch for that one 64-sample
update, down for a push towards narrow, by 18 x (130.8 Hz / f) semitones times the change in the push since the update
before (a full push is 1); a note's first update counts from 0. As a pitch is held for a cycle (§7j) this moves the
pulse's phase, by about half its width's change for each edge. The shift is in proportion to how far Shape is towards the pulse:
(Shape - 95) / 32 of it, none at 95 and below, all of it at 127 (2026-12-23, from the edges at Shape 66-127, within half a percent of a cycle;
ours had given the whole from 65 up, a low thump at each flip of a square LFO). Alone it cannot be heard; against the other oscillator
it decides which harmonics are left. Measured on the instrument with square, saw and triangle LFOs and checked by the
edges' places at notes 24 to 60 (2026-12-23): 3-6 dB out before, 0.7 now. Velocity and the matrix on the
width do not do it, nor does LFO 1 with Shape at or below 95. 490 factory Singles move a pulse with LFO 1.

## 7n. A pulse width is held for a cycle
As with the pitch (§7j), a Classic oscillator takes a new pulse width only when its cycle starts again, Osc 2 with Sync at Osc 1's. Ours changed
it at the next block, so a square LFO put an extra edge into the cycle it fell in. And LFO 1 reaches the width one 64-sample update late
(`width_lfo()`): the flips of a square LFO, free and clocked, at every start phase tried, had come about 2 ms early and now fall in the same
cycle as the instrument's. The shift of §7l comes with the late value. Read from the edges at note 48 and 72 (2026-12-23).

## 7m. What LFOs do to Osc 3
Osc 3 has no modulation dials of its own, but it goes along with Osc 2 (2026-12-23):

- **Pitch.** LFO 1's Osc 2 pitch, and LFO 3 sent to Osc 2 or to both, move Osc 3 by the same semitones. LFO 1's Osc 1
  pitch, Osc 2's own Semitone, Detune and matrix pitch do not. The filter envelope's Osc 2 pitch (Env to Pitch) moves
  Osc 3 as well (2026-12-23: 6 dB out without it at full amount, 1 with it). Ours had left it standing still under any
  vibrato: 348 factory Singles.
- **Shape.** Osc 3's own waves are places on a Classic Shape: the plain waves at 0, Saw at the centre, Pulse (square) at
  the top. LFO 2's Shape amount moves that place as it moves the other two oscillators', stopping at the ends, so a sine
  turns towards a saw and a saw towards a square. Below the centre Saw and Pulse have no wave to fade into and only get
  quieter, to nothing at 0. Velocity on Shape does not move it. Every step checked by harmonic levels, within 0.4 dB.
- **Pulse width.** Osc 3's Pulse takes Osc 2's Pulse Width with all that moves it - LFO 1, LFO 3, the matrix, but not velocity - so it thins and can vanish
  as Osc 2's does, whether or not Osc 2 is a pulse itself. Ours had always been a square (2026-12-23, duties read back from the harmonics at fifteen
  settings; SpaceNigh 5.5 dB to 0.5).

## 7a. Osc 2 Detune drifts
Up to Detune 92 Osc 2's detune is not fixed: it is the dial's cents times (1 + 0.273 d), where d is a triangle of
the voice's own between -1 and 1. At each limit the triangle turns back at a new random speed, 1/2 + r/4 with r
random in ±1, a whole ramp taking 0.743 s divided by that speed (0.99 to 2.97 s). Each voice has its own triangle,
moving while the voice sounds, so two notes drift apart and a new note starts wherever its voice left off. From 93 the detune holds still. Measured at C4: Detune 64 wanders between 6.1 and 10.5 cents, 32 between 2.0
and 3.5; the hardware gave 2.1-3.7 over four notes at 32 (2026-11-08).

## 8. The live controls
Bend, pressure, the wheel and the other controllers the matrix can read. Hidden host parameters bound to their MIDI controls, so they arrive through the host's mapping.

## 9. The matrix
Random gives each note a value across the same span as the bipolar LFOs (-0.5 to 0.5): at full amount to an
oscillator's pitch, 24 notes on the reference and on ours spread alike (34 and 35 semitones standard deviation).
Six slots with up to three destinations each, and each LFO's assign. Sources are 0..1, with an LFO's bipolar source -0.5..0.5, Key Follow (note - 60) / 63, Arp Input -0.5 with the arpeggiator off, and Velocity Off full until a key is released; amounts (byte - 64) / 64. Full amount is 128 dial units, or 128 semitones of pitch: the 10% constant source moves Cutoff by 12.8. Destinations the engine lacks (the effects, for now) are summed and ignored.

## 7c. Pan and level slide across a block
A voice's pan and level are worked out once a block; the gains slide in a straight line from the last block's to this
one's across the block, as the amplifier's level does. Held still, a fast LFO into Pan stepped the gains every block and
ticked (T048, LFO 2 to Pan at full with a 9 Hz triangle, 2026-11-12). A new note starts on its own gains. The reference slides its pan smoothly too, sample by sample, whatever the Anti-alias setting (2026-11-12).

## 7d. The ring with oscillators off Classic
With both oscillators Classic the ring is the product of what they put out (§7). With either one in another model the
reference forms the ring on a second path: the product of the two oscillators' working signals, at a gain 7.1 dB below
the Classic one, where every model other than Classic works at twice the level it puts out (Simple Grain on Osc 1 at
1.12 times, Simple Formant on Osc 1 at 1.25). So one Classic oscillator with any other rings 1 dB below the plain
product, and two non-Classic ones 5 dB above it. Measured with the ring alone (Osc Volume 0, Ring 127), sines and lone
saws at note 48, every pair of the eight models: within 0.5 dB except Simple Grain or Formant on Osc 1 against a
HyperSaw on Osc 2 (5 dB low) and against another Simple model (1-2 dB low).

## 7e. The sub and the ring
The ring modulator takes Osc 1 with its sub: the product is (Osc 1 + sub) x Osc 2, the sub at its own mix level times Osc Volume (as the sub is in the oscillator mix), Osc 1 not. Measured 2026-12-06 in the instrument's stream where the oscillators write, the ring found as the difference between Ring 127 and Ring 0 with a fixed Init Phase: square and triangle subs at 127 with Osc Volume 64, 48, 32, 16 and 0, all within 1 dB; without the Osc Volume the sub in the ring was up to 12 dB hot at Osc Volume 0. With
the ring on, the sub also sounds on its own only at Osc 1's share of Osc Balance (all of it at 0, 0.8 at the centre,
none at 127), as if it had joined Osc 1; with the ring at 0 it sounds at its own level whatever the balance, as before.
Split carries no ring (§6), so there the sub stays as it was. Against reference renders (pulse Osc 2, open filter): a
triangle or square sub, Ring 0, 20 and 80, Osc Balance 0, 64 and 127 - every harmonic of the sub's series within 3 dB
(2026-12-01). Before, the triangle sub with the ring was 9-21 dB short on the sub's odd harmonics, and the square sub
up to 23 dB hot at Balance 127, worst at low Ring (A028 Furley; Rezonard D095).

## 7b. The oscillators' Semitone; Osc 3's Detune
No oscillator's Semitone is equal-tempered: within each octave it is a just ratio - 1, 17/16, 9/8, 6/5, 5/4, 4/3, 7/5,
3/2, 8/5, 5/3, 7/4, 15/8 - with octaves exact; the table is in 1/65536ths of a semitone. Osc 1's and Osc 2's stop at 48
semitones either way (bytes 16-112). Measured on Osc 3 on every value 16-112, the same in every key; on Osc 1 and Osc 2
(2026-11-12) at -24 to +44 semitones, within 0.3 cents (+32 and +44 are 13.7 cents sharp of equal temperament, +40 13.7
flat, as the ratios say). Osc 3's Detune lowers the pitch, 49 cents at full at C4, shrinking
with pitch as Osc 2's does, Transpose included but not Osc 3's own Semitone.

Osc 3's Detune follows the same nine-point curve as Osc 2's (0, 1/64, 1/16, 1/8, 3/16, 1/4, 13/32, 5/8, 1 across the dial
in sixteenths), scaled to 51.3 cents and then with pitch as before; past 20 cents each further cent counts for 0.96.
Against reference renders at notes 36 and 60, every eighth dial value: within 0.07 cents at 60 and 0.19 at 36
(2026-12-23, followed by phase over 0.9 s; the 46.5 it had before beat a tenth too slowly).

Pitch modulation (2026-12-02, checked against the instrument's Osc 1 and Osc 2 pitches, 4096 steps to the semitone, set
every 64 samples): the matrix and the assigns join the Semitone dial ahead of the table, so a route sweeping across
semitones passes through the just ratios, straight between table entries. The fixed LFO routes are added after the
table, in semitones, so they swing evenly about the note: LFO 1 to Osc 1 and to Osc 2, and LFO 3's pitch destinations
(through the table LFO 3 at amount 60 swung -48..+45 cents against the instrument's -43..+42; now -43..+43). LFO 1's
fixed routes read the LFO one update ahead (tiLfo §5).

## 10. Keys
The mono modes differ in two ways (2026-12-23, phrases of held and separate keys on the reference):

| Mode | Envelopes, on a new key and on falling back to a held one | Portamento |
|---|---|---|
| Mono 1 | start again | always |
| Mono 2 | start again | only from a key still held, and only while the amplifier is in its attack or at 0.473 of full or more; else it jumps |
| Mono 3 | play on | always |
| Mono 4 | play on | only from a key still held |

Ours had Mono 2 play on and Mono 3 start again, and never started again on falling back. The 0.473, (11/16)^2, lies between Sustain 87 (jumps) and 88 (glides), whatever the
velocity or volume, with the same line crossed during a decay. After a fall-back the next glide starts from the key fallen back to. Hold keeps every key sounding, but the first key pressed after all
have been let go releases the ones before it; ours had piled them up.

Mono modes keep the keys held and fall back to the last still down. Hold keeps notes after release, as the pedal does.
Portamento steps every 64 samples at 44.1 kHz (1.45 ms, whatever the host's rate): the first step comes before the note sounds, and each step moves the pitch by a share
of what is left plus 1/32 of the whole interval the glide started with, and stops on the note. The share comes from a
nine-point table read at the dial / 16 - 1, 1/4, 1/16, 5/128, 3/128, 1/64, 1/128, 1/256, 1/512 at 0, 16 ... 128 -
straight between, so 0 is instant. The straight-line part is why a glide arrives in a finite time (0.64 s from note 84
to 60 at 96) instead of creeping in. Matched to reference pitch tracks at 32, 64, 96 and 127 within the tracker's
resolution (0.1 semitone at 50 ms), step for step against the reference's own values (2026-11-12). A voice that has never played glides from note 84, as the reference's do after loading. Which notes glide
depends on the key mode, as on the instrument: Poly, Mono 1 and Mono 3 glide every note from the last key pressed;
Mono 2 and Mono 4 only a note played while another is still held (legato), either way; a mono voice falling back to a
key still held glides back. A note that does not glide starts on its own pitch. With Portamento at 0 but a matrix slot or LFO assign on it, notes glide as far as that pushes the dial (2026-12-23; ours had not started a glide at all). (Checked on the hardware by ear,
2026-11-08, with the instrument's MIDI not looped back.)


Filter key follow takes Transpose into account, up and down (an upward one was left out until 2026-11-11: reference renders at Transpose -24 to +24 and keyfollow 96 and 127 now agree to within 1 Hz of spectral centroid).

### 10a. The pedal coming up (2026-12-24)
A host may set a parameter from a thread of its own, so `ti_voices_control()` only stores the pedal and marks that it was
lifted. The voices are let go by `pedal_release()` on the audio thread, before the next note, release, silence or render.

## 11. What moves the cutoff
A cutoff pushed past the top of the dial by envelope, key or modulation stays at the top: on the reference every
setting from 127 up gives the same response.
- The cutoff's floor: the control (cutoff / 128 plus the rate's shift, tiFilter §1a) stops at 0, as the reference's does - a little below the dial's 0 at rates under 46875 Hz (dial -1.13 at 44.1 kHz), where the reference's cutoff reads its bottom (index 1.0; ours read 1.26 when the cutoff stopped at 0, 2026-12-01).
- Two stops (2026-12-07, as the instrument's cutoff): the dial plus its matrix modulation stops at dial 0 first
  (index 1.26), and only then are keyfollow, the envelope and LFO 2's own depth added, the sum stopping at the floor
  above. So at Cutoff 3 with LFO 3 pulling Cutoff 1 down by 11 points, full keyfollow still opens the filter by its
  0.25 points a semitone from where dial 0 is, and the linked Filter 2 (which follows the stopped value) moves only
  the 3 steps down to dial 0. With Link off Cutoff 2 and its matrix stop the same way. Checked at notes 48 and 72,
  keyfollow 0, 64 and 127, LFO 2 to Cutoff 1 (below the first stop). With Link on the matrix moves the Cutoff 2
  dial itself, ahead of its 9-point offset curve, so a small amount does little near the middle; LFO 2's own Cutoff 2
  depth is added after the curve (2026-12-23; the matrix had been added after it too, up to 13 points out).
- And at the top (2026-12-23): the dial with its matrix also stops at 128 before the rest, so a velocity that pushes
  Cutoff past the top leaves nothing in hand for a falling envelope or a negative keyfollow to use up. The linked
  Filter 2's sum - Filter 1's stopped value plus the Cutoff 2 offset - stops at 128 too, but goes on below 0, so an
  envelope has to climb out from under. Checked with envelopes both ways, keyfollow and LFO 2, Link on and off.
- Env Amount: three slopes, 0.5, 1 and 1.25 dial units per step (`env_amount`), reaching 128 at the top, where 127 reads as 128 - a double step from 126, as the reference's cutoff shows for both filters (2026-12-01).
- A filter envelope's attack is a straight line in time, but on its own curve: exactly 8 times the amplifier's time at 64, drawing level with it near 120 (`attack_rate`). Decay and release are the amplifier's.
- Only the amplifier's sustain is curved. A filter envelope's sustain is a straight line in its dial; envelopes 3 and 4 likewise. Both arithmetics take these laws, and the others' Attack, from tiEnvelope (notes §4, §7) since 2026-12-02; Float's own overrides here (a bare line without the floor, an Attack table) are gone.
- Keyfollow: a straight line, about one dial unit per semitone at full, centred on Filter Keytrack Base.
- Velocity scales the envelope's offset, linearly in velocity, its amount through the same 9-point curve as Filter Balance: a positive amount from full at the loudest note down, a negative amount from full at the softest down. The key counts in 126ths: a positive amount is full at velocity 127 and, at 127 itself, nothing at velocity 1. All of the envelope's offset is then 127/128 of what Env Amount says, for either filter at any velocity (2026-12-23, the instrument's cutoff at 34 amounts and seven sensitivities; ours was up to 1.7 dial units out on soft notes).
- Velocity to Shape, Pulse Width and FM add straight lines: (byte - 64) x 2 x velocity for the first two.
- Velocity to Volume runs through the mix curve. Velocity to Resonance adds to it, through the 9-point curve of the linked Cutoff 2 offset, up to 128 dial units.

## 12. LFOs and pitch
An LFO's pitch amount follows a curve read at the amount / 8, nine points either side of zero, straight between: 0,
0.09375, 0.3125, 0.8125, 2, 4, 8, 16 and 32 semitones at amounts 64, 72 ... 128, the same downwards; 127 counts as 128,
so the top of the dial is 32. The depth is the LFO's swing times this. Within 0.7% of reference pitch tracks at every
amount from 24 to 104 (2026-11-12; the curve fitted before skipped three of the points and ran 23% deep between them).
The filter envelope's route to Osc 2 is the same curve doubled. LFO 3 reads its upper half at half the amount, a quarter
as deep (notes §12b). Trigger Phase 1..127 starts the cycle (Trigger Phase - 1)/128 of the way round from the wave's minimum (in 128ths: a square at 65 starts exactly at its half-way edge, as the reference shows, 2026-11-12). Pulse Width, Shape and FM's fixed LFO routes are straight lines, 128, 64 and full travel at full amount. Cutoff, Resonance and Panorama's run through the 9-point curve of the linked Cutoff 2 offset, 64 dial units at full. LFO 2's Cutoff 1 route moves Filter 1 alone: with Cutoff Link on, Filter 2 follows Cutoff 1's dial (and what the matrix does to it) but not this route, which is why LFO 2 to Cutoff 1 and to Cutoff 2 sound the same on two equal filters in series (2026-11-12; at full amount ours had closed both). An LFO in Env Mode always restarts with a note. A clocked LFO follows the host's tempo, always: 120 BPM until the host gives one, and the last it gave once it stops. The patch's own tempo byte is kept with the sound but not used.

Modulation reaches the three pitch depths (Filter Env to Pitch, LFO 1 to Osc 1 and to Osc 2) as it reaches any dial:
added to the dial in full-amount units (128 dial steps), rounded and held within 0-127, then read through the depth
curve - so an LFO's own Assign at amount A moves the depth dial by LFO x (A - 64). Until 2026-11-12 the modulation
was added after the dial was scaled to -1..1 and so counted half: an LFO 1 Assign at 81 onto its own Osc 2 depth with
a square LFO gave Osc 2 +11 cents where the reference gives +38 (ImpOsc02HS); now within 1 cent from +10 to +1600.

## 12a. Env Mode before Mono
An LFO set to Mono and to Env Mode behaves as a per-voice LFO in Env Mode: it starts its single cycle with each note.
On the instrument the two settings give the same sweep, within a hertz of brightness, on a held note (LFO 2 on Cutoff
2 in bank C's CuttaD6, 2026-11-08). Before this a Mono LFO ignored Env Mode and ran free, which left that sound's
filter sweep out. What a chord does with a Mono LFO in Env Mode was not checked.

## 12b. A key-triggered Mono LFO
A Mono LFO with Keytrigger on restarts with each note, at the Keytrigger phase, as a per-voice one does - clocked or
not. On the reference (A054's LFO 2: Mono, Clock 2/1, Keytrigger 1) the LFO starts from the bottom at the note
whether the note comes 0.1 s or 0.84 s after the load; ours had kept the clock's phase from the load, so a note played
some time after loading found the filter elsewhere (2026-12-07). Not yet checked: whether a second note of a chord,
or a legato note, restarts it too.

## 13. Unison
A stack is at most six voices. Each stands at a place from -1 to 1: two at -1 and 1, three at -1, 0, 1, four at -1, -0.5, 0.5, 1, five at -1, -0.5, 0, 0.5, 1, six in thirds, -1, -0.667, -0.333 and the same up (2026-12-22; six had been at 0.3 and 0.6). The place sets its detune and pan, and its level: 1 at the centre, 0.75 at the edges, with no gain on the stack as a whole. Detune, from the centre to the edge, is straight lines between nine points 16 dial steps apart: 0, 0.469, 1.875, 3.75, 5.625, 7.5, 12.19, 18.75, 30 cents (2026-12-22, the instrument's own curve; 28.8 at 127). It had been fitted at five dials, about a fifth too narrow over most of the range. Measured from a pair's beating at nine dials: within 1.3% at every one, in the current format and the old one. All those were at C3, where the curve stands: like Osc 2's Detune, Unison Detune narrows as the pitch rises, by 1.393 every two octaves, Transpose included (§13b). The stack is built in pairs from the centre out, each pair's sharp voice (+x) first and its flat one second; an odd stack's first voice stands alone at the centre. The pairs carry the LFOs' phases (2026-12-23, measured on the instrument, stacks of one to six). The first of them - the innermost pair of an even stack, the centre of an odd one - starts a poly LFO as a single voice would (free-running, or from the key-triggered phase), but only while nothing else is sounding: a note struck over any other voice, held or still dying away, starts its free LFOs 1, 2 and 3 from the pair's own start as well, so in a chord only the first key's LFOs run on (2026-12-23, measured on the instrument over thirteen ways of overlapping two to seven notes; ours had put every note of a poly sound on the one running phase). Every later pair starts a free-running LFO from the pair's own start: Init Phase / 256 of a cycle from the top of the wave, or, with Init Phase at 0, the next value of a running one, 0.375 of a cycle further with every pair (or lone voice) started, a sixteenth less half way round, and back where it was after sixteen. The flat voice of each pair takes its partner's phase moved by Unison LFO Phase, (byte - 64) x 2.8125 degrees, so 64 is no offset; the centre, and a voice played without unison, takes none. Ours had given the offset to the sharp voice, which swapped left and right wherever Pan Spread is up; had started an odd stack's outer pair with the centre; and had held the later pairs at two fixed phases, 0.71875 and 0.09375, two neighbours of the running sixteen. Stacks of three to six with an LFO into Filter Gain: 9 to 14 dB out before, 0.4 to 1.1 after. Unison LFO Phase moves only an LFO that runs free: a key-triggered or Env Mode one starts at the same place in every voice of the stack. A clocked free LFO starts moved, but falls into step in every voice as the clock's own cycle next begins again (2026-12-23, sixteen cases of a two-voice stack through Filter Gain, all matched; ours had moved all of them, and had held one voice of each pair at the top with the LFO clocked and in Env Mode - what had looked like a held voice was the clock's phase, tiLfo notes §2). Not yet certain: LFO 2 and 3 checked only at the second pair. A Single older than format 11 keeps Unison in page A 97-102; the upgrade moves it (tiUpgrade notes).

Pan Spread gives a stack voice an offset o = 2 x place x Spread / 127, at most 1 either way, so it is full from 64 up.
With p the voice's own pan (Panorama, Pan modulation and Pan Velocity together), the voice sits at p + o + |o| x p,
p limited to -1..1 in the last term and the whole to -1..1. Towards the far side the offset shrinks by 1 - |p|; towards
p's own side it grows by 1 + |p|. At Panorama 96 a two-voice stack at Spread 64 sits at the centre and hard right, at 127
both are hard right, and a deep Pan modulation carries the whole stack to either side. Against reference renders voice
by voice, from the line pairs a detuned stack splits each harmonic into: within 0.01 of a pan (2026-11-12).

The limit is on each voice's offset, not on the dial: at 127 the inner voices of a stack of four reach the edges too. The
code had stopped Spread at 64, so they never went past half way and the stack was too narrow (2026-12-22). Four voices, Detune 40,
Spread 127: left and right now correlate 0.18 / 0.03 / -0.18 at three notes, reference 0.19 / 0.08 / -0.08, before 0.59 / 0.50 / 0.34.
Level: 1, 1.5, 2.5, 3.25 of one voice for one to four voices in phase, as the reference. In a stack of six the instrument
starts the last voice late (§13c), which costs the stack 1 to 2 dB.

A clocked LFO without Keytrigger takes the clock's phase in every pair (2026-12-23); the later pairs' own starts are a free LFO's only.

## 13b. Unison Detune narrows up the keyboard
A stack's detune is multiplied by 1.393 ^ ((48 - note) / 24), the note after Transpose: a pair at Detune 48 stands 5.2 cents either way at
note 24, 3.75 at 48 and 2.7 at 72. The same factor as Osc 2's Detune (§7), which counts it from note 60 (2026-12-23, from the partials of
stacks of two and three at Transpose 40-88 and notes 36-72, within 0.2 cents). It had been the C3 value everywhere, so every stack away
from C3 beat at the wrong speed: a two-voice bass two octaves down was 7 dB out over a second and is 0.4 now.

Both detunes are worked out from the note being played, not from where a glide has got to: two octaves of Portamento had started the detuned
oscillator 0.3 semitone too low, and the phase that cost stayed for the whole note (BagHead, 8.0 dB to 1.4).

## 13c. Voices started together
The instrument gets five voices going in one of its blocks of 64 samples. Of a stack or chord struck at one moment the sixth to ninth voices start
a block (1.45 ms) late and any after them two, wherever in the block the note falls (2026-12-23; stacks of two to six, 3 x 2, 2 x 3 and 4 x 2, chords of
four to twelve). In a stack of six that is the flattest voice: with everything else in phase it is 0.19 of a cycle behind at C2 and adds almost nothing,
so six voices came out little louder than five. Ours started them all together and was 1.5 to 2.1 dB louder; now within 0.7. The split is the instrument
running short of time rather than a design, so the count may vary a little with what else is playing; ours is fixed. A voice taken over while it still
sounds starts at once.

## 13a. Split's two sides
In Split the two filters' outputs take the places of a two-voice stack: Filter 1's side -1, Filter 2's +1, each panned by
§13's rule from the voice's own pan with o = -/+ 2 x Spread / 127 (full from 64), whether Unison is on or not. So Spread 0
puts both sides in the middle (a mono sound), 64 and above sends Filter 1 hard left and Filter 2 hard right, and Panorama
moves both: at Panorama 32 and Spread 127 both are hard left. The voices of a stack take no places of their own in Split -
none is offset and none is turned down at the edges - so they sit together on the sides. Against reference renders (Osc 1 or Osc 2 alone, open filter, Filter Balance
0 or 127): Spread 0, 16, 32, 64, 127, Panorama 32 and 96, with and without a two-voice stack: within 0.4 dB on each side,
the stack's own level apart (1.2 dB hot, as outside Split). Eastside D023 (Spread 0) had played hard left (2026-12-01).
SPLIT_GAIN is 0.75, the edge of a pair (§44b): measured with the input in the oscillators' place, where a level is exact.
Until 2026-12-22 it was 1.28 at a hard-panned side, 0.6 dB too loud for every Split Single.

## 12b. LFO 3's pitch depth
To the oscillators' pitch LFO 3's amount a gives a quarter of the pitch curve of §12 read at a / 2 above its middle:
1.2 cents at the top of the swing at 8, 50 at 64, 200 at 96, 400 at 112, 800 at 127. Against reference pitch tracks
within 0.5% up to 96. Amount 127 counts as 128, as LFO 1's does (§12): 800 cents at the top, the reference's 797 (it
was 775, 3% shallow, 2026-12-02).
The width destinations keep the straight line.

## 12c. LFO 1 to Filter Gain
A gain on what the oscillators send the filters, from LFO 1. Its depth is a nine-point table, -0.625, -0.5, -0.375,
-0.25, 0, 0.25, 0.375, 0.5, 0.625 at amounts 0, 16 ... 128, straight between. With u the LFO moved to 0..1 (turned
over for a negative depth) and d the depth: gain = max(0, 2 (S(|d| u) + 1 - |d|) - 1), S the amplifier's sustain curve
read at 128 |d| u. At 0 depth the gain is 1; at either end it swings from silence to 0.63. Worked out once a block and
ramped across it. Against reference renders: within a dB at the loud end at every amount (C039 14 -> 3 dB). With LFO 1 in
Env Mode, whose cycle swings 0..2 from rest (tiLfo notes §2), u is half of it: 0 at rest, so once the cycle is spent
a full depth leaves silence, as the reference does (B093: it fell to -23 dB here and held there, 2026-11-12).


## 12d. Each voice's S&H
Every voice's three LFOs draw their random values (S&H, S&G) from a sequence of their own, seeded from the voice and
the LFO at start-up. They all used to start from 0, so every voice drew the same values: a free-running S&H into
Filter Gain at full negative depth (K019 DesolateBC) opened every note at the one held value, which shut the gain on
all of them. On the instrument the value at a note is whatever that voice's free LFO holds. Unchecked by ear.

## 14. FM
Osc 2's frequency swings by up to 16 times itself at full amount, through zero. The swing is 1, 4, 8 and 16 times the frequency at amounts 32, 64, 96 and 128, a straight line between each, and Amount 127 reads as 128 - the reference's depth is exactly its top there and on the line everywhere below (16-112), 2026-12-01; ours stopped at 15.75. The modulator is Osc 1 as a positive triangle, a triangle, its wave, or noise. The triangle starts from its peak
when Osc 1 restarts: with sync on, where the modulator sits against the restart decides the fundamental, and only from
the peak does a synced Osc 2 match reference renders (20 dB too much fundamental before, C007).

## 14c. FM into a synced Osc 2
The modulator is read at the middle of each sample, not its start: Osc 2's phase over a sample is the frequency's
integral, and read at the start a falling triangle sums high (+0.006 a sample at C3). Near the trough, where full FM
nearly stops Osc 2, that bias moved its wrap 2.5 samples and left the two cycles of an octave-up synced Osc 2 unequal:
odd harmonics of Osc 1 12-15 dB above the reference. Synced, Osc 2 also holds the FM depth its Osc 1 cycle started with,
taking a new one at each restart: a depth falling within the cycle (FM from the Filter Envelope) otherwise unbalanced the
cycles the same way. Checked against the reference's oscillators: with constant FM
8-31 and with the Filter Envelope's FM (A005 EatBass, simplified by the owner) Osc 2 wraps where the reference's does,
within 1-2 samples; the odd harmonics sit at or below the reference's, whose floor (-38 dB) is its sync lag (§7, tiOsc §2a).
Unsynced the hold makes no difference that can be measured and is not used. At exactly full swing (FM 32) ours can still
miss a wrap where the reference does not.

## 14a. FM into a Wavetable, Wave PWM, Grain or Formant Osc 2
FM Modes 1 to 3 move such an oscillator's phase, not its frequency: the pitch stays put whatever the amount, and the
sidebands are those of a phase modulation of the same depth whatever Osc 1's pitch. The modulator is Osc 1's own wave
in every one of those Modes, at its working level (§7d). The depth is a straight line in the amount: 0.0689 radians a
step with a Classic sine on Osc 1 (0.0980 with a Wavetable sine, the working-level ratio), so 8.8 radians at 127. It is
the sum of §14b with FM Amount as a straight line, Amount / 128, in place of its curve.

A Classic, Grain or Formant Osc 1 pushes the phase back as it rises, and a Wavetable, Wave PWM or HyperSaw one forwards.

A Simple Grain or Formant's phase moves with it, window and wave together. A Complex one's half-rate phase moves by the
whole amount, so everything in it moves twice as far (until 2026-12-23 it moved by half, with the waves inside moved on
top, which was right only with Formant Shift at the middle: Complex Formant was 5-7 dB out, now within 1).

## 14f. Mode 0 there is a real frequency modulation
In Mode 0 the same oscillators have their frequency moved by Osc 1's own wave, through zero: f = f2 (1 + 16 d w), with w
Osc 1's wave at its working level and d the depth of §14a in cycles. The sign is §14a's. Read from the reference by
putting a sine on Osc 2 four octaves up and following its phase over Osc 1's cycle (2026-12-23): a sine, triangle, saw,
pulse, HyperSaw and three tables on Osc 1 each leave the integral of their wave, at the right size and place, down to
the few hertz a saw's own offset moves the pitch. Before this, such an Osc 2 took the Classic oscillator's triangle, and
stood 12 to 25 dB out from the second octave up. With Sync on it still does; that has not been looked at.

## 14b. How deep FM goes
The depth is one sum, in the units where full FM Amount reaches 1/2: FM Amount through its 5-point curve (0, 1/32, 1/8,
1/4, 1/2 at 0, 32, 64, 96, 128 - the swing of §14 over 32), plus FM Velocity x velocity, plus FM Env Amount x the
Filter Envelope, plus LFO 2 (+-1/2) x its FM amount, each of those three through the 9-point bipolar curve (-1, -1/2,
-1/4, -1/16, 0, 1/16, 1/4, 1/2, 1 at every 16 steps), never below 0. So full Env Amount or Velocity reaches twice what
full FM Amount does, and through a curve, not in dial steps. Phase modulation (§14a) and a HyperSaw's sync (§21) take
the same sum with FM Amount as a straight line (Amount / 128). Against the reference with a Classic carrier at Velocity
90 and 102, Env Amount 80 and 96: within 1 dB in every band (they were 7-43 dB off in dial steps); with a Wavetable
carrier the same within 1 dB.


## 14d. FM Mode 0's modulator
FM Mode 0 (the default) does not use a triangle in phase with Osc 1's wave. Read from Osc 2's speed on the instrument,
folded on Osc 1's phase: without Sync the modulator is a raised triangle, 0 to 1, at its
top at Osc 1's restart and its bottom half a cycle later (as Mode 1's triangle, §14); with Sync it is Osc 1's own
phase, rising from 0 at the restart to 1 just before the next - a straight ramp across the cycle. It does not depend
on Osc 1's wave (saw and pulse give the same ramp) and the depth is unchanged. Before 2026-12-02 ours peaked a quarter
cycle late, and under Sync was still a triangle. Now within 0.002 of the instrument's speed profile synced (FM 10 and
40) and free; Osc 2 alone at FM 72 and 19 correlates 0.99-0.997 with the instrument sample by sample (0.02-0.65
before). D022 8.1 -> 3.7, D021 4.8 -> 3.8, D015 5.3 -> 4.3.

## 15. Punch
A decaying offset added to the oscillators after their emphasis (§7h) and ahead of the filters: full size from the start, its level the Punch dial read through the amplifier's sustain curve (the instrument's Punch handler calls that same curve) times Osc Volume, not Balance, its sign that of the wave's first sample, taken without the correction at a wave's edge. Its time constant is 0.4 ms at note 36, 2.4 times shorter an octave up - by the note as transposed, not the key: Eat Bass (Transpose -24) at C3 decays as C1 does. Against the instrument, the click alone (Punch 32-127 minus Punch 0) correlates 0.998 at four transpositions, its size within 1% at Punch 32-96 (4% over at 127). The power law it replaced (Punch^1.6) was 1.5 times too small at Punch 32.

## 16. Analog Boost
Moved to the effects, Character's place after the distortion and Patch Volume (tiEffects notes §5), 2026-12-06.

## 17. Saturation
The voice runs upside down against the instrument's until the output turns it over (§7), so each curve is applied mirrored, -f(-x): the same curve on the instrument's own signal. It matters for the curves that are not odd - the Digital ones and the Rectifier - and shows as the sign of the DC they make: on B094, D050 and A116 the instrument's DC after the saturation has the opposite sign to what ours made before the mirror and the same sign after it (2026-12-06; it is still larger than the instrument's, 0.15-0.18 of rms against 0.06-0.14). The Shaper's sine and the analogue ladder's curve are odd and are unchanged by it. The distortion in the effects comes after the output's turn and is not mirrored.

On Filter 1's output, before the mix, so Filter 2 on its own hears none of it. The analog modes have no saturation stage at all.

Above Osc Volume 64 the drive sets two things across nine points: the gain into the curve, 0.125 up to 1 in equal ratios, and a make-up gain out of it, its own for each curve. Curves 1-4 are arctangents, a different one each side of zero. Digital is a hard limit well below full scale. Rectifier blends from the signal to a folded form of it. Shaper is a sine of the driven signal, its level falling by a quarter across the drive. Rate Reducer (9, and 10 with key follow) follows the Distortion curve of that name (tiEffects §2), with drive as Intensity.

Bit Reducer (8) rounds to a step set over nine points of drive: the step is 2 / (16384 n) in the instrument's units, n running 1/16, 1/32, 1/64, 1/128, 1/192, 1/256, 1/384, 1/512, 1/1024 and interpolated between, in n (1/step) as the table holds it. Its harmonics cannot be compared closely with reference renders (rounding a saw makes them depend on the exact level and phase), but its level can: a loud signal keeps its level whatever the step, and only a quiet one shows how coarse the step is. With Resonance high the filter's output is quiet, and at Osc Volume 125-127 the step passes it and the reference falls 15-25 dB (B120 Voltage, whose Osc 1 cut out for most of each note). Against reference renders at Resonance 0, 64, 96 and 110 and Osc Volume 100-127, the factor 2 is the best single one (1.75 and 2.25 both worse): within 0.8 dB at Resonance 0 and 0.3 dB at 64, and at 96 to Osc Volume 123. Above that the reference keeps a floor 47-50 dB down where ours rounds to silence; that floor is not modelled. The step had been half this (2026-12-06), so a quiet filter never fell silent at all.

Low Pass and High Pass (11 and 13, and 12 and 14 with key follow) are the one-pole of tiTone notes §1. The place is 1 - drive for the low pass and drive for the high pass, so low pass closes and high pass opens as Osc Volume rises above 64; key follow adds (note - 60) x 0.536133 / 128, about half an octave of corner per octave of note. Against reference renders, a saw at Osc Volume 72-120 and notes 48 and 72: levels within 0.7 dB and harmonics within 1 dB where the oscillator itself agrees.

## 17a. The Rectifier has no offset of its own
The fold is -|u| in the drive's share, with a DC blocker after it, and nothing else. It had been written as 0.638 - |u|: the same sound while the
drive stands still, but any movement of Osc Volume then moved the constant, and the blocker let that through as a buzz of up to
-12 dB where the filter was closed and the instrument silent (Pstyro3, 11 dB out, 3.5 now; 2026-12-23). It also needed the blocker
started on the settled offset at every note, which has gone too; the blocker starts at rest.

## 17b. Curves 1 to 7 are driven from the filter's gain word
With one of the first seven curves on, the drive into the curve is applied in Filter 1's own gain word (Filter 1's first section),
not after it: 0.125 to 1 with Osc Volume, a fixed quarter for the Rectifier. A smaller gain word leaves fewer steps at a low cutoff
(tiFilter notes §8), so the filter goes quiet sooner: at Cutoff 0 and Resonance 127 the instrument is silent with these curves and rings
at -10 dB without. `satGain` is the part already applied, taken out again before the curve (2026-12-23; LFantSqid 10 dB to 2,
Frogger 10.5 to 1.1).

## 17c. Key follow counts Transpose
The key-followed curves (10, 12, 14) read the note after Transpose (2026-12-23, 4 dB to 0.5).

## 18. The end of the chain
It clips hard at full scale. There is no limiter: a quiet note under a loud chord is not turned down, and recovers the moment the chord stops.

## 19. Arithmetic
See tiFilter notes §9.

## 20. Free LFOs
An LFO with Keytrigger off runs from the moment the sound is loaded, whether clocked or not, so a note finds it
wherever it has got to and two notes struck apart agree; loading another sound starts them again (ti_voices_new_sound
keeps the time as `loaded`, and restarts the Mono LFOs). A voice's phase at a note is rate times the seconds since the
load, from the bottom of the wave (phase 0) 2.8 ms before it - LFO 3 from 0.134 of a cycle further round. Fitted to
reference renders (the Single sent at the start, notes at 0.3 and 0.55 s, rates 2.3 to 7.7 Hz): LFO 1 and
LFO 3 within 0.007 of a cycle (2026-12-02; before, half a cycle out).

The instrument run another way starts elsewhere: there a free LFO is at half a cycle 24 ms before its first
step, and LFO 3 has no extra 0.134. `freePhase` holds the three origins, and tools/tirender takes TI_FREE_PHASE so that
score lines up. To the ear any of these is right.

LFO 3 per voice (not Mono) is free too: it does not restart with a note (2026-12-02, the instrument's pitches at notes
struck 0, 50 and 130 ms apart all fold onto one phase). It had been restarted from the bottom at every note.

A Mono LFO with Keytrigger off runs on the very same phase as a voice's own would (2026-12-23, LFO 1, 2 and 3 to the
cutoff, Mono and per voice alike on the reference); ours had started it from the bottom of the wave at the load. A
ninth of the factory Singles have a Mono LFO 3.

## 20a. Clocked LFOs
A clocked LFO, Mono or per voice, Keytrigger off, starts its cycles from the bottom of the wave at a fixed moment after
the sound's load, whatever the clock's note value or the tempo: on the instrument at Clock 5, 6 and 10 and tempos 120 and
160, LFO 1 per voice and Mono, the phase at its start is 0.96-0.99 (2026-12-02, from the instrument's pitch). A
per-voice LFO takes that phase at a note (free_phase()); a Mono one takes it at its first tick after the load
(monoSync), then runs on. `clockLag` says how long before the load the cycles start: 0 here, and tools/tirender's
TI_CLOCK_LAG lines up the offline score (14.9 ms). D015 2026-12-02: first window 4.9 -> 2.8, D025 3.3 -> 2.9.
G005 (Mono LFO 2 on Clock 5) went 1.6 -> 5.1 in its second window, though the law holds for a Mono LFO 1 at Clock 5
in the words - open.

As the clock's own cycle begins again, an LFO without Keytrigger falls into step with it (`lfo_follow_clock()`, 2026-12-23): per voice, Mono, and Env Mode, which runs at twice the rate and never ends then.

## 21. HyperSaw sync
With Osc 2 in the HyperSaw model the FM Amount, and whatever modulates it, sets a cross-oscillator sync frequency. With Osc 1 a HyperSaw and Sync on, an Osc 2 of any other model takes no FM at all, in any FM Mode (2026-12-23, 77 factory Singles; 0.4 dB on a bare patch).

The saws run at 2^(amount / 32) times their pitch, reaching 16 times at full, and all restart when Osc 1 does. At 0 nothing restarts. Restarting together the saws would add in step, so the stack is scaled back to the level of one. FM itself does not apply.

## 22. Where the matrix reaches
Every destination that is a setting in the sound has a route. LFO amounts add to their own amount before its curve, and a push past the end of the dial stops there, as on the instrument: 127 plus any further push sweeps exactly as 127 does (checked on LFO 2 to Cutoff 1, 2026-11-08, with the curve within 7% of the instrument's from 72 to 127). A slot's amount can be moved by another slot, so those routes are summed in a first pass and added to the amount in the second. A slot whose destination is another slot's amount moves that dial by 128 steps at full, as any other. The envelopes reach no setting the voices share: only LFOs, controllers and constants do. Effects are shared by the voices, so they take the newest voice's modulation, held when nothing sounds, added to their bytes for each block.

Classic Wave Select is one of them: a full amount moves it by 128 waves, twice the 63 ours had, and a wave pushed past the last of the 64 is the first, the
sine, not the last (2026-12-23; read back from the harmonics at 40 settings, through LFO 1's assign and the matrix, either oscillator. WaveSeq and XXI, 6 dB to under 1).

## 22a. Destinations that re-read their dial
A matrix destination moves its parameter's dial and the parameter's own law is read again: the dial plus the sum in
full-amount units (128 steps), rounded and held within 0-127. Built so, 2026-11-12: Osc 3 Detune (and Transpose, 128 steps at full, 2026-12-23), LFO 1 to Filter
Gain, LFO 1 and LFO 2 Contour, Osc 1 and Osc 2 Interpolation (Smooth), Osc 1 and Osc 2 F-Shift (Formant) and F-Spread
(Sync of the grain models), Unison Detune and Pan Spread (each voice's place in the stack times the moved setting, every
block, so the stack follows the matrix while it plays), and the arpeggiator's Note Length, Swing and Pattern (from the
newest voice's matrix, as the effects take theirs). Unison LFO Phase acts when a note starts and is not moved.
The moved dial is not rounded where the law reads between table points (the pitch depths, Osc 3 Detune): the reference
hands the parameter's law the dial plus the sum unrounded (Osc 3 Detune at 64 with the 10% constant source at amounts 96
and 127 reads 70.4 and 76.8). An amount of 127 counts as full (128 steps), as on the dials. Against reference renders
with that source at full amount: Filter Gain within 0.2 dB; Osc 3 Detune exact.

## 22b. Delay Coloration
Read unrounded, as Delay Time is (§22c): the delay takes the dial plus the newest voice's sum (full amount = 128
steps, held within 0-127) as a fraction, as the reference does - a full-amount 10% constant moves Colour 32 to 44.8, and
a bipolar LFO at full amount swings it 64 steps either way. The other effects destinations, Delay Time apart, still
take the rounded byte (§22). See tiEffects notes §25a.

## 22c. Delay Time under modulation
Delay Time takes the dial plus the newest voice's sum unrounded too (2026-12-07), so a slow LFO on it moves the echo's
pitch smoothly, as the reference's does. Rounded to the byte, the time sat still and then hopped a whole step - several
milliseconds, slid over in 10 ms (tiEffects notes §25) - which put a blip of 30-325 cents into the echo each time it
hopped: G029's pitch wobble every couple of seconds, from LFO 1 on Delay Time at amount 65. Against the reference, a sine's
echo with LFO 1 (Rate 17) on Delay Time: a swing of 7 cents at amount 65 as the reference's 7, 57 at 72 against 61.

## 23. Pulse width under modulation
The dial covers the upper half of the width. The matrix moves the dial and stops
at its ends, 0 to 127, as other matrix destinations do (§22). The dedicated routes - LFO 1 to Pulse Width and Velocity
to Pulse Width - are added after that and carry the width on through the square to the narrow side, the sum limited to
-127 to 127. Checked 2026-12-07 against the reference as steady tones, Osc 1 alone at Shape 127: velocity through two
matrix slots pushing ±200 steps from widths 0, 64 and 127 (below 0 the reference holds the square's level, -23.6 dB,
however far it is pushed; above 127 both silent at the same points), Velocity to Pulse Width and a held LFO 1 square
pushing below 0 (both carry on to the narrow side, within 0.2 dB).

LFO 3's width destinations are a dedicated route too, but the two oscillators go opposite ways: it adds to Osc 1's width and takes away from Osc 2's (and
Osc 3's, §7m), so sent to both it sweeps one pulse narrower as the other opens (2026-12-23, duties read back through a cycle from widths 0, 30, 64 and
100). Ours had moved both the same way, and stopped Osc 2 at the square.

## 24. Pitch limit
An oscillator's Semi and its matrix pitch modulation are added, and the sum stops at 48 semitones either way.

## 25. Rate Reducer
The hold is 2.795 x 2^(0.08663 x (Osc Volume - 64)) samples at 48 kHz (2026-12-23, within 0.3% from Osc Volume 72 to 96), set in seconds, so
it follows the sample rate. Without key follow the first eight steps above 64 come in gently - the rate falls as 0.2214 +
0.0082 k + 0.0041 k^2 of the sample rate, k steps short of 72 - and at 64 and below nothing is held. With key follow (curve 10)
the hold law carries on below 64, and halves for every octave above note 60, Transpose included, up to 131 samples. 131 factory
Singles use it.

## 26. The filters and the envelope
The filters are set once a block of ours, and take the envelope as it stands 0.15 ms past the middle of it (2026-12-23). It had been the end of the block, 0.2 ms
too early: nothing to see on most sounds, but a resonant filter swept fast from a low cutoff rings louder or quieter by 10 dB with where in the
wave the sweep passes. Thirty such cases, three decays by ten amounts: 4.7 dB out on average before this and the 127/128 of §11, 0.2 after. Attack 0 needs no time at all: the envelope is at the top on the first sample.

## 27. A key struck again
Every note takes a new voice, even on a key already sounding, held or not: the note before rings out behind it, and six strikes of a held key are six voices.

## 28. Wave PWM's copies
Each oscillator keeps two more phases for Wave PWM's detuned copies (tiOsc notes §6); they start at the
oscillator's phase and are reset with it by a hard sync.

## 29. Grain and Formant
The models' k per stream comes from Formant, Sync and the oscillator's own pitch (tiOsc notes §7-§8). The Complex
ones keep a phase at half the note's rate and the two streams' Detune drift. Formant's and Sync's matrix destinations
(F-Shift, F-Spread) are not routed yet.

## 30. The rate
The instrument computes everything - voices, filters, effects - at its audio interface's rate, one of 32, 44.1, 48,
64, 88.2 and 96 kHz, and so do the voices here. `ti_voices_engine_rate()` picks it for a host rate: the host's own
if it is one of those, else the nearest of the same family (44.1 kHz or 48 kHz multiples), else the nearest at all.

## 31. The wavetable Index, ramped
The Index (Shape, with its modulation) is worked out once a block, but the wavetable models read it ramped sample by
sample from where the last block left it, as the instrument's crossfade of two frames is: a dial moving through the
frames slides instead of stepping each block. A new note starts at its own Index.

## 32. The amplifier, a block at a time
Until 2026-12-07 Float's amplifier reached the output once a block (32 samples): the gain went in a straight line from
where it stood to where the envelope would stand at the end of the block, which kept an Attack 0 re-strike (W010, Mono 1,
Filter 1 near shut) from clicking. Both Arithmetics now take the envelope's own level, which moves as the instrument's
does - an update every 16 samples and a straight line between (tiEnvelope notes §7, §7a) - and that line does the
same job; the block-wide line was what held Float apart from Fixed on arpeggiated and re-struck notes.

## 33. The arpeggiator
In modes Up to Chord the keys go to the arpeggiator (tiArp notes) and not to the voices; it starts and stops notes,
each at its own frame of the block, and the block is rendered in pieces between them. Arp>Matrix plays the keys as they
are. Turning the arpeggiator off stops what it has sounding.

## 34. The same key again (Same Note)
An instance setting, not part of the Single. Stack, the default, is the reference's: a key struck again takes a new
voice like any other note, and the old one sounds on until its key (or the pedal) lets it go. Piano gives the key back
the voices already on it - held, pedal-held or releasing, one per unison voice - and starts the note on them as on a
stolen voice (§9); any voice on the key that is left over is let go. With a sustain pedal and a long release, Stack
piles up a voice for every strike; Piano keeps it to the unison count. Mono modes are untouched.

## 35. The sub oscillator follows Osc 1's mode
The classic sub sounds only while Osc 1 is Classic. With Osc 1 in Wavetable, Wave PWM or any Grain or Formant mode the
reference plays no sub at all, at any Sub Volume, whatever Osc 2 does: measured at note 48, Sub 0 and Sub 127 render
the same there. A HyperSaw, on either oscillator, turns Sub Volume into its own crossfade instead (tiOsc notes §4a),
and with Osc 1 a HyperSaw there is no classic sub on top.

## 36. Filter words, and Serial's Filter 2 gain
Each filter's coefficients are turned into words once all the routing's gains are on them (tiFilter notes §7), and the
digital filters run in words whichever arithmetic is chosen (tiFilter notes §8): the dead band a low cutoff opens in
Serial's second filter is the instrument's behaviour, and Float would otherwise miss it. Serial's Filter 2 gain is
0.707, as the instrument's, not 0.70703 as fitted before: at a low cutoff Filter 2's numerator is a dozen
LSBs, and the difference moved it by one.

## 37. An envelope moving an envelope's controls
A matrix slot from the amplifier's or the filter's envelope into Attack, Decay, Sustain, Sustain Time or Release (of
either envelope) is read again before each of the instrument's envelope updates, every 16 samples, at the envelope's
level then, and not once per sub-block. FlatHat HS (G035) sends the amplifier's envelope to its own Decay (amount +25)
from Decay 0: the instrument's level falls 0.99 -> 0.32 over 80 ms, a Decay of 48-50 times the level re-read at
every update; read every 32 samples the first reads find the level still at 0, run a few updates at Decay 0, and the
note was gone in 40 ms. Against the reference's level: max difference 0.59 -> 0.045, ours a shade slow
(depth 50 against a fitted 48). Float re-reads all through Attack too, because Fixed reaches the top in one update
and Float's Attack 0 takes a few samples. Score 27 -> 6.5 (Fixed), 6.4 (Float).

## 37a. LFO 3's fade-in
Fade (page B 13) is a ramp each voice keeps, restarted on every note, whether LFO 3 runs Mono or per voice: it starts
at -1/8, climbs at the envelope's fall-curve rate for the dial divided by 4 (one step of the fall-curve word every 16
samples at 46875 Hz, so the same in seconds at any rate), and stops at 1. LFO 3 is multiplied by the ramp held at 0
below zero, so it waits an eighth of the fade's length and then grows in a straight line. At Fade 63 that is 0.17 s of
nothing, then full depth 1.5 s after the note. Against the reference the step agrees within 0.1% from
Fade 1 to 112 (4% at 127), and the vibrato's depth over time matches with a saw at Fade 32, 63 and 96, Mono and not.
Before, the fade lived in the LFO, so a Mono LFO 3 (started once, at load) faded in once and every later note had its
whole depth at once; and it stepped once per block, so its length followed the block size.

## 38. The matrix reads this block's LFOs
voice_mods() runs a second time after the LFOs have ticked, so the matrix and the assigns see the LFO values of the
block they are applied to, as the fixed routes do. With only the first pass an LFO's matrix route ran one block
behind its fixed route: D015's LFO 2 assign onto Osc 2's pitch lagged the instrument's pitch by a block
(2026-12-02).

## 38a. A new note's LFOs find one another
Where one LFO moves another's rate or amount, a new note's first block reads the LFOs' own first values, not zero (`lfoStarted`): ours
let the second LFO begin a block at the wrong rate, and with an Env Mode LFO on LFO 2's Rate the whole note stayed out of step
(Wheee!, 13.4 dB to 1.1; 2026-12-23).

## 39. Keys down, kept honest
The voices keep a list of the keys down, for the mono modes' fall-back (§10), legato and the pedal; the arpeggiator keeps
its own. Both outlive a change of sound (§5a), so a key that stayed on a list without a key being down would stay for
good: in a mono mode every later release of that key fell back to it and it sounded on, through Prev and Next, until the
plug-in was reloaded (CT, 2026-12-07). Two ways in are closed. A key pressed again without a release in between, which a
host can send (overlapping notes, two sources on one track), is listed once, so one release clears it. And a release
leaves both lists, whichever took the key: a key pressed on a sound without the arpeggiator and let go on one with it
went to the arpeggiator and never left the voices' list.

## 40. Each voice's pressure and bend (2026-12-08)
`voice_pressure()` is what the matrix source Chan Pressure reads for a voice: the channel's pressure, or the voice's own
where the mode gives it one, whichever is the more - so in POLY and MPE a keyboard sending only channel pressure still
plays as before. POLY: `keyPressure`, set by `ti_voices_key_pressure()` on every sounding voice of the key (a unison
stack has several) and cleared at the voice's start. MPE: the voice records its note's channel (`noteChannel`, set by
the caller before the note-on) and reads that channel's pressure; channel 1 (index 0) is the zone's master, moving every
note. `voice_bend()` adds the note's channel bend, at MPE's default range of +-48 semitones, on top of the channel bend
and the sound's own bend range. A note started by the arpeggiator takes the last note-on's channel.

`pressureOff` (GLOBAL's Aftertouch Off, tiPlugin notes §20) makes `voice_pressure()` answer 0 before anything else.

## 41. The effects sleep (2026-12-08)
With every voice silent the effects went on running, and a sound with a delay, reverb, chorus or phaser switched on
cost more silent than playing one note (0.63% of real time natively on some factory sounds, against 0.27% for a
note; probably the 12% the MPC Live showed with nothing playing). They now stop once they have heard nothing and made nothing
(both under 1e-6) for longer than the delay line, the reverb's pre-delay and its line together: by then everything
written into them has come out, so no pending echo is lost. Any signal from the voices wakes them in the same block.
While asleep their LFOs stand still, and whatever lay under 1e-6 in the lines is picked up again on waking.

## 42. The dry tap (2026-12-12)

`dryTap`, when set, is handed each block's voices just before the effects, for the panel's oscilloscope and voices
meter (tiPlugin notes §21). NULL costs nothing.

## 43. Master Tune (2026-12-22)
GLOBAL, A4 at 420 to 460 Hz, held by the host and not in the Single. It joins every oscillator's pitch and nothing else.

## 44. The input in the voices (2026-12-22)
A side-chain comes in at the voices' own rate (`ti_voices_set_input()`), for the next render alone. Input Mode (page D
124), Input Select (125) and the Atomizer (126) are a Single's; the follower, the vocoder and the FM modes are page B's.
Everything here was compared with the reference using the same input: levels within 0.1 dB, saturation curves within 5%.

**a. Dynamic.** The input takes the oscillators' place in each note's voice, at Osc Volume, and Unison is ignored. Noise
still adds; sub, ring, Osc 3 and Punch are silent. Input Select's L+R gives the left to a voice whose place in its stack
is 0 or less and the right to the others - so Dynamic, one voice a note, plays only the left. The input's sign is turned
over against the oscillators', which an asymmetric saturation curve shows.

**b. Static.** The filters and amplifier play the input with no key: voices of its own on note 36 at velocity 1, one in
the middle for Left or Right, a pair at places -1 and +1 for L+R, spread by Unison Spread. Keys are not heard. A voice's
gain is min(1, envelope x velocity level + 1 - 0.25 x its place), so only the pair hears the envelope at all, in its foot; the
envelope starts again whenever it ends. 1.7071 louder than Dynamic.

**c. FM Mode In L, In L+R, In R.** The input, twice over, moves a Classic Osc 2's speed in place of Osc 1. The other models
are phase modulated by Osc 1's own wave whatever the mode (tiVoices §14).

## 45. The Atomizer (2026-12-22)
From 1 up the oscillators are silent and the input is cut into slices by the keys (tiAtomizer.md). It joins the effects
at the volume - past the DC blocker, the Filter Bank and the Distortion - at Patch Volume x 1.815. With no slice key held
the input goes past every effect, whose tails ring out; with one held it runs through Character, Phaser, Chorus, EQ, Delay
and Reverb.
Open: with a slice held and the effects at nothing, the reference is not quite flat (100 Hz down 0.8 dB, ripples from 4
to 11 kHz), ours is; which effect colours it is not known.

## 46. The vocoder's place (2026-12-22)
The vocoder takes the voices' sum before the effects (tiVocoder.md), and the voices leave their filters out while it is
on. Its dials are the filters': Cutoff the centre of both banks, Cutoff 2 the modulator's offset, the Resonances the two
Qs, Key Follow 1 and 2 the carrier's and modulator's spread, Filter Balance its balance, the filter envelope's Attack and
Decay the bands' own, Sustain Time the spectral balance, Release the number of bands. LFO 1's resonance amount and LFO
2's cutoff amounts move them.
Osc Volume past its centre drives the carrier, up to twice. The modulator is the mean of what Input Select names. On the
reference Noise and the three inputs as carriers sound only with Input Mode at Static, where a voice always runs. Here
they sound whenever chosen: nine factory sounds have the Noise carrier with Input Mode Off and would be silent. To check
on the instrument.

## 47. Osc Reset (2026-12-22)
GLOBAL > PLUG-IN, Off by default (`../../../Docs/osc-reset-survey.md` §5). On, every retriggered note starts Osc 1, 2, 3
and the sub at one phase, Init Phase still placing Osc 2 against Osc 1; the HyperSaw's saws start from one fixed spread
in place of a random one. With Init Phase at 0 a unison stack's voices start apart by their place in it (0.38 of a cycle
from the centre to the edge), so they do not begin as one loud voice. A voice still sounding keeps its filters' state -
Init Phase alone clears them - and each oscillator's jump is declicked before the mix. Off renders byte for byte as
before: 244 factory sounds in each Maths, with a key struck again while sounding. On, the median correlation between one
note's start and the next goes from 0.95 to 1.00.

## 48. Asleep, the LFOs go on (2026-12-29)

`ti_voices_idle()` moves the clock the free LFOs are counted from, and the Mono LFOs, through the time the plug-in sleeps
(tiPlugin notes §22). They stood still before, so a slow sweep came back from a pause where it had stopped.
