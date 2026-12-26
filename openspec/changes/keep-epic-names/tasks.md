# Tasks

## 1. Tests that fail today

- [x] 1.1 `names_tests.blood`: a later sync asks nothing, a new game asks one item, a left-out item is asked again
- [x] 1.2 `names_tests.blood`: the age of a name, failures, saves on the way, parts, broken values, sign-out
- [x] 1.3 `plugin_tests.blood`: a broken file in the storage is no value

## 2. Code

- [x] 2.1 `storage.get` gives `null` for a file that is not one JSON value
- [x] 2.2 `names.blood`: keep, read and forget the names
- [x] 2.3 `web.blood`: ask only for the names that are missing, at most four at once

## 3. Checks

- [x] 3.1 `scripts/gnb test` for `gn.epic` and `gn.engine`, `scripts/gnb plugin-test`, `scripts/gnb check gamenode`
- [x] 3.2 The plugin as a real program on Linux with the real host and a made-up server
- [ ] 3.3 Native runs on Windows and Linux with a real Epic account: two syncs, and a sign-out. Record them in
  `docs/windows-verification.md` and `docs/linux-verification.md`
