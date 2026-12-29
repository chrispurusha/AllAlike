# Z1Alike design

Z1Alike is a SynthLib instrument plug-in (VST3 and AUv2, `aumu Z1al CPur`) inspired by the Korg Z1. It was started
on 2026-12-16 from ProphAlike, because the Z1 is the Prophecy's polyphonic successor: the same oscillator models,
mixer, filters, EGs, LFOs and effects, but with two oscillators each of which may be any of thirteen types. Where the two instruments agree, Z1Alike keeps ProphAlike's engine; where the Z1 differs, the Z1's
behaviour is fitted on its own and recorded in the code notes. Code notes carried over from ProphAlike describe the
Prophecy ("the instrument" there); a section headed "The Z1's ..." is where the Z1 departs from it.

## Product shape

- One instrument per plug-in instance, as for the other Alikes; the same panel, Global settings (Anti-alias,
  Voices, Headroom, Tails) and state handling.
- The Z1 is the reference: captures off the Z1 at 192 kHz, against renders of Z1Alike through its Audio Unit.
- Programs are the Z1's own SysEx (patch notes). No Korg programs ship with the plug-in: a user's own dump goes in
  `~/Library/Application Support/Z1Alike/`.
- Built and released with the other Alikes by AllAlike's `do-plugins` and `do-release`, Windows included, since
  2026-12-16; not yet in the MPC build (`do-mpc`).

## Status (2026-12-16)

### Fitted to the Z1
- **Standard oscillator** (stdOsc notes §6): the Prophecy's oscillator with the Z1's Wave Form law (v/100) and its
  own Sine Level, a third level beside Wave and Triangle. Saw, pulse, sine and Wave Form 50 match the Z1 within
  0.3 dB at notes 48-72; the triangle too since 2026-12-22; Wave Form +99 and a pulse at 90 differ in harmonics.
- **Wave shaper** (voices notes §45): Clip at a fixed +6.7 dB, with no Feedback or Cross Loop, as on the Z1; Clip
  50 and 99 within 0.1 dB.
- **VPM, Type 2** (vpmOsc notes §7): the Prophecy's table with the modulator as frequency modulation at a fixed
  deviation in hertz; levels within 0.8 dB in most cases, harmonics still well apart.
- **Ring** (Mod oscillator, Ring type): the Prophecy's.
- **Programs** (patch notes): the Z1's single and all-programs dumps load and save; 258 of the program's fields have a
  parameter here, and the rest come back as they were. All 256 programs of a Z1's memory round-trip byte for byte.

### Shared with ProphAlike, not yet checked against the Z1
The Comb, Cross and Sync oscillators, Brass, Reed and Pluck, the sub oscillator and noise, the mixer, both filters,
the EGs and LFOs, the pitch section, the amp and the effects. They play with the Prophecy's laws.

### The arpeggiator (arp notes)
The Z1's own since 2026-12-20: 20 patterns in 256-byte records laid out as its own, polyphonic (the 15 user patterns are ours, arp notes §13), the grid, gate, swing and velocity
measured off the Z1 under MIDI clock, the rest from its manual. A program brings its arpeggiator settings.

### Not built
The Resonance, Organ, E.Piano and Bowed oscillators and VPM Type 1: a program using one plays a Standard saw in its
place. The Z1's own parameters with no counterpart here (the sub oscillator's own pitch, the Performance Editor
knobs, some model controls; patch notes §11) are carried in the program but cannot be edited. The hardware link
(GLOBAL page, HARDWARE; z1Hardware notes) works on macOS and is inert on Windows.

## Parameters
The parameters are ProphAlike's, which follow the Prophecy's program, renamed where the Z1 calls them differently
(Triangle Level) and extended where the Z1 has more (Sine Level, at the end of the list). New Z1 parameters go at
the end of the enum, as for every Alike. The Osc 1 and Osc 2 Octave defaults are 8', so a fresh instance plays
note 60 at 261.6 Hz, as the Z1 does at 8'.

## Next, in order
`Docs/todo.md` is the list; in short: check the shared stages against the Z1 program by program, then the
oscillator models the Z1 has and the Prophecy lacks.
