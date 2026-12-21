/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 * Copyright (c) 2026 clang-retro contributors
 *
 * Read the keys once a frame. Each key that is pressed shows its name.
 * A stops the program.
 */
#include <gb.h>
#include <stdio.h>

static const char *const names[8] = {"A", "B", "Select", "Start",
                                     "Right", "Left", "Up", "Down"};

/** Show the keys that are pressed until A comes. */
int main(void)
{
  console_init();
  printf("Press A to stop\n");
  for (;;) {
    vid_vsync();
    key_poll();
    uint8_t hit = key_hit(0xFF);
    for (unsigned i = 0; i < 8; i++)
      if (hit & (1u << i))
        printf("%s pressed\n", names[i]);
    if (hit & KEY_A)
      return 0;
  }
}
