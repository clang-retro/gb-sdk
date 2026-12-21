/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 * Copyright (c) 2026 clang-retro contributors
 *
 * The system calls that picolibc needs on the Game Boy. There is no file
 * system: descriptors 1 and 2 go to the text console (after
 * console_init()) and to the log of the test runner (gb/log.h).
 * Descriptor 0 has no input.
 */
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>

#include <gb/console.h>
#include <gb/irq.h>
#include <gb/log.h>

/** Write to the console and the log. */
ssize_t write(int fd, const void *buf, size_t len)
{
  if (fd != 1 && fd != 2) {
    errno = EBADF;
    return -1;
  }
  if (console_active())
    console_write(buf, len);
  gblog_write(buf, len);
  return (ssize_t)len;
}

/** There is no input: give end of file. */
ssize_t read(int fd, void *buf, size_t len)
{
  (void)buf;
  (void)len;
  if (fd != 0) {
    errno = EBADF;
    return -1;
  }
  return 0;
}

/** The console cannot seek. */
off_t lseek(int fd, off_t off, int whence)
{
  (void)fd;
  (void)off;
  (void)whence;
  errno = ESPIPE;
  return -1;
}

/** The three standard descriptors cannot close. */
int close(int fd)
{
  (void)fd;
  errno = EBADF;
  return -1;
}

/** The standard descriptors are character devices. */
int fstat(int fd, struct stat *st)
{
  if (fd < 0 || fd > 2) {
    errno = EBADF;
    return -1;
  }
  st->st_mode = S_IFCHR;
  return 0;
}

/** The standard descriptors are terminals. */
int isatty(int fd)
{
  return fd >= 0 && fd <= 2;
}

/** Write the exit marker that the test runner looks for, then stop the
 * CPU for ever. */
void _exit(int code)
{
  char text[16] = "[gb-exit ";
  unsigned v = (unsigned)code & 0xFF;
  char digits[3];
  int n = 0, len = 9;
  do {
    digits[n++] = (char)('0' + v % 10);
    v /= 10;
  } while (v);
  while (n)
    text[len++] = digits[--n];
  text[len++] = ']';
  text[len++] = '\n';
  gblog_write(text, (size_t)len);
  irq_off();
  REG_IE = 0;
  for (;;)
    irq_halt();
}
