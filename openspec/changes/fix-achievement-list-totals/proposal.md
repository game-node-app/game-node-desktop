# Proposal

## Why

Opening the achievements of a game can end the whole app. The dialog subtracts the unlocked count of the
summary in memory from the length of the list read from the database. When the list cannot be read, or was
never saved, the app computes 0 - 5 without a sign, and Blood stops the program.

This happens when the user already has a problem: a database that is damaged, was made by a newer version,
or refused a write. With no unlocked achievement the app survives, but says "0 of 0 unlocked" and "No
achievements match this filter", which is not true either.

## What Changes

- The counts of the dialog come from one source: the list when it is here, otherwise the summary.
- A list that could not be read is no longer the same as an empty one. The database worker says which it is.
- The dialog tells three states apart: the list loads, the saved list could not be read, and the game
  has no achievements.
- A complete answer of the store while the dialog is open replaces the unreadable state with the list.
- The diary keeps the unlocks that it shows when a later read of them fails.

## Out of scope

- Repairing the database, or saving again what a failed write lost. The app already tells about both.
- Asking the store again only because the saved list could not be read.
- The dialog of a game that was never read from a store that is not connected. It says that it loads, as today.
- Clamping other subtractions. The audit in the design found no other one with this defect.

## Impact

- `packages/engine`: `achievements.blood`, `keeper.blood`, `jobs.blood`, `core.blood`, `diary.blood`.
- `packages/contract`: one new field of `AchievementListView`.
- `packages/views`: `achievement_dialog.blood`.
- `packages/i18n`: one new text in English and Portuguese.
- No change to the database, the plugins or the protocol.
