# tpBus

## 1. Distortion
A two-pole cut above 4659 Hz, a cut below 409 Hz, a bend (asinh), a one-pole cut above 2587 Hz and a coupling at 26 Hz, before the
compressor. Off below 4 of 255. The first cut comes before the bend, so bright, quiet sounds such as hats hardly drive it; without it they came
out up to 20 dB too bright, with a rumble under them. Fitted to single drum hits at 24 and 80 (about 2 dB from the instrument's, octave by octave)
and to steady tones at 0 to 127; above that it is carried on.

## 2. Compressor
One soft knee: out = L + M - 0.80 x 5.5 x softplus((L - T) / 5.5) dB. T and M are -7.0 and 0.8 at setting 0, -19.6 and 3.4 at 48, -35.1
and 12.0 at 127: it is never quite off. Fitted to a held 1047 Hz tone at nine settings and four volumes, within 0.03 dB. L is the power over 35 ms;
it goes down at once and comes back by an exponential in dB of 18 ms.

What it hears is not the whole sound: two poles above 897 Hz and one below 229 Hz come first, so a snare, a hat or a deep kick is pressed far
less than a middle tone as loud. `earLevel` keeps that 1047 Hz tone at its own level. Without this, loud snares and kicks came out 1 to 2 dB low.
`BUS_IN` brings a voice to the level the laws were measured at. Above 127 T and M go on in a straight line, not measured. Both effects are skipped
with Output at Voice.

## 3. The compressor's envelope
It does not press harder: it moves the whole output's gain, after the compressor, and in dB. At full amount 19.1 dB down, the same (within 0.03
dB) at every Compress setting and at two loudnesses 12 dB apart, and a straight line in the envelope all the way down. It arrives within 2 ms. A negative
amount lifts by the same law: +9.67 dB measured at -64, 9.63 here. The instrument's own knob stops at -64; ours goes on by the same line.

Attack, peak hold and decay run at the voice's own envelope rates. A strike while it runs waits for its end, and only one waits. On the
instrument a busy sound on the same chip slows this envelope (1.16 times in the takes); ours keeps the nominal times. The instrument
starts it from one pad chosen in the beat; ours, with one sound, from every note.
