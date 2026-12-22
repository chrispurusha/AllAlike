# 909Alike - to do

- Cost: live, a busy pattern takes about 25 % of a core at 96 kHz internal; with Sample Sets (built 2026-12-21) under 3 %. Other levers: the slower parts at a lower rate, fewer partitions where they gain nothing
- Toms: the noise's board revision (the first-drawn C54 0.0022u/R194 47k or the later 0.0047u/100k, tr909Tom.md); R178's end; Q30's orientation
- Snare: R258's value (taken 1M); the three 4069 outputs' channel resistance (taken 200 ohms)
- Hand clap: C65, C57 and Q37 now as real units have them (tr909RimClap.md §7); left: its fourth tooth (9 dB under the others, level on real units) and the accent over code 21. The rim shot's R417 (3.3k late, 12k early) and IC50b
- The accent's top: IC23b, IC26a, IC34b and IC48b clip from about code 47-54, so the last accent steps add little; check the DAC's top on a real board
- Hear the plug-in in a host (built 2026-12-21: every voice, level, pan, own outputs, Accent, Sample Sets, the ROM folder and notice): levels against each other, the velocity law, Accent's range
- Hear the sequencer in a host (built 2026-12-21; offline check: every hit on its sample at 44.1-192 kHz, loops, jumps): Sync with the transport, START/STOP, keys 12-19/22/23, DRAG MIDI into a track
- Randomizer roles (SynthLib drumRand.c's kRoles): tune by ear - how many hits Density 50 gives each drum, the clap's and rim's places, the toms' fills
- Decide the sequencer's defaults: Accent 100 %, Flam 20 ms, soft 64, accent law (SynthLib drumSeq.c.md §5)
- Hats and cymbals (tr909Metal.c): silent without sample codes. Check the open hat's shortest decay (C135 can't go below 69 ms as drawn: about 130 ms to -20 dB) and the accent narrowing (METAL_ACCENT, tr909Circuit.md §5) by ear
- Bass drum: DECAY's middle is short and ATTACK spans only 7 dB with the drawn parts (tr909Circuit.md §2); decide whether a pot law or a part off the drawing suits better
- Help (owner 2026-12-21): Help > The Panel and Help > Hat and Cymbal Samples are built; a fuller user's guide (presets, the sequencer, outputs) with one layout across the four x0x plug-ins
- Hats and cymbals' samples: hear your own WAV/AIFF files on them (built 2026-12-21, x9Engine.md §5: through the 6-bit D/A, envelope and filters; no samples for the circuit drums, owner). Left: the same steps in the release's Read Me First.txt
- Tune extras on the rim shot and clap (varispeed) and the hats (their clock): hear them; the snare and toms have Tune already
- Hear the CIRCUIT tab's BOARD buttons in a host (built 2026-12-21; auhost shows them, clicks not yet tried)
- Hear Gain in a host (built 2026-12-21, x9Plugin.md §12; offline: at its middle a normal hit stays as it is; its top drives every drum into the ceiling): the ceiling (2.0 in voice units, full scale at the default mix) against the drive's suggested 0.175, which flattens normal hits at the middle
- Cymbal Decay above x1 (tr909Metal.md §11): the sample memory runs out, so the last eighth is pushed on; hear whether the tail sounds right
- Try a host's bypass button (built 2026-12-22, SynthLib synthlibOnOff notes): it fades out and back with no click and the sequencer comes back in time
