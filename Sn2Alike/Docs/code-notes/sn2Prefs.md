# sn2Prefs.c - the plug-in's preferences

Sn2Alike's own settings file (SynthLib's prefs, under the name "Sn2Alike"): the dial drag mode, restored once per
process.

The knob style: Controls > Classic Look / Shaded Look picks how SynthLib's `render_dial()` and `draw_button()` draw the panel's
dials and buttons (`set_dial_style()`, SynthLib `utilsGraphics.h` notes §15). Shaded is the default when nothing is saved (owner, 2026-12-10); Classic is the flat dial. Saved as
`knobStyle` (0 Classic, 1 Shaded) and applied when the settings are read, as in every Alike.
