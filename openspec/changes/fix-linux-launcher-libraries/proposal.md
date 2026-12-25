# Proposal

## Why

Linux users see a wrong library in two cases:

- Somebody who moved from the Heroic package to its Flatpak still has the old folder. The old list hides games that are
  installed in the Flatpak, so they look not installed or have a folder that does not exist.
- The programs Steam, Heroic and Lutris are shown as games when they come from the package manager. A launcher that is open can
  count as a running game, and its time can go to GameNode as play time.

## What Changes

- Heroic: every folder is read first, and then the best record of each game is taken: an installed game goes before one that
  is only in a library, and one with an existing folder goes before one without.
- `provider.exclude_ids` also counts for the games that a scan finds. Today the engine uses it only for the list of an account.
- The package plugin names the packages of Steam, Heroic and Lutris in its `exclude_ids`.

## Out of scope

- Which Heroic opens a `heroic://` address when both are installed.
- A damaged file in one Heroic folder. It still fails the whole scan, and the app keeps what it knew.
- Emulators, tools and launchers of single publishers in the category Game.
- Play time of a launcher that was already sent. It stays.
- Lutris: it reads one database on purpose.

## Impact

- `packages/plugin_heroic`: `scan.blood`, `heroic_tests.blood`.
- `packages/plugin_packages`: `plugin.json`, `packages_tests.blood`.
- `packages/library`: `machine.blood`, `machine_tests.blood`.
- `docs/plugins.md`: `exclude_ids`, and the places of Heroic.
- No store name enters the engine or the library package.
