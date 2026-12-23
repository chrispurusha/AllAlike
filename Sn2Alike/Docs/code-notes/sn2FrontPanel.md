# sn2FrontPanel.c - the PANEL page (2026-12-22)

SynthLib's `synthlibFrontPanel.md` has the parts, the display and the press; here is only this instrument's.

## 1. Layout
The rack version. The table's unit is one across the whole instrument, measured the same both ways; so are the
two scales: the rack's own 3.3:1 between its ears (3U, 133 mm high), with blanking plates above and below. The round buttons light
themselves. The Vocoder, inputs, performance and part controls are drawn dimmed.

## 2. What the lit buttons choose
SEMI, CENTS and LEVEL act on the lit oscillator (or ring modulator, or noise). LEVEL is the level, width, sync or hardness
the "to" button names, and MOD the depth of the lit "from" source to it. FREQ and RESO are the depths of the lit filter
modulation source. The envelope knobs act on the lit envelope, the LFO's on the lit LFO. What does not exist (noise has no
pitch) leaves the knob idle. MULTI is one bit of Envs Trig, for the lit envelope.

## 3. SPECIAL
The oscillator's and the filter's SPECIAL choose the waves and types with no button of their own: the first press takes
the first of them, the next go round the rest, and the display says which.

## 4. The menus
The instrument's pages, two parameters each, in its order and with its names, less everything a plug-in has no use for:
MIDI routing, outputs, parts, the inputs and the vocoder. OSCILLATORS and LFOS follow the lit oscillator and LFO.
GLOBAL holds the plug-in's own settings, and MIDI and POLYPHONY the ones that belong there.
