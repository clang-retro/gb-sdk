/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 * Copyright (c) 2026 clang-retro contributors
 *
 * gb/irq.h: interrupts. The vectors of the start code save all of the
 * registers and call a C function of __irq_table, so a handler is an
 * ordinary function. It runs with interrupts disabled.
 */
#ifndef GB_IRQ_H
#define GB_IRQ_H

#include <gb/hardware.h>

/** The interrupts, in the order of their vectors. */
enum irq_index {
  II_VBLANK,
  II_STAT,
  II_TIMER,
  II_SERIAL,
  II_JOYPAD,
  II_COUNT
};

/** A handler of an interrupt. */
typedef void (*irq_fn)(void);

/** The handlers. A NULL entry is not permitted: use irq_set(i, NULL). */
extern irq_fn __irq_table[II_COUNT];

/** Set the handler of interrupt @p i (NULL: none), and enable it in IE. */
void irq_set(enum irq_index i, irq_fn fn);

/** Enable the interrupts (EI). */
static inline void irq_on(void)
{
  __asm__ volatile("ei" ::: "memory");
}

/** Disable the interrupts (DI). */
static inline void irq_off(void)
{
  __asm__ volatile("di" ::: "memory");
}

/** Stop the CPU until an enabled interrupt comes (HALT). */
static inline void irq_halt(void)
{
  __asm__ volatile("halt" ::: "memory");
}

#endif
