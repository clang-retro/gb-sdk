/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 * Copyright (c) 2026 clang-retro contributors
 *
 * gb/log.h: a text log in WRAM that the test runner (tools/gb-run) reads.
 *
 * write() to stdout and stderr also adds the text to the log, and _exit()
 * adds "[gb-exit N]", where the runner stops with status N. The log is a
 * ring: the program adds at head, the runner takes from tail and writes
 * tail back (the two counters run free, modulo 256). When the ring is
 * full, the program waits for the runner; without a runner, it drops the
 * text after about 60 ms.
 */
#ifndef GB_LOG_H
#define GB_LOG_H

#include <stddef.h>
#include <stdint.h>

/** The size of the ring, a power of 2, at most 128. */
#define GBLOG_SIZE 128

/** The log. The runner finds it in WRAM by its magic text. */
struct gb_log {
  char magic[8];                 /**< "GBLOG01" */
  volatile uint8_t head;         /**< where the program adds */
  volatile uint8_t tail;         /**< where the runner takes */
  volatile uint8_t runner;       /**< not 0 when a runner reads the log */
  uint8_t pad;
  char text[GBLOG_SIZE];         /**< the ring */
};

/** Add @p n bytes of @p s to the log. */
void gblog_write(const char *s, size_t n);

#endif
