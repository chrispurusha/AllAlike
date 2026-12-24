# Z1Alike

A work in progress inspired by the Korg Z1, as a VST3 and Audio Unit instrument for macOS 12 or later.
Not affiliated with or endorsed by Korg.

> **Incomplete, and approximate.** Z1Alike is fitted to measurements of a Z1's sound, not built from Korg's own
> design, so parts of it are missing and what is there is a close fit rather than the instrument itself. It may never
> be an exact reproduction. Expect programs to sound different from a Z1, some of them very different.

**What plays.** Each oscillator slot takes any of the Z1's oscillator types. Standard, VPM, Resonance and Organ are
fitted to the Z1. Ring, Cross, Sync, Comb, Brass, Reed and Plucked String are ProphAlike's models with the Z1's
settings, only partly checked against the Z1. Electric Piano and Bowed String are built and partly checked. The filters, envelopes and LFOs are shared with
[ProphAlike](../ProphAlike), the Z1's elder sibling, and partly checked against the Z1. The effects, Unison and the
arpeggiator are built and fitted to the Z1. Z1 programs (`.syx`, `.mid`) load and save, and a Triton or Karma `.PCG`
of EXB-MOSS programs loads too - Korg's own conversions of the Z1's preload and its ZSC01 card are free on its site. See [`Docs/design.md`](Docs/design.md)
and [`Docs/todo.md`](Docs/todo.md).

One of the plug-ins in [AllAlike](../README.md), built on [SynthLib](https://github.com/chrispurusha/SynthLib).

With the real instrument connected, Link makes the plug-in its editor. Z1Alike FX, an effect in the same bundle, does it from the audio track the
instrument comes in on. See [Using a plug-in as the editor of the real instrument](../Docs/hardware-link.md). Z1Alike is also
an application for the Mac, with a librarian for the sounds in the instrument's own memory. See
[The applications, and the librarian](../Docs/applications.md).

## Presets

Z1Alike ships with no programs. Put a dump of your own Z1's programs (an all-programs dump or any number of
single-program dumps, as `.syx` or `.mid`) at `~/Library/Application Support/Z1Alike/Presets.syx`, or in the
`Patches` folder beside it, and they appear as banks A and B.

## Building

```
./do-plugin            # VST3, Audio Unit and application, and installs them
./do-plugin au         # one format: vst3, au or app
./do-plugin --no-install
./do-uncrustify        # after editing sources
```

GPLv3. See [LICENSE](LICENSE).
