# Placeholder code notes

The numbered notes for the source of the same name. A section with nothing particular to this plug-in says so.

The knob style: Controls > Shaded Look / Shaded Look + Skirts picks how SynthLib's `render_dial()` and `draw_button()` draw the panel's
dials and buttons (`set_dial_look()`, SynthLib `utilsGraphics.h` notes §15). Shaded is the default when nothing is saved (owner, 2026-12-10). Saved as
`knobStyle` (1 Shaded, 2 Shaded + Skirts; 0, the old flat Classic, opens as Shaded) and applied when the settings are read, as in every Alike.
