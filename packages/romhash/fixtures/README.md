# Test files

Discs with made-up content: headers, a few files and numbers from a formula. Nothing comes from a real game. Tools that we
do not ship made them, so that the readers are compared with the programs that people use. `readers_tests.blood` has the
size, the SHA-256 of the plain image and the hash of each.

| File | Tool and options |
|---|---|
| `cd.chd`, `gd.chd` | `chdman createcd` from a `.cue` and a `.gdi` |
| `dvd.chd` | `chdman createdvd` |
| `game.7z` | `7z a` |
| `*-none.rvz` | `dolphin-tool convert -f rvz -c none -b 32768` |
| `*-zstd.rvz`, `*-bzip2.rvz` | `-c zstd -l 19` and `-c bzip2 -l 9`, `-b 131072` |
| `*-lzma.rvz` | `-c lzma -l 9 -b 2097152` |
| `*-lzma2.wia`, `wii-bzip2.wia` | `dolphin-tool convert -f wia -b 2097152` |
| `*-purge.wia`, `wii-lzma.wia` | `wit copy --raw --wia=purge` and `--wia=lzma` |

`dolphin-tool convert -f iso` gives the plain image back. The discs in `.wia` have no padding from a seed, because only `.rvz`
keeps such a seed.
