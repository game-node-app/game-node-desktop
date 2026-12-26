# Libraries of `gamenode-romhash`

Unchanged copies, only the parts that the program needs. `licenses/romhash-libraries.txt` has their licenses, and the app
shows them in Settings, About.

| Folder | Version | Source | License |
|---|---|---|---|
| `rcheevos` | 12.5.0 (`1433173220a7eaede6a9ed7a18e94117be1821e0`), the hash part | https://github.com/RetroAchievements/rcheevos | MIT |
| `libchdr` | 0.3.0 (`93d8c239ff0d4e8d7722985992649fce12d2463b`) | https://github.com/rtissera/libchdr | BSD 3-Clause |
| `libchdr/deps/miniz-3.1.1` | 3.1.1, from libchdr | https://github.com/richgel999/miniz | MIT |
| `libchdr/deps/zstd-1.5.7` | 1.5.7, from libchdr | https://github.com/facebook/zstd | BSD 3-Clause |
| `libchdr/deps/lzma-25.01`, `lzma` | 25.01, from libchdr and from `packages/os/shim/lzma` | https://www.7-zip.org/sdk.html | public domain |
| dr_flac, in `libchdr/include` | 0.13.3, from libchdr | https://github.com/mackron/dr_libs | public domain or MIT-0 |
| `bzip2` | 1.0.8 | https://sourceware.org/bzip2 | bzip2 |

The readers in `shim/` are ours. The one for `.wia` and `.rvz` comes from the description of the format in Dolphin's
`docs/WiaAndRvz.md`; no code of Dolphin was copied.

rcheevos has readers for `.cue` and `.gdi` too. They read and write outside their memory with a bad file, so
`shim/disc.c` replaces them. Do not turn them on again without the same tests with damaged files.
