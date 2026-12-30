# Proposal

## Why

DRM-free games work on Linux only when they are native programs. Most of them exist only for Windows, so a Linux user still
needs Heroic, Lutris or Steam to start them, and GameNode then has no DRM-free entry with its settings, play time and saves.

## What Changes

- **A Windows program is a game on Linux.** Add game, Locate executable and the watched folders accept a `.exe` there, also
  one without the permission to execute, which is usual after a ZIP archive is opened.
- **Play starts it with Proton**, through `umu-run`, which comes with the app. Steam does not have to be installed.
- **Each game has its own prefix**, the folder with its Windows disk. Removing the game from the library keeps it.
- **The user chooses the Proton version** among the ones on this computer: a default, and another one for a game. Without a
  choice, umu gets its own Proton at the first start.
- **Options of a game**: prefix folder, environment variables, GameMode and a log. MangoHud has its own window (change `configure-mangohud`).
- **Other programs in the prefix**: an installer, a configuration tool, `winecfg` or winetricks.
- **Play time and save backups are right** for these games: they are known by a mark that GameNode gives their processes,
  not by the path of the program, which is the one of Wine.
- A new page "Proton" in Settings has the default and the versions that were found.
- `openspec/config.yaml` and `docs/development.md` still say that DRM-free games work only on Windows. They are corrected.

## Out of scope

- Downloading, updating or removing Proton versions: the change `manage-proton-versions`.
- Plain Wine, separate DXVK or VKD3D versions, and runners of Lutris or Bottles.
- Installing games of GOG or Epic Games, and starting store games with this Proton.
- Game tools such as OptiScaler for these games on Linux.
- Deleting a prefix from the app, and moving one to another folder.
- Windows: nothing changes there.

## Capabilities

### New Capabilities

- `desktop-windows-games-on-linux`: how a DRM-free Windows program runs on Linux: the Proton version, the prefix, the options,
  the start and its failures, and other programs in the prefix.

### Modified Capabilities

- `desktop-drm-free-games`: which files are programs on Linux, and which one discovery prefers.
- `desktop-playtime`: how the processes of these games are known.
- `desktop-save-backups`: saves inside a prefix, and when such a game counts as stopped.
- `desktop-library`: how a DRM-free game says that it runs with Proton.
- `desktop-settings`: the page "Proton".
- `desktop-local-state`: the choices that are kept.
- `desktop-providers`: a store can name folders with compatibility tools.

## Impact

- New package `packages/proton` (`gn.proton`): rules without I/O (what a Proton folder is, the environment of a start, the order
  of versions).
- `packages/os` (Windows programs on Linux, a start with environment and log), `packages/engine`, `packages/contract`,
  `packages/store` (one migration), `packages/plugin` (one manifest field), `packages/plugin_steam` (`plugin.json`),
  `packages/plugin_heroic` (`plugin.json`), `packages/views`, `packages/i18n`, `packages/demo`, `packages/devtool` (staging).
- New bundled program: umu-launcher 1.4.4, zipapp of about 420 KB, GPL-3.0, run as a separate program. It needs Python 3 on the
  computer. Its licence and the address of its source go to `licenses/`.
- Network: umu gets the Steam Runtime from Valve and, without a chosen version, UMU-Proton from GitHub. `README.md` says it.
- Guides: `docs/proton.md` (new), `docs/plugins.md`, `docs/development.md`, `docs/linux-verification.md`.
- No change of the plugin messages.
