# Placeholder code notes

This file is reserved for numbered implementation notes. The inherited code in this area is temporary scaffold and has not been validated against the Korg Prophecy. Do not treat its algorithms, parameter laws or patch handling as instrument findings.

The knob style: Controls > Classic Knobs / Shaded Knobs picks how SynthLib's `render_dial()` draws the panel's
dials (`set_dial_style()`, SynthLib `utilsGraphics.h` notes §15). Shaded is the default when nothing is saved (owner, 2026-12-10); Classic is the flat dial. Saved as
`knobStyle` (0 Classic, 1 Shaded) and applied when the settings are read, as in every Alike.
