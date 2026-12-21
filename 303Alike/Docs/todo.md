# 303Alike - to do

- Factory sounds and patterns of our own (both preset lists open empty)
- Hear the voice against a real TB-303 if one is to hand: the slide's time, the accent's sweep, the resonance at the top of its travel
- Help (owner 2026-12-21): the panel's Help menu has Playing, The Panel, The Sequencer and The Randomizer; still to come, a user's guide: each control, presets, the sequencer; shared layout across 101Alike, 303Alike, 808Alike and 909Alike
- Anti-alias switch (every Alike's standing order): Off would run the voice at the host's rate with no latency; check the voice at 44.1/48 kHz first
- Accent threshold: velocity 100 fixed (a303Plugin.md §2); a setting if anyone asks
- Hear the plug-in in a host: slide by overlapping notes, accents by velocity, Soft Attack, the output level
- Move monoSeq, monoRand and monoSeqTab (staged in plugin/) to SynthLib; 101Alike compiles them from here meanwhile
- Hear the sequencer in a host: slide and accent through the voice, swing, Ping-pong and Random, Keys Transpose, control keys, a loop wrapping, DRAG MIDI into a track
- Sequencer: sliding at the host loop's wrap (the gate drops there by design, monoSeq.md §2); check it is wanted
- Randomizer: defaults (Root E1, keys E0..E3, Density 70 %, E minor) are a first guess; tune by ear
