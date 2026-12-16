# prophDraw.c notes

Since 2026-12-13 the page tabs, the sections of dials, list buttons and Off/On buttons, the envelope drawings, the
value menus, double-click reset, Shift-drag, the one-to-one gold, the Link button's amber, the Controls menu and the
dial-mode and look prefs are SynthLib's table-driven panel, `synthlibPanelUi` (its notes:
`SynthLib/Docs/code-notes/synthlibPanelUi.md`, §9-13 for the pages, envelopes, text hooks, gold and long lists).
What stays in `prophDraw.c` is ProphAlike's own part, given to the panel as hooks: the CLIP light, the meters and
oscilloscope, the patch bar with its name field and presets, the hardware read, and the Link button's reason. The
sections below that describe the dials, tabs and envelopes now describe SynthLib's code; their numbers are kept
because the code still points at some of them.

This source is temporary scaffold inherited from an AllAlike instrument template. The sections below preserve its code-comment references only; its behaviour has not been measured against or validated on the Korg Prophecy. Replace each section with Prophecy-specific findings as the corresponding code is implemented.

## §1

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §2

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §3

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §4

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §5

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §6

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §7

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §8

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §9

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §10

The sound's name, edited in place: a click starts it, Return or a click elsewhere keeps it, Escape drops it;
either case, up to the Single's 16 characters. The name goes to a file at the next save. The field itself is SynthLib's `synthlibNameField` (since 2026-12-15, one copy for every product), and File > Rename
Patch... starts the same edit, for a host where the panel is awkward to click into.

## §11

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §12

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §13

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §14

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §15

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §16

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §17 Envelope drawings (2026-12-12)
A section given an envelope (its `envelope` field in prophParams.c) gains `ENV_COLUMNS` columns at its start for
SynthLib's envelope view (its notes), and its dials move along. The amp EG as the instrument has it: Start (a point of its own, its level only), Attack to A.Level, Decay to Break, Slope to Sustain, Release, straight segments in `proph_eg_shape`'s times. Its dials have 99 steps, so a drag snaps to those. A press on a point grabs it before any dial,
the pointer stays visible (`proph_draw_keeps_pointer`) and the point follows it, snapping to the dial's steps; one drag
can move two parameters (time and level), so an edit carries a second (`paramId2`). The design, and what is still to
draw, are in `AllAlike/Docs/envelope-editor-design.md`.

## §18 The meters and the oscilloscope (2026-12-12)

At the top right, beside the patch name: a one-cycle oscilloscope of the voices before the effects, a meter of the
same, then the output's left and right meters (where the voices and output are one tap, as in Pulse2Alike, the
voices meter is left out and the rest move right). Drawn every frame from the plug-in's taps, which the panel sync
hands over; nothing is drawn until it has. The drawing is SynthLib's meterView.c; its notes give the law.

## §19 An 860 x 560 canvas (2026-12-15)

Fourteen controls a row, as OneShot and UltraAlike, and four rows under the tabs, as Nl3Alike and Sn2Alike: the
Prophecy's sections are long (a Pluck oscillator has 27 parameters), and narrower rows split them into short
pieces that read as separate sections.
