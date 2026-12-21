/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 * Copyright (c) 2026 clang-retro contributors
 *
 * ABI and run-time test of the Game Boy SDK: the RAM sections of the
 * start code, 16- and 32-bit arithmetic, printf, the heap,
 * setjmp, constructors, variadic functions, function pointers and the
 * timer interrupt. Each check prints a line; the program prints "PASS"
 * and returns 0, or "FAIL" and returns 1.
 */
#include <gb.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

/** Print the result of one check and count the failures. */
static void check(const char *name, bool ok)
{
  printf("%-14s %s\n", name, ok ? "ok" : "WRONG");
  if (!ok)
    failures++;
}

/* Data in each RAM section. */
static int data_value = 0x1234;
static int bss_value;
static uint8_t hram_value __attribute__((section(".hram"))) = 0x5A;
static int ctor_ran;
static jmp_buf jump;
static volatile uint8_t timer_ticks;

/** A constructor: the start code must call it before main(). */
__attribute__((constructor)) static void ctor(void)
{
  ctor_ran = 0x600D;
}

/** Add the variadic int arguments, @p n of them. */
static int sum(int n, ...)
{
  va_list ap;
  va_start(ap, n);
  int s = 0;
  while (n--)
    s += va_arg(ap, int);
  va_end(ap);
  return s;
}

/** Leave through longjmp() with @p v. */
__attribute__((noinline)) static void jump_out(int v)
{
  longjmp(jump, v);
}

/** The timer interrupt handler: count the interrupts. */
static void on_timer(void)
{
  timer_ticks++;
}

/** Give the operand unchanged, but hide its value from the optimizer. */
#define OPAQUE(x) (*(volatile __typeof__(x) *)&(__typeof__(x)){x})

/** Run the checks. */
int main(void)
{
  check("data", data_value == 0x1234);
  check("bss", bss_value == 0);
  check("hram", hram_value == 0x5A &&
                (uintptr_t)&hram_value >= 0xFF80);
  check("ctor", ctor_ran == 0x600D);

  int a = OPAQUE(-1234), b = OPAQUE(37), c = OPAQUE(-123);
  check("int16", c * b == -4551);
  check("div16", a / b == -33 && a % b == -13);
  unsigned ua = OPAQUE(60000u), ub = OPAQUE(7u);
  check("udiv16", ua / ub == 8571 && ua % ub == 3);
  long la = OPAQUE(123456789L), lb = OPAQUE(-9876L), lc = OPAQUE(123456L);
  check("int32", lc * lb == -1219251456L);
  check("div32", la / lb == -12500 && la % lb == 6789);
  char buf[24];
  snprintf(buf, sizeof buf, "%d %u %lx %s", -5, 65535u, 0xDEADBEEFul, "ok");
  check("printf", !strcmp(buf, "-5 65535 deadbeef ok"));
  check("strtol", strtol("-12345", NULL, 10) == -12345L);

  char *p = malloc(100), *q = malloc(200);
  check("malloc", p && q && p != q && (uintptr_t)p >= 0xC000);
  if (p && q) {
    memset(p, 0xA5, 100);
    memcpy(q, p, 100);
    check("memcpy", !memcmp(p, q, 100));
  }
  free(p);
  free(q);

  check("varargs", sum(5, 1, 2, 3, 4, 5) == 15);
  int v = setjmp(jump);
  if (!v)
    jump_out(42);
  check("setjmp", v == 42);

  int (*fn)(int, ...) = OPAQUE(&sum);
  check("fnptr", fn(2, 300, 400) == 700);

  /* The timer at 16384 Hz overflows 64 times a second. */
  irq_set(II_TIMER, on_timer);
  REG_TMA = 0;
  REG_TAC = TAC_ON | TAC_16384HZ;
  REG_IF = 0;
  REG_IE = IRQ_TIMER;
  irq_on();
  while (timer_ticks < 4)
    irq_halt();
  irq_off();
  REG_TAC = 0;
  check("irq", timer_ticks >= 4);

  puts(failures ? "FAIL" : "PASS");
  return failures != 0;
}
