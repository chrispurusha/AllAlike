# osDrum.c / osDrum.h

## 1. What a drum voice is
The bass drums of 808Alike and 909Alike, rendered once into a sample which the layer then plays like any other. The
circuits are those plug-ins' own sources (`808Alike/src/tr808Circuit.c`, `909Alike/src/tr909Circuit.c` and the four
files it includes), compiled in from beside this folder: what is corrected there is corrected here. Their notes say
how each drum works. Only the bass drum is built and stepped (`tr808c_init_bass()`, `tr909c_init_bass()`). With the
dials at their defaults OneShot's kick is the parent's, within 0.0005 of a peak of 1.2 to 1.4, times `KICK_GAIN`.
Until 2026-12-23 the 808 kick was an older simulation of OneShot's own.

## 2. The strike
The 808's trigger is 4 V at Accent 0 and 14 V at Accent 100%, 808Alike's range. The 909's is in §9.

## 3. Rate
The circuit runs at the smallest whole multiple of the host's rate that reaches 88.2 kHz, then comes down through a
windowed sinc cutting at 0.45 of the host's rate.

## 4. The 808's Freq
Freq names the pitch the drum settles at, 32 to 63 Hz; the board's own values give 49.4 Hz. It is 808Alike's Tune dial
in Hz: that dial scales C41 and C42 together, so the ring keeps its number of cycles. The parts of §8 move the pitch
as well and Freq then scales what they give; `settled_hz()` is that pitch.

## 5. Length
The render is given 0.5 s plus up to 3.5 s more with Decay, longer in proportion for parts above the board's values,
6 s at most. It is cut where it has fallen 80 dB below its peak, with a 10 ms fade. Some part values make the 808's
network oscillate for good (C41 or R167 well up, C42 well down), as the circuit would: that sample is the whole
length, faded at its end, and the layer's envelope shapes it.

## 6. The 808's Sweep and Time
The drum's falling pitch is its own, from the transistor across R165. Sweep and Time change it, as percentages of what
it does: 100% leaves the circuit alone. Otherwise the drum is rendered twice. The first pass is the circuit as it is,
whose zero crossings give the pitch over time as a ratio to the settled pitch (`drop_read()`). The second moves C41
and C42 every half millisecond so that the excess over the settled pitch becomes Sweep times what it was, on a clock
Time times as slow. Sweep 0% holds the pitch steady.

## 7. Decay and Tone
Both pots are the circuit's, tapers included.

## 8. Gain and the CIRCUIT section
Gain is SynthLib's `fxVoiceDrive` into the parents' ceiling of 2.0, at the circuit's rate and before the layer's Level:
0 dB at the middle, off at the bottom. The CIRCUIT section holds the parts the parent plug-in's CIRCUIT tab has for
its bass drum, each from a quarter to four times the board's value: C41, C42, R167 and R166 in the 808. BOARD is lit
while all four are at the board's values, and a click puts them back there.

## 9. The 909 kick
Its original dials are Tune, Attack and Decay, and its parts C14 and R59 (the oscillator's integrator), C9 (the
sweep's envelope) and C8 (the level's). Accent, Decay, Level and Gain are the 808's parameters serving both; Tune and
Attack are its own. Freq, Tone, Sweep and Time belong to the 808 and are not on its page. Accent 0 is a normal step,
code 21 of the accent DAC, and 100% the top code, 63. Every render starts from the circuit's own power-on, so the
noise in the click and the oscillator's start are the same each time.

## 10. Velocity
As 808Alike and 909Alike have it: velocity 100 is a normal step, below it the trigger falls in proportion, and
above it the accent comes in, whole at 127. `os_drum_force()` gives a strike over the whole one, for a level.

## 11. Variations
The 909's noise generator runs on between hits, so each hit catches it somewhere else. A variation runs the circuit on
for a while before the hit. The 808's kick has no noise and repeats exactly, so it has none.
