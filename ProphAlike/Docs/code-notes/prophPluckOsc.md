# prophPluckOsc.c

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
The mixer's noise (after its own Noise LPF, prophVoices notes §32) times D9, through a Chamberlin state-variable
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
| C0, C4 lengths | the period and the filters' corrections, split by Position (§10a) |
| E0 gate | full scale while held, 0 after |

**Two notes, not one.** Loss and Inharmonicity track the sounding pitch: the host rewrites them as the pitch moves,
an octave transposition included. Decay and Release track the key played, and are written once at note-on and once at
note-off. A sweep that only moves the key cannot tell them apart; two programs with OSC1 an octave up and one with a
pitch envelope did. A key slurred onto a held one strikes nothing, so the string keeps the Decay of the key that did, until the
note-off writes the Release of the key sounding then (2026-12-23).

**The filters' delays are tables** (§10a), not the filters' phase delays at the note.

**The period stops at 5870 samples**, a little below 8 Hz; lower keys play that.

## §10a The lengths, exactly (2026-12-22)
In 65536ths of a sample: L = period + loss correction + dispersion correction + 65536. Each correction is a table of
256 entries read by its word's top 15 bits over 128, straight between entries on the low seven (`prophPluckTables.inc`).
With r = (32767 - Position) / 2, line A is 2 r L / 65536 and line B 2 (32767 - r) L / 65536, neither under a sample.

The fraction matters more than the pitch it moves: line B is read straight between two samples, which damps the
highs most at half a sample and not at all at a whole one. The fitted corrections used until then were 0.1-0.4
samples out - 2 cents - and on a bell-like string took its 4 kHz partial down 29 dB in 0.9 s where the instrument
loses 11.

A string that never dies (Release 99) still rings with what was played before when the next program comes, so on the
instrument such a program's level depends on its predecessor by up to 20 dB; here every voice starts it empty.

## §11 Held a tick
The host makes the Pluck's words once per control tick, as the instrument's host does, and the program holds them
until the next. The envelopes that move Position and Loss are read where the tick ends, as the host computes them
ahead of the tick it writes for. No program tried changed by more than 0.1 dB against words made every block; it is
the instrument's timing, kept for that.

