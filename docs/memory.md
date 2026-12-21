# Memory and sections

## The memory of the Game Boy

| Area | Address | Size | Use in the SDK |
| --- | --- | --- | --- |
| ROM bank 0 | `0x0000` | 16 KiB | Vectors, header, code, read-only data. |
| ROM bank 1 | `0x4000` | 16 KiB | Code and read-only data (no bank switch). |
| VRAM | `0x8000` | 8 KiB | Tiles and tile maps. |
| Cartridge RAM | `0xA000` | 8 KiB | Only with a cartridge that has RAM. |
| WRAM | `0xC000` | 8 KiB | `.data`, `.bss`, the heap, the stack. |
| OAM | `0xFE00` | 160 bytes | The sprites. |
| I/O | `0xFF00` | 128 bytes | The registers. |
| HRAM | `0xFF80` | 127 bytes | `.hram`. |

The CPU can write VRAM only when the LCD does not use it. The
functions of `gb/video.h` wait for this. With the LCD off
(`lcd_off()`), all writes are safe.

## Sections

| Section | Where it goes |
| --- | --- |
| `.vectors` | ROM `0x0000`: the `RST` and interrupt vectors. |
| `.header` | ROM `0x0100`: the jump to `_start` and the header. |
| `.text`, `.rodata` | ROM, from `0x0150`. |
| `.data`, `.bss` | WRAM. |
| `.hram` | HRAM. Use `__attribute__((section(".hram")))`. |

The start code copies `.data` and `.hram` from ROM to RAM, and sets
`.bss` to zero.

## The stack and the heap

The stack goes down from the top of WRAM (`0xE000`). The link fails if
less than 512 bytes of WRAM stay for it. To change the limit, define
`__stack_min` with the linker option `-Wl,--defsym,__stack_min=0x400`.
`malloc()` uses the WRAM between the end of `.bss` and the stack.
