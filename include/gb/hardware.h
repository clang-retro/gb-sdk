/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 * Copyright (c) 2026 clang-retro contributors
 *
 * gb/hardware.h: the memory map and the I/O registers of the Game Boy
 * and the Game Boy Color, from the public documentation (Pan Docs).
 */
#ifndef GB_HARDWARE_H
#define GB_HARDWARE_H

#include <stdint.h>

/** An I/O register at 0xFF00 + @p off. */
#define GB_REG(off) (*(volatile uint8_t *)(0xFF00u + (off)))

/* The memory areas. */
#define GB_ROM0 ((const uint8_t *)0x0000)   /**< ROM bank 0, 16 KiB */
#define GB_ROMX ((const uint8_t *)0x4000)   /**< switchable ROM bank */
#define GB_VRAM ((volatile uint8_t *)0x8000) /**< video RAM, 8 KiB */
#define GB_TILES0 ((volatile uint8_t *)0x8000) /**< tiles 0-255 (unsigned) */
#define GB_TILES1 ((volatile uint8_t *)0x8800) /**< tiles -128-127 (signed) */
#define GB_MAP0 ((volatile uint8_t *)0x9800) /**< tile map 0, 32x32 */
#define GB_MAP1 ((volatile uint8_t *)0x9C00) /**< tile map 1, 32x32 */
#define GB_SRAM ((volatile uint8_t *)0xA000) /**< cartridge RAM */
#define GB_WRAM ((volatile uint8_t *)0xC000) /**< work RAM, 8 KiB */
#define GB_OAM ((volatile uint8_t *)0xFE00)  /**< sprite attributes, 160 bytes */
#define GB_HRAM ((volatile uint8_t *)0xFF80) /**< high RAM, 127 bytes */

/* Joypad and serial. */
#define REG_P1 GB_REG(0x00)   /**< joypad */
#define REG_SB GB_REG(0x01)   /**< serial data */
#define REG_SC GB_REG(0x02)   /**< serial control */
/* Timer. */
#define REG_DIV GB_REG(0x04)  /**< divider, 16384 Hz */
#define REG_TIMA GB_REG(0x05) /**< timer counter */
#define REG_TMA GB_REG(0x06)  /**< timer reload value */
#define REG_TAC GB_REG(0x07)  /**< timer control */
#define REG_IF GB_REG(0x0F)   /**< interrupt requests */
/* Sound. */
#define REG_NR10 GB_REG(0x10)
#define REG_NR11 GB_REG(0x11)
#define REG_NR12 GB_REG(0x12)
#define REG_NR13 GB_REG(0x13)
#define REG_NR14 GB_REG(0x14)
#define REG_NR21 GB_REG(0x16)
#define REG_NR22 GB_REG(0x17)
#define REG_NR23 GB_REG(0x18)
#define REG_NR24 GB_REG(0x19)
#define REG_NR30 GB_REG(0x1A)
#define REG_NR31 GB_REG(0x1B)
#define REG_NR32 GB_REG(0x1C)
#define REG_NR33 GB_REG(0x1D)
#define REG_NR34 GB_REG(0x1E)
#define REG_NR41 GB_REG(0x20)
#define REG_NR42 GB_REG(0x21)
#define REG_NR43 GB_REG(0x22)
#define REG_NR44 GB_REG(0x23)
#define REG_NR50 GB_REG(0x24) /**< master volume */
#define REG_NR51 GB_REG(0x25) /**< panning */
#define REG_NR52 GB_REG(0x26) /**< sound on/off */
#define GB_WAVE ((volatile uint8_t *)0xFF30) /**< wave pattern, 16 bytes */
/* LCD. */
#define REG_LCDC GB_REG(0x40) /**< LCD control */
#define REG_STAT GB_REG(0x41) /**< LCD status */
#define REG_SCY GB_REG(0x42)  /**< background scroll Y */
#define REG_SCX GB_REG(0x43)  /**< background scroll X */
#define REG_LY GB_REG(0x44)   /**< current line, 0-153 */
#define REG_LYC GB_REG(0x45)  /**< line compare */
#define REG_DMA GB_REG(0x46)  /**< OAM DMA source (high byte) */
#define REG_BGP GB_REG(0x47)  /**< background palette */
#define REG_OBP0 GB_REG(0x48) /**< sprite palette 0 */
#define REG_OBP1 GB_REG(0x49) /**< sprite palette 1 */
#define REG_WY GB_REG(0x4A)   /**< window Y */
#define REG_WX GB_REG(0x4B)   /**< window X + 7 */
/* Game Boy Color. */
#define REG_KEY1 GB_REG(0x4D)  /**< speed switch */
#define REG_VBK GB_REG(0x4F)   /**< VRAM bank */
#define REG_HDMA1 GB_REG(0x51) /**< VRAM DMA source high */
#define REG_HDMA2 GB_REG(0x52) /**< VRAM DMA source low */
#define REG_HDMA3 GB_REG(0x53) /**< VRAM DMA destination high */
#define REG_HDMA4 GB_REG(0x54) /**< VRAM DMA destination low */
#define REG_HDMA5 GB_REG(0x55) /**< VRAM DMA length, mode and start */
#define REG_RP GB_REG(0x56)    /**< infrared port */
#define REG_BCPS GB_REG(0x68)  /**< background palette index */
#define REG_BCPD GB_REG(0x69)  /**< background palette data */
#define REG_OCPS GB_REG(0x6A)  /**< sprite palette index */
#define REG_OCPD GB_REG(0x6B)  /**< sprite palette data */
#define REG_SVBK GB_REG(0x70)  /**< WRAM bank */
#define REG_IE GB_REG(0xFF)    /**< interrupt enable */

/* LCDC bits. */
#define LCDC_BG_ON 0x01      /**< background (and window) on */
#define LCDC_OBJ_ON 0x02     /**< sprites on */
#define LCDC_OBJ_8X16 0x04   /**< 8x16 sprites */
#define LCDC_BG_MAP1 0x08    /**< background map at 0x9C00 */
#define LCDC_TILES0 0x10     /**< background tiles at 0x8000 (unsigned) */
#define LCDC_WIN_ON 0x20     /**< window on */
#define LCDC_WIN_MAP1 0x40   /**< window map at 0x9C00 */
#define LCDC_ON 0x80         /**< LCD on */

/* STAT bits. */
#define STAT_MODE 0x03       /**< mode: 0 HBlank, 1 VBlank, 2 OAM, 3 transfer */
#define STAT_LYC 0x04        /**< LY == LYC */
#define STAT_HBLANK_IRQ 0x08
#define STAT_VBLANK_IRQ 0x10
#define STAT_OAM_IRQ 0x20
#define STAT_LYC_IRQ 0x40

/* Interrupt bits (IE and IF). */
#define IRQ_VBLANK 0x01
#define IRQ_STAT 0x02
#define IRQ_TIMER 0x04
#define IRQ_SERIAL 0x08
#define IRQ_JOYPAD 0x10

/* TAC bits. */
#define TAC_ON 0x04          /**< timer on */
#define TAC_4096HZ 0x00
#define TAC_262144HZ 0x01
#define TAC_65536HZ 0x02
#define TAC_16384HZ 0x03

/** The size of the screen in pixels. */
#define SCREEN_WIDTH 160
#define SCREEN_HEIGHT 144

/** A palette byte: the gray level (0 white to 3 black) of colors 0-3. */
#define GB_PALETTE(c0, c1, c2, c3) \
  ((uint8_t)((c0) | ((c1) << 2) | ((c2) << 4) | ((c3) << 6)))

/** The model in A at the start: 0x01 Game Boy, 0xFF Pocket, 0x11 Color. */
extern uint8_t __gb_model;

/** Gives true on a Game Boy Color (or Advance). */
static inline int gb_is_color(void)
{
  return __gb_model == 0x11;
}

#endif
