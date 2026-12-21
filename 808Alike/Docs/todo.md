# 808Alike - to do

- Hear the plug-in in a host (built 2026-12-21: every voice, level, pan, own outputs, Accent, Sample Sets): levels against each other, the velocity law, Accent's range
- A step sequencer
- Factory kits and patterns of our own
- Cost: live, a busy pattern takes about 29 % of a core at 96 kHz internal; with Sample Sets (built 2026-12-21) 3 %. Other levers: the metal voices' parts at a lower rate, a cheaper solve of the swing VCAs
- Hear every voice against a real TR-808 if one is to hand
- Clap: check for the trapezoidal rule's diode overshoot after a trigger edge (2026-12-21: the 909 clap's C59 charged to 8.2 V in place of 6.5 V until it ran 3 samples of backward Euler after each edge, `909Alike/Docs/code-notes/tr909RimClap.md`); compare a 768 kHz solve
- Help (owner 2026-12-21): Help > The Panel is built; a fuller user's guide (presets, the sequencer, outputs) with one layout across the four x0x plug-ins
- The CB v127 hit measured shorter to -60 dB than v100 (390 against 747 ms): check the cowbell's accent path
- Drop-in x0x samples at any format (owner 2026-12-21): read WAV/AIFF at 8/16/24/32-bit integer and 32/64-bit float, mono or stereo, any rate (22.05-192 kHz), and convert once on load to the engine's 96 kHz float (OneShot's loader and resampler as the model); for the 909's hats and cymbals, a sample meant for the D/A goes through it as 6-bit codes, while a finished hit (a recording of a machine) plays as it is
