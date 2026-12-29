# Placeholder code notes

The numbered notes for the source of the same name. A section with nothing particular to this plug-in says so.

The knob style: Controls > Classic Look / Shaded Look picks how SynthLib's `render_dial()` and `draw_button()` draw the panel's
dials and buttons (`set_dial_style()`, SynthLib `utilsGraphics.h` notes §15). Shaded is the default when nothing is saved (owner, 2026-12-10); Classic is the flat dial. Saved as
`knobStyle` (0 Classic, 1 Shaded) and applied when the settings are read, as in every Alike.
