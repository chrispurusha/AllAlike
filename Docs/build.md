# Building AllAlike

SynthLib sits beside this repo:

```
git clone --recurse-submodules https://github.com/chrispurusha/SynthLib.git
git clone https://github.com/chrispurusha/AllAlike.git
cd AllAlike/Pulse2Alike && ./do-plugin
```

Each plug-in builds and releases on its own, from its own folder. See
[SynthLib's build notes](https://github.com/chrispurusha/SynthLib/blob/main/Docs/build.md) for what it needs.

Windows and Linux VST3s are cross-built on the Mac: `tools/do-windows-plugin all` (llvm-mingw), and
`../SynthLib/tools/do-linux-plugin Pulse2Alike` (zig), which takes any of the folders here.

## Releases

Every plug-in carries AllAlike's own version, from the `VERSION` file here: a build (`./do-plugin`, `./do-plugins`,
the Windows scripts) reads it unless a version is given. Change it there, once, for a new version.

`./do-release` builds every plug-in into one `.dmg`, `AllAlike-<version>.dmg`, then the same for Windows into one `AllAlike-<version>-windows.zip` (an `x64` and an `arm64` folder of VST3s; `./do-release-windows` alone builds just that), then for Linux into one
`AllAlike-<version>-linux.tar.gz` (VST3s, each bundle holding x86_64 and aarch64; `./do-release-linux` alone builds just
that, `ALLALIKE_RELEASE_SKIP_LINUX=1` leaves it out), and last the plug-ins the Akai MPC and Force can run into one
`AllAlike-<version>-mpc.zip` (`./do-release-mpc`, `ALLALIKE_RELEASE_SKIP_MPC=1`; [Docs/mpc.md](mpc.md)), tagged `V<version>`, with the same arguments. The Linux synths keep
their presets and settings in `~/.config/<plug-in>`.

What to expect from each plug-in is in [release-expectations.txt](release-expectations.txt), which every `Read Me First.txt` includes: edit it for each release.
