# 303Alike - to do

- Factory sounds and patterns of our own (both preset lists open empty)
- Hear the voice against a real TB-303 if one is to hand: the slide's time, the accent's sweep, the resonance at the top of its travel
- Help (owner 2026-12-21): the panel's Help menu has Playing, The Panel, Condition, The Effects, The Sequencer and The Randomizer; still to come, a user's guide: each control, presets, the sequencer; shared layout across 101Alike, 303Alike, 808Alike and 909Alike
- Anti-alias switch (every Alike's standing order): Off would run the voice at the host's rate with no latency; check the voice at 44.1/48 kHz first
- Accent threshold: velocity 100 fixed (a303Plugin.md §2); a setting if anyone asks
- Hear the plug-in in a host: slide by overlapping notes, accents by velocity, Soft Attack, the output level
- Hear the sequencer in a host: slide and accent through the voice, swing, Ping-pong and Random, Keys Transpose, control keys, a loop wrapping, DRAG MIDI into a track
- Sequencer: sliding at the host loop's wrap (the gate drops there by design, SynthLib monoSeq.c.md §2); check it is wanted
- Randomizer: defaults (Root E1, keys E0..E3, Density 70 %, E minor) are a first guess; tune by ear
- Condition's tolerances and drift (a303Plugin.md §14) are first guesses; hear a worn unit against a new one
- TM3's trimmed value: 63 kohm taken, the rest of the 163 kohm the cutoff was calibrated with being R73 (tb303Circuit.md §11); confirm on a board
- Effects: hear DRIVE and DELAY in a host; fxDrive's latency is reported as 15 samples, measured nearer 14.5 (a303Plugin.md §15)
- Effects: offer the drive's Anti-alias and the delay's Smooth on GLOBAL if wanted (both on, not on the panel)
- A "303Alike Pattern" plug-in (the sequencer as MIDI out, its own ids) - not started
- Sequencer GEN / MOD / UNDO from control keys - not ported; needs the randomizer on the audio thread
- Try a host's bypass button (built 2026-12-22, SynthLib synthlibOnOff notes): it fades out and back with no click and the sequencer comes back in time
