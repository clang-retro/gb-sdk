/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 * Copyright (c) 2026 clang-retro contributors
 *
 * Start code of a Game Boy cartridge program: the RST and interrupt
 * vectors, the cartridge header, and _start.
 *
 * The CPU starts at 0x0100 after the boot ROM (or the emulator) is done,
 * with A = 0x01 on a Game Boy, 0xFF on a Game Boy Pocket and 0x11 on a
 * Game Boy Color. _start keeps A in __gb_model, sets the stack, copies
 * .data and .hram from ROM, sets .bss to zero, runs the constructors and
 * calls main(0, NULL), then exit() with its result.
 *
 * Each interrupt vector saves the registers and calls the function in
 * __irq_table (irq.h), with interrupts disabled, then returns with RETI.
 */

	/* The RST vectors: RST 0x38 is also what an erased ROM (0xFF)
	 * executes, so it stops the program. */
	.section .vectors,"ax"
	.globl	__vectors
__vectors:
	.org	0x38
	jp	__rst38

	/* The interrupt vectors, 8 bytes each: VBlank, LCD STAT, timer,
	 * serial and joypad. */
	.org	0x40
	push	af
	push	hl
	ld	hl, __irq_table + 0
	jp	__irq_common
	push	af
	push	hl
	ld	hl, __irq_table + 2
	jp	__irq_common
	push	af
	push	hl
	ld	hl, __irq_table + 4
	jp	__irq_common
	push	af
	push	hl
	ld	hl, __irq_table + 6
	jp	__irq_common
	push	af
	push	hl
	ld	hl, __irq_table + 8
	jp	__irq_common
	.org	0x100

	/* The cartridge header, 0x0100 to 0x014F. gbfix.py writes the logo
	 * (from a file of the user), the title and the other fields, and
	 * the checksums. */
	.section .header,"ax"
	nop
	jp	_start
	.fill	0x4C, 1, 0

	.section .text.start,"ax"
	.globl	_start
_start:
	di
	ld	sp, __stack_top
	push	af			/* the model, for later */

	/* .data and .hram from ROM, .bss to zero. */
	ld	de, __data_load
	ld	hl, __data_start
	ld	bc, __data_size
	call	__gb_copy
	ld	de, __hram_load
	ld	hl, __hram_start
	ld	bc, __hram_size
	call	__gb_copy
	ld	hl, __bss_start
	ld	bc, __bss_size
	inc	b
	inc	c
	xor	a
	jr	2f
1:	ld	(hl+), a
2:	dec	c
	jr	nz, 1b
	dec	b
	jr	nz, 1b

	pop	af
	ld	(__gb_model), a

	call	__libc_init_array
	ld	hl, 0			/* argc */
	ld	de, 0			/* argv */
	call	main
	call	exit			/* exit(main's result), in HL */
	/* Not reached. */

	/* RST 0x38, or a jump into erased ROM: stop with status 255. */
__rst38:
	ld	hl, 255
	jp	_exit

	/* Copy BC bytes from DE to HL. */
__gb_copy:
	inc	b
	inc	c
	jr	2f
1:	ld	a, (de)
	ld	(hl+), a
	inc	de
2:	dec	c
	jr	nz, 1b
	dec	b
	jr	nz, 1b
	ret

	/* The common part of the interrupt vectors: AF and HL are on the
	 * stack, HL points at the entry of __irq_table. */
__irq_common:
	push	bc
	push	de
	ld	a, (hl+)
	ld	h, (hl)
	ld	l, a
	call	__gb_call_hl
	pop	de
	pop	bc
	pop	hl
	pop	af
	reti

	.globl	__gb_call_hl
__gb_call_hl:
	jp	(hl)

	/* The model byte that the boot ROM leaves in A. */
	.section .bss.__gb_model,"aw",@nobits
	.globl	__gb_model
__gb_model:
	.byte	0
