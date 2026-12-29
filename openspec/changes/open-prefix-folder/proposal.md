# Proposal

## Why

The details of a game open its install folder, but on Linux the saves and settings of a Windows game are often in its prefix. Only the Proton part of *Game settings* opened that folder, and only for DRM-free games.

## What Changes

- The details, the actions menu and the context menu open the Wine or Proton prefix of a game.
- This works for DRM-free Windows games, and for store games whose plugin gives `wine_prefix`.

## Out of scope

- Changing or deleting a prefix from these places.

## Impact

- `desktop-library`: one new requirement.
- `gn.contract.DetailView`, `gn.engine`, `gn.views` and the texts. No change of the plugin protocol or the database.
