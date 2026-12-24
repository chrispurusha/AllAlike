# sn2Laws.c notes

## 1. Words
Every law gives whole steps of a 24-bit fraction, as the instrument's controls do, divided by full scale (2^23) here.
Rounding down is part of the law: at long times the steps are small and the loss is audible as a different time.

## 2. Octaves
Times run on an exponent in 1024ths of an octave, its value read straight between octaves rather than along the curve.

## 3. Envelope times
A dial's exponent rises by a fixed amount a step: 107 for Decay and Release; Attack 363 up to 12 then 107; Delay and
Sustain Time 336 up to 20 then 80. Sustain Time 127 holds for ever. Sustain Rate is the distance from the centre, twice
over, as a time of the same kind, rising or falling.

## 4. Time tracking
The key's distance from middle C times the tracking takes steps off the dials, Attack two thirds as many.

## 5. Glide
Exponential glide moves by a part of what is left and a small fixed step; linear by a step in proportion to the
interval, and never less than two 65536ths of a semitone.

## 6. LFO Soften
A smoothing by the dial, measured.

## 7. Velocity
The curve is ((v v >> 7) v) >> 7; the depth (64 none) tilts the envelope's level by it.

## 8. LFO delay and fade
The same kind of time as the glide's, steeper in its last 32 steps. A fade out runs four times as fast, downwards.

## 9. LFO sync
The speed for each setting at 120 beats a minute, from 1/64 triplet lengths up to many bars.

## 10. Unison
Each voice's cents off, spread evenly about the pitch.
