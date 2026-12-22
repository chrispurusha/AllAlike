# Sn2Alike

A reproduction inspired by the Novation Supernova II, as a VST3 and Audio Unit instrument for macOS 12 or later.
Not affiliated with or endorsed by Novation.

**Beta.** Programs load and play through the three oscillators (sync, skew, formant width, soften, FM, ring and noise),
the filter in all its types, the envelopes, both LFOs (tempo sync among them), the modulation routes, unison, glide, the
arpeggiator with its pattern banks, EQ, distortion, comb, chorus and phaser, delay, reverb and auto-pan, in floating point or in the
instrument's own fixed point (Maths). Programs load and save as `.syx` and `.mid`, banks A-L and any added after them;
a Supernova can follow along (Link) or be read from.

Not built yet: four of the arpeggiator's settings (Constant pitch, RT
Transpose, Output Ranging, Mute) and Performances. Known problems are at the top of [`Docs/todo.md`](Docs/todo.md).

One of the plug-ins in [AllAlike](../README.md), built on [SynthLib](https://github.com/chrispurusha/SynthLib).

## Building

```
git clone --recurse-submodules https://github.com/chrispurusha/SynthLib.git ../../SynthLib
./do-plugin            # VST3 and Audio Unit, and installs them
./do-plugin au         # one format
./do-plugin --no-install
./do-uncrustify        # after editing sources
```

GPLv3. See [LICENSE](LICENSE).
