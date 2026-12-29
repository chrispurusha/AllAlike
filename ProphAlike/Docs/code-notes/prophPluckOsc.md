# prophPluckOsc.c / .h notes

The Pluck oscillator (OSC Set PLUCK, OSC 1): the shared string (pzPluck notes) with this instrument's push and controls,
fitted to a Prophecy.

## §1 The model
`Shared/pzPluck.c` holds the string, its filters and its output, a sample at a time at the host's rate; this file works out
its settings and shapes the push that plucks it.

## §2 The settings
A dial is v / 99, 50 exactly a half. Attack Level and the Noise Fc go by their square, Edge and Release by their cube and Decay
eases into its top. Curve Down's slope goes by its square.

## §3 Notes and lengths
A voice struck again while it sounds keeps its string, and the new push is added to what rings. A voice from silence starts with an empty
string, where the instrument's keeps what rang before: a string that never dies (Release 99) makes a program's level there depend on the
one before it.

The string holds the note's period less what its filters take (pzPluck notes §5), three samples of the loop's own and
`stiff_trim()`, which keeps a very stiff string in tune. String Position splits it: 0 strikes the middle, 99 close to an end. The
period stops at 5870 samples, a little below 8 Hz; lower keys play that.

## §4 The push
It climbs by the Up slope to the top and falls by the Down slope to nothing, once for each key struck; letting go ends
it. Its edge is rounded, and the noise is added to its level.

A Velocity Control takes its dial down at soft keys when positive and at hard ones when negative. It goes by the velocity's cube,
and for the Position by its sixth power.

## §5 The Keyboard Tracks
Loss and Inharmonicity follow the sounding pitch, an octave transposition included, about key 88. Decay and Release follow the
key played, about key 64, and are taken as the key goes down and as it is let go.

## §10 A slurred key
A key slurred onto a held one strikes nothing, so the string keeps the Decay of the key that did, until the note-off brings the Release of
the key sounding then.

## §11 Held a tick
The settings are worked out once per control tick, about 4 ms, and held until the next, as on the instrument. The envelopes that move Position and Loss are read
where the tick ends.
