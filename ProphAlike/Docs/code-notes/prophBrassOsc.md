# prophBrassOsc.c

The Brass oscillator (OSC Set BRASS, OSC 1): the shared brass model, with what it needs worked out from the controls and
the pitch.

## §1 The model
`Shared/pzBrass.c` plays it (pzBrass notes): air and its noise at a lip, three sections, a bore of two delay lines that
cross over when the length jumps, a low-pass at its far end, and a bell. There is one path, in fixed point, for FIXED
and FLOAT alike.

## §2 The words
`proph_brass_osc_words()` computes, once a sub-block, the model's `tPzBrassWords`. Fractions are of 2^31; a 0..99 dial is
v/99, with 50 exactly a half. The model glides the length and smooths the pressure, the breath and the lip itself, so a
step between sub-blocks is not heard.

## §3 Length and tuning (the instrument's own laws, 2026-12-22)
The bore's pitch in 1/256 semitones is a table by instrument type and key (`kBorePitch`, 0-127): the bore overblows to
another partial in zones of a few keys. The length is the note's period times 2^((256 key - table) / 3072). The bore
filter's word is a type constant in octaves (d/99: 15/99, 15/99, 20/99, 0) and the lip filter's one in cycles a period
(92/99, 1, 98/99, 96/99), each 2 sin(pi M / period) as the word; type 1 reads its table a key low.

The length is chosen when a note starts and held while it plays. When it jumps by more than 8 % from the last note's,
the lines swap, so the new length plays from the other line while the old one fades; within a zone it glides on
the same line. The first note always flips.

## §3a Pressure bends the pitch
The length and both filters move with the pressure p, in whole 1/128 semitones, by tables of twelve octaves from key 0:
- types 0 and 1: (p - 0.7) x T(key);
- type 2: (lip - 0.8) x L(key), and above p = 0.6 2 (p - 0.6) x E(key), below it -(D + 4 p C(key) + 8 p^2 A(key));
- type 3: none.
The trims by key that stood here before were these curves taken at one pressure, which left softly blown programs out
of tune and up to 25 dB quiet.

## §4 Pressure
p = EG x EG Int/99 + LFO x Int/99 + Source x Int/99, clamped to 0..1, where the EG Int is itself modulated by its
own source. The Pressure EG selector is a modulation source number (0 Off, 1-4 EG1-EG4, 5 Pitch EG), checked one
value at a time against the instrument. The pressure is p; the lip's gain and the breath are p times a factor by
instrument type (§4a).

## §5 The other controls
The lip character is the dial. Bell Tone is 0.1 x the dial for the open bell, and a line from 0x02800000 to
0x0CCC0000 for the mute; Resonance is -1 + 0.96875 x the dial; Noise is 0x02900000 x the dial. The bell
type picks the bell filter's output: the high-pass for the open bell, the band-pass for the mute.

## §6 Between notes
A bore that starts from silence does not speak: below about 0.6 pressure it settles at rest, and it needs a blown
state to start from. Every program load gives it one: the length and tuning of key 69, breath 0x3445B242 and
pressure 0, played until the first note. The rest lip gain is the type's
times the Pressure EG where a load leaves it: its Start Level, less what Velocity Control takes at no velocity; an EG
that starts at 0 with no attack time stands at its Attack Level. After a note-off every pressure word goes to 0, and
what the bore keeps is enough for the next note, however long after. Nothing in the model hears the
key's gate: `proph_brass_osc_words()` is given it and leaves it.

The rest is the same for every voice, so there is one (`tProphBrassRest`), run for 8192 frames: four for each sample
played or slept from the moment a program arrives, and whatever is left when the first note comes. A voice becoming a
Brass copies it and then keeps its own state from note to note. Until 2026-12-22 each voice ran its own as it was
struck, which for a chord in a small block took more time than the block had.

## §7 Smooth Bending

The bender moves only the filters' tuning; the bore's length stays on the note (it is chosen as the note starts,
§3, and follows the unbent pitch). Smooth Bending moves the length and the filters together by `s` semitones
(voices notes §43) while the tables stay on the unbent key: on Trumpet the filter words moved exactly by 2^(s/12).
Against the reference under the bender and CC#16, in all three directions, the three words agree within 0.03
semitones.

## §4a The breath
The breath is p x max(0, a + b x max(0, key - from) / 127) / 4, with a 55, 75, 45, 24 (in 99ths), b 0, -80, -40, -15 (99ths) and
from 12, 12, 25, 12 by type. The lip's gain is p times 1, 1, 80/99 or 60/99. The words agree with the
instrument's within 3 cents and 0.1 dB on every Brass program tried (31).
