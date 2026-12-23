# wvFilter

## 1. The ladder
Four transistor-pair stages, dv/dt = w (tanh v[n-1] - tanh v[n]), the last capacitor 820 pF against 620. Solved implicitly with each tanh replaced by its slope at the current state.
Checked against a transistor-level circuit simulation.

## 2. The converters
**17 mV a step, inferred, not read.** The drawing has a 1K resistor in each converter's range pin, whose effect depends on how the pins are read (11 or 40 mV). 17 mV is what makes key follow 3 one octave an octave,
as the owner's manual says; it also puts the resonance trimmer near its middle and lets the amplifier open. 20 steps an octave, 12.6 octaves over the dial. The first version used 10 mV: a filter that hardly closed.
The cutoff is exponential through the drawn divider, the resonance linear above its threshold through the trimmer. Top cutoff (20 kHz) and trimmer (4.7K) are GLOBAL dials.

## 3. The amplifier
Gain = ((code + 8) / 257) ^ 4.12: fitted to measurements of the loudness dial, 0.4 dB rms from dial 12 up. An earlier curve held the top far too long: decays seemed to hang and then drop.
The same measurements agree with the control program's envelope steps, one every 36.7 ms, and with the wave envelope's times.
