# uaEosEnv.c

The E5000 Ultra's amplifier envelope, from measurements on the owner's E5000 Ultra (2026-11-16: a looped 1 kHz sine,
the six stages set over SysEx, the level read by a detector locked to the tone).

## 1. Stages, rates and levels
Six stages - Attack 1, Attack 2, Decay 1, Decay 2 (whose level is held while the key is down), Release 1, Release 2 -
each a rate 0-127 and a level 0-100%, as the E5000 shows them. A rate is a speed, not a time: a stage moves toward
its level at that speed and the next begins when it arrives. Rate 0 jumps.

## 2. Levels
A level is a fraction of the envelope's range, which Depth sets: 96 dB at 0, 3 dB less a step, 48 dB at 16. Below 90%
the level falls in a straight line, 0.958 - 0.00984 x percent of the range below full; from 90% to 100% it eases to
full along 0.0072 x (100 - percent). Within 0.4 dB of the measured levels at every tenth. 0% is silence.

## 3. Decay and release speed
Straight in dB, at a speed that halves every ~12 rate steps from 30 up and rises much faster below: 135 dB/s at 30,
23.5 at 60, 4.37 at 90 (depth 16), straight in log between those and the ends (3670 at 0, 0.39 at 127). The speed
scales with the range: twice the dB a second at depth 0.

## 4. Attack
Close to straight in gain. From rate 28 up it follows the decay speed's shape, silence to full in about 34 dB's worth
of it at depth 16 (scaled by 2% to meet the measured rate 28), a fifth longer at depth 0. Below 28 the decay's shape
is too fast - by about 20 ms at every rate from 4 to 24 - so the attack is the E5000's own times there, measured
2026-12-13 on a steady 441 Hz tone as the rise from -20 to -1 dB (0.79 of the whole attack, straight in gain): rate 0
3 ms, 4 43 ms, 8 60, 12 93, 16 103, 20 138, 24 179, 28 219, straight in log time between them. Check: rates 36, 44
and 60 measured 0.287, 0.468, 1.185 s from -20 to -1 dB, and come out 0.29, 0.46, 1.17 here. The curve's exact
shape changes with the depth and is not modelled.

## 5. A bank's rates
An Emulator X bank stores each stage's rate as a fraction with 0.5 for rate 127 (SynthLib emuBank §7): the rate here
is that x 254, clamped to 0-127, and the level its percent. Not yet confirmed against Emulator X itself; the factory
content plays sensibly with it (a piano decays over ~24 s and releases in ~1 s).

## 6. Running
`ua_eos_env_step()` moves the gain toward each stage's level at its rate, attacks in gain and the rest in dB; a stage to
0% ends at the bottom of the range and the voice with it.

## 13. An SFZ's envelope
An SFZ gives its amplifier envelope in seconds (`ampeg_attack`, `hold`, `decay`, `release`) and a sustain in percent
(SynthLib `emuBank.c` notes §9). It is set as an E5000's would be to sound alike: Attack 1 the rate whose measured
attack (§4) takes closest to the attack time, at level 100; Attack 2 instant; Decay 1 the rate that falls from full to
the sustain in the decay time, its level the EOS level whose gain (§2) is the SFZ's sustain as a fraction of full -
an SFZ's 50% is half the amplitude, -6 dB, where an EOS level of 50% is about -22 dB; Decay 2 holding the sustain; Release 1 the rate that falls
60 dB in the release time; all at depth 16, the one the laws were measured at. Hold is not reproduced yet (Attack 2
could carry it). The nearest rate is chosen on a log scale; an EOS rate can only be so fine.

## 14. Where it stands
`ua_eos_env_percent` turns the envelope's gain back into its level in percent, the inverse of §2, for the VEnv cord
sources.
