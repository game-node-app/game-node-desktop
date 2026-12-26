# Proposal

## Why

The Blood edition ships the official Epic Games Store plugin, but its manifest names only a
Windows target. The native Epic Games Launcher AppImage preview runs on Linux and starts Windows
games through Proton itself. A Linux user can therefore sign in, install and play outside
GameNode, while GameNode neither lists the Epic library, nor tracks its play time, nor hands Play
and Install to the launcher.

## What Changes

- Add a Linux target to `org.gamenode.plugin.epic` and Linux roots for the native launcher's
  install metadata. The provider id `epic`, the account model, the catalogue and the
  `epicgames` play-time source stay the same.
- Add a bounded, read-only Linux discovery adapter for the native launcher's install records
  (`installations.jsonl`, last complete record per installation). It excludes add-ons, incomplete
  installs and engine builds like the Windows adapter. A missing launcher is a successful empty
  scan; an unknown layout fails only the Epic provider and preserves the records it knew. The
  observed paths and structures are in [`docs/epic-games-store.md`](../../../docs/epic-games-store.md).
- Keep the `com.epicgames.launcher://` handoff for Play and Install. The launcher, not GameNode,
  runs the game through Proton. A missing desktop handler is an actionable error; GameNode does
  not spawn the AppImage, Wine/Proton or an arbitrary executable.
- Name an installed game from what the account listed before, or from its install folder, because the
  install record has no name.
- Recognise a running game by the `STEAM_COMPAT_DATA_PATH` of its Proton processes.
- Report a missing desktop handler on Linux before the address is opened. Today the app reports it only
  when `xdg-open` itself cannot run.
- Detect the running AppImage for a provider whose manifest declares it, check the URI handler,
  and, after the user confirms, register the handler to that exact AppImage. The warning names the
  detected path; GameNode never registers a handler on its own.
- Build and stage the Epic plugin on Linux through its new target, and cover the adapter, the
  account/catalogue/play-time flow and the handler-present/handler-missing actions with tests.
- Update `desktop-providers` and `desktop-store-accounts`: Epic names Windows and Linux.

## Out of scope

- Windows Epic behaviour, tests and acceptance: they are not changed and are not required by this
  change.
- Installing or updating the Epic launcher AppImage, and registering it without a confirmation.
- Managing, configuring or invoking Proton/Wine; the launcher owns that.
- macOS, a second Epic provider identity, changes to the Epic API and PC ports.

## Impact

- `packages/plugin_epic/plugin.json`: Linux target and Linux roots.
- `packages/plugin_epic/scan.blood` and `epic_tests.blood`: Linux adapter, fixtures and fail modes.
- `packages/devtool/stage.blood`: no change expected; a plugin with a Linux target is already
  staged on Linux.
- `packages/plugin/manifest.blood`: the optional `linux_appimage` field.
- `packages/os`: the handler check and the registration for a scheme.
- `packages/engine`, `packages/contract`, `packages/views`, `packages/i18n`: the offer to repair the
  handler, without a store name.
- `docs/plugins.md`, `docs/epic-games-store.md`: the Linux launcher data, the new manifest field and
  the desktop-handler requirement.
- `README.md`, `docs/development.md`, `openspec/config.yaml`: they say that Epic works only on Windows.
- No store-specific code in the engine, the contract or the screens.
