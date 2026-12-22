# osPerc.c / osPerc.h

A percussion synthesiser for what the kick body and the simulated drums do not cover: hats, cymbals, shakers, snares,
claps, toms and clicks. A Perc layer (osParams §19) renders one on the loader thread whenever a control changes, and
the layer then plays it as an ordinary sample.

## 1. The sound
Two halves, each brought to the same peak before Mix sets how much of each is heard: a tone of up to eight sine
partials (§2, §3) and a band of noise with its own envelope (§4-§6). The sum is scaled to a peak of 0.707, as the body
is, so Mix never changes the peak level. A render ends where its longest part has fallen 60 dB, 4 s at most, with a
5 ms fade.

## 2. The partials
Partial k (from 1) sounds at `Freq * k^Stretch`. Stretch 1 is a harmonic series. Below 1 the partials crowd together,
as a drum skin's and a snare's do, and above 1 they spread like a bar's or a bell's. Bright is the step in level from
each partial to the next, in dB. A partial at or above half the sample rate is left out, so the tone does not alias.

## 3. The tone's pitch and decay
The pitch starts Sweep semitones above Freq and falls exponentially, with Sweep Time as its time constant. Decay is the
time the lowest partial takes to fall 60 dB. Partial k takes `k^(-2 * Damping)` of that, so Damping makes the upper
partials die first.

## 4. The noise's band
White noise through a 24 dB an octave high-pass at Low and a low-pass of the same slope at High. Ring raises the
resonance of the first high-pass stage from 0.707 to 11.3, which puts a peak at Low: a metallic hat rather than a hiss.
Darken lowers High by that many octaves over each Decay, for up to two of them, so the top goes first. The filters are
trapezoidal state-variable filters, set again every 16 frames.

## 5. The noise's envelope
A straight Attack, then an exponential fall that takes Decay to drop 60 dB. Tail mixes in a second fall lasting
Tail Time, for an open hat's ring or a snare's wires under a short hit.

## 6. Bursts
A clap: the envelope starts again every Spacing ms, Bursts times in all. Only the last is heard to its end.

## 7. Seed
Picks the noise. The same Seed at the same sample rate always gives the same samples, so every hit is alike and a
bounce matches what was heard. Two layers with different Seeds do not cancel or comb.
