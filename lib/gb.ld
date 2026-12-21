/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 * Copyright (c) 2026 clang-retro contributors
 *
 * Linker script of a Game Boy cartridge program of 32 KiB (no memory bank
 * controller).
 *
 *   ROM   0x0000  the vectors (0x0000), the header (0x0100), code,
 *                 read-only data, and the load images of .data and .hram
 *   WRAM  0xC000  .data, .bss, the heap, and the stack at the top
 *   HRAM  0xFF80  .hram: fast data and the OAM DMA routine
 */
OUTPUT_FORMAT("elf32-z80")
ENTRY(_start)

MEMORY {
  rom  (rx)  : ORIGIN = 0x0000, LENGTH = 32K
  wram (rwx) : ORIGIN = 0xC000, LENGTH = 8K
  hram (rwx) : ORIGIN = 0xFF80, LENGTH = 127
}

/* The stack goes down from the top of WRAM. */
__stack_top = ORIGIN(wram) + LENGTH(wram);
/* The smallest stack that the link permits. */
__stack_min = DEFINED(__stack_min) ? __stack_min : 0x200;

SECTIONS {
  /* The RST and interrupt vectors, at 0x0000 to 0x00FF. */
  .vectors 0x0000 : { KEEP(*(.vectors)) } > rom

  /* The cartridge header: the entry point at 0x0100, then the fields
   * that gbfix.py writes, to 0x014F. */
  .header 0x0100 : { KEEP(*(.header)) } > rom
  ASSERT(SIZEOF(.header) == 0x50, "the header must be 0x50 bytes")

  .text 0x0150 : {
    *(.text.start)
    *(.text.unlikely .text.unlikely.*)
    *(.text.startup .text.startup.*)
    *(.text .text.*)
  } > rom

  .rodata : {
    *(.rodata .rodata.*)
  } > rom

  /* The preinit array comes just before the init array: picolibc runs
   * them both with one loop. */
  .init_array : {
    PROVIDE_HIDDEN(__bothinit_array_start = .);
    PROVIDE_HIDDEN(__preinit_array_start = .);
    KEEP(*(.preinit_array))
    PROVIDE_HIDDEN(__preinit_array_end = .);
    PROVIDE_HIDDEN(__init_array_start = .);
    KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*) SORT_BY_INIT_PRIORITY(.ctors.*)))
    KEEP(*(.init_array .ctors))
    PROVIDE_HIDDEN(__init_array_end = .);
    PROVIDE_HIDDEN(__bothinit_array_end = .);
  } > rom

  .fini_array : {
    PROVIDE_HIDDEN(__fini_array_start = .);
    KEEP(*(SORT_BY_INIT_PRIORITY(.fini_array.*) SORT_BY_INIT_PRIORITY(.dtors.*)))
    KEEP(*(.fini_array .dtors))
    PROVIDE_HIDDEN(__fini_array_end = .);
  } > rom

  /* HRAM: code and data that the start code copies from ROM. */
  .hram : {
    __hram_start = .;
    *(.hram .hram.*)
    __hram_end = .;
  } > hram AT> rom
  __hram_load = LOADADDR(.hram);
  __hram_size = SIZEOF(.hram);

  /* WRAM: data that the start code copies from ROM, then data that it
   * sets to zero. */
  .data : {
    __data_start = .;
    *(.data .data.*)
    __data_end = .;
  } > wram AT> rom
  __data_load = LOADADDR(.data);
  __data_size = SIZEOF(.data);

  .bss (NOLOAD) : {
    __bss_start = .;
    *(.bss .bss.*)
    *(COMMON)
    __bss_end = .;
  } > wram
  __bss_size = SIZEOF(.bss);

  .noinit (NOLOAD) : { *(.noinit .noinit.*) } > wram

  /* The heap is the rest of WRAM, below the stack. */
  __heap_start = .;
  __heap_end = __stack_top - __stack_min;
  ASSERT(__heap_start <= __heap_end, "WRAM is full: no room for the stack")

  /DISCARD/ : { *(.note.GNU-stack) *(.comment) }
}
