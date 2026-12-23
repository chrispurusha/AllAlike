# vyFrontPanel.c - the PANEL page (2026-12-22)

SynthLib's `synthlibFrontPanel.md` has the parts, the display and the press; here is only this instrument's.

## 1. Layout
The keyboard version's panel (owner). The table's unit is one across the whole panel, the same both ways, and the panel
fills the page at its own 3.3:1, so there are no blanking plates; the wood of the front stands below it. The display is
drawn wider than the instrument's, to be readable. Every knob has the look of the Destination selectors (owner), at the
hardware's different sizes. Headphones and ENV. GATE have no counterpart and are dimmed.

## 2. The lamps
The one by RATE blinks at the LFO's rate, but with a phase of its own: the panel does not hear the voices. The mixer's is
the clip lamp. MIDI stays dark.

## 3. Controls that are not one parameter
The plug-in keeps an oscillator's pitch as semitones and detune. OCTAVE and FREQUENCY are worked out from it, and go back
into it, as the instrument's own controllers do (`vy_voyager_cc_out()`, `vy_voyager_cc()`; vyVoyager notes §13), so one
stays put while the other turns. 3 KB CONT goes the same way, which keeps the Frequency knob where it is.

The mixer has levels and no switches. A switch turned off sets the level to 0 and remembers it; the knob stays where it
was, can be turned while off, and the switch brings the level back. The memory goes when the level moves by any other way
or another preset is loaded, and is not saved. A channel at 0 with nothing remembered comes on at 100.

## 4. The display
PANEL shows the sound. -1 and +1 step through the presets, and ENTER opens the list of them. EDIT and MASTER open the
instrument's pages, in its order and with its names, less what a plug-in has no use for; MASTER ends with the plug-in's
own settings. There -1 and +1 turn the pages, ENTER goes into a page and out again, and inside CURSOR moves between its
values and -1 and +1 change the one marked. -1 and +1 repeat while held.

## 5. The touch surface
A drag plays it, as on the TOUCH page, and lets go on release. The size of the spot is A, which has no strip here: Shift
with a drag up or down sets it. `vyDraw.c` draws and plays it.
