/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 * Copyright (c) 2026 clang-retro contributors
 *
 * gb/console.h: a text console of 20x18 characters on the background, for
 * printf() and the other output to stdout and stderr.
 *
 * The console uses tiles 0x20-0x7F (characters 0x20-0x7F of ASCII) at
 * 0x8000 and tile map 0 at 0x9800. It turns the LCD on with the
 * background on.
 */
#ifndef GB_CONSOLE_H
#define GB_CONSOLE_H

#include <stddef.h>

/** Set up the console: the font, the palette and a clear map, and turn
 * the LCD on. After it, stdout and stderr also write to the console. */
void console_init(void);

/** Gives true after console_init(). */
int console_active(void);

/** Write @p n characters to the console. '\n' starts a new line; the
 * console scrolls up at the bottom. */
void console_write(const char *s, size_t n);

/** Clear the console and put the cursor at the top left. */
void console_clear(void);

#endif
