/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 * Copyright (c) 2026 clang-retro contributors
 *
 * gb/input.h: the keys of the joypad.
 */
#ifndef GB_INPUT_H
#define GB_INPUT_H

#include <stdint.h>

/* The keys: a bit for each key, 1 when the key is down. */
#define KEY_A 0x01
#define KEY_B 0x02
#define KEY_SELECT 0x04
#define KEY_START 0x08
#define KEY_RIGHT 0x10
#define KEY_LEFT 0x20
#define KEY_UP 0x40
#define KEY_DOWN 0x80

/** The keys at the last key_poll(), and at the poll before it. */
extern uint8_t __key_curr, __key_prev;

/** Read the joypad: the keys that are down now. */
uint8_t key_read(void);

/** Read the joypad and keep the keys of the last poll. Call it once a
 * frame. */
void key_poll(void);

/** Gives the keys that are down. */
static inline uint8_t key_held(void)
{
  return __key_curr;
}

/** Gives the keys that went down at the last poll. */
static inline uint8_t key_hit(uint8_t keys)
{
  return (uint8_t)(__key_curr & ~__key_prev & keys);
}

#endif
