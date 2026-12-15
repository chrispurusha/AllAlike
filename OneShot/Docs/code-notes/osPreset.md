# osPreset.c

A OneShot preset (`.oneshot`, 2026-12-14) is a whole instance as plain text: each layer's sample and every one of its
controls, plus the instance's Oversample and Tails. Text so that one can be read, edited by hand, or written by a
script that makes presets from some other source.

    OneShot preset 1
    name = Deep Kick
    oversample = Off
    tails = On

    # layer 1
    layer 1 sample = Samples/Deep Kick Click.wav
    layer 1 0 = 0.811023622   # Volume: ...
    ...

## 1. Reading
The first line names the format and its version; a newer version than this build knows is refused rather than half
read. After it, `key = value` lines in any order; `#` starts a comment, and anything after the value is ignored.
`layer <n> <id>` sets layer n's control by its parameter id - the same ids host projects save, appended to and never
reused (osParams.h) - as a normalized value 0..1; the name after the `#` is only for reading. Every control the file
does not mention loads at its default, so a preset from before a control existed loads with that control at its
default, and an id this build does not know is skipped. A layer with no `sample` line, or an empty one, loads
empty. A relative sample path is taken from the preset's own folder.

## 2. Writing
Every layer and every control is written, empty layers included, so a preset loads to the same sound whatever was
loaded before it. A sample beside the preset or in a folder below it is written relative to the preset's folder, so
a folder holding presets and their samples can be moved or shared as a whole; any other sample is written as its full
path. Values are written to 17 significant figures, so each reads back as exactly the value saved.

## 3. The Global tab (2026-12-15)
`global <i> = <value>`, one line per Global control in `kOsGlobal*` order, normalized, followed by a comment with its
text. A preset without these lines loads the defaults. An older build skips the lines it does not know, so the format
stays at 1. A layer with Source = Body needs no sample. If it names one, the file is not read on load and is kept for
when Source goes back to Sample.

## 4. Oversample phase
`oversample phase = Linear | Minimum`, after `oversample`. A preset without the line loads Linear, which is what it
was made with.

## 5. A layer's wave
`layer N wave = <file>`, named relative to the preset like a sample, and written only when the layer has one: the
single cycle a Body layer's Drive Mode Wave mixes in (osBody §12).
