# The MPC screens

Each plug-in has its own touch pages, Q-Link layout, Sounds mode tile and Track Edit icon on the MPC and Force.
They come from two things in the product's folder, and `tools/do-mpc` builds them into `Plugin Skins/`:

| | |
|---|---|
| `<Product>/mpc/ui.json` | The pages. The SDK's `docs/ui-guide.md` says what it may hold; `tools/mpc-ui.py` says what we add to it (function key and place behind it, section headings, short labels) |
| `<Product>/mpc/browser_images/` | The tile (270 x 110) and icon (64 x 64), drawn by the SDK's `tools/make_tile.py`. ModAlike has none: only instruments do |

The first `ui.json` files were written from the desktop panels' own tables (2026-12-25), so sections, short names and
section colours match the desktop. They are edited by hand from now on: a parameter added to a panel is added there too.

## Rules

- A page is a 4 x 4 grid, and a row is one group of four Q-Links. A section starts on a new row unless it fits whole in
  what is left of the last one.
- Six function keys, up to eight pages behind each (press the key again), 32 pages in all. The first page is the one to
  play from.
- On/Off, and lists of two to four short names, are buttons; longer lists are a knob with a menu; levels and envelope
  stages are faders; everything else is a knob.
- `param` is the name the MPC gets, which SynthLib's VST2 wrapper cuts to 31 characters; `nth` picks between two that
  are the same after that.

## What is not on a page

Presets and parameters keep everything; these have no control on the MPC's screen:

- **Z1Alike** (393 of 1698 shown) and **ProphAlike** (351 of 826): most modulation sources and amounts, the performance
  editor, keyboard and velocity scaling of the envelopes. Z1Alike also leaves out the settings of the insert effects.
- **OneShot**: the drum circuits' part values, the kick's fade and a few of the percussion's settings.
- The hardware link, everywhere: these builds have none.

Checked with the SDK's validator and preview only; not yet on a machine.
