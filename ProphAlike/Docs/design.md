# ProphAlike design

ProphAlike is a SynthLib instrument plug-in (VST3 and AUv2, `aumu Prph CPur`) inspired by the Korg Prophecy, started 2026-11-20.
Its engine is our own, fitted to the sound of a Prophecy.

## Product shape

- One instrument and one program per plug-in instance. One voice by default, as the instrument, up to 32.
- The engine runs at 48 kHz whatever the host's rate, in double floating point.
- The GUI, parameters, state and wrappers follow the other Alikes and SynthLib. Anti-alias, Headroom, Osc Reset, Tails and Amp Start are
  the plug-in's own settings on the GLOBAL page, never part of a sound.
- What ProphAlike and Z1Alike have in common is in `Shared/pz*` (`Shared/Docs/code-notes`).
- No Korg programs ship with it: a user's own dumps load.

## The voice

| Part | Where | Notes |
|---|---|---|
| Standard, Comb, VPM and MOD oscillators | `src/proph*Osc.c` | code-notes of the same names |
| Brass, Reed and Pluck | `src/proph*Osc.c` on `Shared/pzBrass`, `pzReed`, `pzPluck` | the bore, types and controls are this plug-in's |
| Sub oscillator, noise, wave shapers, mixer and feedback | `Shared/pzSubOsc`, `src/prophVoices.c` | voices notes §21, §29-§32 |
| Filters 1 and 2, their routing | `Shared/pzFilter`, `src/prophFilter.c` | filter notes, voices notes §23-§24 |
| EG 1-4, Pitch EG, Amp EG, LFO 1-4 | `src/prophModulators.c`, `Shared/pzLfo` | modulators notes |
| Pitch: bender, scales, portamento, slope, random pitch | `src/prophVoices.c` | voices notes §34-§43 |
| Distortion, Wah, Delay, Chorus, EQ, Reverb, pan | `src/prophFx.c`, `Shared/pzDistortion`, `Shared/pzReverb` | fx notes |
| Arpeggiator | `src/prophArp.c` | arp notes; its five step patterns are our own |

## How it is checked

Whole programs are played beside a Prophecy's sound, as a phrase and as held notes, and compared in level, spectrum and envelope.
Many programs differ from take to take on the instrument itself (free phases, noise, strings that never die), so a gap is only worth
chasing when it is larger than that. What is still off is in `todo.md`; what has not been heard in a host yet, in `to-test.md`.
