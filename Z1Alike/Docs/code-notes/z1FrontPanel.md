# z1FrontPanel.c - the PANEL page (2026-12-22)

SynthLib's `synthlibFrontPanel.md` has the parts, the display and the press; here is only this instrument's.

## 1. Layout
The whole keyboard at its own proportions, sliding under the page (`synthlibFrontPanel.md` §12).

## 2. The knobs
Filter and envelope knobs are their parameters; FILTER SELECT says which filter's envelope they turn. The X-Y pad's axes also
have dials on the CONTROL tab.

## 3. The display's pages
Five parameters to a tab, tabs to a page, pages to a section, with the instrument's names. An oscillator's or effect's own
sections follow the type chosen, and the page moves if that changes. COMPARE plays the stored sound and puts the edits back
(`synthlibPanelUi.md` §25). INT/CARD steps by two banks. MULTI, MIDI and the arpeggio's INT/CARD have no counterpart.

## 4. The whole panel (2026-12-29)

Asked for in AllAlike issue 22. "Whole Panel", on the plate under the keyboard, opens a window of 1400 x 500 with the panel at
the size it has under its tab, and no map or tabs; "Back to Tabs" returns to the tab and the window size left. Controls has the
same choice from any tab. Both windows are resized by dragging, each to its own shape and remembering its own size.

It is each instance's own choice (`whole` in `tZ1Plugin`), kept while the instance lives and not in the project. The resize is
asked for at the end of a release, when nothing of the panel's is running (`resize_for_layout()`). Where a host refuses, the
panel is drawn to the width there is. See synthlibPlugin.h notes §25b in SynthLib.
