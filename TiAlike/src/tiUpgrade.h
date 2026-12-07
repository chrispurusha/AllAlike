/*
 * TiAlike - bringing a Single from an older format up to the current one.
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
// Notes: Docs/code-notes/tiUpgrade.md

#ifndef __TI_UPGRADE_H__
#define __TI_UPGRADE_H__

#include <stdint.h>

#define TI_SINGLE_FORMAT    (12)   // page A byte 0 of a Single in the current format

// notes §1: the four pages of one Single, changed in place; a Single already current is left alone
void ti_single_upgrade(uint8_t * a, uint8_t * b, uint8_t * c, uint8_t * d);

#endif
