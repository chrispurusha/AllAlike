# ProphAlike

A work in progress inspired by the Korg Prophecy, as a VST3 and Audio Unit instrument for macOS 12 or later.
Not affiliated with or endorsed by Korg.

**Work in progress.** The whole voice is built and the Prophecy's programs load and play: every oscillator model
(Standard, Comb, VPM, MOD, Brass, Reed, Plucked String) and the sub, the mixer with its wave shapers, noise and
feedback, both filters and their routing (Filter 1 the instrument's, in fixed and floating point), the envelopes, LFOs,
the pitch section, the effects and the arpeggiator. Some programs still sound different from a Prophecy;
what is off is in [`Docs/todo.md`](Docs/todo.md). See [`Docs/design.md`](Docs/design.md).

One of the plug-ins in [AllAlike](../README.md), built on [SynthLib](https://github.com/chrispurusha/SynthLib).

With the real instrument connected, Link makes the plug-in its editor. ProphAlike FX, an effect in the same bundle, does it from the audio track the
instrument comes in on. See [Using a plug-in as the editor of the real instrument](../Docs/hardware-link.md). ProphAlike is also
an application for the Mac, with a librarian for the sounds in the instrument's own memory. See
[The applications, and the librarian](../Docs/applications.md).

## Building

```
./do-plugin            # VST3, Audio Unit and application, and installs them
./do-plugin au         # one format: vst3, au or app
./do-plugin --no-install
./do-uncrustify        # after editing sources
```

GPLv3. See [LICENSE](LICENSE).
