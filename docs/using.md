# Using the SDK

## Compile and link

`gb.cfg` gives clang all of the options for the Game Boy:

```sh
clang --config=gb.cfg -Os -c game.c
clang --config=gb.cfg game.o -o game.elf
```

The configuration file sets these options:

| Option | Why |
| --- | --- |
| `--target=sm83-none-elf` | The SM83, the CPU of the Game Boy. `gbz80` is an alias of `sm83`. |
| `--sysroot=<CFGDIR>/../sm83-gb` | The sysroot next to the `bin` directory. |
| `-D__GB__` | Lets portable code find the Game Boy. |
| `-T gb.ld`, `-lgb` | The linker script and the SDK library (start code included). |
| `--gc-sections` | Removes the functions that the program does not use. |

Then make the ROM with `gbfix.py` ([Making a ROM](rom.md)).

Use `-Os`. The ROM has 32 KiB, and code for an 8-bit CPU is large.

## The SM83 target

The SM83 is like a Z80 without the IX and IY registers, the second
register set, the `ED` instructions and the parity and sign conditions.
It has some instructions that the Z80 does not have, for example
`LDH`, `LD A,(HL+)`, `ADD SP,e`, `LD HL,SP+e` and `SWAP`. clang
predefines `__sm83__`, `__SM83__` and `__gbz80__`, and not `__z80__`.

| Type | Size |
| --- | --- |
| `char` | 8 bits |
| `short`, `int`, pointers | 16 bits |
| `long` | 32 bits |
| `long long` | 64 bits |
| `float`, `double` | 32 bits (soft float) |

The assembler takes the SM83 forms of the instructions, also
`ld a, (hl+)`, `ldi a, (hl)`, `ldh (c), a` and `ld (c), a`.

## A first program

```c
#include <gb.h>
#include <stdio.h>

int main(void)
{
  console_init();
  printf("Hello, Game Boy!\n");
  for (;;)
    vid_vsync();
}
```

`console_init()` shows `stdout` on the screen: 20 columns and 18 rows.
Without it, `stdout` and `stderr` go only to the test log
(`gb/log.h`).

## The hardware library

| Header | What it has |
| --- | --- |
| `gb/hardware.h` | The memory areas and the registers (`REG_LCDC`, `REG_IE`, ...), with their bits. |
| `gb/irq.h` | `irq_set()` gives a C function for an interrupt. `irq_on()`, `irq_off()`, `irq_halt()`. |
| `gb/input.h` | `key_poll()` once a frame, then `key_held()` and `key_hit()`. |
| `gb/video.h` | `vid_vsync()`, `lcd_off()`, `lcd_on()`, and VRAM writes that wait until VRAM is free. |
| `gb/console.h` | The text console. |
| `gb/log.h` | The text log that the test runner reads. |

`__gb_model` has the value of register A at the start: `0x01` Game
Boy, `0xFF` Game Boy Pocket, `0x11` Game Boy Color.

## The C library

picolibc has the usual C library: `printf`, `malloc`, `string.h`,
`setjmp`, and the others. `printf` has no exact float conversion: it is
too large for 32 KiB. `malloc()` uses the WRAM that the program does not
use. There are no files: `fopen()` fails. `read()` from `stdin` gives
end of file.

`main()` gets `argc` 0 and `argv` NULL. When `main()` returns, `exit()`
runs the destructors, sends `[gb-exit N]` to the test log and halts the
CPU.

## Interrupts

Give a C function for an interrupt with `irq_set()`, set its bit in
`REG_IE`, and turn on the interrupts:

```c
static void on_vblank(void) { frame++; }

irq_set(II_VBLANK, on_vblank);
REG_IE |= IRQ_VBLANK;
irq_on();
```

The handler is a usual C function. The start code keeps the registers.
