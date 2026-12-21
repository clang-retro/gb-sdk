# License

Copyright (C) clang-retro contributors.

The clang-retro Game Boy SDK is free software under the Apache License v2.0
with LLVM Exceptions (`Apache-2.0 WITH LLVM-exception`), the license of
the LLVM Project. The full text is in [LICENSE](../LICENSE). If you
compile a program with the SDK and parts of the SDK go into the program,
the LLVM exception lets you distribute the program without the notices
that sections 4(a), 4(b) and 4(d) of the license ask for.

The sysroot also has picolibc (BSD licenses, in
`share/licenses/picolibc-COPYING`) and the compiler-rt builtins (the
license of LLVM, in `share/licenses/compiler-rt-LICENSE`).

The console font comes from the X11 `5x8` font, which is in the public
domain.

The SDK has no files from the Nintendo SDK, from the Game Boy boot ROM
or from cartridges. It does not have the Nintendo logo of the cartridge
header:
`gbfix.py` reads it from a file that the user supplies.
