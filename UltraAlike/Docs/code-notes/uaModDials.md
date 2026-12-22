# uaModDials - notes

## 1. The dial set
A bank voice's modulation as the FILTER, ENV, LFO and CORDS pages show it (2026-12-13): the filter's type, frequency
and Q, the filter and auxiliary envelopes' six rates and levels, both LFOs (rate, shape, delay, variation, sync), the
two lags, and the 18 cords' source, destination and amount. Lists are held as indices into the names (§2). `set` is
false until a preset's values have been put on the dials (uaPlugin §24); until then the voices play the bank as
stored, whatever the dials say.

## 2. The lists
E-mu's own numbers and names, for what UltraAlike plays: its filter types (all since 2026-12-22), the 16 LFO shapes and Random, the
cord sources and destinations the voices model (uaBankVoice §17, §20). Each ends in Other, which is how a bank's value
outside the list is shown; Other chosen on a dial leaves every voice its own.

## 3. Applying the dials
As the AMP ENVELOPE dials (uaBankVoice §6): the reference is the preset's first voice, and each voice gets every
dial's movement from it - a number step for step, clamped to its range (a cord amount 1.27 bank units a percent), a
list replaced by the dial's choice once it differs from the reference. An unmoved dial leaves every voice exactly as
stored (checked: renders identical with the dials applied and ignored).

## 4. A voice with no filter
A zone holding no filter (a loose sample, SFZ, Emulator X) shows Type 4-Pole LP, Freq 255 and Q 0 - fully open - so
the dials start where such a sample sounds unfiltered; `ua_mod_dials_filter_type` gives the type a Type dial names,
0xFF for Other (uaBankVoice notes §26).

Likewise a zone with no filter or auxiliary envelope of its own (a loose sample; an SFZ, whose envelopes are in seconds)
shows each at rest - every rate and level 0 - and applying the dials gives it an empty one to fill, so the ENV page
acts on any source (owner, 2026-12-13: every modulation dial should work whatever the source holds). An empty
envelope's output is 0, as an absent one's was. LFOs, lags and cords never needed the source to hold them.

## 5. The morph settings and the voice's start (2026-12-22)
The six morph settings (uaFilter §9), chorus, sample start and glide are dials as the others are. A voice with no filter
shows its morph settings at 64, flat.
