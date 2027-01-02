# rsLearn.c

## 1. What is taken
The recording at 48 kHz, from just before it begins to where it is over, at one level. Two sides are kept; the modes are looked
for in their middle.

## 2. The order
The glide, then the modes, then what is left as noise, then the whole played by the real voice and corrected.

## 3. The glide
A falling pitch smears every mode, so it is taken out first: time is warped until the strongest mode stands still. The first guess
is from the crossings of zero, in what is below 500 Hz and then below 2500, as a straight line against exp(-t/ms). Others from a grid
are tried, and the one that lets a single mode take the most is improved by small steps. Once there are several modes the same is
done with all of them.

Over more than an octave and a half, a mode's pitch has to be right to a part in a thousand or it is cycles out at the start, so
there it is found by how much it takes, not by its phase (`LONG_GLIDE`).

Where no such curve fits, the strongest low mode is followed from moment to moment and its own pitch and level are the curves.

The test learns our own sounds again. Two of the 116 come back more than 2.7 dB further off than the same sound struck twice: Hard
Kick, 5.0 (six modes falling 40 semitones), and Dead Tom, 3.1. The test allows two in any one part, and 7 dB.

## 4. The modes
Peaks of the spectrum, over what is round them. Each is brought down to 0 Hz and smoothed; the slope of its log is its fall. One is
kept if it is steady (noise wavers) and outlasts the noise round it. All are then solved for together, by least squares, and each
fitted again with the others taken away. If the attack is not at once, the one that lets them take the most is used.

Where the modes come to little of the whole, the sound is noise, and only those that stand clear stay.

## 5. The noise
What is left, band by band and moment by moment.

## 6. Put right
The model is played by the real voice and the table corrected by the difference, `PASSES` times. Bands overlap, so this finds what
a calculation would not.

## 7. Four ways
With the pitch followed or not, and with an attack or not. Each is scored by §8 and the closest is kept. Leaving everything to the
noise can score well and sounds wrong, so it costs up to `RINGING` dB.

## 8. How far off
The average difference in dB over every band and moment within hearing of the loudest. It is the figure on the panel.
