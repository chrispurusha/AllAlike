# tiAtomizer.c - the live input cut into slices

## 1. What it is
Page D 126: 0 is off, 1 to 16 how often a slice is recorded again. The keys do not play notes, they choose slices.

## 2. Slices
- Keys 40 to 47: 48, 24, 16, 12, 8, 6, 4 and 3 ninety-sixths of a whole note at the host's tempo.
- Keys 48 up: the period of the note two octaves below the key, so a slice has a pitch; Pitch Bend moves it.

The first slice is heard live while it is recorded, then loops with hard edges. At 1 it is never recorded again; at N, 2 or more,
every Nth slice is. Checked against the reference: key 60 loops 674 samples at 44.1 kHz, 72 338, and the pattern of live and
looped slices at 2 and 3 is the same.

## 3. The other keys
38 plays each slice there and back. 37 or 39 alone mutes, both together sound. 36, a beat tracker on the instrument, does
nothing here.

## 4. Several keys
A second slice key changes only the length; what was recorded stays. Letting go of the last one pressed ends the slice,
whatever else is down.
