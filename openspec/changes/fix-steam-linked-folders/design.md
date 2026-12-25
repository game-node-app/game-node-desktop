# Design

## Context

`std.sys.Fs.stat` tells about the entry itself, as `lstat` does: a link answers `Symlink`, not `Dir`. This
is the documented behaviour of the standard library, and `packages/plugin_packages/scan.blood:56` already
has a comment about it. `Fs.resolve` follows links, fails for a loop, and keeps missing last parts of a
path. `Fs.list`, `Fs.read` and `read_regular_bounded` follow links. A link in the middle of a path is
followed too, so only the last part of a checked path matters.

| Place | What is lost when the last part is a link |
| --- | --- |
| `plugin_steam/scan.blood:20` `real`, used at `:59` | a root, with all its games |
| `plugin_steam/scan.blood:66` | a library |
| `plugin_steam/scan.blood:69` | the `steamapps` of a library |
| `plugin_steam/scan.blood:46` | one game |
| `plugin_steam/counter.blood:11` | the play time of a root |
| `plugin_steam/compat.blood:97` | a custom compatibility tool, so its display name |
| `plugin_steam/appinfo.blood:226` | the sharded app info cache, so the execution facts |
| `plugin_heroic/scan.blood:159` | the whole of Heroic, for a linked `~/.config/heroic` |
| `plugin_gog/scan.blood:120` | one game; at `:97` a linked working folder is replaced by the game folder |
| `plugin_epic/scan.blood:55`, `:58` | the launcher data or its `Manifests` |
| `plugin_xbox/scan.blood:137` | the games folder of a drive |
| `plugin_lutris/scan.blood:23`, `:103` | the database; `:28` also makes its change mark from the link |

`real` resolves the path only after the check, so the resolve never sees a link at the end.

The scenario "Symlinked native root" of *Store roots come from the manifest* (desktop-providers) covers a
link to `~/.local/share/Steam`. It holds today only because that real folder is itself the second place in
the manifest. No scenario covers a link whose target is not in the manifest, which is the Debian case.

How a running game is found (`packages/engine/play.blood`):

- On Windows, and for a store without process rules, the program of the process must be below
  `install_dir` (`owner_of_exe`).
- On Linux, Steam, Heroic and Lutris have process rules, so the id or name in the process counts and
  `install_dir` does not (`by_app`).

## Decisions

### D1. One helper in the SDK

A new file `packages/plugin_sdk/folders.blood` has:

- `real_folder(path) -> str`: resolves first, then requires `Dir` on the result.
- `real_file(path) -> str`: the same with `File`.

Both give `""` for an empty path and for every failure. On Windows they cut a `\\?\` or `\\?\UNC\` head,
because the path is shown to the user and opened by the shell. Every plugin already depends on the SDK, and
authors of other plugins get the same help.

*Rejected:* a local fix in each plugin. Five packages have a copy of the wrong `is_folder` today; five
corrected copies would invite the same mistake again. *Rejected:* `gn.os.Desk.folder`, which resolves too:
it would link the C code of `gn.os` into plugins that do not need it.

### D2. Resolve first, and no way back to the unresolved path

A broken link resolves to a path that does not exist, and a loop fails to resolve. Both give `""`, as a
missing folder does now. The `?? path` of `real` goes away: a path that cannot be resolved is not a root.
No limit of our own is needed, because nothing walks through folders recursively.

### D3. Steam reads each real `steamapps` once

Roots are already compared after resolving. Libraries are compared by their own real path, which is not
enough when two libraries have a `steamapps` that links to the same folder. The key becomes the real
`steamapps` folder, so games and the number of library folders are both right.

*Rejected:* relying on the set of game ids. The games would be right, but the number in Settings would not.

### D4. `install_dir` is the real folder of the game

Steam, GOG and Epic Games put `real_folder(game folder)` in the record. The game folder is resolved as a
whole, so a linked `common` and a linked game folder both work. When an Epic folder does not exist now, the
record keeps the path from the file, as today: Epic never dropped such a game.

For GOG, the launch target and the command for GOG Galaxy keep the folder from the registry. The registry
values are compared with it as text, Galaxy knows the game by it, and an approved target must not change.

Heroic and Lutris keep the path from their files: their process rules find the game, and the user knows
that path.

Xbox resolves only the games folder of a drive. Its games start from folders that Windows itself links, and
which path their processes report was not checked, so the path of one game stays as it is.

*Rejected:* keeping the link in `install_dir` and resolving in the engine. The engine would need I/O for
every entry, and `docs/plugins.md` already asks the plugin to follow links for `executable`.

### D5. Lutris copies from beside the real database

SQLite keeps the log and the journal beside the real file, with the real file's name. The plugin resolves
`pga.db` once and reads the real path plus `""`, `-wal` and `-journal`. The copy keeps the names it has
now. `stamp` then sees every write.

## Risks

- **Process rules of Steam on Linux.** `plugin.json` looks at a process whose path has `/steamapps/`. A
  native game in a linked folder runs from another path. The app still finds it when a parent such as
  `reaper` carries the app id, which the spec allows. The native run must prove this.
- **Paths of processes on Windows.** The plan expects the real path from the system for a program started
  through a junction. Tests cannot prove it; the native Windows run must.
- **Changed `install_dir`.** A linked game that is already in a library (possible with a linked `common`,
  GOG or Epic) gets another folder at the next scan. The entry key does not contain the folder, so matches, play time and saves stay.
- **DRM-free games.** The app compares the folder of a store game with the path of a program that the user adds, as
  text. This is no risk: `gn.os.Desk.inspect` keeps a picked program by its real path (`realpath` on Linux,
  `GetFinalPathNameByHandleW` on Windows), also when the user picked it through a link. Before this change a linked
  `install_dir` (Epic, or a linked `common`) did not hold that path; now both are real, and the app asks whether the
  program is the store game. The test "a program picked through a link belongs to the store game in the real folder"
  in `gn.engine` shows it on Linux.
- **Capabilities.** The checker did not ask for `.Fs` in the `caps` of the `gn.plugin_sdk` dependencies, so they stay.

## Open questions

None.
