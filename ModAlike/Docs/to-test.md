# To test

Built; tried in Ableton Live (owner, 2026-11-22), these not yet checked one by one. Confirmed: delete the line. Failed: move it to todo.md.

- Dial values in their units (plugin notes §7, 2026-12-16): Rate and Detune in Hz, Amount in %, Range in ms, on the panel, while dragging and in the host's parameter list
- Loads in Ableton as an effect (VST3 and AU); its panel opens, resizes, and its dials, lists and menus work; automation moves the panel's dials
- The panel follows a change made in the host (automation, the generic parameter list) and a reopened project
- A saved project reopens with its effect and settings, Stereo, Offset, Chorus Input and Mix included
- Wide at 90 and 180 degrees on headphones; Mid/Side keeps a wide mix's image; Mix 50% has no comb filtering (the dry path lines up)
- Changing LFO Offset jumps the sweep (expected): check it is not a loud click
- Switching effects, Chorus Input, Rate and Maths while playing (2027-01-02): a fifth of a second of the dry sound, no click
- Engine Rate switched while playing: no silence, then no latency; Ableton re-aligns the track
- Maths Fixed against Float on a long Flanger feedback tail; Stage On on bright material
- The latency (31 samples) is compensated: a dry and a processed track stay aligned
- Each effect against the instrument itself, same settings, through its inputs (the engine's modules are Confirmed; the plug-in's
  level and stereo handling are not)
- Flanger Range (2026-11-14): turning Range no longer zippers - Range and FB glide over 125 ms as every dial does
- Double-click a dial: back to its default, undoable in the host
- Shift-drag a dial: a quarter of the movement, in each dial mode but Rotary
- Panel colours (11-17, ../Docs/panel-layout.md Colours): the effects not chosen grey, not dimmed; Anti-alias and Stage flip buttons (Anti-alias grey at 96 kHz); PLUG-IN (was ENGINE) steel blue in the order Anti-alias, Maths, Rate, Stage; OUTPUT sage
- Buttons of two options flip on a click instead of opening a list (2026-11-22, ../Docs/panel-layout.md)
- Panel now SynthLib's synthlibPanelUi (2026-12-13): every dial drags (Vertical/Horizontal/Rotary, Shift fine), double-click resets, lists open and pick, Anti-alias/Stage flip, Controls menu sets the mode and look and they are kept on reload; looks pixel-identical to before
- Undo and redo (2026-12-16, SynthLib synthlibUndo notes): Edit menu first (no File menu), and the circular-arrow buttons at the menu bar's right end (anticlockwise Undo, clockwise Redo, grey when there is nothing, drawn pushed in while held and acting on the release); a dial drag, a double-click to default and a list choice are each one step, named for the control; undoing puts the values back and the host's own undo and automation see each value as an edit; Cmd-Z / Shift-Cmd-Z where the host passes the keys (not in Live)
- The panel on cards (2026-12-22, `../Docs/panel-layout.md`): every page in a host - nothing cut off at the edge or the bottom, dials and lists land where they are drawn
- Bypass (2026-12-22, SynthLib synthlibOnOff notes): a host's bypass button crossfades to the dry sound with no click and no shift in time, in the VST3 and in Logic
