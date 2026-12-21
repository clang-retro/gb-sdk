# Tests and mGBA

`tests/run-tests.sh` builds the examples and the tests at `-O0`, `-O2`
and `-Os`, and runs them in the Game Boy core of mGBA. The emulator
starts each program at `0x0100` without a boot ROM, so the tests need
no Nintendo file.

## gb-run

`tools/gb-run.c` runs a ROM in mGBA without a window. Build it against
libmgba (Ubuntu: `libmgba-dev`):

```sh
cc -O2 tools/gb-run.c -o gb-run -lmgba -lz
./gb-run -f 600 -s shot.png game.gb
```

| Option | What it does |
| --- | --- |
| `-f FRAMES` | Stop after this many frames (default 600, 10 seconds). |
| `-s SHOT.png` | Write a screenshot when the program stops. |
| `-S FRAME` | Take the screenshot at this frame. |
| `-k FRAME:KEYS` | From FRAME on, hold the keys of the bit mask KEYS (bit 0 is A). |
| `-v` | Also show the warnings of mGBA. |

The Game Boy has no debug port. The program keeps a text ring in WRAM
(`gb/log.h`). After each frame, `gb-run` finds the ring by its magic
text `GBLOG01`, prints the new text on standard output and frees the
ring. When the program exits, the tool stops with the exit status of
the program. When the frames run out, the status is 124.

## What the tests check

| Test | What it checks |
| --- | --- |
| `tests/abitest.c` | The start code, the RAM sections and HRAM, constructors, 16- and 32-bit arithmetic, `printf`, `strtol`, `malloc`, `setjmp`, variadic functions, function pointers, the timer interrupt. |
| `tests/mathtest.c` | The 64-bit integer helpers (one ROM) and the soft float (`-DMATH_FLOAT`, a second ROM). |
| `examples/hello.c` | The text console and `printf`; the test checks pixels of the screenshot. |
| `examples/keys.c` | The keys (the runner presses Start, then A). |
| `gbfix.py` | The header fields, the logo from a file, the checksums, the size. |

The `check` workflow runs the tests for each pull request and each push
to `main`.
