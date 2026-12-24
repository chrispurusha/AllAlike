/*
 * AllAlike - a digitally controlled oscillator's period and pulse width.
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
// Notes: Docs/code-notes/pvDco.md - "// notes §k" refers there.

#ifndef __PV_DCO_H__
#define __PV_DCO_H__

#include <stdint.h>

#define PV_DCO_CLOCK_HZ          (12000000.0)
#define PV_PITCH_PER_SEMITONE    (256)
#define PV_PITCH_MAX             (196 * PV_PITCH_PER_SEMITONE)
#define PV_WIDTH_MAX             (0x7E00)
#define PV_WIDTH_SQUARE          (0x8000)   // notes §3: an exact half cycle

uint32_t pv_dco_period_ticks(int32_t pitch);   // notes §2
double pv_dco_pulse_fraction(int32_t width);   // notes §3: of the cycle the pulse is high

#endif // __PV_DCO_H__
