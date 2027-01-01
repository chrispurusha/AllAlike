/*
 * TempestAlike - which of the instrument's categories a sound belongs to.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef TP_KINDS_H
#define TP_KINDS_H

// notes: Docs/code-notes/tpKinds.md

enum {   // in the instrument's order
    eTpKicks,
    eTpSnares,
    eTpHats,
    eTpToms,
    eTpCymbals,
    eTpPercussion,
    eTpNoise,
    eTpBass,
    eTpLead,
    eTpMisc,
    TP_KINDS
};

const char * tp_kind_name(int kind);
int tp_kind_of_bank(const char * bank);   // "01 Kicks"; -1 for a bank that is none of them
int tp_kind_of_sound(const char * name);

#endif // TP_KINDS_H
