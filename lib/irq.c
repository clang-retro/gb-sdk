/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 * Copyright (c) 2026 clang-retro contributors
 *
 * The table of the interrupt handlers that the vectors of crt0.S call.
 */
#include <gb/irq.h>

/** The handler of an interrupt that has none: do nothing. */
static void irq_none(void)
{
}

irq_fn __irq_table[II_COUNT] = {irq_none, irq_none, irq_none, irq_none,
                                irq_none};

/** Set the handler of interrupt @p i and enable or disable it in IE. */
void irq_set(enum irq_index i, irq_fn fn)
{
  uint8_t bit = (uint8_t)(1u << i);
  irq_off();
  __irq_table[i] = fn ? fn : irq_none;
  if (fn)
    REG_IE |= bit;
  else
    REG_IE &= (uint8_t)~bit;
  REG_IF &= (uint8_t)~bit;
  irq_on();
}
