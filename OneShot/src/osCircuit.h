/*
 * OneShot - a one-sample player, as a VST3 and Audio Unit instrument.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the
 * GNU General Public License as published by the Free Software Foundation, either version 3 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without
 * even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If
 * not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/osCircuit.md - "// notes §k" refers there.

#ifndef __OS_CIRCUIT_H__
#define __OS_CIRCUIT_H__

#include <stdbool.h>

// notes §1: a small analogue circuit, solved one time step at a time; node 0 is ground
typedef struct tOsCircuit tOsCircuit;

tOsCircuit * os_circuit_new(int nodes);
void os_circuit_free(tOsCircuit * c);

void os_circuit_resistor(tOsCircuit * c, int a, int b, double ohms);
int os_circuit_variable_resistor(tOsCircuit * c, int a, int b, double ohms); // returns its handle
void os_circuit_set_resistance(tOsCircuit * c, int resistor, double ohms);   // from the next step
void os_circuit_capacitor(tOsCircuit * c, int a, int b, double farads);
int os_circuit_source(tOsCircuit * c, int plus, int minus, double volts);    // returns its handle
void os_circuit_set_source(tOsCircuit * c, int source, double volts);
void os_circuit_diode(tOsCircuit * c, int anode, int cathode);
void os_circuit_npn(tOsCircuit * c, int collector, int base, int emitter);   // notes §2: a generic small-signal part
void os_circuit_transistor(tOsCircuit * c, int collector, int base, int emitter, bool pnp, double is, double bf, double br);
void os_circuit_pnp(tOsCircuit * c, int collector, int base, int emitter);
void os_circuit_knee(tOsCircuit * c, int from, int to, int control, double slope, double width, double knee, double sign); // notes §5
void os_circuit_opamp(tOsCircuit * c, int plus, int minus, int out);                                                       // notes §3: ideal, saturating at the rails

bool os_circuit_start(tOsCircuit * c, double step);                                                                        // notes §4: rests, then steps of this many seconds
bool os_circuit_step(tOsCircuit * c);
double os_circuit_voltage(const tOsCircuit * c, int node);
int os_circuit_unsettled(const tOsCircuit * c);   // steps that did not converge

#endif // __OS_CIRCUIT_H__
