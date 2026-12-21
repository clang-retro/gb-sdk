#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 clang-retro contributors
"""Make a Game Boy ROM (.gb or .gbc) from a linked program.

    gbfix.py PROGRAM.elf -o GAME.gb [-t TITLE] [-m MAKER] [-r VERSION]
             [--color {none,compatible,only}] [--sgb] [--mbc TYPE]
             [--ram SIZE] [--japan] [--logo FILE]

The input is the ELF file from the link (or a raw ROM image). The tool
writes the ROM image, pads it to a size of 32 KiB times a power of two,
sets the fields of the cartridge header, and calculates the header and
global checksums.

The header must hold the Nintendo logo, or a real Game Boy does not start
the program. The SDK does not have the logo. Give --logo with a file of
the 48 logo bytes, or with a Game Boy ROM that you own: the tool copies
the bytes at offset 0x104 to 0x133. Without --logo the logo area stays
zero. Emulators that start without a boot ROM (mGBA, for example) do not
check it.
"""
import argparse
import struct
import sys

ROM_MAX = 8 << 20
BANK0_END = 0x8000  # ROM is 0x0000-0x7FFF in the address space
LOGO_OFF, LOGO_LEN = 0x104, 48
TITLE_OFF, MANUF_OFF, CGB_OFF = 0x134, 0x13F, 0x143
LICENSEE_OFF, SGB_OFF, TYPE_OFF = 0x144, 0x146, 0x147
ROM_SIZE_OFF, RAM_SIZE_OFF, DEST_OFF = 0x148, 0x149, 0x14A
OLD_LICENSEE_OFF, VERSION_OFF = 0x14B, 0x14C
HEADER_CHECK_OFF, GLOBAL_CHECK_OFF = 0x14D, 0x14E
HEADER_LEN = 0x150

# The cartridge types of --mbc.
MBC_TYPES = {
    "none": 0x00, "mbc1": 0x01, "mbc1+ram": 0x02, "mbc1+ram+battery": 0x03,
    "mbc3+ram+battery": 0x13, "mbc5": 0x19, "mbc5+ram": 0x1A,
    "mbc5+ram+battery": 0x1B,
}
# The RAM sizes of --ram, in KiB, and their codes.
RAM_SIZES = {0: 0x00, 8: 0x02, 32: 0x03, 128: 0x04, 64: 0x05}


def elf_rom_image(data):
    """Give the ROM image of an ELF file: the bytes of each loadable
    segment whose load address is in ROM. A program with ROM banks gives
    bank n at file offset n * 0x4000 (the linker places it so)."""
    if data[4] != 1 or data[5] != 1:
        sys.exit("gbfix: the ELF file is not 32-bit little endian")
    phoff, = struct.unpack_from("<I", data, 0x1C)
    phentsize, phnum = struct.unpack_from("<HH", data, 0x2A)
    image = bytearray()
    for i in range(phnum):
        p_type, p_offset, _, p_paddr, p_filesz = struct.unpack_from(
            "<IIIII", data, phoff + i * phentsize)
        if p_type != 1 or p_filesz == 0:
            continue
        if p_paddr >= ROM_MAX or (p_paddr >= BANK0_END and p_paddr < 0x10000):
            sys.exit("gbfix: segment at 0x%04X is not in ROM" % p_paddr)
        end = p_paddr + p_filesz
        if len(image) < end:
            image.extend(b"\xff" * (end - len(image)))
        image[p_paddr:end] = data[p_offset:p_offset + p_filesz]
    return image


def read_logo(path):
    """Give the 48 logo bytes from a logo file or from a Game Boy ROM."""
    with open(path, "rb") as f:
        data = f.read()
    if len(data) == LOGO_LEN:
        return data
    if len(data) >= HEADER_LEN:
        return data[LOGO_OFF:LOGO_OFF + LOGO_LEN]
    sys.exit("gbfix: %s is not a logo file (48 bytes) or a Game Boy ROM" % path)


def header_checksum(rom):
    """Give the check of header bytes 0x134 to 0x14C, as the boot ROM
    calculates it."""
    chk = 0
    for b in rom[TITLE_OFF:HEADER_CHECK_OFF]:
        chk = chk - b - 1
    return chk & 0xFF


def global_checksum(rom):
    """Give the 16-bit sum of all of the bytes but the checksum itself."""
    return (sum(rom) - rom[GLOBAL_CHECK_OFF] - rom[GLOBAL_CHECK_OFF + 1]) & 0xFFFF


def put_text(rom, off, length, text, what):
    """Write @p text, padded with zeros, in a header field."""
    raw = text.encode("ascii")
    if len(raw) > length:
        sys.exit("gbfix: the %s has more than %d characters" % (what, length))
    rom[off:off + length] = raw.ljust(length, b"\0")


def main():
    """Parse the arguments and write the ROM."""
    ap = argparse.ArgumentParser(description="Make a Game Boy ROM from a program.")
    ap.add_argument("input", help="ELF file from the link, or a ROM image")
    ap.add_argument("-o", "--output", help="the ROM (default: in place for a ROM image)")
    ap.add_argument("-t", "--title", help="title, up to 15 characters (11 with --code)")
    ap.add_argument("-c", "--code", help="manufacturer code, 4 characters")
    ap.add_argument("-m", "--maker", help="licensee (maker) code, 2 characters")
    ap.add_argument("-r", "--version", type=int, help="ROM version, 0 to 255")
    ap.add_argument("--color", choices=("none", "compatible", "only"),
                    help="Game Boy Color support")
    ap.add_argument("--sgb", action="store_true", help="Super Game Boy support")
    ap.add_argument("--mbc", choices=sorted(MBC_TYPES), help="cartridge type")
    ap.add_argument("--ram", type=int, choices=sorted(RAM_SIZES),
                    help="cartridge RAM in KiB")
    ap.add_argument("--japan", action="store_true", help="destination code Japan")
    ap.add_argument("--logo", help="file with the logo bytes, or a Game Boy ROM to copy them from")
    args = ap.parse_args()

    with open(args.input, "rb") as f:
        data = f.read()
    is_elf = data[:4] == b"\x7fELF"
    rom = elf_rom_image(data) if is_elf else bytearray(data)
    if len(rom) < HEADER_LEN:
        sys.exit("gbfix: the image is smaller than the cartridge header")
    output = args.output or (None if is_elf else args.input)
    if not output:
        sys.exit("gbfix: give -o for an ELF input")

    if args.logo:
        rom[LOGO_OFF:LOGO_OFF + LOGO_LEN] = read_logo(args.logo)
    if args.title is not None:
        title_len = 11 if args.code is not None else 15
        put_text(rom, TITLE_OFF, title_len, args.title.upper(), "title")
    if args.code is not None:
        put_text(rom, MANUF_OFF, 4, args.code.upper(), "manufacturer code")
    if args.color is not None:
        rom[CGB_OFF] = {"none": 0x00, "compatible": 0x80, "only": 0xC0}[args.color]
    if args.maker is not None:
        put_text(rom, LICENSEE_OFF, 2, args.maker.upper(), "maker code")
    rom[OLD_LICENSEE_OFF] = 0x33  # the licensee is at 0x144
    rom[SGB_OFF] = 0x03 if args.sgb else 0x00
    if args.mbc is not None:
        rom[TYPE_OFF] = MBC_TYPES[args.mbc]
    if args.ram is not None:
        rom[RAM_SIZE_OFF] = RAM_SIZES[args.ram]
    rom[DEST_OFF] = 0x00 if args.japan else 0x01
    if args.version is not None:
        rom[VERSION_OFF] = args.version & 0xFF

    # Pad to 32 KiB times a power of two, and give that size in the header.
    code = 0
    while (0x8000 << code) < len(rom):
        code += 1
    if (0x8000 << code) > ROM_MAX:
        sys.exit("gbfix: the program is larger than 8 MiB")
    rom.extend(b"\xff" * ((0x8000 << code) - len(rom)))
    rom[ROM_SIZE_OFF] = code

    rom[HEADER_CHECK_OFF] = header_checksum(rom)
    struct.pack_into(">H", rom, GLOBAL_CHECK_OFF, global_checksum(rom))

    with open(output, "wb") as f:
        f.write(rom)


if __name__ == "__main__":
    main()
