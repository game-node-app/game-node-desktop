# Tasks

## 1. Evidence

- [x] 1.1 Write a table of the layouts and places from public documentation: layout, places on Windows, in a prefix and on Linux, times,
  definition list, link to the source and its license; verify that each row has a link or says *None cited*, and that the
  maintainer agrees with the list (agreed on 2026-12-30)
- [x] 1.2 Make real files without a game: outside the repository, a small program of ours calls the exported functions of the
  open-source layer of D4 with a test id, unlocks two achievements and ends, on Linux and on Windows or in a prefix; verify that the
  files agree with the table. If this is not possible on one system, mark its rows *not confirmed*
- [x] 1.3 Write the samples of the tests by hand from 1.1 and 1.2, without user names and without data of a game; verify that each names
  its source and that there is one for each layout

## 2. Protocol

- [x] 2.1 Add the types of `achievements.local` and `achievements.list` to `packages/plugin/wire.blood` and the permission
  `achievements.local` (official, extension only); verify with tests that a manifest of others is refused
- [x] 2.2 Add `Store.achievement_list` to `packages/plugin_sdk/serve.blood` with `unsupported` as its usual answer; verify with
  `scripts/gnb test gn.plugin_sdk`
- [x] 2.3 Describe both questions and the permission in `docs/plugins.md`; verify that names and fields agree with `wire.blood`

## 3. The plugin that reads files

- [x] 3.1 Create `packages/plugin_local_achievements` with `plugin.json` for Windows and Linux; verify that `scripts/gnb stage`
  packs it and `scripts/gnb plugin-test` starts it
- [x] 3.2 Write the readers of D4; verify with the samples, and with damaged, cut, too large and UTF-16 files
- [x] 3.3 Write the table of places and the ids from the game folder; verify with temporary folders for Windows places, a
  prefix and a native Linux game, and with a file of another id that must not be used
- [x] 3.4 Write the bounded search; verify with tests of depth, folder count, a link out of the folder and a shared root
- [x] 3.5 Join several files, and use `last`; verify with a test that no second search runs, and one that compares all files
  before and after a read
- [x] 3.6 Give the possible `places`, and follow the settings that move the files; verify the limit of 128, a relative place, and one
  outside the game folder and the known places that must not be followed
- [x] 3.7 Accept a picture only when its real path is inside the game folder; verify with `..` and with a link

## 4. The public list of Steam

- [x] 4.1 Answer `achievements.list` in `packages/plugin_steam` from the public list, with the address of the icons; verify with
  a local server: a list, an empty answer, a refusal, and no token or account in the request

## 5. Ids from GameNode

- [x] 5.1 Add `Api.store_ids` to `packages/account`; verify with tests of a list, several stores, 404 and a broken answer

## 6. Database

- [x] 6.1 Add the migration of D8 and carry the fields through `gn.store`; verify with a round trip in `store_tests.blood` and an
  upgrade of an older file
- [x] 6.2 Add the table of the `places` of a game with its case of `gn.store.Change`; verify with a round trip
- [x] 6.3 Delete the rows of a removed DRM-free game in the same write; verify with a test

## 7. Engine

- [x] 7.1 Add `AchSource` and replace the tests of `EMULATED` in the achievement code, with no change of behaviour; verify that
  the present tests of `gn.engine` pass unchanged
- [x] 7.2 Add the source `Local` with its queue, owner and schedule; verify selection, end of a game, refresh, start, guest, change
  of library and stopped plugin with tests
- [x] 7.3 Write the worker: the first question, the second one with the ids in the order of D6, list of the store and the join of D5; verify codes in another case, a missing code, a
  list of another game, a failure of the store, and no request for a game without files
- [x] 7.4 Keep stored data after `.None` and `.Failed`, keep an unlock that a later file does not have, and read again after a new match; verify with tests
- [x] 7.5 Give icons the hosts of `list_store`; verify that another host is not asked
- [x] 7.6 Include the source in the recap, the diary, the summary and Insights, and leave out a game without a total where
  completion counts; verify with one test for each
- [x] 7.7 Compare memory with the table in `docs/development.md` with 500 DRM-free games; note the result in the pull request

## 8. Copies of the saves

- [x] 8.1 Add the `places` to the rules of a run in `savework.blood`; verify with the backup program that a copy has the file, that a
  missing file is no problem, and that an unsafe place is left out
- [x] 8.2 Restore a version with the file, and an older one without it; verify the preview, the files and that stored unlocks stay
- [x] 8.3 Write form 2 of the record only for versions with an achievement file, and read both forms, also in the properties of the
  list; verify with `scripts/gnb test gn.cloud`, and that form 1 stays byte for byte the same
- [x] 8.4 Map the places between Windows and a prefix, and wait for a first read when a game has none; verify a restore on a computer
  that never had the file
- [x] 8.5 Update `docs/cloud-saves.md`; verify that it names form 2 and what an older app does

## 9. Screens

- [x] 9.1 Add `complete` to the contract, and show a list without a total in the details, the dialog and Big Picture; verify in
  `packages/views/screen_tests.blood`
- [x] 9.2 Add the texts in English and Portuguese; verify with `scripts/gnb texts --check`
- [x] 9.3 Add one DRM-free game with a total and one without to `gn.demo`; verify in both languages in the built demo

## 10. Integration

- [x] 10.1 Update `docs/privacy.md` (what is read, what the store is asked) and the package map in `docs/development.md`; verify
  against the requests that the tests of 7.3 saw
- [x] 10.2 Add the note in `.changeset` in English and Portuguese, which speaks of DRM-free games; verify its format
- [x] 10.3 Run `scripts/gnb test gn.engine`, `scripts/gnb plugin-test`, `scripts/gnb check gamenode` and the checks of texts and
  icons; verify that all pass
- [ ] 10.4 Add the program of 1.2 as a DRM-free game, start it from the app and let it unlock an achievement; verify that it is in the
  details, the recap and the diary, and in the copy of its saves with a profile made by hand. Record the runs, the Windows one in
  `docs/windows-verification.md`, and say there that no real game was tested

## 11. More places and the saves beside them

- [x] 11.1 Add the places of `docs/local-achievements.md` for ids of Steam; verify that a test reads each one and that its folder is in `places`
- [x] 11.2 Add the readers for braces, several fields, hexadecimal numbers, two lists, plain lines and the table with CRC-32; verify each with a
  sample, and that the looser ones are refused outside a known place
- [x] 11.3 Read the places for GOG, Epic and Ubisoft with the ids of files beside the program; verify that a path out of the game folder is not
  followed
- [x] 11.4 Put the folders of the game in the copies of its saves; verify with the backup program a copy, a restore, a restore from Windows into a
  prefix, and that another game stays out
- [x] 11.5 Make a profile for a game whose only rule is the folder of a store; verify it after the first read
- [x] 11.6 Take the list of the store before the full list of the files; verify icons, no answer, and an unlock that the store does not have
- [ ] 11.7 Confirm the rows with files of real programs

## Workflow follow-up

- After the release, ask users with DRM-free games for the result, and confirm or correct the table of 1.1.
- Archive this change after `sync-saves-between-computers`, because the copies in the cloud are described there.
- Archive this change after `add-emulated-games`, because both modify the same requirements of `desktop-achievements`.
