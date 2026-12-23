# vyHardware.c

The port, the lock and the MIDI input are SynthLib's `hardwareLink` (its notes); here is only the Voyager's panel.

## 1. Finding the instrument
The Voyager is a DIN instrument behind a MIDI interface, so the port is chosen: Voyager > MIDI Port lists the
destinations, and the name picked is kept in the prefs (`voyagerPort`, default "Voyager"). Destination and source
are the first whose name contains it, any case; the Voyager's MIDI OUT must come back on the same interface for
Link to read its panel.

## 5. The Voyager's panel (2026-12-17)
A Panel Dump request is `F0 04 01 00 05 F7`; the Voyager answers with its Panel Dump, `F0 04 01 <id> 02`, 149
bytes, the sound as it plays now. The input is opened on the first request and kept; a Panel Dump arriving is kept
until polled. A Panel Dump sent to the Voyager replaces that sound and writes nothing to its memory.
