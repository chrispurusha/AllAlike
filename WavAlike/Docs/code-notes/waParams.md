# waParams.c

## 1. Values

Dials with a law we know read in its units (Hz, s, ms, ct); the others 0 to 10, as the panel's scales do. The
order of every list is the panel's, top to bottom and left to right, except the filter types and destinations, which
start at the panel's lowest left light.

A slot's parameters are `kSlotStride` apart. The first `kMorphed` are the knobs a morph can move, and the three morphs'
ranges follow the slot's own parameters in the same order. The delay's Amount is the one shared knob a morph moves.

## 2. Programs and dials

`waSound.c` turns a program into parameter values and back. Lists are in the panel's order here and in the instrument's own in
a program, so each has a map. Hz, seconds and cents come from the laws themselves (`wa_lfo_hertz` and its neighbours).
