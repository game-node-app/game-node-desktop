# Proposal

## Why

Settings refused to look for updates with "A game is running. Close it first.", although no game was open.
Two causes came together:

- On Windows, each program below the folder of an installed Steam item counted as a running game. Wallpaper
  Engine is such an item, and it runs all day. Steam itself gives it the type `Application`, not `Game`.
- A running game also stopped a look that the user asked for. A look closes nothing, so there was no reason
  for it, and the message did not say which game ran or why it had to end.

## What Changes

- A look that the user asks for works while a game runs. The automatic look still waits.
- The download, the installation and the restart still wait for the end of the game, because the update closes
  the app and the play time would stop. The message names the game and says why.
- A copy that was not installed can open its download page while a game runs.
- On Windows, an item that Steam calls an application stays in the library, but never counts as a running game.

## Out of scope

- Linux, where Steam games are found by their app id.
- Programs of other stores that are not games.

## Impact

- `packages/plugin_steam`: the record of an application has an empty `executable`, which the protocol has already.
- `packages/contract`, `packages/engine`, `packages/views`, `packages/i18n`: the rule and the message.
- The app keeps no sessions of its own for Steam applications on Windows. The counter of Steam still gives their time.
- No change to the protocol or the database.
