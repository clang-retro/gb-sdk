/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 * Copyright (c) 2026 clang-retro contributors
 *
 * The LCD and VRAM access.
 */
#include <gb/video.h>

/** Wait until the CPU can write VRAM: LCD off, or not in mode 3. Mode 0
 * and mode 1 are long enough for some writes after the test. */
static inline void wait_vram(void)
{
  if (!(REG_LCDC & LCDC_ON))
    return;
  while (REG_STAT & 0x02)
    ;
}

/** Wait for the start of the next VBlank. */
void vid_vsync(void)
{
  if (!(REG_LCDC & LCDC_ON))
    return;
  while (REG_LY == 144)
    ;
  while (REG_LY != 144)
    ;
}

/** Turn the LCD off at the start of a VBlank. */
void lcd_off(void)
{
  if (!(REG_LCDC & LCDC_ON))
    return;
  while (REG_LY < 144)
    ;
  REG_LCDC &= (uint8_t)~LCDC_ON;
}

/** Turn the LCD on with @p lcdc. */
void lcd_on(uint8_t lcdc)
{
  REG_LCDC = (uint8_t)(lcdc | LCDC_ON);
}

/** Write a byte to VRAM. */
void vram_put(volatile uint8_t *dst, uint8_t value)
{
  wait_vram();
  *dst = value;
}

/** Copy @p n bytes to VRAM. */
void vram_copy(volatile uint8_t *dst, const void *src, size_t n)
{
  const uint8_t *s = src;
  while (n--) {
    wait_vram();
    *dst++ = *s++;
  }
}

/** Fill @p n bytes of VRAM. */
void vram_fill(volatile uint8_t *dst, uint8_t value, size_t n)
{
  while (n--) {
    wait_vram();
    *dst++ = value;
  }
}
