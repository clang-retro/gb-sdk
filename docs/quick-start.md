# Quick start

1. Build the sysroot. Refer to [Building the sysroot](building.md).
2. Put `cfg/gb.cfg` in the directory of clang.
3. Compile the program, make the ROM and run it in mGBA:

```sh
clang --config=gb.cfg -Os hello.c -o hello.elf
python3 sm83-gb/share/gb-sdk/gbfix.py hello.elf -o hello.gb -t HELLO
mgba hello.gb
```

The ROM tool reads the header logo from a file that you supply. The SDK
does not include Nintendo files. Refer to [Making a ROM](rom.md).
