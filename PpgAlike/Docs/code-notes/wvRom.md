# wvRom

## 1. Which ROM
Addresses are the processor's. The six chips are mapped from 0x4000 up, 8 KB each; the last exists in two versions (6e0, 6e1), either is accepted.
Only V6 is supported, because the control law reads its tables at fixed addresses: a hash of those three tables decides, not one of the whole file, so
differing copies of the last chip pass. The directory is walked once before use, so a damaged file cannot send the loader out of bounds.

## 2. The loader
A table is a list of (wave, slot) pairs up to slot 60. Between two of them the loader repeatedly averages the nearest filled slots into the middle of an
empty run. **It marks a filled slot with its wave number, so wave 0 reads as empty.** In table 4, whose middle key is wave 0, the scan for the next filled
slot then runs past the marks into the waves, and the average is taken with memory far beyond them. The port keeps the work area and what follows it for that reason;
stopping at the edge gave 34 wrong waves. The second half of each wave is the first mirrored and inverted. Slots 60-63 are the same in every table.
