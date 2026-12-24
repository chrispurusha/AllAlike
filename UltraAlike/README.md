# UltraAlike

A sampler inspired by the E-mu Ultra samplers (the EOS 4 generation: E4XT Ultra, E5000 Ultra, E6400 Ultra and
their kin), to be a SynthLib plug-in (VST3 + AU) like the other Alikes. Not affiliated with or endorsed by E-mu Systems.

**Alpha.** One preset or sample an instance. It opens:

- EOS banks (`.E4B`)
- Emulator X banks (`.exb`, inside the bank's folder beside its samples)
- SFZ instruments (`.sfz`)
- loose samples: WAV, and AIFF/AIFC

Prev and Next step through a bank's presets and on into the folder's next bank. Zones by key and velocity, loops, release
samples, level and pan play; the amplifier envelope and, with Anti-alias Off, the interpolation are the E5000's, measured.
All 21 filter types (only the lowpasses measured), the filter and auxiliary envelopes, two LFOs and eighteen modulation
cords a voice play too, with key and velocity crossfades, chorus, glide and the two effects; voice limit, stealing, sustain
and bend. Still to come: the Solo modes' differences (all play mono), the glide's curves and the filter types only
Emulator X has. See `Docs/design.md` and `Docs/todo.md`.

It is also an application for the Mac, to play without a DAW: see [The applications](../Docs/applications.md).

GPLv3. See [LICENSE](../LICENSE).
