# Making a ROM

`gbfix.py` makes a ROM from the ELF file of the link:

```sh
python3 sm83-gb/share/gb-sdk/gbfix.py game.elf -o game.gb -t GAME
```

The tool writes the bytes of the ROM, pads them to 32 KiB times a power
of two, sets the fields of the cartridge header and calculates the
header checksum and the global checksum.

| Option | Header field |
| --- | --- |
| `-t TITLE` | The title, at most 15 characters (11 with `-c`). |
| `-c CODE` | The manufacturer code, 4 characters. |
| `-m MAKER` | The licensee code, 2 characters. |
| `-r VERSION` | The ROM version, 0 to 255. |
| `--color {none,compatible,only}` | The Game Boy Color flag. |
| `--sgb` | Super Game Boy functions. |
| `--mbc TYPE` | The cartridge type, such as `mbc1` or `mbc5+ram+battery`. |
| `--ram SIZE` | The size of the cartridge RAM. |
| `--japan` | The destination code for Japan. |
| `--logo FILE` | The Nintendo logo (refer to the next section). |

## The Nintendo logo

The boot ROM of a real Game Boy compares the logo in the header with
its own copy. If they are different, the Game Boy stops. The SDK does
not have the logo, because we cannot redistribute it. Give `--logo`
with a file that has the 48 logo bytes, or with a Game Boy ROM that you
own: the tool copies the bytes at `0x104` to `0x133`. Without `--logo`,
the logo area stays zero. Emulators that start without a boot ROM, such
as mGBA, do not compare the logo.
