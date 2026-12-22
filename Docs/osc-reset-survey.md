# Oscillator reset on a new note: survey

The owner asked (2026-12-19) whether every synth here could start a note's oscillators at a fixed phase, for consistent
bass, and in particular a key struck again under Same Note Piano, where the voice is still sounding. This is a survey
only: nothing has been changed. The work is listed in `todo.md` beside this file (the shared declick) and in each product's `Docs/todo.md`.

## 1. Where each plug-in stands

| Plug-in | Reset today | On a voice still sounding | Band-limits the jump? |
|---|---|---|---|
| Pulse2Alike | None: phases run free, seeded once per instance | n/a | No (polyBLEP covers the wave's own edges only) |
| VoyAlike | None (Pulse2Alike's engine; LFO Sync only) | n/a | No (the 1-2 sync restart is not band-limited either) |
| TiAlike | **Osc Init Phase** > 0: every retriggered note | **Yes**: a Piano restrike jumps the phase | No. The sync restart's BLEP handles any step, and could be reused |
| Sn2Alike | **Osc Trigger** Percussive: every note | **Yes**: in FLOAT, phases and the 4x filter history go to 0 | No. `todo.md` already records restrikes 5-10 dB brighter above 8 kHz than the reference |
| Nl3Alike | None. Dual Sine restarts on every note | Dual Sine: **yes**. Restarting a sounding voice was tried and removed because it ticked (`nl3Voices.md` §34) | No (fixed edge table; sync uses a 4-sample fade) |
| ProphAlike | **Osc Trigger** Percuss: from silence only | No: a sounding voice runs on, as the reference does (`prophVoices.md` §8) | No |
| Z1Alike | As ProphAlike; also random VPM modulator, sub, unison and organ starts | No | No |
| UltraAlike | Always: every note starts the sample at 0 in a new slot | The old voice fades over 3 ms beside the new one | Not needed: this is a crossfade already |

## 2. Why 101Alike needed no declick and the others may

101Alike's oscillator runs at 96 kHz behind its VCF. A reset step there measured no larger than the saw's own edges and
added no energy above 8 kHz. Most engines here run firmware-exact naive oscillators at the host rate, or at 4x with a
FIR, and soften only the wave's own wrap. A jump anywhere else is an unfiltered step, and clearing the FIR history
(Sn2Alike, ProphAlike) cuts its output abruptly as well. Sn2Alike's restrike measurement shows the effect is audible.

## 3. Ways to declick, per case

- **From silence**: a hard reset is clean everywhere (the amp is at 0). This is all Pulse2Alike and VoyAlike would need for
  a first version.
- **A sounding voice**: the methods are:
  1. A decaying offset: add the step (old output minus new) at the oscillator mix and let it decay over about 1 ms. This
     is cheap, works for any oscillator and is the most general.
  2. A BLEP residual sized to the step: exact, but only where an oscillator has a BLEP path (TiAlike's sync restart).
  3. A short crossfade between the old and new phase (2-5 ms): this needs a second oscillator state for the length of
     the fade. UltraAlike does it at voice level already.

  Method 1 is a candidate for SynthLib: one small state per voice and per oscillator, fed the step when a reset happens.

## 4. Order, if the owner wants it

1. Sn2Alike: a known gap against the reference. First find what the reference restarts on a restrike (`todo.md`),
   then declick what remains.
2. TiAlike: Init Phase on a Piano restrike, and Nl3Alike's Dual Sine restart: existing jumps on sounding voices.
3. Pulse2Alike and VoyAlike: an Osc Reset switch from silence, as 101Alike's. Hard sync and X-PWM couple osc 1-3, so all
   three reset together.
4. ProphAlike and Z1Alike: an option to reset sounding voices too, which the references do not do. Their reset
   functions also clear glide state (form, VPM levels, MOD depth), so a phase-only reset is needed. The deliberate
   random starts (Z1 sub, unison, organ bars, VPM modulator) stay unless the owner says otherwise.

## 5. Built (2026-12-19)

The shared declick is SynthLib's `synthlibDeclick.h` (its notes §1): a 1 ms decaying offset, marked only at a reset,
so a plug-in with the switch Off renders exactly as before. Four plug-ins have an **Osc Reset** switch, GLOBAL >
PLUG-IN, Off by default (`panel-layout.md`). On, every retriggered note that is not legato starts the oscillators'
phases as a note from silence does, a voice still sounding included, with the jump declicked:

| Plug-in | What resets | Notes |
|---|---|---|
| Pulse2Alike | Osc 1-3 together, unison at golden-ratio steps, paraphonic voices | `p2Plugin.md` §76 |
| VoyAlike | The same | `vyPlugin.md` §126 |
| ProphAlike | Phases only: Standard, MOD, VPM, sub, the Comb's input; levels and glides run on | `prophVoices.md` §49 |
| Z1Alike | The same, keeping the random starts (sub, unison, organ bars, VPM modulator) | `z1Voices.md` §70 |

| Sn2Alike (2026-12-22) | All the oscillators, in FLOAT and FIXED | `sn2Voices.md` §29 |
| TiAlike (2026-12-22) | Osc 1-3 and the sub, to their Init Phase places | `tiVoices.md` §47 |
| Nl3Alike (2026-12-22) | Both oscillators, Dual Sine's restart declicked too | `nl3Voices.md` §56 |

The first four render Off identical to the build before and pass `auval`. On, the energy above 8 kHz just after a restrike
in a tail drops 7-20 dB against the undeclicked reset. The last three also render Off
identical. In them the declick is heard only in some sounds: the new attack covers the jump in most. With the switch
Off the instruments' own jumps stay as they were (TiAlike's Init Phase on a Piano restrike, Nl3Alike's Dual Sine).
