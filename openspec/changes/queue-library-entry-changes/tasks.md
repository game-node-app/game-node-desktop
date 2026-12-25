# Tasks

## 1. The queue

- [ ] 1.1 In `machine_tests.blood`, write a test that fails today: `SetStatus` and `AddToCollection` on one game,
      with the answers of both reads in turn. The last `UpdateEntry` has the new status and the new collection.
- [ ] 1.2 Write a test that fails today: two `SetStatus` in a row. Both write, in order, and the second status stays.
- [ ] 1.3 Start a run only when it is the first, start the next one in `finish`, and remove the check for the same
      kind in `bulk`. Assert that at most one run has a request open.
- [ ] 1.4 End a run without items at once. Test: a run where all games are skipped, sent while another works, does not
      replace the later result of that one.
- [ ] 1.5 Test an edit of one game and an undo that wait behind a status run: both work after it, and the dialog
      shows its games as waiting until then.

## 2. Ends of runs

- [ ] 2.1 Test and change `close_add`: before the write the run goes away and the next starts; after the write was
      sent the run ends normally, and the next run reads only then.
- [ ] 2.2 Test a sign-out with one run working and two waiting: no more request, and all three end as failed.
- [ ] 2.3 Test a run whose write fails: the next run still starts.

## 3. The recap

- [ ] 3.1 In `recap_tests.blood`, write a test that fails today: a status run is active, the recap saves
      `Finished`, and after all answers the server got `finished` with the collections kept.
- [ ] 3.2 Write a test that fails today: the complete read of the account library failed, the entry of the game was
      read by itself, and the recap saves a status. The server gets it.
- [ ] 3.3 Use `membership_of` in `bulk`. The present test "a bulk status skips games outside the library" still passes.

## 4. Checks

- [ ] 4.1 `scripts/gnb test gn.library`, `scripts/gnb test gn.engine`, `scripts/gnb check gamenode`.
- [ ] 4.2 Run the program with a test server: change the status of 20 games, then add one of them to a collection at
      once. The server has both changes. Record it in `docs/linux-verification.md` or `docs/windows-verification.md`.
