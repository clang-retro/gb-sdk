# gb-sdk

[![built with clang-retro](https://clang-retro.github.io/assets/brand/badges/built-with.svg)](https://clang-retro.github.io/)

The Game Boy SDK lets you make Game Boy programs in C with clang from
[clang-retro/llvm](https://github.com/clang-retro/llvm), which has a
back end for the Sharp SM83, the CPU of the Game Boy. The programs are
32 KiB cartridge ROMs (`.gb`). The SDK has start code, a linker script,
headers for the hardware, a small hardware library, a C library
([picolibc](https://github.com/clang-retro/picolibc)) and a tool that
makes the ROM. The tests run in the Game Boy core of mGBA. We wrote all
of the files, and you can redistribute all of them. The SDK has no
Nintendo files: the ROM tool reads the header logo from a file that you
supply.

## Quick start

Build the sysroot ([Building the sysroot](docs/building.md)), put
`cfg/gb.cfg` next to clang, then:

```sh
clang --config=gb.cfg -Os hello.c -o hello.elf
python3 sm83-gb/share/gb-sdk/gbfix.py hello.elf -o hello.gb -t HELLO
mgba hello.gb
```

## Documentation

- [Using the SDK](docs/using.md)
- [Memory and sections](docs/memory.md)
- [Making a ROM](docs/rom.md)
- [Tests and mGBA](docs/testing.md)
- [Building the sysroot](docs/building.md)
- [Not there yet](docs/status.md)
- [Contributing](CONTRIBUTING.md)

## License

The SDK is under the Apache License v2.0 with LLVM Exceptions, the
license of the LLVM Project. Refer to [LICENSE](LICENSE) and
[docs/license.md](docs/license.md).
