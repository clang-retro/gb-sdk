/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 * Copyright (c) 2026 clang-retro contributors
 *
 * Hello world on the text console of the Game Boy.
 */
#include <gb.h>
#include <stdio.h>

/** Show some text, then stop. */
int main(void)
{
  console_init();
  printf("Hello, Game Boy!\n\n");
  printf("clang %d.%d, SM83\n", __clang_major__, __clang_minor__);
  printf("model 0x%02x\n", __gb_model);
  for (int i = 1; i <= 5; i++)
    printf("%d squared is %d\n", i, i * i);
  printf("hello done\n");
  return 0;
}
