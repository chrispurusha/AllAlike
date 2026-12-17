# Z1Alike todo

One line per item. The Z1 is the reference; captures go under the shared capture drive's `Z1` folder.

## Oscillators the Z1 has that are not built (a program using one plays a saw)
- By use in the factory bank (256 programs read 2026-12-16): Resonance 19 as OSC 1 + 13 as OSC 2, Organ 10 + 14, Electric Piano 2 + 1, Bowed String 2 - 33 programs (13%) play a saw on OSC 1 alone; build in that order
- Resonance oscillator
- Organ model
- E.Piano model
- Bowed String model
- VPM Type 1 (Type 2 is built)

## Oscillators shared with ProphAlike, to check against the Z1
- Sync (16 + 9 programs) and Cross (10 + 4): not yet compared with the Z1
- Comb: the Z1's Comb fields (24 have no parameter here; patch notes §11) and its sound
- Cross and Sync (the Mod oscillator's other two types)
- Brass, Reed, Pluck: the shared fields read since 2026-12-16 (patch notes §14); compare each with the Z1
- VPM: the carrier's own table and shaping (9-25 dB apart in harmonic rms even unmodulated), Mod Level 25 (-2.8 dB), Feedback (-1.7/-2.5 dB)
- Standard: the triangle 0.4-0.7 dB quiet; Wave Form +99 and pulse 90 harmonics

## The rest of the voice
- Bank-wide A/B (2026-12-16): the factory bank captured on the Z1 (edit buffer only, key 60, velocity 100, controllers at rest) and rendered here, ranked by level, band and envelope gap; it found the reader faults fixed that day (patch notes §13-§14). Work from its ranking
- Unison: 33 factory programs (2, 3 or 6 voices, Fixed or Dynamic, Detune) - not built; Unison Lead (6 voices, Detune 20) spans about 22 cents on the Z1, unevenly spaced (peaks steady over harmonics 1-4)
- Voice Assign Mode read since 2026-12-16 (patch notes §15); check a mono program against the Z1
- Effects: the Z1's Effect 1, Effect 2 and Master Effect (type, send, their settings) are not read; every Z1 program plays dry here
- EG time modulation (all five EGs): Node Time Mod Source with each stage's intensity, EG Time Mod and EG Level Mod - not read
- Filters: Cutoff Mod 2 is lost unless one route is an LFO (patch notes §16); Filter-B (the second band of 2BPF, which plays as BPF) and the noise generator's filter not read
- LFO Frequency Mod 2, Common Pitch Mod, Portamento Time Mod - not read (Portamento SW read since 2026-12-16)
- Pluck: Harmonics, Pickup and Low EQ not read; Korgiami still 14 dB quiet, Twin Peaks and Touch FingerBass far apart in band
- Reed and Brass: the Z1's 17 and 6 instrument types against the engine's 13 and 4 - types not read
- Mixer Output SW (one bit per source) not read
- Sub oscillator: the Z1's own octave, semitone and fine tune, instead of a relative interval (patch notes §12)
- Init-patch sweeps on the Z1, one law at a time (Filter 1 cutoff/resonance done, notes §12 of z1Filter; key tracking and EG depth done, z1Voices notes §23; Filter 2 and the routings checked, §24; LFO rate and EG times done, z1Modulators notes §1, §3): next the LFO waveforms (only the triangle measured), EG Slope/Break and level velocity, amp and effects
- The Reed's words and the filter re-set every 195 samples; the Z1's LFO ticks every 4.096 ms (196.6 samples) - check whether those do too
- Factory bank: programs far quieter than the Z1 (Noise Burst, Ring Hi Hat, Hihat X-Y, Shorty, Dream Flute, New Solo Reed); Sample&Hold 20 dB quieter since its LFO runs at the Z1's rate
- Filter cutoff limits: the Z1 closes a little more softly near the floor (-42.5 steps at EG -45, we give -45.3) and an EG at +99 drives its cutoff past the ceiling (HPF silent); neither modelled (z1Voices notes §23)
- The Z1's parameters with no counterpart (649 of the program's fields; the Performance Editor knobs among them): add them at the end of the enum, then to the map
- Remove the Prophecy's program-field table (`gZ1Fields`, in `z1ProgramPages.inc`), no longer read
- Panel pages: show the Z1's oscillator types and the Sine Level dials on every page that needs them
- Hardware link (send and read programs over MIDI), inert now

## Product
- MPC build (`do-mpc`) if wanted
- Windows: builds (2026-12-16), not yet run in a host
