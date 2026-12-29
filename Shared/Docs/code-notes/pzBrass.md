# pzBrass.c / .h notes

The brass instrument both products share: breath through a pair of lips into a bore with three joints, and a bell. The
lengths, tunings and types are each product's own.

## §1 The breath
A steady breath plus noise weighed by the pressure. The pressure eases over 43 ms and the other controls over 5 ms.

## §2 The lips
The air at the lips is the breath and the wave coming back. The lips are a two-pole filter, tuned near the note, that this
air pushes; how far they move, bent a little and driven into its limits, opens and shuts them about half way. What gets past is
the air times the opening. `lip` is the panel's lip character, how hard they move.

## §3 The joints
Three places where the bore widens. At each, a share of the difference between the wave going out and the one
coming back crosses over.

## §4 The bore
A delay line of the note's length, then a two-pole low-pass at its far end, a share of which comes back. There are two lines:
when a new note asks for another partial of the tube, `pz_brass_other_line()` starts the other one at the new length and the
old one fades out over about a millisecond. Within one partial the length glides.

## §5 The bell
A two-pole filter on the bore's end: its high-pass is the open bell, its band-pass the mute.
