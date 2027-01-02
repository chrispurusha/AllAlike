# WavAlike

A synthesizer inspired by the Clavia Nord Wave, as a VST3 and Audio Unit instrument (`aumu WaAl CPur`) for macOS 12 or later.
Two sounds a program, each with two oscillators (analogue shapes with sync, wavetables, FM, noises, samples), a filter of six
types, two LFOs, three envelopes, three morph groups, EQ and chorus; a tube amplifier, delay and reverb over both. Eighteen
voices. Early: compared with an instrument, and some sounds still differ.

**It contains nothing of the instrument's.** It plays wavetables and sampled waves of our own, under the same numbers.

**The instrument's own waves.** If you have its OS update (v2.14), File > Load Waves from OS Update takes them from it: choose
the update itself, or the `os.cab` in its Contents/Resources. The file's checksum and every part of it are checked first, and
a copy is kept so that you are asked once. Forget the OS Update's Waves, in the same menu, goes back.

**Programs and samples.** File > Import takes a whole backup (`.nwb`), a program (`.nwp`), a sample (`.nwi`, `.nsmp`,
`.nsmp3`, `.nsmp4`) or a folder of them. Programs keep the slots, and samples the numbers, that they have on the instrument.
They are kept in `/Users/Shared/ChrisPurusha/WavAlike`. Fifteen starter programs of our own are in the User bank.

**Changing program** lets the old notes play out in their own sound (GLOBAL > Tails, on by default).

With [SynthLib](https://github.com/chrispurusha/SynthLib) and [G2AlikeMaths](https://github.com/chrispurusha/G2AlikeMaths)
beside AllAlike:

```
./do-plugin              # VST3, Audio Unit and application, and installs them
./do-plugin au           # one format: vst3, au or app
./do-plugin --no-install
./do-uncrustify
```

See [`Docs/design.md`](Docs/design.md). GPLv3. Not connected with, or endorsed by, the makers of the instrument.

It is also an application for the Mac, to play without a DAW: see [The applications](../Docs/applications.md).
