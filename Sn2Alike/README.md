# Sn2Alike

A reproduction inspired by the Novation Supernova II, as a VST3 and Audio Unit instrument for macOS 12 or later.
Not affiliated with or endorsed by Novation.

Programs load and play through the three oscillators (sync, skew, formant width, soften, FM, ring and noise),
the filter in all its types, the envelopes, both LFOs (tempo sync among them), the modulation routes, unison, glide, the
arpeggiator with its pattern banks, EQ, distortion, comb, chorus and phaser, delay, reverb and auto-pan, in floating point or in the
instrument's own fixed point (Maths). Programs load and save as `.syx` and `.mid`, banks A-L and any added after them;
a Supernova can follow along (Link) or be read from.

Not built yet: Performances. Known problems are at the top of [`Docs/todo.md`](Docs/todo.md).

One of the plug-ins in [AllAlike](../README.md), built on [SynthLib](https://github.com/chrispurusha/SynthLib).

With the real instrument connected, Link makes the plug-in its editor. Sn2Alike FX, an effect in the same bundle, does it from the audio track the
instrument comes in on. See [Using a plug-in as the editor of the real instrument](../Docs/hardware-link.md). Sn2Alike is also
an application for the Mac, with a librarian for the sounds in the instrument's own memory. See
[The applications, and the librarian](../Docs/applications.md).

## Building

```
git clone --recurse-submodules https://github.com/chrispurusha/SynthLib.git ../../SynthLib
./do-plugin            # VST3, Audio Unit and application, and installs them
./do-plugin au         # one format: vst3, au or app
./do-plugin --no-install
./do-uncrustify        # after editing sources
```

GPLv3. See [LICENSE](LICENSE).
