/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 * Copyright (c) 2026 clang-retro contributors
 *
 * The text log for the test runner (gb/log.h).
 */
#include <gb/hardware.h>
#include <gb/log.h>

/** The log. "used" keeps it in a link with --gc-sections. */
__attribute__((used)) struct gb_log __gb_log = {
    .magic = "GBLOG01",
};

/** Wait until the ring has room. Without a runner, give up after about
 * 60 ms (1000 changes of DIV). Gives false when the text must be
 * dropped. */
static int wait_room(void)
{
  unsigned spins = 0;
  uint8_t div = REG_DIV;
  while ((uint8_t)(__gb_log.head - __gb_log.tail) >= GBLOG_SIZE) {
    if (__gb_log.runner)
      continue;
    if (REG_DIV != div) {
      div = REG_DIV;
      if (++spins == 1000)
        return 0;
    }
  }
  return 1;
}

/** Add @p n bytes of @p s to the log. */
void gblog_write(const char *s, size_t n)
{
  while (n--) {
    if (!wait_room())
      return;
    uint8_t h = __gb_log.head;
    __gb_log.text[h & (GBLOG_SIZE - 1)] = *s++;
    __gb_log.head = (uint8_t)(h + 1);
  }
}
