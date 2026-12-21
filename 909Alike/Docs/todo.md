# 909Alike - to do

- Cost: the seven analogue voices together take about 73 % of a core in a busy pattern at 96 kHz (each tom about 14 %, the snare 12 %, the bass drum 10 %, the clap 6 %, the rim shot 4 %); levers: render a hit once per setting and play the copy, the slower parts at a lower rate, fewer partitions where they gain nothing
- Toms: the noise's board revision (the first-drawn C54 0.0022u/R194 47k or the later 0.0047u/100k, tr909Tom.md); R178's end; Q30's orientation
- Snare: R258's value (taken 1M); the three 4069 outputs' channel resistance (taken 200 ohms)
- Hand clap: TM's setting (tr909RimClap.md); C65 printed 0.47u, measured nearer 0.40u on real units; the rim shot's R417 (3.3k late, 12k early) and IC50b
- The accent's top: IC23b, IC26a, IC34b and IC48b clip from about code 47-54, so the last accent steps add little; check the DAC's top on a real board
- The plug-in: the circuit voices in a SynthLib plug-in (VST3 + AU), with a mixer, the panel's knobs and a step sequencer; new plug-in ids
- Hats and cymbals: BUILT 2026-12-21 (tr909Metal.c), silent without sample codes. Check the open hat's shortest decay (C135 can't go below 69 ms as drawn: about 130 ms to -20 dB) and the accent narrowing (METAL_ACCENT, tr909Circuit.md §5) by ear
- Bass drum: DECAY's middle is short and ATTACK spans only 7 dB with the drawn parts (tr909Circuit.md §2); decide whether a pot law or a part off the drawing suits better
- Sample sets (owner 2026-12-21, not urgent): an optional switch, as OneShot's, rendering a set of hits per voice and setting into memory and playing them back at random, never the same one twice in a row; for cost (the live circuits take most of a core in a busy pattern). The live circuits stay the default and come first
- Hats and cymbals for the public plug-in (owner 2026-12-21): the voices take their samples from the caller (tr909Metal.md), so let a user drop in their own WAV or AIFF per voice, played through the 6-bit D/A, envelope and filter; and/or hats and cymbals of our own, recorded and reduced to 6 bits
- Sample ROMs from the data folder (owner 2026-12-21): the plug-in looks in ~/Library/Application Support/909Alike/Samples/ for the 909's three sample ROMs by their dump names (hn61256p__c43.ic69 hats, __c42.ic62 crash, __c44.ic54 ride) and, when there, feeds them to the hats and cymbals; otherwise the user's own WAV/AIFF or ours. The plug-in ships none
