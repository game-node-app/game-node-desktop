# Proposal

## Why

On Debian and Ubuntu, Steam is usually reachable only through `~/.steam/steam`, a link to
`~/.steam/debian-installation`. The Steam plugin asks whether that path is a folder, gets the answer
"it is a link", and drops it. The user sees no Steam games, no Steam play time, and "store not found".

The same check drops a linked library, `steamapps` or game folder. This also concerns Windows, where a
game that was moved to another drive is often left behind as a junction. The plugins of Heroic, GOG,
Epic Games, Xbox and Lutris make the same mistake with their own folders or files.

## What Changes

- The SDK gets `real_folder` and `real_file`. They follow links, and give the real path, or `""` when
  there is no such folder or file (a broken link, a loop of links, something else).
- Steam uses them for roots, libraries, `steamapps`, game folders, custom compatibility tools and the
  app info cache. The play time counter uses the same roots.
- A `steamapps` folder that is reached by two paths is read and counted once.
- Steam, GOG and Epic Games give the real folder of a game as its `install_dir`, because the system
  reports the real path of a running program.
- Heroic, GOG, Epic Games and Xbox use `real_folder` in place of their own copy of the check.
- Lutris follows a linked `pga.db` and takes the log and the journal beside the real file.

## Out of scope

- New places to look for a store, such as the Snap package of Steam.
- Linked folders below `userdata` in the search for captures (`packages/engine/captures.blood`), and
  links that an extension reads through the host (`packages/engine/services.blood`).
- Steam libraries whose paths differ only by case on Linux. They count as one today; that is another defect.
- `packages/plugin_packages`, which already follows links.

## Impact

- `packages/plugin_sdk`: two new functions.
- `packages/plugin_steam`, `plugin_heroic`, `plugin_gog`, `plugin_epic`, `plugin_xbox`, `plugin_lutris`.
- `docs/plugins.md`: the two functions, and what `install_dir` must be.
- No change to the protocol, the manifests, the engine, the screens, the texts or the database.
