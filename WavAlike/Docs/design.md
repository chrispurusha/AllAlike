# WavAlike: design

Started 2027-01-02 (owner). Inspired by the Clavia Nord Wave.

- `src/waEngine.c`, `waOsc.c`, `waFilter.c`, `waEffects.c`: the sound, written for this plug-in and set by ear and measurement.
- `src/waWaves.c`: wavetables and sampled waves of our own. `waUpdate.c`: the instrument's, out of a file the user brings.
- `src/waProgram.c`, `waSample.c`: the instrument's program and sample files.
- `plugin/waPlugin.c`, `waParams.c`, `waSound.c`, `waLibrary.c`, `waEditor.c`, `waFrontPanel.c`: parameters, library, panel.

Nothing of the instrument's is in the repository or a release: no waves, samples, programs or code.

Two sounds (slots) a program, as the instrument has; 18 voices. Banks keep the instrument's slots one to one.
