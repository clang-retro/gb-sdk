# Not there yet

These parts are not in the SDK at this time:

- **C++.** clang++ compiles C++ for the SM83, but libc++ is not in the
  sysroot. Most of libc++ is too large for 32 KiB of ROM.
- **Small helper functions.** The compiler-rt helpers are C code for
  the SM83 and they are large: the soft float is about 13 KiB, and
  64-bit division is about 6 KiB. Hand-written SM83 versions will make
  them smaller.
- **Bank switching.** The linker script makes 32 KiB ROMs only. Larger
  ROMs need a memory bank controller (MBC) and code that changes banks.
- **Game Boy Color functions.** The headers have the registers, but the
  library does not use the color palettes, the second VRAM bank or the
  double speed mode.
- **Sound, sprites and a tile library.** The headers have the
  registers.
- **Clocks.** `clock()` and `time()` have no time source.
- **Tests on hardware.** The tests run in mGBA only.
- **The toolchain release.** The sysroot is not yet in the clang-retro
  release packages and `install.sh`. Build it with `build-sysroot.sh`.
