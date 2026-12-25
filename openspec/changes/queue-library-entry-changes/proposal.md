# Proposal

## Why

A change of a GameNode library entry can disappear without a word.

- When the user changes the status of a game and adds it to a collection right after, the second write can carry
  the old status. The game goes back to the status it had.
- A second status change is dropped while the first one still runs.
- The recap of a session closes on Save although the status was not taken: a status change was running, or the
  account library was not read yet.

## What Changes

- All runs that write library entries (add, edit, status, collection, undo) wait in one queue. One run
  works at a time, in the order of the user. Each still reads an entry right before it writes it.
- A new status or collection change is never dropped because another one runs.
- A game whose GameNode entry was read by itself counts as "in the library", also before the whole account library
  was read. So the status chosen in the recap reaches GameNode, or the user is told that it failed.

## Out of scope

- A change that the user makes at the same moment on the website. The server has no version of an entry to compare.
- Favorites and ratings: they have their own addresses and do not write the entry.
- A list of waiting changes on the screen, and keeping them after the app ends. The change
  `save-library-changes-offline` adds both.

## Capabilities

### Modified Capabilities

- `desktop-account-library`: two added requirements. No present requirement changes.

## Impact

- `packages/library`: `account.blood` and `machine_tests.blood`.
- `packages/engine`: tests in `recap_tests.blood`, and a lab server in `engine_tests.blood` whose read of the whole
  account library can fail. `recap.blood` needs no change.
- No change of the contract, the texts, the database or the server requests.
