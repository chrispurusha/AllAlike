# prophBrassOsc.c

The Brass oscillator (OSC Set BRASS, OSC 1): the shared brass model with this instrument's types, tuning and controls,
fitted to a Prophecy.

## §1 The model
`Shared/pzBrass.c` plays it (pzBrass notes), at the host's rate with Anti-alias on or off.

## §2 The settings
`proph_brass_osc_set()` works out once a sub-block what the model is asked for. The model eases every control itself, so a step between sub-blocks
is not heard.

## §3 Length and tuning
A brass tube sounds the partial nearest the lips' pitch, so the bore is not simply as long as the note: `kBore` gives, by zones of a
few keys, how many of the note's periods it holds, less an end of so many samples. The lips and the
bore's low-pass stand at a share of the note's own pitch, by type.

The number of periods is chosen when a note starts and held while it plays. When it is more than 8 % off the last note's, the
model takes its other line (pzBrass notes §4); within a zone the length glides on the same one.

## §3a Pressure bends the pitch
The length and both filters move together with the pressure p, by curves over the keyboard, an octave a point:
- types 0 and 1: (p - 0.7) times the curve;
- type 2: the lip character's own curve times (lip - 0.8), and with the pressure a parabola up to 0.6, where it speaks, and a
  line from there up;
- type 3: none.

## §4 Pressure
p = EG x EG Int/99 + LFO x Int/99 + Source x Int/99, clamped to 0..1, where the EG Int is itself modulated by its
own source. The Pressure EG selector is a modulation source number (0 Off, 1-4 EG1-EG4, 5 Pitch EG), checked one
value at a time against the instrument. The pressure is p; the lip's gain and the breath are p times a factor by
instrument type (§4a).

## §5 The other controls
The lip character is the dial. Bell Tone is the open bell's pitch in proportion to the dial, and for the mute a line from a low pitch to a
middling one. Resonance takes all but 3 % of the bell's damping away. Noise is a share of the pressure. The bell type picks
the bell filter's output: the high-pass for the open bell, the band-pass for the mute.

## §6 Between notes
A bore that starts from silence does not speak: below about 0.6 pressure it settles at rest, and it needs a blown
state to start from. Every program load gives it one: a steady breath at the length and tuning of key 69,
played until the first note. The rest lip gain is the type's
times the Pressure EG where a load leaves it: its Start Level, less what Velocity Control takes at no velocity; an EG
that starts at 0 with no attack time stands at its Attack Level. After a note-off the pressure goes to 0, and
what the bore keeps is enough for the next note, however long after.

The rest is the same for every voice, so there is one (`tProphBrassRest`), run for 8192 frames: four for each sample
played or slept from the moment a program arrives, and whatever is left when the first note comes. A voice becoming a
Brass copies it and then keeps its own state from note to note. Until 2026-12-22 each voice ran its own as it was
struck, which for a chord in a small block took more time than the block had.

## §7 Smooth Bending

The bender moves only the filters' tuning; the bore's length stays on the note (it is chosen as the note starts,
§3, and follows the unbent pitch). Smooth Bending moves the length and the filters together by `s` semitones
(voices notes §43) while the curves stay on the unbent key.

## §4a The breath
A type has a breath at full pressure, and what it loses over the keyboard from a key of its own up. The lips' gain is the
pressure times the type's.
