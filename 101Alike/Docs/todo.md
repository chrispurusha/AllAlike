# 101Alike - to do

- The arpeggiator (UP, U&D, DOWN), the step sequencer and HOLD in the plug-in, on the host's tempo
- R35 and R31 (the MODULATOR's thresholds) are not printed: 47k taken (sh101Circuit.md §9); confirm on a board
- VR15's bottom: drawn on the bus; on ground the 2 OCT pulse sub would be about 4 dB louder (sh101Circuit.md §12)
- R196: as drawn or on S6's ENV contact (sh101Circuit.md §8)
- ENV GEN's rail: 14.4 V taken from the drawn symbol (sh101Circuit.md §7)
- ENV LFO trigger: which half of the square opens the gate (sh101Circuit.md §18)
- The ENV slider's depth into the VCF, 10 octaves at full as drawn; check against a board (sh101Circuit.md §17)
- The noise's level: not in the service notes, set to the saw's (sh101Circuit.md §14)
- The bender's swing at the lever's ends: 1 V taken (sh101Circuit.md §11)
- Aliasing from the filter's and the VCA's tanh at high notes (-58 dB at 3 kHz on 2'): oversample the filter if it is heard
- The CPU's side: the D/A's actual KCV steps, the gate and TRIG timing, the arpeggiator, the sequencer, HOLD
- Factory patches of our own
- Hear the voice against a real SH-101 if one is to hand
- VCF MOD depth: check VR20's law and R191 (±4.9 octaves at full with the triangle, notes §17) and the resonance under fast cutoff modulation; a resonant lead with deep VCF MOD is where it shows
- Help (owner 2026-12-21): the panel's Help menu has Playing and The Panel; still to come, a user's guide: each control, presets, the sequencer; shared layout across 101Alike, 303Alike, 808Alike and 909Alike
- Presets: a program list of our own (the parameters are the whole state today)
- Anti-alias switch (every Alike's standing order): Off would run the voice at the host's rate with no latency; check the voice at 44.1/48 kHz first
- Hear the plug-in in a host: portamento modes, ENV triggers, the bender and mod wheel depths, the output level
