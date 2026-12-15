# osCircuit.c / osCircuit.h

A small analogue circuit simulator, for the Drum source's voices (osDrum.c).

## 1. What it solves

Modified nodal analysis: one unknown per node voltage (node 0 is ground and has none) and one per voltage
source and op-amp output current. Every part adds its share to a dense matrix, solved by Gaussian elimination
with partial pivoting; a drum voice has tens of nodes, where a dense solve is cheaper than anything sparse.

Capacitors are integrated with the trapezoidal rule, which keeps a ringing network ringing at the right rate
and does not damp it the way backward Euler does. Nonlinear parts (diodes, transistors, a saturated op-amp)
are linearised about the last guess and the step repeated, Newton's method, up to 60 times or until no node
moves more than 0.1 µV. A step that does not settle keeps its last guess and is counted
(`os_circuit_unsettled()`), so a fault shows up as a number rather than as silence.

## 2. Junctions and transistors

A diode is the Shockley law, saturation current 1e-14 A, with a tiny conductance (1e-12 S) across it so a
node held only by reverse-biased junctions still has a defined voltage. A step's junction voltage is limited
the way SPICE limits it (a logarithmic step past the critical voltage), without which one Newton guess of a
few volts across a forward junction overflows the exponential.

Transistors are the Ebers-Moll transport model: two junctions, a forward beta of 200 and a reverse one of 2,
which is a general-purpose small-signal part. `os_circuit_transistor()` takes the saturation current and the
two betas for a part whose behaviour matters to the sound, such as a transistor used as a variable
resistance across a resonator.

## 3. Op-amps

Ideal while it is in range: the output takes whatever current holds plus and minus equal. Real ones run from
±15 V rails and cannot go past about ±13.5 V, and a drum's resonator is struck hard enough to reach that, so
an output solved beyond the swing is held at the rail for that step and the step solved again; it lets go
once its inputs would pull it back inside. A smooth open-loop law (a tanh with finite gain) was tried first
and left Newton unsettled on almost every step: the gain makes the system too stiff to linearise.

## 4. Start and step

`os_circuit_start()` first finds where the circuit rests - capacitors open, sources at their initial values -
so a voice starts from its own quiescent state rather than from every node at zero, which would strike it
with a power-on transient. It then sets the step; `os_circuit_step()` advances one step of that length.

## 5. Knee
A current from one node to another set by a third node's voltage, zero below a knee and rising with a
constant slope past it, joined smoothly: slope/width ln(1 + e^(width (sign v - knee))). It stands for a part
whose current is easier to describe by its measured law than by its physics - such as a transistor
conducting backwards when a signal swings past it - and gives that law a single number to scale.
