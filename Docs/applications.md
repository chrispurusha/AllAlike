# The applications, and the librarian

Every instrument here is also an application for the Mac: the same instrument in a window of its own, with no DAW. ModAlike is
an effect and has none. The application and the plug-in are separate files; either works without the other.

For the seven modelled on an instrument you may own - Nl3Alike (Nord Lead 3), ProphAlike (Prophecy), Pulse2Alike (Pulse 2),
Sn2Alike (Supernova II), TiAlike (Virus TI), VoyAlike (Voyager) and Z1Alike (Z1) - the application also has a **librarian**,
which reads and writes the sounds in the instrument's own memory.

**The librarian is new.** It has been checked against simulated instruments, and not yet against real ones. Before you write to
an instrument for the first time, keep a backup of it made some other way, and try one sound in a place you can spare.

## Installing

Drag the application from the `.dmg` to Applications, then in Terminal, once:

```
xattr -dr com.apple.quarantine /Applications/Nl3Alike.app
```

ChrisPurushaInstaller does both for you.

## Playing

The window is the plug-in's own, with the same presets, menus and pages. What a DAW would provide is in the Mac's menu bar:

| Menu | |
|---|---|
| Audio | the output, and the buffer size: smaller answers the keys sooner, larger is safer if the sound breaks up |
| MIDI | which keyboard plays it (all of them to begin with) and on which channel |
| Play | Play / Stop and the tempo, for arpeggiators, sequencers and synced LFOs; All Notes Off |
| Window | the librarian, where there is one, and a short help for it |

Play and the tempo are also at the right of the title bar. Another program can play the application too: it appears as a MIDI
destination with its name. The sound is kept as you leave it and is there again the next time.

Link, Engine and Notes work as they do in the plug-in: see
[Using a plug-in as the editor of the real instrument](hardware-link.md). Only one of the application and the plug-in can have the
instrument at a time. The other reads BUSY.

## The librarian

### Setting it up

1. Connect the instrument with MIDI **both ways**, by USB or an interface. Reading needs its MIDI OUT to reach the Mac.
2. Choose its port in the window's MIDI menu (Voyager > MIDI Port on VoyAlike; found by itself on Pulse2Alike and TiAlike).
   On the GLOBAL page, set the Channel, and on Nl3Alike the SysEx ID, to the instrument's own.
3. Turn the instrument's **Memory Protect** off if you want to write to it. Reading works with it on.
4. Open **Librarian**, at the right of the title bar.

### Reading

The left list is the instrument's memory, the right one the presets on this Mac. **Read Bank** reads the bank shown, **Read All**
everything; a bar shows how much is left. An empty place on some instruments does not answer, and stays blank. What was read is
kept, and is shown with its date the next time.

A place whose sound is also among your presets says which one.

### Arranging

Choose sounds by clicking, or a run of them with Shift. Then:

| To | Do |
|---|---|
| copy a sound into your presets | drag it to the right, or **Copy >**. It asks first, and saves the presets at once |
| put a preset in the instrument | drag it to the left, or **< Copy** |
| change two places over | drag one onto the other, in the left list |
| rename | **Rename** |
| see what differs between two sounds | choose one on each side, then **Compare** |
| hear a sound in the application | double-click it, or **Load in Editor** |
| use a file | **Open File** takes a `.syx` file whose sounds say their place; **Save File** makes one of the sounds chosen |
| go back | **Undo Changes** |

**Nothing on the left has reached the instrument yet.** Changed places say *changed, not written* until you write them.

### Writing

**Write Changes** sends only the places you changed:

1. It reads those places again and saves what is there to a file.
2. It asks, naming each sound and what it replaces. Cancel writes nothing.
3. It writes. Leave the instrument on, and do not play it.
4. It reads them back, and tells you whether they are the same. Any that are not stay marked as changes.

To undo a write, use Open File on the newest file in
`~/Library/Application Support/<application>/Backups`, then Write again.

### Particular to an instrument

- **Virus TI**: banks A to D can be written. The others are read only.
- **Supernova II**: it can only send whole banks, so writing one sound reads its bank first and again afterwards.
- **Voyager**: read a place before copying a preset to it. The Voyager keeps settings there that a preset does not hold, and they
  are left as they are.
- **Pulse 2**: its last place, P500, is never written.

### When it does not work

| It says | Look at |
|---|---|
| Its MIDI port is not there | is it on, and is its port chosen in the main window? |
| Another copy is using it | turn Link off in the plug-in, in whichever project has it |
| It did not answer | MIDI in both directions, and the Channel or SysEx ID |
| Some did not read back the same | Memory Protect on the instrument |

## Not there yet

- Applications for Windows and Linux.
- Following MIDI clock from another machine.
- Separate outputs: a drum that 808Alike or 909Alike sends to its own output is heard in the main one.
