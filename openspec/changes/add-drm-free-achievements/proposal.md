# Proposal

## Why

A DRM-free game has no achievements in GameNode Desktop, even when the game records them on this computer. The app
reads achievements only from the account of a store or from RetroAchievements, and a DRM-free game has neither. Its
progress is then missing from the details of the game, the diary, the recap, the summary and Insights.

## What Changes

- The app reads the achievements that a DRM-free game keeps in files on this computer, on Windows and Linux, and for
  Windows games that run with Proton. No account is necessary, so it also works for a guest.
- The files are found by the store ids of the game and by a short search of its folder, not by a scan of the disk.
- The ids come from the files of the game, from GameNode's mapping of a matched game to its stores, and from the list
  of save folders that the app already has.
- Names, descriptions, icons, rarity and the total come from the public achievement list of a store, when the files do
  not have them. No sign-in to that store is necessary.
- When no list is known, the app shows what is unlocked and does not invent a total.
- The knowledge of file layouts is in a new plugin that comes with the app. The user can stop it.
- Saves that a game keeps beside its achievement files, instead of in its usual folder, are in the copies too.
- The achievement files of a game are part of the copies of its saves, and so also of the user's own cloud when that is on.
- An unlock that was read once stays, also after an older save is restored.
- Nothing of this goes to GameNode or to a store.

## Capabilities

### New Capabilities

- `desktop-local-achievements`: how the achievements of DRM-free games are found, read, completed with names, kept and
  shown.

### Modified Capabilities

- `desktop-achievements`: a DRM-free game can have achievements without a store manifest, and its icons may come from
  the hosts of the store that gave the list.
- `desktop-save-backups`: the copies of a DRM-free game also hold its achievement files.
- `desktop-plugin-api`: two new questions, one for the achievements of a local game and one for the public achievement
  list of a store.

## Out of scope

- A notice at the moment of the unlock, and a watch of the files during play. The system hides most notifications during a
  fullscreen game, so a notice is useful only inside the picture of the game, which is a feature of its own.
- Any change of a game: no file is written into its folder or its prefix, and no code goes into its process.
- Achievements that exist only inside the save file of one game. Each game needs a reader of its own, which
  an update of the game can break.
- Unlocking, editing or resetting achievements, and sending them to GameNode or to a store.
- Games of stores and emulated games. They keep their present sources.
- A copy only for achievements, for a game without a save profile. The copies of the app's data already hold what was read.
- Plugins of others as a source of local achievements.

## Impact

- New package `packages/plugin_local_achievements`.
- `packages/plugin`, `packages/plugin_sdk`: the two questions and the permission `achievements.local`.
- `packages/plugin_steam`: the answer to the question about the public list.
- `packages/account`: the store ids of a GameNode game, from `game/repository/{id}/external-stores`, which exists.
- `packages/engine`: a third kind of source for the achievement cache.
- `packages/store`: one migration, for `achievement_games` and for the files of a game.
- `packages/cloud`: a second form of the record, for versions with achievement files.
- `packages/contract`, `packages/views`, `packages/demo`, `packages/i18n`: a list without a total, and its texts.
- `docs/plugins.md`, `docs/privacy.md`, `docs/development.md`.
- No change to the GameNode server.
