# prophModOsc.c / .h notes

The MOD oscillator, OSC 2 whenever the OSC Set puts it there: Ring, Cross or Sync against another signal. Its laws are fitted to a
Prophecy.

## §1 The three types
- **Ring:** the input times a carrier, the product then rounded as a round sine is (pzParts notes §1), which adds a few
  harmonics of its own.
- **Cross:** the input times the depth is added to the carrier's step: linear frequency modulation. The depth glides.
- **Sync:** the slave's phase starts again whenever the master rises through zero. Its start is eased in by how far the master had
  been below zero, and its end by how far the phase is from the jump, so a restart does not click. The Saw takes both;
  the Triangle only the start.
A carrier is a round sine, a saw or a square.

## §2 The controls
Modulator Shape scales both easings. The end's also narrows with the pitch, to the fourth power of the octaves below about key 128. Shape 0
plays as 1. Cross Modulation Depth takes an EG and a source, each times its intensity.

## §4 Inputs
OSC 1's sample of the same frame, the feedback or the noise. Against a Standard OSC 1 the Sync follows its phase, so
the slave restarts once a cycle whatever the wave; against any other model, the feedback or the noise it follows the signal
itself, so a deeply modulated VPM restarts it many times a cycle. The feedback is the voice's last filtered sample.
