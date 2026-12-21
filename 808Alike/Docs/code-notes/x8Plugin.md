# x8Plugin.c, x8Editor.c

The plug-in and its panel, on SynthLib's wrappers and drawn panel.

## 1. The panel

The drums left to right in the TR-808's panel order, each drum's own knobs first, then its Level and Pan, as the
signal goes; MASTER's Accent and Volume last. GLOBAL holds each drum's output and the plug-in's own settings.

## 2. Dials

Every dial has 256 steps. A drum's own knobs read 0 to 10, as the TR-808's panel marks them, and go to the circuit as
0..1 pot travel. Level and Volume are (step / 180) squared: 0 dB at 180, +6 dB at the top, off at 0; Pan reads L50 to
R50 with C at 128. Accent reads in per cent.

## 3. Outputs

Main, then a stereo pair per drum. OWN sends a drum to its pair in place of Main, after its Level and Pan and before
Volume and Headroom; with a host that does not read that pair the drum stays in Main.

## 4. Sample Sets

GLOBAL's Sample Sets, On by default, switches x8Engine.md §3 on; Help > The Panel explains it to the user.
