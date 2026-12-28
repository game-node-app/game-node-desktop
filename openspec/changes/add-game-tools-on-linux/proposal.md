# Proposal

## Why

Many people on Linux put OptiScaler in Windows games that run with Proton. GameNode installs it only on Windows, and people on Linux copy the files by hand and
have no way back to the folder as it was.

## What Changes

- Game tools are offered on Linux for every game that is not native there, and for DRM-free `.exe` games.
- GameNode sets `WINEDLLOVERRIDES` when it starts a DRM-free game with a tool.
- For a game of a store, the window shows the launch options that the chosen DLL name needs, with a button that copies them. The default name needs none.
- A game that runs in Wine is seen before its folder changes.
- A file of the game with the same name in another case is the one that is copied and replaced.

This replaces the requirement "Game tools are offered only on Windows" of `hide-windows-only-actions-on-linux`.

## Out of scope

- Writing the launch options of a store.
- The OptiScaler that some versions of Proton bring (`PROTON_USE_OPTISCALER`).
- Native Linux games and emulated games.

## Capabilities

### Modified Capabilities

- `desktop-game-tools`: Linux, the override, a running game and the case of names.
- `desktop-providers`: a store can say how its launch options take variables.

## Impact

- `packages/contract`, `packages/engine`, `packages/proton`, `packages/views`, `packages/i18n`.
- `packages/plugin` (one manifest field) and `packages/plugin_steam` (`plugin.json`). No change of the plugin messages or the database.
- Guides: `docs/proton.md`, `docs/plugins.md`, `docs/development.md`, `README.md`.
