/*
 * WavAlike - the panel's values and a program's, one from the other.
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
#ifndef WA_SOUND_H
#define WA_SOUND_H

#include <stdbool.h>
#include <stddef.h>

#include "waProgram.h"

void wa_sound_program(const double * values, tWaProgram * p);        // what the panel shows, as a program
void wa_sound_values(const tWaProgram * p, double * values);         // and back: only what a program holds
size_t wa_sound_text(const tWaProgram * p, char * out, size_t len);  // as a factory preset's lines

#endif // WA_SOUND_H
