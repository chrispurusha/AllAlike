# 808Alike - to do

- Hear the plug-in in a host (built 2026-12-21: every voice, level, pan, own outputs, Accent, Sample Sets): levels against each other, the velocity law, Accent's range
- Hear the sequencer in a host (built 2026-12-21; offline check: every hit on its sample at 44.1-192 kHz, loops, jumps): Sync with the transport, START/STOP, keys 12-19/22/23, DRAG MIDI into a track
- Randomizer roles (SynthLib drumRand.c's kRoles): tune by ear - how many hits Density 50 gives each drum, the clap's and rim's places, the toms' fills
- Decide the sequencer's defaults: Accent 100 %, Flam 20 ms, soft 64, accent law (SynthLib drumSeq.c.md §5)
- Factory kits and patterns of our own (the preset lists are built, empty)
- Cost: live, a busy pattern takes about 29 % of a core at 96 kHz internal; with Sample Sets (built 2026-12-21) 3 %. Other levers: the metal voices' parts at a lower rate, a cheaper solve of the swing VCAs
- Hear every voice against a real TR-808 if one is to hand
- Clap: check for the trapezoidal rule's diode overshoot after a trigger edge (2026-12-21: the 909 clap's C59 charged to 8.2 V in place of 6.5 V until it ran 3 samples of backward Euler after each edge, `909Alike/Docs/code-notes/tr909RimClap.md`); compare a 768 kHz solve
- Help (owner 2026-12-21): Help > The Panel is built; a fuller user's guide (presets, the sequencer, outputs) with one layout across the four x0x plug-ins
- The CB v127 hit measured shorter to -60 dB than v100 (390 against 747 ms): check the cowbell's accent path
- Drop-in x0x samples at any format (owner 2026-12-21): read WAV/AIFF at 8/16/24/32-bit integer and 32/64-bit float, mono or stereo, any rate (22.05-192 kHz), and convert once on load to the engine's 96 kHz float (OneShot's loader and resampler as the model); for the 909's hats and cymbals, a sample meant for the D/A goes through it as 6-bit codes, while a finished hit (a recording of a machine) plays as it is
- Tune extras (varispeed): the shared noise is held for a faster voice's extra samples (x8Engine.md §6); hear whether the snare's and hats' noise changes colour at +12 st
- Decay x4 on the low tom: 3.7 times as long (0.41 to 1.50 s) and louder than its length explains (rms over 4 s 0.037 to 0.256): the T's higher Q; decide whether to trim
- The circuit has Decay for the rim shot and clap too (tr808c_decay): add them as extras if wanted
- Hear the CIRCUIT tab's BOARD buttons and the snare's board flip in a host (built 2026-12-21; auhost shows them, clicks not yet tried)
- Hear CB Tune (built 2026-12-21; offline: +12 st doubles the zero crossings, 345 to 670 in 0.2 s, and halves the length)
- Hear Gain in a host (built 2026-12-21, x8Plugin.md §13; offline: at its middle a normal hit changes only by the anti-alias top cut below; its top drives every drum into the ceiling): the ceiling (2.0 in voice units, full scale at the default mix) against the drive's suggested 0.175, which flattens normal hits at the middle
- Gain's anti-alias form cuts the top at the middle too (-1.4 dB at 15-20 kHz, x8Engine.md §7): decide whether SynthLib's fxVoiceDrive should pass the straight part untouched, or the anti-alias go off here; a GLOBAL Anti-alias switch if wanted

- Changing kit (preset or defaults) sometimes glitches audibly (owner, 2026-12-21); check whether other kits do too.
