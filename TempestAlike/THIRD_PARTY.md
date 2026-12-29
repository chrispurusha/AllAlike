# Third-Party Software

TempestAlike is licensed under the **GNU General Public License v3.0** (see `LICENSE`).

Checked against the built plug-in, 2026-12-29 (`otool -L`, `nm`): two third-party components are linked in, and
everything else is an Apple system framework or library. Check again when the source list in `do-plugin` changes.

## FreeType 2 (statically linked)

- **Website**: https://freetype.org
- **Licence**: The FreeType Project License (FTL) - `SynthLib/ThirdParty/freetype/docs/FTL.TXT`

FreeType is dual-licensed FTL or GPLv2, and this project takes the **FTL** option: FreeType's own `LICENSE.TXT` says
the FTL "is compatible to the GNU General Public License version 3, but not version 2".

**Binary redistribution obligation (FTL §2):** the distribution's documentation must say the software is based in
part on the work of the FreeType Team. AllAlike's `do-release` writes that into the `.dmg`'s `Read Me First.txt` and
copies `FTL.TXT` into its `Licences/` folder. The panel draws its text with it.

## VST3 SDK - interface headers and IID definitions (statically linked, VST3 only)

- **Website**: https://github.com/steinbergmedia/vst3sdk
- **Licence**: MIT, Copyright (c) 2025 Steinberg Media Technologies GmbH

Parts of `pluginterfaces/` and `public.sdk/source/vst/vstinitiids.cpp`; no CMake, no VSTGUI, no helper classes.

**Binary redistribution obligation (MIT):** the copyright and permission notice travels with the binary -
`do-release` copies the SDK's `LICENSE.txt` into the `.dmg`'s `Licences/` folder.

## Not in the binary

**GLFW** (zlib/libpng): its headers only, for SynthLib's key constants; a plug-in is handed a window by its host.
