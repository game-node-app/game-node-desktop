# Tasks

## 1. The link to the store entry

- [x] 1.1 In `local_tests.blood`, extend the test of the claimed game: after the transfer send `.Picked` with
      `replace` set and another program, and assert that `transferred_keys(c)` is still `["shop:77"]`. It fails today.
- [x] 1.2 Add the same assertion for a taken-over game that is removed and picked again, and one that is removed and
      found again while its store entry is not installed. Assert the custom cover too.
- [x] 1.3 Add a test for `reviewed` with another program of the same folder: link, cover and arguments stay.
- [x] 1.4 Add `kept_from` and use it in `picked`, `take_identity`, `take_offers` and `reviewed`. Tests 1.1 to 1.3 pass.

## 2. Damaged registrations

- [x] 2.1 In `measured_tests.blood`, write a test that fails today: a game in the folder of a store game with a
      counter, without a link, whose sum the server already has. After a scan and a look, `standing` is
      `.Stays` and the server has 0 seconds for it.
- [x] 2.2 Take `store_entry_of` out of `claim_of`. The present claim test still passes.
- [x] 2.3 Set the missing links in `local_scanned`, save them and call `measured_moved`. Assert in 2.1 that the
      revision and the match stay, and that a game outside every store folder and a removed game do not change.
- [x] 2.4 Restart the core on the same database in test 2.1 and assert that the link was saved.

## 3. Questions to the catalog

- [x] 3.1 Give the `Http` of the test lab a switch for "no network". Write a test that fails today: a game is
      added without a network, the network comes back, the clock moves 300 seconds, and the game has its match.
- [x] 3.2 Add a test where the session is verified only after `.Enriched` arrived: the next tick asks.
- [x] 3.3 Add `unasked`, `next_match`, `ask_matches` and `.InferFailed`. Assert that nothing is asked before the
      300 seconds, and that an answer for an old revision or another account changes nothing.
- [x] 3.4 Write a test that fails today: a suggestion that fails is not in `titles`, and is asked again later.
      Then replace `rejected` by `failed` and add `next_suggest`.

## 4. The editor

- [x] 4.1 Add `edit_answers`, `edit_error` and `LocalProblem.Busy`, with its text in English and Portuguese and its
      case in `local_error`. Extend `PROBLEMS` in `values_tests.blood`.
- [x] 4.2 Engine test: a saved change, a wrong path, an old revision and a Save during another change each add one
      answer, and the last one leaves the other change running. Then implement it.
- [x] 4.3 View test that fails today: after Save the editor is open; a refused answer keeps the typed title and
      shows the reason; a good answer closes it. Then implement it.
- [x] 4.4 View test: a new revision that changes the program keeps a typed title. Then change `fill_editor`.
- [x] 4.5 View test: closing during the wait sends no `DiscardCover`; a game that is gone closes the editor.

## 5. Checks

- [x] 5.1 `scripts/gnb test gn.contract`, `scripts/gnb test gn.engine`, `scripts/gnb test gn.views`.
- [x] 5.2 `scripts/gnb texts`, `scripts/gnb texts --check`, `scripts/gnb check gamenode`.
- [ ] 5.3 On Windows, with a test server: take over a store game, locate its program again, play, and see that the
      server gets no measured time. Save a wrong path in the editor. Add a game without a network and connect
      again. Record the run in `docs/windows-verification.md`.
- [ ] 5.4 Write the text for the release notes: the correction of the totals, and what to do with a game that was
      moved out of the store folder.
