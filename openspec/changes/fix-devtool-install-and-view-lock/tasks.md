# Tasks

## 1. `gnb install --dir`

- [ ] 1.1 In `packages/devtool/install_tests.blood`, test the words for the setup with `/mnt/d/Games/GameNode`: they must have `D:\Games\GameNode`. It fails today.
- [ ] 1.2 Test that `/home/x`, `GameNode` and `/mnt/data/x` are refused, and that `D:\Games` is accepted as it is.
- [ ] 1.3 Convert and check once, before the build (D1). Tests: 1.1 and 1.2.
- [ ] 1.4 Change the text of the failure (D2) and make it a pure function. Test: it does not speak of a window and names the program to start.

## 2. The lock of a view

- [ ] 2.1 In `packages/devtool/views_tests.blood`, hold the lock of a view and test that a second try without waiting fails, also for the function that prepares a view. The second part fails today.
- [ ] 2.2 Write `lock_view` and use it in `blood`. Test: the first part of 2.1.
- [ ] 2.3 `prepare_view` returns its lock (D3). Test: 2.1.
- [ ] 2.4 Test that a list of names with repetitions gives the sorted order without them, then use it for each batch (D4).
- [ ] 2.5 Keep the locks until the last use in `blood_all`, `build_all` and `plugintest`. Test: `scripts/gnb check gn.devtool`, and 4.3.
- [ ] 2.6 Print the message of D5 once. Test: the function that decides it.

## 3. `gnb gc`

- [ ] 3.1 In `packages/devtool/gc_tests.blood`, use a temporary views folder with a former package whose lock is held. Test that the view and the lock file stay. It fails today.
- [ ] 3.2 Test that after the lock is free the view goes and the lock file stays.
- [ ] 3.3 Test the views of a deleted worktree: one busy view keeps the folder.
- [ ] 3.4 Change `gc_views` and the removal of orphans (D6), and count the busy views in the summary. Tests: 3.1 to 3.3.

## 4. Checks

- [ ] 4.1 `scripts/gnb test gn.devtool`
- [ ] 4.2 `scripts/gnb check gamenode`
- [ ] 4.3 In one worktree, run `scripts/gnb test-all` and `scripts/gnb check gn.views` at the same time, then `scripts/gnb plugin-test` and `scripts/gnb gc`. Both must end correctly.
- [ ] 4.4 Add one sentence about tasks at the same time to `docs/development.md`.
- [ ] 4.5 From WSL with a real Windows: `scripts/gnb install --dir /mnt/<drive>/...` installs in that folder. Record the run in `docs/windows-verification.md`.
