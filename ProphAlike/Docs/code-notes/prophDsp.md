# prophDsp.h

The instrument's signal processor, as far as a program run instruction by instruction needs it. Generated programs
(`prophBrassProgram.inc`) call nothing else.

## §1 Registers and memories
- `c[256]`: the coefficient words, 32 bits, written by the host and by the program.
- `d[256]`: 24-bit data words, addressed from `base`, which moves down one each frame, so a word written at d[n]
  is read at d[n + 1] the next frame: a free one-sample delay for every address.
- `m`, `mr`, `mw`: the 52-bit product register, with the copy its output stage reads; a product written in one
  instruction is read two instructions later, which the generated code follows exactly.
- `a`: the accumulator; `ca`, `id`: the coefficient and data pointers some instructions step.
- The delay memory: 24-bit words addressed from `xba`, which also moves down one each frame, so a read at offset k
  returns what was written k frames before. Reads arrive some instructions after they are asked for; the generated
  code carries each through its own pipeline.

`PROPH_DSP_CHECK` adds a record of every memory write, for comparing a generated program with the instrument's.

## §2 The product register's output
The output stage shifts the 52-bit product left by 0, 2 or 4 places (modes 0-2) or right by 8 (mode 3). In modes
0-2, a product whose top bits would be lost by the shift clips to the largest value of its sign; mode 3 never
clips.
