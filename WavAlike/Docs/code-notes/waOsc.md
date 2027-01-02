# waOsc.c

## 1. Waves with corners

A pulse, saw or triangle is drawn with its corners rounded over a fixed time rather than sharp, which keeps most of the
aliasing away. Shape moves the pulse's width, adds a second saw against the first, or sharpens the triangle.

## 2. Sync

A second phase runs faster by Shape, up to five octaves, and is started again by the note's own. Near the restart the two
waves are crossed over, so that there is a short slope and not a step.

## 3. Operators

One sine with itself, two, or three in a row. An operator heard by another is turned down the faster it runs. What one
hears of itself is the mean of its last two readings at about 48 kHz, whatever the rate, so that it sounds the same there.

## 4. Wavetables and recordings

A table is read from the cycle that fits the pitch. A recording is read through 8 taps; with the chorus on, a stereo
recording plays its own sides, and without it the left alone.

## 5. Noise, and the sums of harmonics

Three noises: low, in a band, and metallic (six pulses). Two sums of sines, odd harmonics or all, given by a closed form.
