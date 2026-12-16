# Z1Alike todo

One line per item. The Z1 is the reference; captures go under the shared capture drive's `Z1` folder.

## Oscillators the Z1 has that are not built (a program using one plays a saw)
- Resonance oscillator
- Organ model
- E.Piano model
- Bowed String model
- VPM Type 1 (Type 2 is built)

## Oscillators shared with ProphAlike, to check against the Z1
- Comb: the Z1's Comb fields (24 have no parameter here; patch notes §11) and its sound
- Cross and Sync (the Mod oscillator's other two types)
- Brass, Reed, Pluck: their Z1 fields differ from the Prophecy's (38, 42 and 62 unplaced); map them, then compare
- VPM: the carrier's own table and shaping (9-25 dB apart in harmonic rms even unmodulated), Mod Level 25 (-2.8 dB), Feedback (-1.7/-2.5 dB)
- Standard: the triangle 0.4-0.7 dB quiet; Wave Form +99 and pulse 90 harmonics

## The rest of the voice
- Sub oscillator: the Z1's own octave, semitone and fine tune, instead of a relative interval (patch notes §12)
- Mixer, both filters, filter routing, EGs, LFOs, amp and effects: compare program by program with the Z1
- The Z1's parameters with no counterpart (689 of the program's fields; the Performance Editor knobs among them): add them at the end of the enum, then to the map
- Remove the Prophecy's program-field table (`gZ1Fields`, in `z1ProgramPages.inc`), no longer read
- Panel pages: show the Z1's oscillator types and the Sine Level dials on every page that needs them
- Hardware link (send and read programs over MIDI), inert now

## Product
- MPC build (`do-mpc`) if wanted
- Windows: builds (2026-12-16), not yet run in a host
