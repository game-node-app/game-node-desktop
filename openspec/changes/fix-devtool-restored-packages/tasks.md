# Tasks

## 1. The views

- [x] 1.1 Reproduce: with a kept view and an empty `XDG_CACHE_HOME`, `scripts/gnb check gn.plugin_pack` fails with
  the error of CI
- [x] 1.2 In `packages/devtool/views.blood`, run `blood pkg fetch` in `ensure_locked` when the lock is kept (D1).
  1.1 passes
- [x] 1.3 The same check passes again without network

## 2. `scripts/gnb`

- [x] 2.1 Reproduce with a kept `tools/build`, no built program and an empty `XDG_CACHE_HOME`
- [x] 2.2 Fetch when the script keeps its lock (D2). 2.1 passes

## 3. Checks

- [x] 3.1 `scripts/gnb test gn.dev`
- [x] 3.2 `scripts/gnb check gamenode`
- [x] 3.3 Measure `scripts/gnb check-all` before and after, with all packages in place
- [x] 3.4 The CI of the pull request is green in a run that restores a cache
