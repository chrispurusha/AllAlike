# 909Alike - to do

- Cost: live, a busy pattern takes about 25 % of a core at 96 kHz internal; with Sample Sets (built 2026-12-21) under 3 %. Other levers: the slower parts at a lower rate, fewer partitions where they gain nothing
- Toms: the noise's board revision (the first-drawn C54 0.0022u/R194 47k or the later 0.0047u/100k, tr909Tom.md); R178's end; Q30's orientation
- Snare: R258's value (taken 1M); the three 4069 outputs' channel resistance (taken 200 ohms)
- Hand clap: C65, C57 and Q37 now as real units have them (tr909RimClap.md §7); left: its fourth tooth (9 dB under the others, level on real units) and the accent over code 21. The rim shot's R417 (3.3k late, 12k early) and IC50b
- The accent's top: IC23b, IC26a, IC34b and IC48b clip from about code 47-54, so the last accent steps add little; check the DAC's top on a real board
- Hear the plug-in in a host (built 2026-12-21: every voice, level, pan, own outputs, Accent, Sample Sets, the ROM folder and notice): levels against each other, the velocity law, Accent's range
- A step sequencer
- Hats and cymbals (tr909Metal.c): silent without sample codes. Check the open hat's shortest decay (C135 can't go below 69 ms as drawn: about 130 ms to -20 dB) and the accent narrowing (METAL_ACCENT, tr909Circuit.md §5) by ear
- Bass drum: DECAY's middle is short and ATTACK spans only 7 dB with the drawn parts (tr909Circuit.md §2); decide whether a pot law or a part off the drawing suits better
- Help (owner 2026-12-21): Help > The Panel and Help > Sample ROMs are built; a fuller user's guide (presets, the sequencer, outputs) with one layout across the four x0x plug-ins
- Drop-in x0x samples at any format (owner 2026-12-21): read WAV/AIFF at 8/16/24/32-bit integer and 32/64-bit float, mono or stereo, any rate (22.05-192 kHz), and convert once on load to the engine's 96 kHz float (OneShot's loader and resampler as the model); for the 909's hats and cymbals, a sample meant for the D/A goes through it as 6-bit codes, while a finished hit (a recording of a machine) plays as it is
- Hats and cymbals' samples: the ROM folder, the notice, README and Help are built (2026-12-21); left: the same steps in the release's Read Me First.txt, and the user's own WAV/AIFF per voice (through the 6-bit D/A, envelope and filter) or hits of our own reduced to 6 bits for users without dumps
