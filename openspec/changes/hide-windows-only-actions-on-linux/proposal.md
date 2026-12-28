# Proposal

> **Replaced in part:** `add-game-tools-on-linux` offers game tools on Linux, so the delta of `desktop-game-tools` is not here any more and the
> points about tools below are history.

## Why

DRM-free games, watched folders, save backups and game tools work only on Windows. `README.md` and `docs/development.md` say this. On Linux the interface still offers some of them:

- "Add a game", "Search another folder" and "Choose folder…" open a file dialog, or an error, for a feature that is not there. A chosen folder is even saved, and never checked.
- "Game tools…" opens on Linux and can install Windows files in a game folder. A plugin that asks for the same is refused.
- The search in Settings finds rows that the page does not show, such as "Start with Windows".

A new Linux user meets the first of these in the first minutes, in the first-run guide.

## What Changes

- The offers of DRM-free games are not drawn when the system does not support them. The first-run guide has two steps there.
- "Game tools" is not offered on Linux. A tool that an earlier version installed can still be removed.
- The Tools page of Settings says that the feature is not available on this system, as DRM-free games and Backups do.
- The search in Settings and the command palette find only what the page shows.
- The engine refuses the same commands, so no other way in is left.

## Out of scope

- Support for these features on Linux.
- Removal of watched folders that a Linux user already saved. They have no effect.
- The items of a manual game that came with a copied database, except "Game tools".
- Windows: nothing changes there.

## Impact

- `packages/views` (`shell`, `shell_dialogs`, `home`, `library`, `game_menus`, `detail`, `settings`, `settings_library`), `packages/engine` (`local`, `tools`), `packages/i18n/texts.json`.
- No change in the contract, the database or the plugin protocol.
- `docs/development.md` and `README.md` are already right.
