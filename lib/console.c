/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 * Copyright (c) 2026 clang-retro contributors
 *
 * The text console on the background (gb/console.h).
 */
#include <gb/console.h>
#include <gb/hardware.h>
#include <gb/video.h>

#define COLS 20 /* visible columns */
#define ROWS 18 /* visible rows */
#define FIRST 0x20 /* the first character of the font */

/** The font: characters 0x20-0x7F, one byte a row, bit 7 at the left. */
extern const uint8_t __console_font[96][8];

static uint8_t col, row, top; /* the cursor, and the map row at the top */
static uint8_t ready;

/** Clear map row @p r (all 32 cells). */
static void clear_row(uint8_t r)
{
  vram_fill(GB_MAP0 + (unsigned)r * 32, ' ', 32);
}

/** Clear the console and put the cursor at the top left. */
void console_clear(void)
{
  vram_fill(GB_MAP0, ' ', 32 * 32);
  col = row = top = 0;
  REG_SCY = 0;
  REG_SCX = 0;
}

/** Load the font and set up the background. */
void console_init(void)
{
  lcd_off();
  volatile uint8_t *t = GB_TILES0 + FIRST * 16;
  for (unsigned c = 0; c < 96; c++)
    for (unsigned y = 0; y < 8; y++) {
      /* Color 3 (black) where the glyph has a pixel. */
      *t++ = __console_font[c][y];
      *t++ = __console_font[c][y];
    }
  console_clear();
  REG_BGP = GB_PALETTE(0, 1, 2, 3);
  lcd_on(LCDC_BG_ON | LCDC_TILES0);
  ready = 1;
}

/** Gives true after console_init(). */
int console_active(void)
{
  return ready;
}

/** Start a new line, and scroll when the cursor leaves the screen. */
static void new_line(void)
{
  col = 0;
  row = (uint8_t)((row + 1) & 31);
  if (((row - top) & 31) == ROWS) {
    top = (uint8_t)((top + 1) & 31);
    REG_SCY = (uint8_t)(top * 8);
  }
  clear_row(row);
}

/** Write @p n characters. */
void console_write(const char *s, size_t n)
{
  if (!ready)
    console_init();
  while (n--) {
    unsigned char c = (unsigned char)*s++;
    if (c == '\n') {
      new_line();
      continue;
    }
    if (c == '\r') {
      col = 0;
      continue;
    }
    if (col == COLS)
      new_line();
    if (c < FIRST || c > 0x7F)
      c = '?';
    vram_put(GB_MAP0 + (unsigned)row * 32 + col, c);
    col++;
  }
}
