# tpStandIn

## 1. A drum
Made when the plug-in loads, on the samples' thread, from the dials in `tpStandInDrums.h`; no recording is kept or played. Up to five layers are
added: a strike of a drum machine, a body, partials, noise and an attack. The noise's seed is the sample's number, so a drum is the same every time.
The peak is set last.

The strikes are 808Alike's `tr808Circuit` and 909Alike's `tr909*`, compiled from their folders. A change there changes these drums.

## 2. A strike
One hit of an 808 or 909 voice at a few settings of its knobs (`kHits`), read faster or slower for pitch, with an extra fade and a tanh. It is
solved at 88.2 kHz. Setting a machine up is most of the work, so it is done once and copied, and a strike is kept, as several drums share it, until
`tpd_done()`. The 909's hats and cymbals are not used: they play a ROM, and there is none here. New entries in `kHits` go at the end; the drums
name them by place.

## 3. The body
A sine with two falls in pitch and two in level, then a tanh. Its phase at the start is a dial: a drum is often played with an oscillator, and
the first cycles must add to it as they should.

## 4. The partials
Up to ten sines, each with its note, level and time, under one fall in pitch.

## 5. The noise
Twelve bands, 0.7 octave apart, each with its own level and time and its own noise, so that they add up as energies. All have the same tail, so
much lower and so much longer, and the same bursts, which are a clap's hands.

## 6. The attack
A burst of noise in eight bands, over in a few milliseconds, and a click: one raised cosine, up or down. The burst has its own seed, as in so short a
time one noise is not as good as another.

## 7. The dials
Found by comparing with the sound a drum stands in for: its energy by band and moment, its first 25 ms by the millisecond, how much of each band is one tone,
and its lows as a waveform. A poor one is kept, as better than silence.

The level is set last, for loudness and not for peak. A stand-in is often spikier than the original, so a ceiling bends its peaks over: straight to
0.6 of it, then a tanh. Sounds that swell and stop are drums made the right way round and turned.

## 8. Whose is played
Files are read first; a number without one gets its stand-in, if there is one. A file found later by Look Again takes its place. The stand-in is
not freed, as a voice may be playing it. It is never shown under the original's name, `names.txt` or not.
