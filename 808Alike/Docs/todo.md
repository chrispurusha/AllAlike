# 808Alike - to do

- The plug-in: the circuit voices in a SynthLib plug-in (VST3 + AU), with a mixer (level, pan, own outputs), the panel's knobs and a step sequencer; new plug-in ids
- Factory kits and patterns of our own
- Congas: the toms' circuit has the board's conga switch (tr808Circuit.md §13); a key or option to select it
- Cost: thirteen voices together take about a core in a dense pattern; levers: render a voice once per setting and play the copy, the metal voices' parts at a lower rate, a cheaper solve of the swing VCAs
- Hear every voice against a real TR-808 if one is to hand
- Clap: check for the trapezoidal rule's diode overshoot after a trigger edge (2026-12-21: the 909 clap's C59 charged to 8.2 V in place of 6.5 V until it ran 3 samples of backward Euler after each edge, `909Alike/Docs/code-notes/tr909RimClap.md`); compare a 768 kHz solve
- Sample sets (owner 2026-12-21, not urgent): an optional switch, as OneShot's, rendering a set of hits per voice and setting into memory and playing them back at random, never the same one twice in a row; for cost (the live circuits take most of a core in a busy pattern). The live circuits stay the default and come first
