# tiLfo.c - the LFOs

## 1. Rate
The envelope's fall curve (tiEnvelope §7) read at (127 - dial) x 15/16 + 8, taken at 9/32 of that, times 0.00087478 Hz
a unit. There is no 128/127 stretch: the instrument computes one and then overwrites it before reading the curve (as
for the envelopes' decay). Read from the instrument's own rate word for all 128 dial values (2026-12-02): the word is
exactly the fall-curve value times 21.2585 (its x20 and its rate scale), spread 0.0009, and the frequency is that word
times 4.1150e-5 Hz - so the LFO period now matches the instrument's within 0.1-0.2% from 40 to 120 (it was 1.9% long
at 40, 0.9% long in the middle and 0.4-0.9% short above 100 while the stretch was applied). The delay and chorus LFOs
share the law.

## 2. Env Mode
One cycle, lifted to sit on zero (so it swings 0..2), from the Keytrigger phase (the top with Keytrigger off), and
then it rests where the cycle ended - the value just before that phase, the end of the cycle when it is 0 - until the
next note. From the top that is the bottom, 0. Against reference renders through Filter Gain, saw and square at
Keytrigger 1 to 113: a square started in its first half rests high, in its second half low; a saw rests lower the later
it starts (2026-11-12; K030 FunkMamaBC, Keytrigger 57, was silent here once its cycle was spent). Its rate has its own law (2026-12-02, from the instrument's LFO slope at rates 30-80): the fall curve read at (127 - dial) itself, without §1's 15/16 and +8, at 0.8 of §1's scale - within 0.2-0.6% of the instrument, where the old "twice the LFO's rate" was 2-12% out - unless the LFO is clocked, when its cycle is the clock's note value, as without Env Mode (against reference renders, Clock 6 and 10, 2026-11-12: U076 OfcHell ended its note in half the time here). S&H and S&G are not lifted, and they end holding their value rather than falling to nothing.

## 3. Contour
Bends the phase, so a shape's ends stay where they are.

The sine is the exception (2026-11-09, osc 2's pitch tracked on the instrument, LFO 1 at rate 48): its phase is not
bent. Above the middle, Contour drives it into a limit - gain (1 - contour)^-0.8, so it holds at the top and bottom for
about half the cycle at Symmetry 96, most of it at 112, and is a square with sine-shaped edges at 127. Below the
middle it stays a sine (at 0 the instrument's is slightly skewed; not modelled). The triangle's bend was checked
against the instrument at 64, 96 and 127 and matches.

## 3a. The wave shapes' sign
The wave shapes (6 and up) read the oscillators' waves, and the oscillators are the other way up from the output
(tiVoices §7), so the LFO takes them turned over. Against the reference's own LFO word (Y:$c, LFO 2, keytriggered, Rate
60): shapes 0-3 follow it at a constant scale, and shapes 6, 7, 8, 12, 20, 40 and 67 did too, but with the opposite sign,
until this (2026-12-01). The shapes' small departures from the reference (within about 20% at a few points) are not
looked at yet.

## 4. Where a cycle starts
Sine and triangle start at their minimum, saw and square at their top. A free-running LFO (Keytrigger off) starts half
a cycle in when the Single is loaded (voices §20): a note straight after loading finds the saw halfway down and the
sine at its top, at every rate, on the reference.

## 5. Key-triggered LFOs start an update ahead
A key-triggered LFO 1 or 2, and any LFO in Env Mode, takes one of the instrument's 64-sample updates (1.45 ms) at its
first tick; LFO 1's fixed pitch routes also read the value one update ahead of the one the LFO holds (ti_lfo_ahead):
the instrument writes the pitch word from the LFO's next value. Against its Osc pitch words (2026-12-02): LFO 1
key-triggered at Trigger Phase 1 to Osc 2 exact; Env Mode, saw and triangle, rates 40-104, Keytrigger off and 40,
within 0.5-2.1 cents rms (without the lead the instrument's cycle ran 2.75 ms ahead of ours, up to 7 cents; two updates
overshoot the triangle). A free LFO takes none: given one too it moved D025, D015 and A027 away. Env Mode, S&H and
S&G read their present value rather than one ahead.

## 6. LFO 3's Keyfollow
LFO 3's Keyfollow (page B 10) scales its rate about note 60 by 2^x, x = (note - 60)/12 x Keyfollow/128, read straight
between half-octave points (2^(k/2)), so a quarter octave reads 1.2071 rather than 1.1892. Only a per-voice LFO 3
follows the key; a Mono one does not. Read from the instrument's pitch words at Keyfollow 0, 32, 64, 96 and 127 and
notes 36-72 (2026-12-02): the half-octave points fall within 0.3%, the quarter points show the straight line's +0.024
octave. The rate does not depend on the dial: the ratio is the same at rate 70, 94 and 110. It had been ignored, so
D015-style patches with Keyfollow 60 ran LFO 3 37% fast at note 48.
