# Tasks

## 1. Preferences

- [x]  In `engine_tests.blood`, write a test that fails today: change "Start with Windows", then the status bar and
      the place of the window, then deliver the failure of the first. Only the first goes back, and the database
      has the same values.
- [x]  Add `patched` and `undo_of`, with a test over every case of `AppPreferencePatch`: `undo_of` after `patched`
      gives the first preferences.
- [x]  Change `SettingFailed`, `StoreJob.Settings` and `Job.Autostart`, and correct the value as in D1. Test 1.1 passes.
- [x]  Test: the user chose another value before the failure arrived, and nothing goes back.
- [x]  Test: the write of a start preference fails; an `Autostart` job with the old value and without an answer goes
      out. When everything fails, the messages end.
- [x]  Test: a language and a list of shared games that go back change the store name and the rows.

## 2. Collections

- [x]  In `machine_tests.blood`, write a test that fails today: the scope is a collection, `AccountSynced` comes
      without it, and the scope is All games and the layout is saved.
- [x]  Add `leave_gone_collection` and call it in `account_synced`. Test that a failed read, a collection that is still
      there and an active saved view change nothing.

## 3. Achievements

- [x]  Write an engine test that fails today: a read is running and `a`, `b` and `c` wait. Refresh `a`, then select
      `b`. The queue has each game once and `b` has the level of a selected game.
- [x]  Add `ach_requeue` and use it in `ach_next` and `ach_refresh`.
- [x]  Test that the later question about a closed game still waits after `ach_now`.

## 4. Checks

- [x]  `scripts/gnb test gn.library`, `scripts/gnb test gn.engine`, `scripts/gnb check gamenode`.
- [ ] 4.2 On Windows, with an installed copy in a throwaway Windows account: refuse writes to the `Run` key, change
      "Start with Windows" and another preference, and start again. The first has its old value and the second its new
      one. Record it in `docs/windows-verification.md`. Linux has no such entry.
