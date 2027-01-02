# rsDraw.c

## 1. One set of dials for eight pads
The controls name a pad's parameters by their place in it, and the panel's base is the pad shown. Those for all pads are in the same
sections, so their ids are moved back by the base each time it changes, and their steps and defaults are set for every base.

## 2. The picture
The sound as it will be played: morphed, tuned, spread, with Body and Noise. The noise is its average over the first 100 ms. Heights
are in dB below the loudest thing shown.

## 3. The lists
A flyout for each group. The item's `param` is the sound, or the kit.
