# Proposal

## Why

Three parts of the engine keep a value that is no longer true.

- **Settings.** When Windows refuses the change of "Start with Windows", the switch goes back on the screen only. The
  saved data still has the new value, so it can come back at the next start. Other settings that the user changed in
  the meantime go back too, although nothing was wrong with them.
- **Library.** When the user deletes a collection on the website while it is open in the app, the app stays in it and
  shows an empty list until the next start.
- **Achievements.** After "Refresh" during a running read, a list of positions is wrong. Selecting another game can
  then remove the waiting question of a third one, or be ignored itself.

## What Changes

- A preference that fails goes back alone, on the screen and in the saved data. When the entry for the start with
  Windows is concerned, it is written again to fit.
- After each complete read of the account library, a scope on a collection that is gone becomes All games.
- The positions of the achievement queue are made again when a refresh changes the queue.

## Out of scope

- A saved view that points to a deleted collection. It belongs to the user and stays, as at the start of the app.
- The order, the pace and the limits of the achievement reads.
- A new text: the present message for a preference that could not be saved is used.

## Capabilities

### Modified Capabilities

- `desktop-settings`, `desktop-library`, `desktop-achievements`: one added requirement each. No present requirement
  changes.

## Impact

- `packages/engine`: `core.blood`, `jobs.blood`, `keeper.blood`, `work.blood`, `achievements.blood` and tests.
- `packages/library`: `machine.blood`, `saved_views.blood`, `machine_tests.blood`.
- No change of the contract, the screens, the texts or the shape of the database.
