#!/bin/sh
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 clang-retro contributors
#
# Build the examples and the tests, and run them in the Game Boy core of
# mGBA (tools/gb-run) without a boot ROM. No Nintendo file is used.
#
#   CC=.../bin/clang CFG=.../bin/gb.cfg GB_RUN=.../gb-run \
#     tests/run-tests.sh [OUT]
#
# OUT (default ./tests-out) gets the ROMs, their output and the
# screenshots.
set -e
here=$(cd "$(dirname "$0")/.." && pwd)
CC=${CC:-clang}
CFG=${CFG:-gb.cfg}
GB_RUN=${GB_RUN:-gb-run}
out=${1:-$PWD/tests-out}
mkdir -p "$out"
gbfix="python3 $here/tools/gbfix.py"
fail=0

ok() { echo "ok   $*"; }
bad() { echo "FAIL $*"; fail=1; }

# build NAME SOURCE FLAGS...: compile and link SOURCE, then make NAME.gb.
build() {
  name=$1 src=$2
  shift 2
  if $CC --config="$CFG" -Wall -Werror -I"$here/include" "$@" "$src" \
      -o "$out/$name.elf" >"$out/$name.build.log" 2>&1 &&
    $gbfix "$out/$name.elf" -o "$out/$name.gb" -t "$name" >>"$out/$name.build.log" 2>&1; then
    ok "build $name"
  else
    bad "build $name"
    cat "$out/$name.build.log"
  fi
}

# run NAME TEXT [gb-run options]: run NAME.gb; it must exit with 0 and
# print TEXT.
run() {
  name=$1 text=$2
  shift 2
  [ -f "$out/$name.gb" ] || { bad "run $name (no ROM)"; return; }
  if "$GB_RUN" "$@" "$out/$name.gb" >"$out/$name.log" 2>&1 &&
    grep -q "$text" "$out/$name.log"; then
    ok "run $name"
  else
    bad "run $name"
    tail -20 "$out/$name.log"
  fi
}

for opt in O0 O2 Os; do
  build "abitest-$opt" "$here/tests/abitest.c" "-$opt"
  run "abitest-$opt" '^PASS$' -f 1200
  build "int64-$opt" "$here/tests/mathtest.c" "-$opt"
  run "int64-$opt" '^PASS$' -f 1200
  build "float-$opt" "$here/tests/mathtest.c" "-$opt" -DMATH_FLOAT
  run "float-$opt" '^PASS$' -f 1200
done
build hello "$here/examples/hello.c" -Os
run hello "hello done" -s "$out/hello.png"
build keys "$here/examples/keys.c" -Os
# Press Start at frame 30 and A at frame 60: the program stops.
run keys "Start pressed" -k 30:8 -k 32:0 -k 60:1 -k 62:0 -s "$out/keys.png"
grep -q "A pressed" "$out/keys.log" && ok "keys A" || bad "keys A"
# Console text is black on white: the left stroke of "H" is black, the
# bottom right corner of the screen is white.
if python3 "$here/tests/check-pixels.py" "$out/hello.png" \
    1,1=000000 1,3=000000 159,143=ffffff; then
  ok "console pixels"
else
  bad "console pixels"
fi

# gbfix: the logo comes from a file, and the checksums are right.
head -c 48 /dev/urandom >"$out/logo.bin"
if $gbfix "$out/hello.elf" -o "$out/hello-logo.gb" -t LOGOTEST -m 01 -r 3 \
    --logo "$out/logo.bin" &&
  python3 - "$out/hello-logo.gb" "$out/logo.bin" <<'PY'
import sys
rom = open(sys.argv[1], "rb").read()
logo = open(sys.argv[2], "rb").read()
assert rom[0x104:0x134] == logo, "logo"
assert rom[0x134:0x13C] == b"LOGOTEST", rom[0x134:0x144]
assert rom[0x14C] == 3, "version"
x = 0
for b in rom[0x134:0x14D]:
    x = (x - b - 1) & 0xFF
assert rom[0x14D] == x, "header checksum"
g = (sum(rom) - rom[0x14E] - rom[0x14F]) & 0xFFFF
assert rom[0x14E:0x150] == bytes([g >> 8, g & 0xFF]), "global checksum"
assert len(rom) == 0x8000 << rom[0x148], "size"
PY
then
  ok "gbfix header"
else
  bad "gbfix header"
fi
exit $fail
