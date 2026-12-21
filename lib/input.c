/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 * Copyright (c) 2026 clang-retro contributors
 *
 * The joypad.
 */
#include <gb/hardware.h>
#include <gb/input.h>

uint8_t __key_curr, __key_prev;

/** Read one half of the joypad: @p select is 0x20 (the direction keys) or
 * 0x10 (the buttons). The lines settle after some reads. */
static uint8_t read_half(uint8_t select)
{
  REG_P1 = select;
  uint8_t v = REG_P1;
  v = REG_P1;
  v = REG_P1;
  v = REG_P1;
  return (uint8_t)(~v & 0x0F);
}

/** Read the joypad: the keys that are down now. */
uint8_t key_read(void)
{
  uint8_t dpad = read_half(0x20);
  uint8_t buttons = read_half(0x10);
  REG_P1 = 0x30;
  return (uint8_t)(buttons | (dpad << 4));
}

/** Read the joypad and keep the keys of the last poll. */
void key_poll(void)
{
  __key_prev = __key_curr;
  __key_curr = key_read();
}
