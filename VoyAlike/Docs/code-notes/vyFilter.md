# vyFilter.c / vyFilter.h - notes

The Voyager's filter as measured through EXT IN (design §5, captures of 2026-12-16): a four-pole transistor ladder
with feedback from the fourth stage, fitted take by take within 0.15-0.5 dB rms.

## 1. The controls' scale
The panel's Cutoff and Resonance run 0-127; the Voyager's are 14-bit, 0-16383. Every law here is written in the
Voyager's units and the dial is scaled onto them, so a law reads as it was measured.

## 2. The cutoff law
The corner - each stage's pole, where four equal poles are 12 dB down and where the loop rings at full feedback -
is `2^(7.34329 + 1.27636 x - 0.01624 x^2)` Hz with `x = (Cutoff - 8192) / 2048`: 162 Hz at 8192, 4.67 kHz at
16383, about 1.28 octaves per 2048 steps at the middle, a little less towards the top. Fitted to the corners of
the linear fits at Resonance 0 from 6144 to 16383 (7 cents rms, 17 at most), each raised 1% to what the saturating
model needs at -12 dBFS. Below 6144 the rig's own low end meets the filter and the law is extrapolated. Measured
with keyboard tracking at zero at note 60.

## 3. The feedback
`k = 0.662 x Resonance / 2048` (0.668 until 2026-12-16, which put 12288 at 4.008, just oscillating, where the fit and the instrument are stable): linear, reaching 4 - where the loop oscillates - at about 12260; the instrument
was still stable at 12288 and oscillating at 13312. Fitted with the saturation of §4 at Cutoff 12288 (0.04 at 0,
0.62, 1.31, 2.01, 2.69, 3.39 at 2048-10240, 3.97 at 12288); Cutoff 8192 came out 4% higher. Above 4 the line
carries on; the self-oscillation's level is checked against the oscillators in vyPlugin notes §92 - the loop
alone oscillates 3.2 dB under the Voyager in these units.

## 4. The saturation
Two drives since 2026-12-16: 0.40 at the loop input and 0.50 in each stage (`tanh(d x) / d`; one drive of 0.65 before), in units where 1.0 is the full scale
of a sine into EXT IN with the mixer's External at 8192. That gives the passband's 0.33 dB of compression at
-6 dBFS and 1.43 dB at 0 dBFS, and the resonant takes at -24 to 0 dBFS within 0.34-0.62 dB rms. The compression
is smaller with resonance up (0.3 dB at 0 dBFS, Resonance 12288), which places it inside the loop, not ahead of
it: the loop input carries the input minus the feedback. Splitting the drive between loop input and stages
(0.4/0.8, 1.0/0.5) fitted no better. The stage is the TPT one-pole with its tanh linearised about the state; the
loop is solved for this sample's output by carrying each state through the stages after it.

Checked again 2026-12-16 against the published transistor-ladder model (tanh at the loop input on the input minus
the feedback, tanh in each stage), with the input, stage and a separate pre-loop drive free, and an input stage with
a linear share (`(1 - b) tanh(d e) / d + b e`). Note the level takes above were made before the cutoff law moved up
1.54 octaves (vyPlugin notes §89): their corner is near 800 Hz, Cutoff 9816 on today's law, and the fit must be run
there. The form fits the level takes (0.37 dB rms at 0.65/0.65, none of the variants better than 0.36), but every
setting that does oscillates at 0.23-0.29 in these units, where the Voyager oscillates at 0.40 (measured through
EXT IN, vyPlugin notes §92). The settings that oscillate at 0.40 (weak stages, or a linear share of 0.5) lose the
squash of the resonant peak at Resonance 12288 (0.6-1.6 dB rms against 0.36-0.64). The Voyager squashes the peak
hard yet oscillates large, which the published form does not do: something in its loop departs from it, not
identified without the circuit. Until then §92 matches the oscillation against the oscillators instead.

Re-fitted the same night from a second set measured on the Voyager: EXT IN sweeps at -24, -12, -6 and 0 dBFS, Cutoff
8192, Resonance 0 and 12288-16383. The Voyager squashes the driven peak less than the 0.65 drive did (1.5-2 dB at -6
and 0 dBFS) and lets more of its own oscillation through at -24. Over both sets, an input drive of 0.40 and a stage
drive of 0.50 fit best (0.44 dB rms on the new set, 1.00 before; 0.53 on the first set, 0.37 before) and oscillate
at 0.365 against the Voyager's 0.40. A tanh in the feedback path, and one ahead of the loop, did not improve on it.
With the larger oscillation, §92's balance puts osc 1 into the filter at about 0.35, near the 0.385 measured through
EXT IN, where the old drive needed 0.27.

Three drives since the same night: 0.283 at the input pair, 0.533 in each stage and 0.877 at the output, the input of
the output VCAs ahead of Volume (`tanh(0.877 y) / 0.877`). Fitted on a third set measured on the Voyager, sweeps into
FILTER IN at -36 to 0 dBFS at Resonance 0 and 12288 (input scale 4.27: FILTER IN is 12.6 dB hotter than EXT IN at
External 8192, taken from the -36 dBFS takes, as the -12 dBFS ones are already squashed 1.7 dB), with the oscillation's
size held in the objective: 0.387 dB rms over those takes, the oscillation 0.373 against the Voyager's 0.404, and
Resonance 14336 2.1 dB under full (Voyager 2.0). On the EXT IN set it was not fitted to: 1.08 dB rms against 1.18 for
0.40/0.50, Resonance 0 alone 0.26 against 0.76. At Resonance 0 the output ceiling is about -5.4 dBFS and FILTER IN at
0 dBFS squashes 9.8 dB at 60 Hz with h3/h5/h7 at -13/-21/-29 dB, which only the output drive gives; at Resonance 12288
the low end squashes only 0.8 dB, so the squash is in the loop or after it, not ahead. A feedback-path drive, and a
pre-filter stage, fitted worse (0.76 and up).

## 5. The other modes
LP12, BP12 and HP12 are still the Pulse 2's output mixes, now on the Voyager's ladder: placeholders until the
Voyager's own pole switch (1, 2, 4) and high-pass/low-pass mode are measured. The Pulse 2's shelf, top pole and
leak terms are gone; the Voyager's passband was flat to the rig's limits.

## 6. Recomputed only on change
The cutoff's gain and the feedback are worked out again only when their input has moved - the plug-in sets them
every sample while modulated.

## 9. HP/LP (2026-12-16)
The Voyager's second mode puts a high-pass ahead of the same low-pass. Measured against DUAL LP at the same Cutoff
(12288) and Resonance (0, 6144, 10240, 12288), Spacing 4096, 8192 and 12288: the high-pass is the same at every
Resonance - the resonance reaches the low-pass only - and is the input less a plain four-pole low-pass,
`gain x (x - 1.344 lp4)`, the low-pass with a feedback of 0.083. It comes back 1.344 times too strong, so the floor,
-12.3 dB, is inverted; the rise of 1-1.4 dB above the corner is that subtraction's own overshoot. Its corner (each
stage's) is 0.1733 x the Cutoff's corner (§2) x 2^(0.781 (Spacing - 8192) / 2048), 459 Hz at Cutoff 12288 and
Spacing 8192, and the gain -2.24 dB. All twelve takes within 0.18-0.49 dB rms with one law (the state-variable shape
it replaces fitted its own takes within 0.26-0.50 with seven constants). DUAL LP renders bit for bit as before.
Spacing in DUAL LP moves one side's low-pass only, 0.81 octave per 2048 (46 Hz to 4.2 kHz at Cutoff 8192, the other
side staying at 439 Hz): the second side waits for the stereo pair.

## 10. The pole switch (2026-12-16)

Measured through Filter In at Cutoff 12288, resonance 0: one pole is 3.1 dB down at the 960 Hz corner and falls 6 dB an
octave, two poles 6.3 dB and 12 dB an octave, four poles 12 dB and 24 dB an octave - the same corner, one stage's
-3 dB each. So the switch takes the output after stage 1, 2, 3 or 4 of the same ladder; the feedback still comes from
stage 4. `vy_filter_set_poles()` picks the tap for DUAL LP.

## 11. The law's height (2026-12-16)
The law was fitted to sweeps through Filter In on a panel whose filter envelope was gated by MIDI clock, which the
rig supplies, at Sustain 3452 and Env Amount 0 - full negative (vyPlugin notes §90). That held every corner 1.54
octaves low. Measured on a self-oscillating filter at Cutoff 8192: 157 Hz with that envelope, 456 Hz with the
envelope at nothing (Sustain 0, or Env Amount at its middle). The envelope's share was the same at every Cutoff, so
the slope and bend stand and only the height moves: 7.343 + 1.540. Dial alone, the top is now 13.5 kHz.

## 11b. The law from self-oscillation (2026-12-16)
§11 moved the law's height by one point. The oscillation itself, measured on the Voyager at Resonance full and no
envelope, is 84, 195, 456, 1061, 2432, 3639, 5375, 7811 and 11105 Hz at Cutoff 4096, 6144, 8192, 10240, 12288,
13312, 14336, 15360 and 16383: 1.22 octaves per 2048 in the middle, bending to 1.05 at the top, where the law had
1.28 and fell 12% flat at 4096 and 18% sharp at 16383. The filter oscillates at 0.963 of the corner at every
Cutoff (its own loop), so the law is fitted to the oscillation over 0.963, now with a cube:
`2^(8.88730 + 1.23015 x - 0.00164 x^2 - 0.00448 x^3)`, within 8 cents at all nine points, and the plug-in within
1.2% of the Voyager at each. The small-signal response then agrees too: at Cutoff 8192, FILTER IN at -36 dBFS,
within 0.3-1.2 dB from 100 Hz to 2 kHz at Resonance 0, and at Resonance 12288 the peak on the same 450 Hz. The
Voyager's envelope at full from Cutoff 8192 reaches 26 kHz, beyond the dial, and the cube's flattening above the
top gives it (vyPlugin notes §98): the Voyager's control voltages add before one converter, whose top flattens.
The pole switch's taps against each other hold at every Cutoff (vyPlugin notes §96).

## 11a. DUAL LP's second side (2026-12-16, replaced 2026-12-17)
Filter B's corner was this law's times a ratio set by Spacing, from a sweep at Cutoff 8192 alone, where a ratio and an
addition to the Cutoff are within 0.03 octave. At other Cutoffs the Voyager adds: the plug-in now passes Filter B its
own cutoff (vyPlugin notes §93) and the multiplier is gone.

## 12. The corner below Cutoff 4096 (2026-12-17)
§11b was fitted from 4096 up. Read below it the same way, the filter's own whistle at full Resonance with nothing
else sounding (`lowcut-2026-12-17`, Cutoff 0 to 10240 in 512s): 16.0, 19.6, 23.9, 29.4, 36.3, 44.7, 55.1, 68.0 and
84.1 Hz from 0 to 4096, where the law gave 19.7 Hz at 0 - 365 cents sharp, the gap growing as the dial goes down.
Below 4096 the law now takes off 14.39 x (e^(1.621 d) - 1) cents, d being how far below 4096 in 2048s: within 20
cents at every point. From 4096 up the law is as it was (the whistle within 30 cents; the Voyager read 13 cents
higher at 8192 than the day before). A sawtooth through the filter at Resonance 0 agrees in level and harmonics down
to Cutoff 0 within a few dB, so the filter's response below the corner stands.

## 13. The loop loses gain as the corner rises (2026-12-17)
Where the Voyager starts to whistle, by Cutoff (Resonance 0-16383): about 12,600 up to 10240, 13,100 at 12288, 13,200
at 13312, 13,600 at 14336, 14,250 at 15360 and 15,200 at 16383. The plug-in started at about 12,500 everywhere. The loop
gain is now divided by 1 + 1.88e-5 x the corner in Hz, which is within 1.2% of each of those. Preset 121, which rang
where the Voyager does not, goes from 0.18 to 0.55 on the waveform score (vyPlugin notes §115).

## 13b. The loss stops at the dial's top (2026-12-17)
§13's thresholds were measured with the Cutoff dial alone, so no higher than its top (about 11.6 kHz). Carried on past
it, the law took the loop below ringing wherever modulation pushed the corner further, up to the sum's 27.8 kHz
(vyPlugin notes §98). Preset 1 (Filter Bubbles) is a filter ringing alone, with osc 3 sweeping it at full depth; on the
Voyager each bubble starts at 28 kHz, but the plug-in fell silent once osc 3 ran faster than about 35 Hz (the touch
surface's Y moves it), down to -115 dB at the top of Y. The Voyager stays audible there. The loss is now held at its
value at the dial's top: Preset 1 holds its level at every Y.

## 14. The corner rises with the feedback (2026-12-17)
The whistle was 45-70 cents flat through the middle of the Cutoff's range and right at the top. Raising the whole law
made the sounds with little Resonance worse, so the lift follows the loop: 0.047 octave where the loop rings, in
proportion below that, less 0.00068 x^3 (x in 2048s from 8192) so that the top stays. At full Resonance the whistle is
now within 10 cents of the Voyager's from Cutoff 8192 up, and 21 sharp at 4096. The whistle is still 2-4 dB louder
against the oscillators than the Voyager's.
