# Z1Alike

A work in progress inspired by the Korg Z1, as a VST3 and Audio Unit instrument for macOS 12 or later.
Not affiliated with or endorsed by Korg.

**Early work.** The Standard oscillator, its wave shaper and the VPM oscillator are fitted to the Z1; the rest of
the voice is shared with [ProphAlike](../ProphAlike), the Z1's elder sibling, and not yet checked against the Z1.
Z1 programs (`.syx`) load and save. See [`Docs/design.md`](Docs/design.md).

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
