/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 * Copyright (c) 2026 clang-retro contributors
 *
 * Arithmetic test of the Game Boy SDK: the 64-bit and soft-float
 * helper functions of compiler-rt. It is a separate program, because
 * these helpers and abitest.c together do not fit in 32 KiB. Build it
 * two times: without MATH_FLOAT it checks the 64-bit integers, with
 * -DMATH_FLOAT the soft float (one ROM cannot hold both). Each
 * check prints a line; the program prints "PASS" and returns 0, or
 * "FAIL" and returns 1.
 */
#include <gb.h>
#include <stdbool.h>
#include <stdio.h>

static int failures;

/** Print the result of one check and count the failures. */
static void check(const char *name, bool ok)
{
  printf("%-14s %s\n", name, ok ? "ok" : "WRONG");
  if (!ok)
    failures++;
}

/** Give the operand unchanged, but hide its value from the optimizer. */
#define OPAQUE(x) (*(volatile __typeof__(x) *)&(__typeof__(x)){x})

/** Run the checks. */
int main(void)
{
#ifndef MATH_FLOAT
  long long qa = OPAQUE(0x123456789ALL), qb = OPAQUE(-77LL);
  check("int64", qa * qb == -6020437001810LL && qa / qb == -1015421993LL &&
                 qa % qb == 69LL);
  check("shift64", (qa << 13) == 0x2468ACF134000LL && (qa >> 9) == 0x91A2B3CLL);
#else
  float fa = OPAQUE(1.5f), fb = OPAQUE(-2.25f);
  check("float", fa * fb == -3.375f && fa / fb < -0.66f && fa / fb > -0.67f &&
                 (int)(fa - fb) == 3);
  /* double has 32 bits on the SM83, the same as float. */
  double da = OPAQUE(1e6), db = OPAQUE(3.0);
  check("double", sizeof(double) == 4 && da / db > 333333.0 && da / db < 333334.0);

  long long big = OPAQUE(-5000000000LL);
  check("ll->float", (float)big < -4.9e9f && (float)big > -5.1e9f);
  check("float->ll", (long long)OPAQUE(-1.5e9f) == -1500000000LL);
#endif

  puts(failures ? "FAIL" : "PASS");
  return failures != 0;
}
