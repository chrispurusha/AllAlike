# waSample.c

## 1. A sample file

`.nwi` and the older `.nsmp`: a header of 24 or 44 bytes, then chunks: a tag of three letters, a version, a length. In the
older kind a length covers what follows it too. `map` gives each key a level and a tuning and lists the recordings by their
top key; each `stk` is one recording: root, rate, channels, level, where it loops and where it starts without its attack.
The level a recording was turned down by is put back as it is read, so a loud one may pass 1 and is turned down by its key.

Later files (`.nsmp3`, `.nsmp4`) are read by G2AlikeMaths' `nordSample.c`.

## 2. The packed blocks

Each block has a width for its numbers and an order: the difference from the reading before, or the difference of those
differences, and so on. The channels take turns. A file that runs out, or ends elsewhere than it says, is refused.
