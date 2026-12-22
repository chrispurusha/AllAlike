# tiVocoder.c - the vocoder

The input (the modulator) is heard in up to 32 narrow bands, and the level in each opens the same band of the carrier.

## 1. Vocoder Mode
Off; the oscillators; the oscillators with their notes held; noise; or the input itself, left, both or right.

## 2. The bands
The carrier's bands are laid evenly in pitch from centre + spread downwards, a spread of half a dial being the whole
range; the modulator's likewise from its own centre and spread, plus the offset - so the two can be laid crosswise. A band
either bank puts outside the range is left out. The filters are the voices' band-pass (tiFilter.md); a band's width grows
with the Q dial and the number of bands, and its gain with it.
The modulator is measured on every second sample, so its filters are tuned an octave up. The voices' filters correct their
tuning for the sample rate and these do not: the bands move with it, as on the reference. Past 50 kHz, where the instrument
does not go, whole octaves are taken out.

## 3. Levels
Every 64 samples each band's mean level, weighted by Spectral Balance (3 dB a step of a line across the bands, turning about
a low one), is followed: a peak that lets go at the Release's share a block, a smoothed level moving to it at the Attack's.
The carrier's gain ramps to it over the next block, and stops at a half.

## 4. Silence
When the modulator has been silent for 3750 blocks (5 s at 48 kHz) nothing is heard, the balance's direct share included.

## 5. Checks (2026-12-22)
Against the reference with the same noise and tones, octave by octave from 100 Hz to 12.8 kHz: within 0.2 dB with the
defaults, spread, Q, offset, balance, spectral balance, attack and release moved one at a time; 0.8 dB at 8 bands, and up
to 1 dB in the band at 6.4 kHz. Above 12.8 kHz ours is 8 dB quieter, 20 dB below the rest.
