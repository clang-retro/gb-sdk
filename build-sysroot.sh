#!/bin/sh
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 clang-retro contributors
#
# Build the sm83-gb sysroot of the Game Boy SDK: picolibc and the
# compiler-rt builtins for the SM83, the SDK library (libgb.a: start
# code, interrupts, keys, video, console, test log), the linker script,
# the headers and the ROM tool.
#
#   BIN=... LLVM_SRC=... PICOLIBC_SRC=... ./build-sysroot.sh OUT
#
#   BIN           directory with clang, llvm-ar and the other LLVM tools
#                 (clang-retro/llvm, with the sm83 target)
#   LLVM_SRC      clang-retro/llvm checkout (compiler-rt)
#   PICOLIBC_SRC  clang-retro/picolibc checkout
#   WORK          build directory (default: ./build-gb)
#
# OUT gets include/, lib/ (libc.a, libm.a, libclang_rt.builtins.a,
# libgb.a, gb.ld), share/gb-sdk/ (gbfix.py) and share/licenses/.
# Everything in it can be redistributed. meson and ninja must be on PATH.
set -e
out=${1:?usage: build-sysroot.sh OUT}
: "${BIN:?set BIN}" "${LLVM_SRC:?set LLVM_SRC}" "${PICOLIBC_SRC:?set PICOLIBC_SRC}"
here=$(cd "$(dirname "$0")" && pwd)
WORK=${WORK:-$PWD/build-gb}
mkdir -p "$out/include" "$out/lib" "$WORK"
out=$(cd "$out" && pwd) WORK=$(cd "$WORK" && pwd)
PATH=$BIN:$PATH
export PATH
target=sm83-none-elf

# picolibc: stdio on read() and write() (lib/syscalls.c). The exact float
# conversion (Ryu) needs 64- and 128-bit arithmetic: too big for 32 KiB.
rm -rf "$WORK/picolibc" "$WORK/picolibc-install"
meson setup "$WORK/picolibc" "$PICOLIBC_SRC" \
  --cross-file "$here/cross/sm83-gb.txt" --buildtype=minsize \
  -Dmultilib=false -Dpicocrt=false -Dsemihost=false \
  -Dtests=false -Dposix-console=true -Dsingle-thread=true \
  -Dthread-local-storage=false -Dspecsdir=none -Dio-float-exact=false \
  --prefix="$WORK/picolibc-install" >"$WORK/picolibc.log" 2>&1 ||
  { tail -20 "$WORK/picolibc.log"; exit 1; }
ninja -C "$WORK/picolibc" install >>"$WORK/picolibc.log" 2>&1 ||
  { grep -E 'error|FAILED' "$WORK/picolibc.log" | head -20; exit 1; }
cp -R "$WORK/picolibc-install/include/." "$out/include/"
cp "$WORK/picolibc-install/lib/libc.a" "$out/lib/"
if [ -f "$WORK/picolibc-install/lib/libm.a" ]; then
  cp "$WORK/picolibc-install/lib/libm.a" "$out/lib/"
else
  llvm-ar rcs "$out/lib/libm.a"
fi

# compiler-rt builtins: 16-bit multiplication and division, 32- and
# 64-bit arithmetic and soft float. LLVM_RUNTIMES_BUILD=ON keeps CMake
# from looking for an LLVM package.
cmake -G Ninja -S "$LLVM_SRC/compiler-rt/lib/builtins" -B "$WORK/builtins" \
  -DLLVM_RUNTIMES_BUILD=ON \
  -DCMAKE_SYSTEM_NAME=Generic -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DCMAKE_C_COMPILER="$BIN/clang" -DCMAKE_ASM_COMPILER="$BIN/clang" \
  -DCMAKE_CXX_COMPILER="$BIN/clang++" \
  -DCMAKE_C_COMPILER_TARGET=$target -DCMAKE_ASM_COMPILER_TARGET=$target \
  -DCMAKE_CXX_COMPILER_TARGET=$target \
  -DCMAKE_C_FLAGS="--sysroot=$out -ffunction-sections -fdata-sections" \
  -DCMAKE_AR="$BIN/llvm-ar" -DCMAKE_RANLIB="$BIN/llvm-ranlib" \
  -DCMAKE_NM="$BIN/llvm-nm" \
  -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY \
  -DCOMPILER_RT_DEFAULT_TARGET_ONLY=ON -DCOMPILER_RT_BAREMETAL_BUILD=ON \
  -DCOMPILER_RT_OS_DIR=gb >"$WORK/builtins.log" 2>&1 ||
  { tail -20 "$WORK/builtins.log"; exit 1; }
ninja -C "$WORK/builtins" >>"$WORK/builtins.log" 2>&1 ||
  { grep -E 'error|FAILED' "$WORK/builtins.log" | head -20; exit 1; }
cp "$(find "$WORK/builtins/lib" -name 'libclang_rt.builtins*.a' | head -n 1)" \
  "$out/lib/libclang_rt.builtins.a"

# The SDK headers and libgb.a (crt0.S is in it: ENTRY(_start) of gb.ld
# pulls it into each link).
cp -R "$here/include/." "$out/include/"
rm -rf "$WORK/libgb"
mkdir -p "$WORK/libgb"
for src in "$here"/lib/*.c "$here"/lib/*.S; do
  obj="$WORK/libgb/$(basename "$src").o"
  clang --target=$target --sysroot="$out" -Os -ffunction-sections \
    -fdata-sections -Wall -Wextra -Werror -c "$src" -o "$obj"
done
rm -f "$out/lib/libgb.a"
llvm-ar rcs "$out/lib/libgb.a" "$WORK"/libgb/*.o
cp "$here/lib/gb.ld" "$out/lib/"

# The ROM tool.
mkdir -p "$out/share/gb-sdk"
cp "$here/tools/gbfix.py" "$out/share/gb-sdk/"

# The licences.
mkdir -p "$out/share/licenses"
cp "$here/LICENSE" "$out/share/licenses/gb-sdk-LICENSE"
cp "$PICOLIBC_SRC/COPYING.picolibc" "$out/share/licenses/picolibc-COPYING"
cp "$LLVM_SRC/compiler-rt/LICENSE.TXT" "$out/share/licenses/compiler-rt-LICENSE"
echo "Sysroot written to $out"
