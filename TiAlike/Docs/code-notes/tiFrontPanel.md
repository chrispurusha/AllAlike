# tiFrontPanel.c - the PANEL page (2026-12-22)

SynthLib's `synthlibFrontPanel.md` has the parts, the display and the press; here is only this instrument's.

## 1. Layout
The desktop version, at its own 2.5:1 (470 x 188 mm), with blanking plates above and below. The table is taller than
that, so `scaleY` is 0.788. The red legends are what SHIFT makes of a control.

## 2. What the chosen parts make of a control
SELECT and the lamps choose the oscillator, filter, LFO, matrix slot and effects that the shared knobs act on. WAVE SEL/PW
is the wave until Shape passes the middle, where it becomes the pulse width, as the oscillator itself does. The effects'
knobs turn what the lit effect has at that place, and are idle where it has nothing.

## 3. LFO select, and the arrows
The first press of an LFO's SELECT takes that LFO; each further one moves on to its next destination, whose amount the
display shows. The arrows are the display's pages while a menu is open, else the banks; - and + are the value turned last,
else the program.

## 4. The menus
Each EDIT opens the pages of its own section, three parameters each, in the instrument's order and with its names, for the
chosen oscillator, LFO, slot or effect. The parts all oscillators share (sub, noise, ring modulator, saturation) end each
oscillator's menu. EDIT by the display has the sound's common settings, unison, punch, velocity and envelopes 3 and 4;
CONFIG the plug-in's own settings. MIDI, multis, categories, the soft knobs and surround are left out.
