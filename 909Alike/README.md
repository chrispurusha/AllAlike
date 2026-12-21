# 909Alike

A drum machine inspired by the Roland TR-909, its analogue voices simulated from the TR-909's service notes: its
schematics and parts list run as circuits, sample by sample, by SynthLib's circuit solver.

**Work in progress: no plug-in yet.** Built so far: the bass drum and the noise generator
(`src/tr909Circuit.c`), the snare (`src/tr909Snare.c`), the low, mid and high toms (`src/tr909Tom.c`), and the rim shot
and hand clap (`src/tr909RimClap.c`), and the hats, crash and ride's clocks, counters, D/As and analogue stages (`src/tr909Metal.c`), each with its notes in `Docs/code-notes/`. The hats and cymbals play sample memories the caller supplies;
none ships here. Still to come: the plug-in around them. See `Docs/todo.md`.

GPLv3. See [LICENSE](../LICENSE).
