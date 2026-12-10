# nl3Prefs.c - the plug-in's preferences

Nl3Alike's own settings file (SynthLib's prefs, under the name "Nl3Alike"): the dial drag mode, restored once per
process.

The knob style: Controls > Classic Knobs / Shaded Knobs picks how SynthLib's `render_dial()` draws the panel's
dials (`set_dial_style()`, SynthLib `utilsGraphics.h` notes §15). Shaded is the default when nothing is saved (owner, 2026-12-10); Classic is the flat dial. Saved as
`knobStyle` (0 Classic, 1 Shaded) and applied when the settings are read, as in every Alike.
