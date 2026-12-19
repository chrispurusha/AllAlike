/*
 * AllAlike - what Linux builds need beside SynthLib: the panel font, and the macOS thread-naming call.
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

// Linux's part of what tools/windows/alikeCompat.h is to Windows, given to every file of a Linux build with -include.

#ifndef __ALIKE_LINUX_H__
#define __ALIKE_LINUX_H__

#if defined (__linux__) && !defined (__cplusplus)

// glibc's extensions (dladdr, pthread_setname_np, strcasestr ...), as macOS has its own by default. Defined here,
// ahead of every system header, since the first one included fixes what the rest declare.
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <pthread.h>

// macOS names only the calling thread; glibc takes the thread as well. As tools/windows/alikeCompat.h does.
#define pthread_setname_np(name) pthread_setname_np(pthread_self(), (name))

// The panel font: Arial if it is installed, or Liberation Sans, which has Arial's metrics; NULL if neither is found.
// The Mac reads Arial from /System/Library/Fonts, Windows from its fonts folder (tools/windows/alikeWin.c).
const char * alike_font_path(void);

#endif // __linux__ && !__cplusplus

#endif // __ALIKE_LINUX_H__
