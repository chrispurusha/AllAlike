# rsSounds.c

## 1. Recipes
A sound is a row: which ratios its modes have, how many, the lowest, how long and how damped, how bright; a glide; and a noise with
its edges, slope, click, rise, length and strokes. The ratios are those of an ideal head, a head tuned by its air, a free bar, a
block and a bell. Everything random comes from the sound's name, so the order of the table can change.

## 2. Clouds
Cymbals and jingles have no such ratios: their modes are spread at random, evenly in octaves.

## 3. Levels
Each is brought to its group's peak (`kPeak`), so that a hi-hat in a kit is not as loud as its kick.

## 4. Kits
Eight pads: sound A, sound B if there is one, tune, pan, choke. The first kit is what a new copy opens with, and its pans and chokes
are the parameters' defaults (rsParams §1).
