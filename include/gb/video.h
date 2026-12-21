/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 * Copyright (c) 2026 clang-retro contributors
 *
 * gb/video.h: the LCD, tiles and tile maps.
 *
 * The CPU can write VRAM only when the LCD is off, or in modes 0 to 2
 * (not while the LCD reads it, mode 3). These functions wait for that.
 */
#ifndef GB_VIDEO_H
#define GB_VIDEO_H

#include <stddef.h>
#include <stdint.h>

#include <gb/hardware.h>

/** Wait for the start of the next VBlank (LY 144). Interrupts can be on
 * or off. */
void vid_vsync(void);

/** Turn the LCD off, at the start of a VBlank. The LCD must not be turned
 * off at another time. */
void lcd_off(void);

/** Turn the LCD on with the LCDC bits @p lcdc (LCDC_ON is added). */
void lcd_on(uint8_t lcdc);

/** Copy @p n bytes from @p src to VRAM at @p dst, waiting for the LCD as
 * needed. */
void vram_copy(volatile uint8_t *dst, const void *src, size_t n);

/** Set @p n bytes of VRAM at @p dst to @p value. */
void vram_fill(volatile uint8_t *dst, uint8_t value, size_t n);

/** Write a byte to VRAM, waiting for the LCD as needed. */
void vram_put(volatile uint8_t *dst, uint8_t value);

#endif
