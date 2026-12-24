# prophPluckOsc.c

The Pluck oscillator (OSC Set PLUCK, OSC 1): the shared string (pzPluck notes) with this instrument's controls and push,
checked against the instrument.

## §1 The model
`Shared/pzPluck.c` holds the string, its filters and its output, a sample at a time at the host's rate; this file works the
controls out into its words and shapes the push (§6). Two lines of 8192 samples cover the lowest note with room to spare.
Samples are 24 bits and gains 32, a sum clipped only when it is stored: the string is a loop, so the rounding is part of the
sound.

## §2 The words
What a program and a note change: the two line lengths (samples x 65536), the loop gain (negative, the Decay while the key is
held and the Release after it), the dispersion coefficient, the loss low-pass, the attack's noise level and plain level, the
noise filter (which output, frequency, damping), the push (up, down, edge) and the gate. Unlike the Reed's, they follow the
panel live. Their laws: §10.

## §3 Notes and voices
The delay memory is not cleared between notes: a voice struck again while it still sounds keeps its string, and
the new pulse is added to what rings. A voice starting from silence starts with empty lines. The length
smoothers (§4) start a voice's first note on its lengths; after that they glide to each new note's lengths at
1/128 a sample (about 2.7 ms).

## §4 The string
The loop: line A, read at its whole length and one more and joined by a first-order allpass (coefficient
(1 - f/2)(1 - f) for a fraction f, an approximation of (1 - f)/(1 + f)); the loss low-pass,
y += loss (x - y); the loop gain; the dispersion (§7); a sign change; line B, read at its whole length plus one and
two and joined linearly; and back into line A. The excitation is added before line A and before the dispersion.
Each length is smoothed one-pole from its word, and split into a whole number of samples and a 16-bit
fraction. The two lengths together, with the filters' delays, make the period; how they split it is the string
position.

## §5 The attack noise
The mixer's noise (after its own Noise LPF, prophVoices notes §32) through a Chamberlin state-variable filter: low-pass +=
fc x band-pass; high-pass = in - low-pass + damping x band-pass (the word is minus the damping); band-pass += fc x
high-pass. The Noise Filter Type picks which is heard. That output times the noise level is the noise; the plain level is
the push's own.

## §6 The attack pulse
A ramp runs from 0 up by the Up word a sample to the top; the push climbs by the same with it and, once the ramp has
topped out, falls by the Down word (negative) a sample to 0. It starts again whenever the gate rises, and a gate of 0 holds it at
nothing. The edge is a one-pole on the push, s = s (1 - edge) + 2 edge x: a gain of two. The excitation is the edged
push times (its level + the noise level x the filtered noise).

## §7 The inharmonicity
Four first-order allpasses in a row, y = -a x + x' + a y', a the smoothed dispersion. They delay low harmonics more than
high ones, which spreads the partials; the lines are shortened to keep the pitch.

## §8 The output
Half the sum of the two excitation points (the inputs of line A and of the dispersion), through a DC block
(y = x - x' + 0.977 y'), a first-order shelf, x4 (0.199 x - 0.191 x' + 0.249 y'), and a gain of 1.8.

## §9 Floating point
The same loop in doubles, saturating where the fixed point stores a sample. It differs from the fixed point by
rounding only: 33-40 dB below the signal over a struck second.

## §10 The words' laws

Each control moves only its own words, from a sweep of every control at several keys and velocities. A dial's
value `v` reads as `L(v) = v/99`, with 50 exactly a half. A Velocity Control `c` scales its dial by
`1 - L(c)(1 - h)` when positive and `1 - L(|c|)h` when negative, where `h` is the velocity cubed (for Position, to the
sixth power).

| Word | Law |
|---|---|
| Attack noise | `L(attack)^2 x vel x L(noise) x vel` |
| Attack push | `L(attack)^2 x vel x (1 - L(noise)) / 2` |
| Noise type | LPF, HPF, BPF take the low-pass, high-pass, band-pass (§5) |
| Noise fc | `L(Fc)^2 x vel` |
| Noise damping | `resonance/99 - 1` |
| Up | `1/2048 + (1/4 - 1/2048) L(up) x vel` |
| Down | `-(1/4096 + 0.125237 (L(down) x vel)^2)` |
| Edge | `1/128 + (3/4 - 1/128) L(edge)^3` |
| Loss | `1 - loss`, where loss = `L(loss) + L(track)(pitch - 88)/128 + modulation`, clipped to 0..1 |
| Dispersion | `L(inharm) + L(track)(pitch - 88)/128`, clipped to 0..0.95 |
| Gain | `-(1 - (1 - L(decay))^2 + L(track)(64 - key) x 2/127)` held; `-(L(release)^3 + ...)` released |
| Lengths | the period and the filters' corrections, split by Position (§10a) |
| Gate | full scale while held, 0 after |

**Two notes, not one.** Loss and Inharmonicity track the sounding pitch: they move as the pitch does,
an octave transposition included. Decay and Release track the key played, and are written once at note-on and once at
note-off. A sweep that only moves the key cannot tell them apart; two programs with OSC1 an octave up and one with a
pitch envelope did. A key slurred onto a held one strikes nothing, so the string keeps the Decay of the key that did, until the
note-off writes the Release of the key sounding then (2026-12-23).

**The filters' delays are tables** (§10a), not the filters' phase delays at the note.

**The period stops at 5870 samples**, a little below 8 Hz; lower keys play that.

## §10a The lengths, exactly (2026-12-22)
In 65536ths of a sample: L = period + loss correction + dispersion correction + 65536. Each correction is a table of
256 entries looked up by its fraction in 15 bits over 128, straight between entries on the low seven (`prophPluckTables.inc`).
With r = (32767 - Position) / 2, line A is 2 r L / 65536 and line B 2 (32767 - r) L / 65536, neither under a sample.

The fraction matters more than the pitch it moves: line B is read straight between two samples, which damps the
highs most at half a sample and not at all at a whole one. The fitted corrections used until then were 0.1-0.4
samples out - 2 cents - and on a bell-like string took its 4 kHz partial down 29 dB in 0.9 s where the instrument
loses 11.

A string that never dies (Release 99) still rings with what was played before when the next program comes, so on the
instrument such a program's level depends on its predecessor by up to 20 dB; here every voice starts it empty.

## §11 Held a tick
The Pluck's words are worked out once per control tick and held until the next, as on the instrument. The envelopes that
move Position and Loss are read where the tick ends. No program tried changed by more than 0.1 dB against words made every
block; it is the instrument's timing, kept for that.

