# rsModel.c

## 1. What a model is
Up to 64 modes (pitch in Hz, level, time to fall 60 dB, phase, balance) and a table of noise in dB, `RS_BANDS` bands by `RS_POINTS`
moments. Plain floats and a name, so a saved sound is the structure's fields in order, checked by `rs_model_sound` on reading.

## 2. Span
The first moments are close together, up to 100 ms, where a hit does most of what it does. Those after are stretched by `span`, so
that a click and a five second cymbal use the same table. `rs_point_ms` gives a point's time.

## 3. Morphing
Modes are paired in order of pitch; a pair slides in pitch and in the log of its level and length. One with no partner fades. The
noise goes band by band in dB, each side read at the same time in ms, as their spans may differ.

## 4. The bend
Semitones above where the modes end, at each moment, for all of them together. `rs_glide` fills it from a size and a time.

## 5. The attack
Most hits speak at once. Some, a soft beater or a tambourine, take a few ms, and `attack` is how long the modes take to come in.
