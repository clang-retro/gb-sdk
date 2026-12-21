# Building the sysroot

`build-sysroot.sh` builds the `sm83-gb` sysroot. You need:

- clang, ld.lld and the LLVM tools of
  [clang-retro/llvm](https://github.com/clang-retro/llvm), with the
  `sm83` target.
- A checkout of clang-retro/llvm (for compiler-rt) and of
  [clang-retro/picolibc](https://github.com/clang-retro/picolibc).
- meson, ninja, CMake and Python 3.

```sh
BIN=/opt/clang-retro/bin LLVM_SRC=~/llvm PICOLIBC_SRC=~/picolibc \
  ./build-sysroot.sh /opt/clang-retro/sm83-gb
cp cfg/gb.cfg /opt/clang-retro/bin/
```

The script builds:

| Part | Files |
| --- | --- |
| picolibc | `include/`, `lib/libc.a`, `lib/libm.a` |
| compiler-rt builtins | `lib/libclang_rt.builtins.a` |
| The SDK library | `include/gb.h`, `include/gb/`, `lib/libgb.a`, `lib/gb.ld` |
| The ROM tool | `share/gb-sdk/gbfix.py` |
| The licenses | `share/licenses/` |

Put the sysroot next to the `bin` directory of clang: `gb.cfg` looks
for it at `<bin>/../sm83-gb`.

## The console font

`lib/font.c` comes from the X11 `5x8` font. To make it again:

```sh
python3 tools/gen-font.py /usr/share/fonts/X11/misc/5x8-ISO8859-1.pcf.gz
```
