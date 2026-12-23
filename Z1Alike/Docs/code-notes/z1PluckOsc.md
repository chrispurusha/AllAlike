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

## §3a A voice from silence starts on its gain and dispersion (2026-12-20)
The loop's gain and the dispersion are smoothed one-pole from the host's words, a time constant of about 160 samples.
They started from 0 on a voice from silence, so the string's gain took some 20 ms to reach its word, and a push in a
note's first milliseconds mostly died in the string. The faster the edge, and the higher the key, the more of the push
was lost: at key 72 (Position 25, Curve Down 30) an Up of 99 came out 9 dB under the Z1 and an Up of 20 8 dB over it,
where the Z1's level rises 13 dB from one to the other. A synthetic pulse fed 6 or 20 ms into the note sounded 15-17 dB
louder than the same pulse at the start. The instrument's voice keeps its smoothers running between notes, so a voice
from silence already sits on its words; they now start there, as the lengths do (§3). The Up sweep then sits within
2 dB of the Z1 from Up 20 to 99 at keys 48, 60 and 72, and the strike's and the noise's gains were fitted again (§17h).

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


## §5a A filtered noise generator feeds the string as filtered (2026-12-19)
The noise above is the program's own (§5), and it matched the Z1 wherever the noise generator was at Thru or Low Pass.
An added preset (Wind Chimes, Noise 70) set its noise generator to High Pass at Cutoff 98, Trim 50, and there the Z1's
Pluck carried 10-20 dB more from 4 to 20 kHz than here, for the whole note. Taken on the plain Pluck at Noise 75
with only the generator's settings changed (Thru, Trim 99, Cutoff 99 to High Pass, Trim 50, Cutoff 98), the Z1's
Pluck noise rose 6 dB from 1.5 to 20 kHz and fell 3 dB below; here it did not move. So the Pluck hears the generator
after its filter: at High Pass and Band Pass `generator` (the voice's noise as the mixer hears it, z1Voices notes §51)
replaces the program's noise, and as Thru reaches the mixer at a quarter, the noise is taken four times up
(`GENERATOR_GAIN`) once past the Pluck's own noise filter, so the filter keeps its headroom. At Thru the
program's own noise stays. At Low Pass it did too until 2026-12-22 (fed the same way it had come out 4-7 dB bright at
14-20 kHz), but the program's one-pole has no resonance: Korgiami (021, Low Pass 99 with Resonance 39,
Noise 90) was 10-13 dB short from 4 to 8 kHz in every take with its noise on and right with it off. Fed by the generator
it is within 4 dB there at key 60 and 6 dB at key 84, and five added Plucks at Low Pass and Resonance 0 are as close as before or closer. The Reed's
noise was tried the same way and is better left as it is.

Against the hybrid take the top bands then sit within 2 dB (they were 7-10 dB short). Over the 19 added Pluck takes
the mean gap went from 2.99/4.16/10.62 to 2.79/4.12/9.47 (with §17g); the factory Plucks and the 98 takes did not
move. FLOAT clips the noise's feed to a word as the fixed path does; on the hottest take (the hybrid) it still runs
2.8 dB above FIXED. Wind Chimes itself stays 5-19 dB short above 4 kHz after its first 6 ms wherever Inharmonicity 94,
its higher octave and String Position 26 combine.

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
`1 - L(c)(1 - h)` when positive and `1 - L(|c|)h` when negative, where `h` is the velocity (for Position, squared;
it was cubed and to the sixth power until §17j).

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
| E9 loss | `1 - loss`, where loss = `L(loss) + L(track)(pitch - 84)/128 + modulation`, clipped to 0..1 (§10a) |
| CB dispersion | `L(inharm) + L(track)(pitch - 84)/128`, clipped to 0..0.95 |
| C8 gain | `-(1 - (1 - L(decay))^2)` held, `-L(release)^3` released, raised to the period's power times the track's rate (§10a, §12) |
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

## §10a The Keyboard Tracks turn about middle C (2026-12-19)
The added Pluck presets brought the Decay track out: Phretless, Dyna Slap Bass and Finger Bass (Decay 78-85 with a Decay
Keyboard Track of +20 to +99) fell 2-3 times faster at key 60 on the Z1 than here, where the track pushed the gain to 1
and held the note. A sweep on the plain Pluck (Position 50, Decay 60/80/90 against tracks of -99 to +99, keys 36-84)
settled it: at key 60 every track leaves the decay rate where it was, so the tracks turn about key 60, not 64; and a
track does not add to the gain but scales the decay rate, by `2^(octaves x 0.912 (1 - e^(-1.525 L(track))))` from key
60 - 1.64 times an octave at +99, 1.40 at +50, 0.48 at -50, near 0.1 at -99 - and no more than about 9 times. Decay's
own curve is unchanged (Decay 60, 80 and 90 at track 0 land within 1 dB/s at every key). The rates now land within
1-2 dB/s of the Z1 at every key and track of the sweep. Release and its track take the same law, not yet measured.

The Loss track was off the same way: on the scale of the pitch the Pluck sees (two octaves above the key) it crossed
at 88, which is key 64; the Z1's Damping 94 decays at 53 dB/s at key 60 with a track of 0 and of +87 alike, so it
crosses at 84. Inharmonicity's track takes the same point, not yet measured.

Over the 14 added Pluck presets the mean gap went from 4.0/6.6/7.0 dB (early, late, harmonics) to 2.9/4.9/5.5;
the factory Pluck programs and the excitation takes are unchanged. Still open: Decay 90 at keys 72 and 84 decays at
0.4-0.8 dB/s on the Z1 whatever the track (2.4 here, and 2.3 on the Z1 at lower keys); the Loss track's slope away from
key 60 (Damping 50 with +87 decays 12.5 dB/s at key 84 on the Z1, 5.6 here).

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

While the lengths move (a String Position modulated by an LFO, a vibrato, a glide) the two are smoothed as before and
only then split again, line B rounded to a whole sample and line A given the rest (2026-12-22). Until then line B glided
through the fractions between and lost its highs there: Distorted Thang's String Position moved by LFO3 at +25 to +75
left 8-16 kHz at -120 dB after 0.8 s, where the Z1 keeps -61 to -65 (-65 to -75 here now) and a Position held still was
right already. Two notes of one such program can still differ by 15 dB on the Z1, quiet or loud, where ours come out
alike; why is not known.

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


## §12b The gain word's loss comes in steps (2026-12-19)
At Decay 90 the Z1's note falls 2.3 dB a second at keys 36, 48 and 60, and not at all at 72 and 84 - whatever its
Keyboard Track, even +99, which elsewhere makes high notes fall several times faster; at Decay 80 with a track of -99
it likewise holds at 72 and 84. Decay 90 at key 72 asks for a loss of 5.3e-4 a pass, at 60 1.06e-3, Decay 80 at 84
1.07e-3 and at 72 2.05e-3; the ones under about 1e-3 are the ones that do not fall. So the loss a pass is cut down to
whole steps of 1/1024 (`LOSS_STEP`), and the rate set before the cut is 12% higher (`GAIN_RATE` 31.9, was 28.5),
which the cut takes back on average. The Decay sweep (Decay 60, 80 and 90 with tracks of -99 to +99, keys 36-84) then
lands within 1-2 dB a second everywhere, the notes that hold included; the 98 takes, the factory Pluck programs and
the added presets are unchanged within 0.3 dB.

## §12a Damping by key, measured (2026-12-19)
Damping 40, 60, 70, 75, 80, 84, 88, 92 and 96 at keys 30-90 in sixes (Decay 99, Position 50, no track) show two things
§12's law missed. Above key 66 the Z1 loses more as the key rises than the law did: at Damping 60-75 about 2.3-2.7
times §12's rate by key 90, at 80 1.8 times, at 88 the same, at 92 half. `high_slope()` gives those doublings over the
two octaves above key 66, by L, and scales the low-pass's strength by them. And below a key that rises with Damping -
about key 30 at Damping 75, 35 at 80, 41 at 84, 47 at 88, 53 at 92, 59 at 96 - the Z1's note dies within a fraction
of a second, where at Damping 60 it rings at every key. Ours adds that cliff as a loss in dB a second at the
fundamental, `94 x 2^((cliff - key) / 2.3)`, turned into the low-pass's strength.

On the sweep the rates now land within a factor of 1.6 (rms over Damping 60-92, the dead notes counted as at least 60
dB a second), where §12's law was 3.2 times off. The Keyboard Track sweep (Damping 60, 80 and 88 with tracks of -99 to
+99) then follows with no change to the track: a track moves the Damping by `L(track)(pitch - key 60)/128`, and the
Z1 decays as at that Damping.

Tried and left: solving the low-pass so the fundamental (or the harmonic nearest 150 Hz) falls at the Z1's measured
rate. The rates came right, but the program's one-pole loses its upper harmonics as the frequency squared where the
Z1's lose as its 1.1-1.5th power, so a law set by the fundamental took the factory Pluck programs' harmonics from 3.4
to 8.9 dB off; §12's law, set on the harmonics, keeps them.

Over the 14 factory Pluck programs the mean gap went from 2.8/3.3/3.4 dB to 2.7/2.8/4.1 (Sassy Squares' harmonics -5
to -13: Damping 88 an octave and a fifth down, at the cliff's edge); over the 14 added presets from 3.0/3.1/5.6 to
2.8/2.6/5.4. Mute Guitar (Damping 94, track +87, an octave down) went from 8/20 dB loud to 4.5/10 quiet.


## §12c The top of the Damping dial (2026-12-19)
Above Damping 88 §12a's law fell 1.3-4 times too fast at keys 60-84. From key 66 to 90 the Z1's rate rises by about
3.2 doublings at Damping 88, 2.8 at 92 and 1.8 at 96, where the law gave 2.8, 1.9 and 1.0, and it starts lower.
`high_slope()` now runs on to 0.31, -0.12 and -0.95 doublings at L 0.89, 0.93 and 0.97 (it had fallen steeply past
0.89), and `top_cut()` takes 0.42, 0.97 and 2.4 doublings off the loss there, before the cliff is added; both hold
their last value past 0.97. They were fitted to the Damping sweep's top rows and three Keyboard Track takes whose
track lands there, through a model of the fundamental's loss a pass that follows the renderer within 1 dB a second.
Damping 84-96 now land within about 15% at keys 54-90 (they were up to 4 times off), Damping 80 and 88 with a track of
+50 to +99 likewise; the Pluck of an added preset with Damping 94 and a track of +87 an octave down went from 88 dB
quiet after a second to 5. Elsewhere nothing moved.

A track that takes Damping past the top is one point: Damping 88 with a track of +87 at key 84 falls 70.7 dB a second
on the Z1, as it does with no track (68.8), where here the loss reaches the top and the note stops at once.

## §12d The low end of the Damping dial (2026-12-20)
§12's law was fitted from Damping 40 up. Below it the Z1's string never loses as little as the law said: Digital
Dulcimer (A005: Position 72, Damping 43 with its modulation off, key 60) taken at Damping 43, 30, 20, 12, 5 and 0 sounds,
by its 1-16 kHz bands early and late, as ours did at 46, 38, 30, 20, 14 and 8. `low_loss_lifted()` adds 0.09 to the
loss (Damping 9) up to 0.30 and fades that to nothing at 0.45, after the tracks and the modulation are summed; each
take now matches ours at its own setting (within one step of the sweep, rms 4.7-8.0 dB over the bands, as before at
the best match). The whole program with its Velocity[Soft] -32 on the Damping (velocity 60, 100 and 127), which takes
the sum to about 0.1, had been 7-13 dB bright at 4-8 kHz late in the note; it is now within 2-5 at velocity 100 and 127, and 6-10 dark at
60 (it was 2-7 bright there), so the Velocity[Soft] law or the Damping's modulation scale is not settled.

Of the factory programs only 005, 045, 085, 115 and 219 move. 045's 2 kHz band late went from +5.5 to -1.4 dB; 115's
and 219's from -8 and -17 to -11 and -20 (both were already short there, and 219 runs 9-11 dB loud for another reason).
Still open in A005: the attack noise, about 8 dB over the Z1's at 2-4 kHz in the first 60 ms, and the 500 Hz band
8-11 dB short while the noise is on (with it off it is within 3).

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
- **Curve Up** (superseded by §17a). At Curve Up 30 the Z1's pulse climbs in a straight line for about 100 samples at keys 60 and 84;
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

Distorted Thang moves its Position 50 by LFO3 at +53, a Triangle '90 with Key Sync by Timbre (this note called it a Saw
Up '180 until 2026-12-22). The Z1's take has
its notches at harmonics 3 and 6, as Position 30 does here with the mod off; its level gap is §17's.


## §14a Where the Z1 strikes near an end (2026-12-19)
Taken at Positions 0, 3, 6, 10, 15, 20 and 25 at keys 48, 60 and 72 (Curve Up and Down 30), the Z1's strike sits at
a share of the period that hardly moves with the key: 0.052, 0.054 and 0.059 at Position 0; 0.141 to 0.143 at 10;
0.270 to 0.275 at 25. Here it sat a little nearer the end, and nearer still at key 72 (0.045 to 0.052 at Position 0,
0.128 at 10, 0.259 at 25), as line A was a share of the lines alone and the loop's other delays went to line B: 1.5 to
2 samples short at every key. `PLACE_NEAR` puts 1.6 samples back at Position 0, fading to none at 99, where the place
was already right (0.064 at key 72 against the Z1's 0.0645). Every place now lies within 0.006 of the Z1's (it was up
to 0.016). Over the 98 takes the mean gap went from 2.51/2.16 to 2.46/2.22; over the factory programs' harmonics from
5.0 to 4.7 dB.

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

## §17a The push and its reflection into the string (2026-12-19)
Taken on the plain Pluck at key 60, one edge at a time (Curve Up and Down at 0, 60 and 99 in turn, Noise 0 and 20),
and at String Positions 25, 50, 75, 87 and 99 (Up/Down 99/0, 0/99, 24/75):
- Each Curve is an edge of its own. Up 0 and 10 have none and the push starts at its top, so Up 0 with Down 99 is
  a single falling edge, the mirror of Up 99 with Down 0; Down 0 and 10 have none and the push holds, falling only
  over the program's slowest rate (about 85 ms) - slow enough to be no edge, and it is what ends the noise.
- An edge's rate is `0.00327 ((C - 10) / 10)^1.73` a sample, C the Curve after its velocity: rise times (10-90%)
  5.1 ms at 20, 1.7 at 30, 0.77 at 40, 0.46 at 50 (§17).
- After a fast edge the Z1's output falls three quarters of the way back within 0.25 ms at Position 0, and the
  string's first echo comes one period after the push stops rising. A strike in the middle is 3-8 dB louder than
  one at a quarter or an end.
- So the string hears the push less itself one round trip to the nearer end of the string later - the shorter of
  the two lines, which at Position 0 is a few samples (the push's slope, near enough) and at 50 half a period (most
  of the push), beside the program's own feed (the push, times the noise and the pulse level). Its gain is §17b's.
  The push holds when the key is let go, so the release adds no edge.

Tried and left: the slope alone at gains 40-240, without the program's feed (New Wood Bs 16 dB quiet); slow edges
shrunk in proportion to their rate (made with the string clipping, §17b; without it the Curve sweep is closer
unshrunk); curved (squared) edges.

## §17b The string runs below a word, its feed scaled by the string (2026-12-19)
The first version of §17a fed the push less its reflection at ten times the pulse level, which reached five times
full scale: the feed, the line's input and the output stage all clipped, at every key and Position, and the clipped
string held its level where the Z1's falls. At key 48 with Decay 80 the note did not fall at all for its first
0.45 s; the Z1's falls 10 dB a second from the start on every harmonic. Fat Fingers, an octave down, decayed 8 dB in
its first second where the Z1 decays 14. Earlier comparisons of the first 0.1 s had also been made against the Z1's
note 0.3 s in (the Z1 sounds that much before the time it was sent); the figures here are taken again against its
true onset.

So the feed is divided by `STRING_DOWN` (16) and the output raised by `OUT_GAIN` (4.2); nothing in the string clips,
and the output leaves the oscillator above a word, `Z1_PLUCK_HEADROOM` (4) under the voice's word as the Bowed's does
(z1Voices notes §56). Unclipped, the string's level falls with pitch, 4 dB from key 48 to 60 and 10 more to 72
(23 more to 84), where the Z1's holds; and its ends fall 7 dB under its middle against the Z1's 3-8. The push less
its reflection is therefore scaled by `(183.4 / L)`, L the string's length in samples (middle C's is 183.4), and by
`(46 / R)^0.35`, R the near-end round trip; the noise beside it by `NOISE_GAIN` (1.8).

Against the Z1 then, at keys 48, 60 and 72: Decay and String Loss fall at the Z1's rates on every harmonic (Decay 80,
Loss 70 and 85; at key 48 ours had been a third of the Z1's at Loss 85); the single edges and the Curve sweep sit
within 0-5 dB (the sweep's mean gap 4.0 dB early and 3.6 late before, 1.9 and 2.0 after); Fat Fingers falls -17,
-24, -31 dB at 0.1, 0.5 and 1 s on the Z1 and -19, -26, -31 here. Over the 14 factory programs that play the
Pluck (key 60, velocity 100) the mean gap is 4.2 dB early, 4.3 late and 5.4 in the harmonics (3.6, 4.4 and 3.5 with
the clipping, which had brightened them): Touch FingerBass -9/-12, New Wood Bs -11/-12 and E.&Syn Bass -5 are quiet,
FingerBass mostly as Inharmonicity adds 6-8 dB on the Z1 and 1-4 here; Fat Fingers' level matches and its 6th to 9th
harmonics are 20 dB under the Z1's. Distorted Thang taken again (key 60, velocity 100) is within 1 dB; its bank take
is +11.

## §17c Curve velocity scales the edge's rate (2026-12-19)
Taken on the plain Pluck (Down 0, Position 87, key 60) with Curve Up 24 and 50 and their Velocity at +99, +50 and
-99, and with Up 0, Down 40 and Down Velocity +99, at velocities 40 to 127. On the Z1 a Curve's velocity leaves the
note's spectrum as it is and lowers its level, by the same at Up 24 and Up 50: 4-5 dB at velocity 100, 9 at 80, 13-16
at 60, and at 40 the note starts silent and swells to 17 dB down by half a second. Velocity -99 is the mirror: 7 dB
down at velocity 40, silent at 127. Moving the Curve itself, as the host's law does, slows a Curve near 10 far more
than one at 50, changes the tone and leaves an edge at 10 or below starting at its top, loud where the Z1 is silent.

So velocity scales the edge's rate and not its Curve, by `1 - L(c)(1 - v^3)` for a positive control and
`1 - L(|c|)(1 - (1 - v)^3)` for a negative one (`curve_velocity()`, v the velocity), and a rate velocity takes to
nothing stays the smallest word rather than 0, which would start the push at its top. Against those takes the
level lands within 0-5 dB; the note at velocity 40 is still 23 dB loud in its first 0.1 s, where the Z1 is silent.
Over the 14 factory programs (velocity 100) the mean gap went from 4.2 to 3.8 dB early, 4.3 to 4.2 late and 5.4 to
4.5 in the harmonics: New Wood Bs -11/-12 to +4/+1, Fat Fingers' harmonics from 19 to 10 dB under the Z1's; Wave
Drum went from +2/+7 to +8/+12 and Sassy Squares from 0/+3 to +4/+6. Velocity squared fitted the takes 3-7 dB loud;
to the fourth, the bank as well and the takes worse.

## §17d The near-end round trip runs through the allpasses (2026-12-19)
Taken on the plain Pluck (Up 30, Down 30, Noise 0, key 60, velocity 127) with Inharmonicity 0 to 99 at Position 50,
87 and 99. On the Z1 Inharmonicity raises the level the nearer the strike is to the end: at Position 99 by 15 dB
from 0 to 85, at 87 by 8, at 50 not at all; the host here raised it by 4, 3 and 0. The strike enters the string at
both ends of the four allpasses, so they lie on line B's side of it, and the round trip the reflection is read
over (§17a) is line B and the allpasses' delay, not line B alone: at Position 99 that moves the short side from 12
samples to 54 at Inharmonicity 85. With it the level follows the Z1's within 1 dB from Inharmonicity 0 to 85 at
Positions 87 and 99.

At Inharmonicity 99 the Z1 plays sharp, 301 Hz for middle C with its second and third partials at 924 and 2213 Hz.
That is the same coefficient as here (0.95, the top) and a loop 26.5 samples long outside the allpasses: the host
takes 39.2 samples a pass for them at the top of its table, where 36.2 left the note at 275 Hz. With 39.2 the
partials land within 2 Hz and the late level within 2 dB.

Over the 14 Pluck programs the mean gap went from 3.8/4.2/4.5 dB to 3.4/3.9/4.0 (Touch FingerBass -9/-12 to -6/-9).

A slow push was left 2-6 dB loud here; §17e found why.

## §17e The strike passes a high-pass (2026-12-19)
A slow push (Curve Up 24-60) was 2-6 dB loud at every Position, and New Wood Bs 6 dB loud in its fundamental while
its upper harmonics were 2-8 dB short: not a level but a tilt. The waveforms show it. At Position 50 the Z1's string
carries narrow pulses, about as wide as the push takes to rise, where ours carried blocks one round trip wide - near
a square wave, all fundamental. A fast step at Position 25 shows the same: the Z1's pulse falls away at once, to 1/e
in 0.72 ms, where ours held flat for the round trip. Taken again at keys 36, 48, 60 and 72 (a step at Position 25 and
an Up of 40 at Position 50), the fall is 0.72 ms at every key below 72, where the round trip ends it first: a fixed
time, not the string's. So the push less its reflection passes a one-pole high-pass with that time constant
(`STRIKE_TAU`, about 220 Hz) before it enters the string, restarting with each strike.

With the pulse that narrow, its fundamental no longer grows with the string, so the string's length no longer scales
the feed for strings longer than middle C's (§17b's `183.4 / L` now acts only above it), and the near-end round trip's
power is 0.5 (it was 0.35), the gain 9 (it was 10); these three fitted together over 98 takes (every Curve, edge,
Position, key, Curve velocity and Inharmonicity 0 take, and New Wood Bs with its Pluck settings taken away one at a
time). The mean gap there went from 3.6 dB early and 2.9 late to 2.6 and 2.1: slow pushes from +2..+6 to -1..+2,
an Up of 40 at Position 50 within 2 dB at every key, New Wood Bs from +6 to +2..+3. Fast steps at Position 25 went
from -1 to -3.5. Over the 14 Pluck programs the mean gap went from 3.5/3.9/4.1 to 2.7/3.4/3.5 (Touch FingerBass
-6/-9 to -3.5/-6, New Wood Bs +4.5 to +1, Wave Drum +7/+11 to +3/+8); Distorted Thang's bank take went from +11 to
+16 (taken again, it had been within 1 dB).

Tried and left: the slow push scaled by its ramp (the takes' level right, every harmonic past the fundamental
lower); the high-pass alone, with the string's length still scaling the feed (key 36 9 dB quiet).


## §17f The push is bent, slow edges slower (2026-12-19)
Damping 40 at keys 30-90 (Curve Up and Down 30, Position 50) left a hole: 22 dB quiet at key 72, 8 at 84, and 8 dB
loud at 78. At key 72 the push's rise lasts one period, and a straight ramp that long has nothing at any of the
string's harmonics; the Z1 has no hole, and its push at Position 0 rises with a slope that grows (§17). Bending the
push halfway to its square, `(p + p^2) / 2`, keeps its rise time (10-90%) within 5% and fills the hole; bent fully it
needed its rate slowed by a quarter, which dulled the factory programs by 2-5 dB in their upper harmonics. Only the
strike's push is bent; the program's own feed, which carries the noise, stays straight.

A bent push ends steeper, which the strike's high-pass passes: edges at Curve 20-24 came out 2-3 dB loud. So edges at
Curve 30 and below run at three quarters of their rate, rising to the full rate at 50 (`slow_edge()`). And above
middle C the strike's scaling by the string's length (§17b) grew too fast once the hole was gone: it is now
`(183.4 / L)^0.6`.

Against the sweep the level at 0.1 s now sits within -2.1..+2.7 dB of the Z1's from key 30 to 90 (it was -22..+8.6),
at Damping 40 and 75 alike. Over the 98 takes the mean gap went from 2.65/2.27 to 2.51/2.15; over the 14 factory
Pluck programs from 2.7/2.8/4.1 to 2.4/2.5/5.0 (the harmonics a shade darker: the slow edges); over the 14 added Pluck
presets from 2.5/2.5/7.6 to 2.7/2.6/7.6.

Tried and left: the push as a clamp holding the struck place while it lasts and letting go at Curve Down. The Z1's
output does rise smoothly through the push with no echo of the string even when the push spans two periods (key 78),
but that smoothness is its output's DC block on the ramp; and a clamp holds a push that rises at once and never falls
(Up 99, Down 0) quiet, where the Z1 rings at full level, as the push less its reflection does here.


## §17g Velocity never slows the fall past the slowest rate (2026-12-19)
A Curve Down above 10 whose rate velocity scales (§17c) could fall slower than the program's slowest rate (about 85 ms,
`DOWN_FLOOR`), or not at all: the push then held while the key did, and with it the noise, which built up in the
string. An added preset (Dyna Slap Bass: Down 12 at a velocity of -80, Noise 35) grew 5-11 dB a second from 1 to 8 kHz
while held, where the Z1's fell 8-24. The fall now never runs slower than `DOWN_FLOOR`, as Down 0-10 already did; its
bands then fall within 1-6 dB a second of the Z1's, and its Pluck alone went from 14 dB bright in its harmonics to 3.

## §17h The strike and noise gains, fitted again with the string's gain there from the start (2026-12-20)
The gains of §17b-§17f were fitted while the string's gain still faded in over a note's first 20 ms (§3a), which ate
the early push and noise the more the higher the key, and the fits had made up for it. Fitted again, over 465 notes of
every Pluck take (§17e's 98 with every key of each, and the Inharmonicity, Decay, Loss, Damping and program-variant
takes): `REFLECT_GAIN` 9 to 6.5, `REFLECT_POWER` 0.5 to 0.3, `REFLECT_LENGTH` 0.6 to -0.15 (above middle C the strike
now falls a shade with the string's length where it rose), `NOISE_GAIN` 1.8 to 1.3; `GENERATOR_GAIN` keeps its 4
(§5a). The slow-edge share (§17f) and the strike's high-pass (§17e) came out where they were.

Against the takes the mean gap went from 2.1 dB early and 2.4 late to 1.8 and 1.8 (late leaving out the Damping and
Loss takes, whose level by then sits on the floor), the 98 from 2.46/2.22 to 2.45/1.93, and Wind Chimes' narrowing
takes from 6.1/7.9 to 1.4/3.4: its filtered noise at keys 72 and 84, 8-15 dB short, had been the fade-in (§5a). The
noise's bands over the first 0.3 s went from a mean gap of 5.4 dB to 4.9. Over the 14 factory Pluck programs the mean
gap went from 2.3/2.6/4.6 to 3.0/3.3/4.2: the programs striking near the end with Inharmonicity 67-95 (045, 085, 235)
and the noise-heavy 021 came out 3-5 dB quieter. Over the 19 added Pluck presets from 2.7/3.3/8.6 to 2.6/4.4/8.2.

## §17i Slow edges below Curve 20 (2026-12-20)
`EDGE_POWER`'s law was read off Curves 20-50 and runs away below 20: Curve 14 took 42 ms to rise, 12 took 138 ms, 11
took 456. Taken on the Z1 with the string killed (key 84, Decay 0, noise alone, so the output carries the push's
envelope), the rise lasts about 30 ms at Curve 11, 20 ms at 12 to 14, 14 at 16, 10 at 18 and 7.5 at 20 - a halving
of the rate every 4.6 steps below 20. Below 20 an edge now runs at the rate at 20 halved every `EDGE_LOW_STEP` (4.6)
steps, 33 ms at 11 and 16 at 16; Up and Down alike, as above 20. Measured the same way, ours now keeps the Z1's
proportions from Curve 11 to 20.

## §17j A Velocity Control follows the velocity, not its cube (2026-12-20)
Three factory programs taken on the Z1 with their filters opened, their amp EG flat and their other sources off
(Korgiami, Touch FingerBass, Wave Drum), then with one Pluck setting at a time taken away, came out 3-6 dB quiet
here at velocity 100, and most of it went when their Velocity Controls were set to 0 (Wave Drum from -3.9 to +1.6).
The program variants taken earlier (034, 045, 047, at velocity 100 and 127) say the same: from 127 to 100 ours
fell 2-4 dB further than the Z1. The Attack Level, Noise Level and Noise Fc controls now follow the velocity itself
where they followed its cube, Position its square where it followed the sixth power; 0.75 fitted as well, 1.5 and
2 worse. The Curves' velocity (§17c) keeps its own law.

Over the 465 notes of every Pluck take the mean gap went from 1.77/1.78 to 1.71/1.64 dB, over the program variants
from 2.8/3.4 to 1.8/1.9. Over the 14 factory Pluck programs from 3.1/3.3/4.3 to 2.2/2.6/2.9 (Wave Drum -5.3/-8.0 to
-1.9/-4.8, Touch FingerBass -4.7 to -2.8, Korgiami -4.3 to -2.8, E.&Syn Bass -2.6 to -0.5), over the 19 added Pluck
presets from 2.4/4.2/8.0 to 2.5/3.3/9.1.

## §17k The strike's high-pass eases at the far end (2026-12-20)
With the strike near line B's end (String Position 87 to 99) the Z1's fundamental was 4-12 dB stronger than here
against the next harmonics, the more so the lower the key: Boost Bass (Position 90, at 130 Hz) 10 dB, the plain Pluck
at Position 99 8.5 dB at key 60 and 12 at key 48, Fat Fingers moved to Position 99 5 dB. The levels of its Low EQ and
Low Boost matched the Z1's exactly, and Damping, Dispersion and Amp EG moved nothing, so the gap is in the strike.
Taking §17e's high-pass away put those within 1 dB but left Position 50, where it was measured, 8-12 dB loud in its
fundamental at keys 36-48; and Fat Fingers as it is (Position 87, Inharmonicity 50) and New Wood Bs (82, swept
towards the middle by EG1) wanted it whole. What separates them is how far line A outruns line B and the allpasses:
Inharmonicity 0 at Position 87 wants the high-pass eased, Inharmonicity 50 does not; at Position 99 every
Inharmonicity up to 67 wants it eased, 85 not.

So the high-pass's time constant moves from 0.72 ms to `FAR_TAU` (3 ms) as line A less line B and four times the
allpasses' delay goes from `FAR_FROM` (0.52) to 0.63 of the string. The strike's gain stays (0.8 there fitted Boost
Bass's level but lost on the other takes). Over the 465 Pluck takes (every Curve, edge, Position, key, Curve velocity,
Inharmonicity, Loss and Decay, and the programs' settings taken away one at a time) the cost went from 3.37 to 3.29:
Inharmonicity 1.3/0.7 to 1.0/0.4 dB early/late, Fat Fingers' Loss takes' fundamental -4 to -1 dB, Twin Peaks' and
Fat Fingers' variants 1.8-2.0 to 1.5-1.8. Over the 13 bank programs' first six harmonics the mean gap went from 5.05
to 5.14 dB: Boost Bass's fundamental -4 to -1, its 2nd-6th 2-3 dB louder; Touch FingerBass -14 to -13.

Tried and left: the high-pass only as line A outruns line B (Fat Fingers and New Wood Bs 5 dB loud); the high-pass
taken away there rather than slowed; set where the strike finds it rather than followed (no change).

## §17l The same at line A's end (2026-12-20)
At String Position 0 the Z1's strike showed the same tilt against ours: the fundamental 8-14 dB under the Z1's, the
2nd 5-8, the 7th to 10th 2-5 dB over (the Curve sweep and the single edges, keys 48-72). §17k's rule is now
mirrored: the high-pass eases as either side outruns the other, line B counted with four times the allpasses' delay,
so a strike near line A's end eases it as one near line B's does, and Position 25, where §17e measured the fast
high-pass, keeps it (line B leads by 0.46 of the string there). At Position 0 the fundamental went from -12.6, -10.6
and -8.3 dB at keys 48, 60 and 72 to -5.5, -6.7 and -7.4, the 2nd from -5 to -3; the Pluck takes' cost held at
3.29 and the bank Pluck programs at 5.06 (Digital Dulcimer a shade closer). What is left at Position 0 is a level
gap (taking the high-pass away entirely leaves it at -3.4, -5.7 and -7.2), not the strike's filter.

## §18 Inharmonicity's mod (2026-12-18)
Its mod source and intensity add to the Amount in its own units, as the key track does: by a constant source at
full, +50 sounds as Amount 50 and +99 as 99, partial for partial at keys 48 and 60, on the Z1 and here alike. In the
bank the programs that use it drive it from Portamento, and none moves by more than 0.4 dB.

## §18a The allpasses ease with the pitch (2026-12-19)
Fitting a loop of four allpasses and a plain delay to the partials of each Inharmonicity take gives the allpasses'
coefficient: at Inharmonicity 50, 85 and 99 at middle C it is the dial's level (0.50, 0.86, 0.95), as here; at 67 it
is 0.75 at key 48, 0.68 at 60 and 0.58 at 72; and a program with Inharmonicity 94 sounding an octave above middle C
gives 0.86. So with its Keyboard Track at 0 the coefficient still falls by the pitch's distance from middle C over 128
(`SPREAD_SLOPE`), and the track adds to that. Without it the octave-up program asked for more allpass delay than its
period holds: its lines shrank to two samples, it sounded at 372 Hz where the Z1 sounds 537, and the strike's
`183.4 / L` scaling grew 40 dB. With it the partials land within 2% (549, 1198, 1999 and 2959 Hz against 537, 1206,
1973 and 2910) and the level within 1-5 dB from 0.1 to 0.8 s.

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
