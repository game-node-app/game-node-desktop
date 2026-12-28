# Tasks

Apply `run-windows-games-with-proton` and `read-save-sizes-from-record` first. Commit each group by itself. Set `GN_TEST_LUDUSAVI` to the real 0.32.1 for every test of saves.

## 1. Ludusavi 0.32.1

- [x] 1.1 Pin 0.32.1 in both `backup-inputs.json` files (Linux archive SHA-256 `a7ede76ef4d475805e59c0641b5ee6009c0d26f26226b02b146371dd02a585f3`, Windows archive `54d7f2d086f42cb6713d5910f7596e57c26f7276d74efe5580fc1445f9c7998c`), `HELPER_VERSION`, `backup-inputs.md` and `licenses/README.md`; compare the notices with `ludusavi-v0.32.1-legal.zip`. Verify: `scripts/gnb stage` for both systems, and no `0.31.0` is left outside history documents.
- [x] 1.2 Accept `:` and control characters in full Linux paths as in D11, make `literal_path` work in one pass, and show control characters in a visible form. Verify: the test of the sizes passes unchanged with the real program; tests that copy, restore and find in the recovery copy the names `a: b`, `C:`, and names with a tab, a new line and the bytes 1 and 2; tests that `C:/.../a.sav:x`, `ntuser.dat::$DATA`, `<base>/a:b` and `dosdevices/z:` stay refused.
- [x] 1.3 Read `semantics` in `copy_sizes`. Verify: a record from a prefix gives the sizes, and the history asks for no restore plan.
- [x] 1.4 Add `--no-interactive`, the new `failed` and `errors` fields, and zip copies with zstd. Verify: tests with a history of folders and zips: list, sizes, retention, restore of each.
- [x] 1.5 Write copies directly to the history, remove staging and journal but keep `mend` for leftovers, and add the reason `WhileOpen`. Verify: tests for a game that opens during the copy, a job that ended without its record, a leftover journal, a full disk, and a killed program.
- [x] 1.6 Run the kill and disk-full trials with `ludusavi.exe` on native Windows. Verify: the result is in `docs/windows-verification.md`; when a history is damaged, put the staging back for Windows.
- [x] 1.7 Run `validate` before each restore, and show a damaged copy and an unreadable record with Open folder and Start a new history. Verify: engine tests for a missing file, a damaged zip and a broken `mapping.yaml`, and screen tests.
- [x] 1.8 Remove the pauses of 1.1 s from the tests. Verify: they pass ten times one after the other.

## 2. Saves in prefixes and on SD cards

- [x] 2.1 Add `wine_prefix` to the documented fields in `docs/plugins.md` and read it in the engine, with the checks of D9. Verify: tests for a relative path, a folder without `drive_c`, a link and a missing folder.
- [x] 2.2 Give the prefix from Steam, Heroic and Lutris. Verify: plugin tests with a second library, Proton and Wine, a native game and a game that never started; `scripts/gnb plugin-test`.
- [x] 2.3 Use the prefix for finding, copying and restoring saves of store games, and see programs in it by their variables. Verify: the case of the design with a Steam folder and the real program, and tests with a program that runs in the prefix.
- [x] 2.4 Accept `/run/media/<user>/<disk>`. Verify: tests for the SD card, `/run/user`, `/run/media` alone and a sensitive folder on the card.
- [x] 2.5 Restore into another prefix in place of the refusal: redirects, `winePrefix`, and no registry files. Verify: tests with the real program that the old prefix and the `.reg` files of the new one are unchanged, and that the same prefix gets its registry back.

## 3. Google Drive client

- [x] 3.1 Make `packages/drive` with the service `Cloud` and a local test server that behaves like Drive: parts, 308, 401, 403 for a full Drive, 404, 429. Verify: `scripts/gnb test gn.drive`.
- [x] 3.2 Add the sign-in of D2. Verify: tests for a good answer, a wrong state, a refusal, a second answer, the time limit, a refused refresh token, and that no log line has a token or a code.
- [x] 3.3 Add list, upload in parts, continue after a stop, download with SHA-256, delete and about. Verify: tests with a file larger than two parts and a stop in each phase; a 500 MB file adds less than 32 MB of memory.
- [x] 3.4 Add the client id, the secret as a file of the package, `GAMENODE_GOOGLE_CLIENT` and the release check of D2. Verify: devtool tests for an empty, a first and a changed value.

## 4. Versions and decisions

- [x] 4.1 Add migration 19, the cases of `gn.store.Change` and the fast schema for new databases. Verify: `store_tests.blood` with a round trip of each table and an upgrade from 18.
- [x] 4.2 Write the record, the cut `mapping.yaml` and the portable paths of D5. Verify: tests that the same save from Windows, a prefix and another user gives an equal list, and that a cut record passes `validate` of the real program.
- [x] 4.3 Write the table of D4 as a function without I/O. Verify: one test for each row, two uploads at once, a wrong clock, deleted ancestors, and a random run of three computers in which no version is lost.
- [x] 4.4 Match games as in D7, with links of the user and the usual mode from the `cloud` part of the save list. Verify: tests for Epic and Heroic, two editions, an emulated file with another name, shared cards, and Steam Cloud.

## 5. Upload and look

- [x] 5.1 Add the lane for transfers, waits, and reconciliation after a restart. Verify: engine tests for no internet, a stop after the zip and before the record, a full Drive, an ended sign-in, and local copies during a slow upload.
- [x] 5.2 Add the first run over the library and its list of large games and games without saves. Verify: an engine test with the 30 games of the specification.
- [x] 5.3 Look for new versions at the times of the specification, and apply the retention. Verify: tests that count the requests in one hour in the tray, and that never delete a head, a foreign file or a version of a conflict.

## 6. Restore between computers

- [ ] 6.1 Add `restore_plan` of D6 for local and cloud versions. Verify: tests with the real program for Windows to prefix, prefix to prefix and other user and game folder; for prefix to Windows the plan, and the trial of 8.2.
- [x] 6.2 Refuse damaged, changed and foreign records. Verify: tests for a wrong SHA-256, `..`, a path of another game, an untranslated path, an unknown form and registry-only saves; nothing is written in each case.
- [x] 6.3 Add restore of several versions, conflicts and Restore and play. Verify: engine tests for each choice, a failure in the middle, a game that opens, and a start without internet that waits at most three seconds.

## 7. Screens

- [x] 7.1 Add the cloud part of `gn.contract` and the mock with each state. Verify: `scripts/gnb check gn.views`.
- [x] 7.2 Read `DESIGN.md`, then add the card in Settings > Backups: connect, account, space, first run and disconnect. Verify: screen tests for each state and a build without a client.
- [x] 7.3 Add the page Cloud saves, the message on Home, the number in the app menu and the notification. Verify: screen tests for none, one, several, a conflict, a blocked version, and use with only the keyboard.
- [x] 7.4 Add the window before a start, and the state and cloud versions in the game page and the save dialog, with mode, link and Delete from the cloud. Verify: screen tests for each action.
- [x] 7.5 Add texts in English and Portuguese, icons and the states of `gn.demo`. Verify: `scripts/gnb texts --check`, `scripts/gnb icons --check` and `scripts/gnb build gn.demo --dev`.
- [x] 7.6 Write `docs/cloud-saves.md` with the files in Drive and the steps for the Google client, and update `docs/privacy.md`, `README.md`, `README.pt-BR.md`, `docs/development.md` and the note in `.changeset` (`release: minor`). Verify: each address that the change uses is named, and `scripts/gnb change-check` passes.

## 8. Checks of the whole

- [ ] 8.1 Run the full tests of the changed packages, `scripts/gnb plugin-test` and `scripts/gnb check gamenode`, and compare the memory with the table in `docs/development.md`. Verify: all pass, and the app in the tray is not larger.
- [ ] 8.2 With a real Google account, native Windows and native Linux: connect both, play a Steam game and a DRM-free game, go in both directions, make a conflict, and disconnect. Verify: `docs/windows-verification.md` and `docs/linux-verification.md` say what was tried and what was not.
- [ ] 8.3 The same with a Steam Deck and a game on its SD card. Verify: `docs/linux-verification.md`.
- [ ] 8.4 Put the secret of the published Google project in the release build with GitHub Actions. Verify: a new Google account outside the project can connect, and stays connected after eight days.
