# Tasks

Tests with links run where the system lets the user make them (`if !std.os.windows()`), as
`packages/engine/sizes_tests.blood` does.

## 1. Tests that fail today

- [x] 1.1 `steam_tests.blood`: a root that is a link to a folder outside the list gives its games, and
  `root` is the real folder (the Debian layout)
- [x] 1.2 `steam_tests.blood`: a linked library, a linked `steamapps` and a linked game folder each give
  their game, with the real folder in `install_dir`
- [x] 1.3 `steam_tests.blood`: `counters` reads the play time below a linked root

## 2. SDK

- [x] 2.1 Add `real_folder` and `real_file` in `packages/plugin_sdk/folders.blood`. Test: folder, file,
  link to each, link to a link, broken link, loop of two links, empty path
- [x] 2.2 Cut the `\\?\` and `\\?\UNC\` heads. Test the text rule on both systems
- [x] 2.3 Add `.Fs` to the `test_caps` of the SDK, and to the `caps` of the plugins only if the checker asks

## 3. Steam

- [x] 3.1 Make `real` use `real_folder` without the way back to the unresolved path; 1.1 and 1.3 pass
- [x] 3.2 Use the real `steamapps` and the real game folder in `scan` and `read_game`; 1.2 passes
- [x] 3.3 Compare libraries by the real `steamapps`. Test: the same library by two paths, and two libraries
  with one shared `steamapps`, give each game once and `folders == 1`
- [x] 3.4 Test: a broken link and a loop among the roots and libraries leave the other games in the answer
- [x] 3.5 Use `real_folder` in `compat.blood` and `appinfo.blood`, and remove `is_folder`. Test: a linked tool
  folder gives its display name, and a linked `appcache/appinfo` gives the execution facts

## 4. Other plugins

- [x] 4.1 Heroic: a linked folder is read. Test: a linked root, and the same root by two paths gives each
  game once
- [x] 4.2 GOG: a linked game folder is kept, with its real path in `install_dir` and the registry path in the
  target; a linked working folder is used. Test both
- [x] 4.3 Epic Games: linked data and `Manifests` folders are read, and `install_dir` is the real folder when it
  exists. Test: a linked game folder, and a missing one that keeps its path
- [x] 4.4 Xbox: a linked games folder is read, with real paths. Test it
- [x] 4.5 Lutris: read the real `pga.db` and the files beside it. Test: a linked `pga.db` with another real
  name and an open write-ahead log gives the newest games

## 5. Documentation

- [x] 5.1 `docs/plugins.md`: the two functions, and that `install_dir` is the real folder when the app has to find
  the process by it

## 6. Checks

- [x] 6.1 `scripts/gnb test` for `gn.plugin_sdk`, `gn.steam`, `gn.heroic`, `gn.gog`, `gn.epic`, `gn.xbox` and `gn.lutris`
- [x] 6.2 `scripts/gnb plugin-test`
- [x] 6.3 `scripts/gnb check gamenode`
- [ ] 6.4 Native Linux run with Steam only behind `~/.steam/steam` (Debian or Ubuntu package): games, play time,
  and start and end of a native game and a Proton game, one of them in a linked game folder. Record it in
  `docs/linux-verification.md`
- [ ] 6.5 Native Windows run with a Steam game moved to another folder and left as a junction: the game is
  listed, and its start and end are seen. Do the same for GOG or Epic Games if one is installed. Record
  it in `docs/windows-verification.md`, with what was not run
