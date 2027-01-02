# waLibrary.c

One library for every instance in the process, in WavAlike's folder (SynthLib's `synthlibFolder.h`):

| | |
|---|---|
| `OS Update/os.cab` | a copy of the user's update, if they gave one |
| `Samples/` | the instrument's samples, up to 99 |
| `Samples/1 <name>/` | another backup's, for the banks whose names start with `<name>` |
| `Banks/<name>/` | programs, 128 a bank |

## 1. Names and places

A program names a sample by number. A file that came out of an instrument holds its own; any other may start its name with one
("07 Choir"), or takes the first free place. Maker's marks and versions are cut from the names shown.

A number means nothing without the samples that were on the instrument with it. So each backup's samples are a set of their
own: a set has 100 places, and a bank's programs count from its set's first.

Programs sit in the slots they have on the instrument, and an empty slot there is empty here. Only a second program for one
slot, or a file without one, goes to the first free slot.

## 2. Seats

A slot asks for a sample through its seat. A worker thread decodes it, and the audio thread takes it when it is ready: it never
waits, opens a file or frees memory. Six instruments nobody plays are kept. Wavetables are made the same way, when first asked for.

## 3. Bringing files in

A backup (`.nwb`, a stored zip), a folder, `.nwp`, `.nwi`, `.nsmp`, `.nsmp3` or `.nsmp4`. Programs become a new bank, samples
are copied. A backup's samples go to `Samples/` if that is empty, else to a set of their own.

## 4. Whose waves

`tWaves` is one source of tables and sampled waves: those made here, or an update's. Another source replaces it whole; the
old one is kept until nothing plays, as a voice may still be reading it. Forgetting an update deletes our copy only.
