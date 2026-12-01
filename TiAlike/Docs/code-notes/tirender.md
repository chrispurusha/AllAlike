
## Script lines
`on`/`off` ch note velocity, and since 2026-11-02 `cc` ch n value, which sets page A byte n from that time (a controller is page A's parameter of that number). Until then a `cc` line was read as a note-off of note n.

## State dump
`tools/do-tirender` builds with `-DTI_STATE_DUMP`; with `TI_STATE=file` set, the engine writes one line per voice and
block - `seconds voice tag a b` - for offline comparison of control values with the reference: `cut` (each filter's
cutoff as an index word, 256 + 7680 x control, the control taken before any clamp), `fm` (the FM depth word and the
straight-line word), `fenv` and `aenv` (the filter and amplifier envelope levels). The plug-ins are built without it.
`seconds` counts from the load, so align on a voice's first line.
