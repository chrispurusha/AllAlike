# x9Metal.c, x9MetalDials.h

Hats and cymbals of our own (2026-12-30), for the sample memories a user has no samples for. Called stand-ins, as TempestAlike's are.
Made when the plug-in first loads, from dials; no recording is kept or played, and none is in the repo. They are 6-bit codes in the memories'
places, so everything after them, the D/A, envelope, VCA, filters, Tune, Decay and Accent, is the circuit's (tr909Metal.md).

## 1. The sound
A cymbal is a thin plate, and a plate's modes are evenly spread in pitch: one every c h / (sqrt(3) A) Hz, for bronze's 3400 m/s, its thickness h and
area A. That is 14 to 26 Hz here, so 1200 to 1500 modes a drum from 150 Hz up. A few dozen sines alone ring like bells; this many sound like metal.
The hats are two plates, 1.0 and 1.3 mm, whose modes lie between one another. Each mode's place is the even one shifted by chance, near neighbours kept
apart, and its level is by chance, as where the stick falls decides it. `stray` lets their phases wander, which fills the gaps between them: under the
tones that stand out, a cymbal is a continuous hiss.

Among them stand up to 240 tones, at pitches of their own and steady. Each belongs to the band it lies in and shares that band's level over time, so the
attack is one attack. (First made with envelopes of their own, they pulled against the bands and made every drum worse.)

The wash of a real cymbal dies first and leaves its ringing, so each band's hiss falls at a rate of its own (`hiss`) under its tones.

All are summed with one complex turn each, eight at a time: the four take under 100 ms together on an M4.

## 2. The dials
`tX9Metal`, one a drum: the level of 24 bands at 16 moments, straight in dB between them, the first eight inside 15 ms; the tones, each with its pitch, its
level over the rest of its band and its time; `hiss`; `stray`; and `seed` and `start`, the draws of the modes and of the tones' phases, as in the
first milliseconds one draw is not as good as another.

They were found by comparing with the sounds they stand in for: the energy by band and moment, by twelfth of an octave, the attack by the
millisecond, how each band flutters, and how far its strongest lines stand out and how much of it they hold. The waveform is not the original's and is not meant to be.
The table is generated; the plates' sizes, the bands and the moments are part of what it was found with, so a change to them asks for new dials.

**The first version** (same day) had 18 bands, 8 moments and, on the crash, no tones and much stray; the owner heard the crash as smeared. Its score had
only energy by band and moment, which cannot hear that.

**The second** (the same day, released in 1.8.0) had 160 tones at the right pitches but the wrong strengths, and hiss that never fell: other tones led than in the
originals, and the owner heard the tuning as wrong. Now each tone's level and time are set one by one, by what stands out early, in the middle and late, and what
stands out in ours alone counts against it. The error over the 40 strongest is down to 33-48 % of what it was. The closed hat has 100: in a tenth of a second
more of them only pile up at the bottom.

## 3. Level
Six bits hold 36 dB, so a sample stays loud for its whole length and the board's envelope makes the decay. Peaks past 0.75 of full scale bend over,
and the last 64 codes fade. The closed hat sounds from its first code, where the envelope is still at full gain, so its dials are half a dB lower than they were found.

## 4. Through the circuits
Every knob at half travel, a normal hit, generated less originals: level within 0.5 dB over the first 200 ms; the time to -20 dB within 5 ms on the closed hat,
14 on the open, 33 on the crash, 23 on the ride. Under 250 Hz, where there is little, they are 1 to 3 dB up.
