# Z1Alike

A work in progress inspired by the Korg Z1, as a VST3 and Audio Unit instrument for macOS 12 or later.
Not affiliated with or endorsed by Korg.

> **Incomplete, and approximate.** Z1Alike is fitted to measurements of a Z1's sound, not built from Korg's own
> design, so parts of it are missing and what is there is a close fit rather than the instrument itself. It may never
> be an exact reproduction. Expect programs to sound different from a Z1, some of them very different.

**What plays.** Each oscillator slot takes any of the Z1's oscillator types. Standard, VPM, Resonance and Organ are
fitted to the Z1. Ring, Cross, Sync, Comb, Brass, Reed and Plucked String are ProphAlike's models with the Z1's
settings, only partly checked against the Z1. Electric Piano is built and partly checked; Bowed String is not built yet and plays a plain saw. The filters, envelopes and LFOs are shared with
[ProphAlike](../ProphAlike), the Z1's elder sibling, and only partly checked against the Z1. The effects and Unison
are not built: every program plays dry. Z1 programs (`.syx`, `.mid`) load and save, and a Triton or Karma `.PCG`
of EXB-MOSS programs loads too - Korg's own conversions of the Z1's preload and its ZSC01 card are free on its site. See [`Docs/design.md`](Docs/design.md)
and [`Docs/todo.md`](Docs/todo.md).

One of the plug-ins in [AllAlike](../README.md), built on [SynthLib](https://github.com/chrispurusha/SynthLib).

## Presets

Z1Alike ships with no programs. Put a dump of your own Z1's programs (an all-programs dump or any number of
single-program dumps, as `.syx` or `.mid`) at `~/Library/Application Support/Z1Alike/Presets.syx`, or in the
`Patches` folder beside it, and they appear as banks A and B.

## Building

```
./do-plugin            # VST3 and Audio Unit, and installs them
./do-plugin au         # one format
./do-plugin --no-install
./do-uncrustify        # after editing sources
```

GPLv3. See [LICENSE](LICENSE).
