/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 * Copyright (c) 2026 clang-retro contributors
 *
 * gb-run: run a Game Boy ROM in the Game Boy core of mGBA without a
 * window, for tests. Build it against libmgba (the libmgba-dev package):
 *
 *   cc -O2 tools/gb-run.c -o gb-run -lmgba -lz
 *
 *   gb-run [-f FRAMES] [-s SHOT.png] [-S FRAME] [-k FRAME:KEYS]... [-v] ROM
 *
 *   -f FRAMES     stop after this many frames (default 600, 10 seconds)
 *   -s SHOT.png   write a screenshot when the program stops
 *   -S FRAME      take the screenshot at this frame, then go on
 *   -k FRAME:KEYS from FRAME on, hold the keys of the bit mask KEYS
 *                 (bit 0 A, 1 B, 2 Select, 3 Start, 4 Right, 5 Left,
 *                 6 Up, 7 Down)
 *   -v            also show the log messages of mGBA itself
 *
 * The Game Boy has no debug port. The program keeps a text ring in WRAM
 * (gb/log.h). After each frame, the tool finds the ring by its magic
 * text, prints the new text on stdout and frees the ring. When the
 * program sends "[gb-exit N]" (from _exit()), the tool stops with exit
 * status N. When the frames run out first, it stops with status 124.
 * The tool starts the program at 0x100 without a boot ROM, so no
 * Nintendo file is needed.
 */
#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/core/config.h>
#include <mgba-util/vfs.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

/** One key change of the -k option. */
struct KeyEvent {
  unsigned frame;
  unsigned keys;
};

/** The layout of struct gb_log (gb/log.h). */
enum {
  LOG_MAGIC_LEN = 8,
  LOG_HEAD = 8,
  LOG_TAIL = 9,
  LOG_RUNNER = 10,
  LOG_TEXT = 12,
  LOG_SIZE = 128,
  WRAM_START = 0xC000,
  WRAM_END = 0xE000,
};

static const char log_magic[LOG_MAGIC_LEN] = "GBLOG01";
static int exit_code = -1;
static bool verbose;

/** Show the messages of mGBA itself, only with -v. */
static void run_log(struct mLogger *logger, int category, enum mLogLevel level,
                    const char *format, va_list args)
{
  (void)logger;
  if (!verbose || level > mLOG_WARN)
    return;
  const char *name = mLogCategoryName(category);
  fprintf(stderr, "mgba: %s: ", name ? name : "?");
  vfprintf(stderr, format, args);
  fputc('\n', stderr);
}

/** Find the log ring in WRAM. Give its address, or 0. */
static uint32_t find_log(struct mCore *core)
{
  for (uint32_t a = WRAM_START; a + LOG_TEXT + LOG_SIZE <= WRAM_END; a++) {
    unsigned i = 0;
    while (i < LOG_MAGIC_LEN && core->busRead8(core, a + i) == (uint8_t)log_magic[i])
      i++;
    if (i == LOG_MAGIC_LEN)
      return a;
  }
  return 0;
}

/** Take one character of the log. Print full lines on stdout and look
 * for the exit marker. */
static void log_char(char c)
{
  static char line[256];
  static size_t len;
  if (c != '\n' && len + 1 < sizeof line) {
    line[len++] = c;
    return;
  }
  line[len] = 0;
  len = 0;
  int code;
  if (sscanf(line, "[gb-exit %d]", &code) == 1) {
    exit_code = code & 0xFF;
    return;
  }
  printf("%s\n", line);
  fflush(stdout);
}

/** Tell the program that a runner reads the log, then take the new text
 * from the ring and free it. */
static void drain_log(struct mCore *core, uint32_t log)
{
  core->busWrite8(core, log + LOG_RUNNER, 1);
  uint8_t head = core->busRead8(core, log + LOG_HEAD);
  uint8_t tail = core->busRead8(core, log + LOG_TAIL);
  while (tail != head && exit_code < 0) {
    log_char((char)core->busRead8(core, log + LOG_TEXT + (tail & (LOG_SIZE - 1))));
    tail++;
  }
  core->busWrite8(core, log + LOG_TAIL, tail);
}

/** Append a PNG chunk of @p type with @p len bytes of @p data to @p f. */
static void png_chunk(FILE *f, const char *type, const unsigned char *data, unsigned len)
{
  unsigned char hdr[8] = {len >> 24, len >> 16, len >> 8, len,
                          type[0], type[1], type[2], type[3]};
  fwrite(hdr, 1, 8, f);
  if (len)
    fwrite(data, 1, len, f);
  unsigned long crc = crc32(0, hdr + 4, 4);
  if (len)
    crc = crc32(crc, data, len);
  unsigned char c[4] = {crc >> 24, crc >> 16, crc >> 8, crc};
  fwrite(c, 1, 4, f);
}

/** Write the frame buffer (@p w x @p h pixels, R in the low byte) to an
 * RGB PNG file. Give false on an error. */
static bool write_png(const char *path, const color_t *pixels, unsigned w, unsigned h,
                      unsigned stride)
{
  size_t raw_len = (size_t)(w * 3 + 1) * h;
  unsigned char *raw = malloc(raw_len);
  uLongf z_len = compressBound(raw_len);
  unsigned char *z = malloc(z_len);
  FILE *f = fopen(path, "wb");
  if (!raw || !z || !f) {
    free(raw);
    free(z);
    if (f)
      fclose(f);
    return false;
  }
  unsigned char *p = raw;
  for (unsigned y = 0; y < h; y++) {
    *p++ = 0;
    for (unsigned x = 0; x < w; x++) {
      uint32_t c = pixels[y * stride + x];
      *p++ = c & 0xFF;
      *p++ = (c >> 8) & 0xFF;
      *p++ = (c >> 16) & 0xFF;
    }
  }
  compress2(z, &z_len, raw, raw_len, 6);
  static const unsigned char sig[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
  unsigned char ihdr[13] = {w >> 24, w >> 16, w >> 8, w, h >> 24, h >> 16, h >> 8, h,
                            8, 2, 0, 0, 0};
  fwrite(sig, 1, 8, f);
  png_chunk(f, "IHDR", ihdr, 13);
  png_chunk(f, "IDAT", z, (unsigned)z_len);
  png_chunk(f, "IEND", NULL, 0);
  fclose(f);
  free(raw);
  free(z);
  return true;
}

/** Print the usage text and stop with status 2. */
static void usage(void)
{
  fprintf(stderr, "usage: gb-run [-f FRAMES] [-s SHOT.png] [-S FRAME] [-k FRAME:KEYS]... [-v] ROM\n");
  exit(2);
}

/** Parse the options, run the ROM and give the exit status. */
int main(int argc, char **argv)
{
  unsigned frames = 600, shot_frame = 0;
  const char *shot = NULL, *rom = NULL;
  struct KeyEvent keys[64];
  int nkeys = 0;
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "-f") && i + 1 < argc)
      frames = strtoul(argv[++i], NULL, 0);
    else if (!strcmp(argv[i], "-s") && i + 1 < argc)
      shot = argv[++i];
    else if (!strcmp(argv[i], "-S") && i + 1 < argc)
      shot_frame = strtoul(argv[++i], NULL, 0);
    else if (!strcmp(argv[i], "-k") && i + 1 < argc && nkeys < 64) {
      char *colon;
      keys[nkeys].frame = strtoul(argv[++i], &colon, 0);
      if (*colon != ':')
        usage();
      keys[nkeys++].keys = strtoul(colon + 1, NULL, 0);
    } else if (!strcmp(argv[i], "-v"))
      verbose = true;
    else if (argv[i][0] == '-' || rom)
      usage();
    else
      rom = argv[i];
  }
  if (!rom)
    usage();

  struct mLogger logger = {.log = run_log, .filter = NULL};
  mLogSetDefaultLogger(&logger);

  /* Make a Game Boy core: mCoreFind() wants the Nintendo logo in the
   * header, and test ROMs do not have it. */
  struct mCore *core = mCoreCreate(mPLATFORM_GB);
  if (!core || !core->init(core)) {
    fprintf(stderr, "gb-run: cannot make the Game Boy core of mGBA\n");
    return 2;
  }
  mCoreInitConfig(core, NULL);
  /* Never run a boot ROM file: start at 0x100. */
  mCoreConfigSetIntValue(&core->config, "useBios", 0);
  mCoreConfigSetIntValue(&core->config, "skipBios", 1);
  mCoreLoadConfig(core);
  unsigned w, h;
  /* The first size is the largest one (with the Super Game Boy border).
   * The buffer keeps it as its stride; the picture can be smaller. */
  core->desiredVideoDimensions(core, &w, &h);
  unsigned stride = w;
  color_t *buffer = calloc((size_t)w * h, sizeof *buffer);
  core->setVideoBuffer(core, buffer, stride);
  /* Not mCoreLoadFile(): it also wants the logo. */
  struct VFile *vf = VFileOpen(rom, O_RDONLY);
  if (!vf || !core->loadROM(core, vf)) {
    fprintf(stderr, "gb-run: cannot load %s\n", rom);
    return 2;
  }
  core->reset(core);

  uint32_t log = 0;
  unsigned frame;
  for (frame = 0; frame < frames && exit_code < 0; frame++) {
    for (int k = 0; k < nkeys; k++)
      if (keys[k].frame == frame)
        core->setKeys(core, keys[k].keys);
    core->runFrame(core);
    if (!log)
      log = find_log(core);
    if (log)
      drain_log(core, log);
    if (shot && shot_frame && frame + 1 == shot_frame) {
      core->desiredVideoDimensions(core, &w, &h);
      write_png(shot, buffer, w, h, stride);
    }
  }
  if (shot && !shot_frame) {
    /* One more frame, so the picture of the last frame is complete. */
    if (exit_code >= 0)
      core->runFrame(core);
    core->desiredVideoDimensions(core, &w, &h);
    if (!write_png(shot, buffer, w, h, stride))
      fprintf(stderr, "gb-run: cannot write %s\n", shot);
  }
  core->deinit(core);
  free(buffer);
  if (exit_code < 0) {
    fprintf(stderr, "gb-run: no exit after %u frames\n", frames);
    return 124;
  }
  return exit_code;
}
