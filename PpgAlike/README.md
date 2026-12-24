# PpgAlike

A reproduction inspired by the PPG Wave 2.3, as a VST3 and Audio Unit instrument (`aumu WvAl CPur`) for macOS 12 or
later. Eight voices, thirty wavetables, the control law in the instrument's own whole numbers, and its analogue filter
and amplifier as circuit models. Early: not yet compared with an instrument.

**It contains nothing of the instrument's: you need your own Wave 2.3 V6 ROM.** File > Load ROM takes one 64 KB image, or
one of the six 8 KB chip files with the others beside it, and remembers where it is. Without it the plug-in is silent.

**Presets.** Starter is our own, User is empty for yours. A preset file put in the `Banks` folder (in
`~/Library/Application Support/PpgAlike`) becomes a bank named after it; the files the plug-in stores there are of that kind.

**Changing preset** lets the old notes play out in their own sound (GLOBAL > Tails, on by default).

With [SynthLib](https://github.com/chrispurusha/SynthLib) beside AllAlike (`../../SynthLib`):

```
./do-plugin              # VST3, Audio Unit and application, and installs them
./do-plugin au           # one format: vst3, au or app
./do-plugin --no-install
./do-uncrustify
```

See [`Docs/design.md`](Docs/design.md). GPLv3. Not connected with, or endorsed by, the makers of the instrument.

It is also an application for the Mac, to play without a DAW: see [The applications](../Docs/applications.md).
