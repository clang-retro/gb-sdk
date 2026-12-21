#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 clang-retro contributors
"""Make lib/font.c, the 8x8 font of the text console, from the X11 "5x8"
font (5x8-ISO8859-1.pcf.gz of the xfonts-base package). The X11 misc
fonts are in the public domain ("Public domain font. Share and enjoy.").

    python3 tools/gen-font.py /usr/share/fonts/X11/misc/5x8-ISO8859-1.pcf.gz

The output has one byte for each row of each glyph, 0x20 to 0x7F, with
bit 7 as the left pixel (the order of Game Boy tiles). Pillow reads the
font."""
import gzip
import io
import os
import sys

from PIL import PcfFontFile

HERE = os.path.dirname(os.path.abspath(__file__))


def glyph_rows(font, code):
    """Give the 8 row bytes of character @p code, 0 for a missing one.
    Each glyph of the 5x8 font fills its 5x8 cell; it goes one pixel in
    from the left of the 8x8 tile."""
    g = font.glyph[code]
    rows = [0] * 8
    if not g:
        return rows
    im = g[3]
    w, h = im.size
    for y in range(min(h, 8)):
        for x in range(w):
            if im.getpixel((x, y)):
                rows[y] |= 0x80 >> (x + 1)
    return rows


def main(path):
    """Read the PCF font at @p path and write lib/font.c."""
    with gzip.open(path) if path.endswith(".gz") else open(path, "rb") as f:
        font = PcfFontFile.PcfFontFile(io.BytesIO(f.read()), "iso8859-1")
    out = [
        "/*",
        " * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception",
        " * Copyright (c) 2026 clang-retro contributors",
        " *",
        " * The 8x8 console font, characters 0x20 to 0x7F of ASCII. Made by",
        " * tools/gen-font.py from the X11 \"5x8\" font, which is in the public",
        " * domain. Do not edit.",
        " */",
        "#include <stdint.h>",
        "",
        "/** One byte for each row; bit 7 is the left pixel. */",
        "const uint8_t __console_font[96][8] = {",
    ]
    for code in range(0x20, 0x80):
        rows = glyph_rows(font, code)
        out.append("  {%s}, /* 0x%02X */" % (", ".join("0x%02X" % r for r in rows), code))
    out.append("};")
    with open(os.path.join(HERE, "..", "lib", "font.c"), "w") as f:
        f.write("\n".join(out) + "\n")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
