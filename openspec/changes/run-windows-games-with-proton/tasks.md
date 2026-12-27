# Tasks

## 1. Prove the approach

- [x] 1.1 Stage umu-launcher 1.4.4: input and SHA-256 `eb590691841f7fad3fc3ad8fd5db4ccb87849fe7948e62b28ece7a4ee48cc851` in `packaging/linux/`, extraction in `packages/devtool`, licence and source address in `licenses/`. Verify: `scripts/gnb stage` has an `umu-run` that answers `--version`, and the Windows package does not have it.
- [x] 1.2 By hand, with the staged umu, start a small Windows program with GE-Proton 11 and with an older Proton, with `GAMENODE_GAME` set. Record in `docs/proton.md` which processes carry it in `/proc/<pid>/environ`, the names in `/proc/<pid>/exe` and what stays after the exit. Verify: the table is written; if the mark is missing, change D5 before group 5.

## 2. The operating system

- [x] 2.1 Add `windows` to `FileFacts` and read the marks of a `.exe` in `packages/os/shim/linux/files.c` (inspect and folder search). Verify: `scripts/gnb test gn.os` covers a `.exe` without permission, a text file named `.exe`, an ending in capitals, a cut header and a native program.
- [x] 2.2 Add `Desk.spawn_with(dir, args, env, log)` and `Desk.stop_marked(name, value)`, which stops every process with a variable. Verify: tests start a script that writes its variables to the log, and stop one whose child has a session of its own.

## 3. Rules and storage

- [x] 3.1 Make `packages/proton` (`gn.proton`) with what a version folder is, its name, the order of versions, the environment and arguments of a start, and the reserved names. Verify: `scripts/gnb test gn.proton` has each row of the table in D4 and each reserved name. Add it to the package map in `docs/development.md`.
- [x] 3.2 Add the migration and `FRESH_SCHEMA` tables of D11, the `gn.store.Change` cases and the reads. Verify: round trips and an upgrade from the present version in `store_tests.blood`.
- [x] 3.3 Add `compat_folders` to the manifest, only for plugins that come with the app; fill it for Steam and for the Proton folder of Heroic; describe it in `docs/plugins.md`. Verify: manifest tests accept and refuse it, and `scripts/gnb plugin-test` passes.

## 4. Add and start

- [x] 4.1 Accept Windows programs in Add, Locate, Check and Review on Linux, and prefer a native program in discovery. Verify: tests in `local_tests.blood` for each scenario of the `desktop-drm-free-games` delta.
- [x] 4.2 List versions in a worker from the folders of D7 and the added ones; put default and list in the contract. Verify: engine tests with temporary folders: valid, incomplete, duplicate through a link, missing root.
- [x] 4.3 Start through umu: copy it to the data folder, make the prefix, refuse a missing version, a missing Python and an unusable prefix, write the log. Verify: engine tests with a fake `umu-run` for each refusal, for the arguments and for the environment.
- [x] 4.4 Run another program, `winecfg` and components of winetricks in the prefix, without `GAMENODE_GAME`. Verify: tests for the three file types and the refusal while the game runs.

## 5. Play time

- [x] 5.1 Add the rule of the engine for the mark, and take Windows registrations out of the path rules and of `local_learn` on Linux. Verify: tests in `engine_tests.blood` for each scenario of the `desktop-playtime` delta.
- [x] 5.2 Add the state "preparing", its end by the first counted process, its failure and Cancel. Verify: tests that a long preparation adds no play time and that a cancelled start makes no session and no backup.

## 6. Saves

- [x] 6.1 Make `stopped` use the rule of the prefix. Verify: a test in which a process with the mark and the path of Wine blocks a backup and a restore.
- [x] 6.2 Give `--wine-prefix` to the Ludusavi calls that read saves. Verify: the app with the real helper copies and restores a file below `drive_c/users`; recorded in `docs/linux-verification.md`.
- [x] 6.3 Refuse a restore of another prefix. Verify: an engine test for the scenario.
- [x] 6.4 Check with the real helper whether the registry of a prefix is copied. Verify: the result is in `docs/proton.md`.

## 7. Screens

- [x] 7.1 Add the Proton section to Game settings: version, prefix, variables, options, other programs and the hint for installers. Read `DESIGN.md` first. Verify: tests in `screen_tests.blood` for shown, hidden (native, Windows) and refused names.
- [x] 7.2 Add the page "Proton" to Settings and its search rows. Verify: screen tests on Linux and Windows setups.
- [x] 7.3 Show preparation, Cancel, and the failures with "Open log"; name the kept prefix in the removal window. Verify: screen tests for each notice.
- [x] 7.4 Report execution for DRM-free games on Linux, and open Game settings from the section. Verify: tests for the badge, the facet and the action.
- [x] 7.5 Add the texts in English and Portuguese and the states to `gn.demo`. Verify: `scripts/gnb texts --check`, `scripts/gnb icons --check` and `scripts/gnb build gn.demo --dev`.

## 8. Documents and integration

- [x] 8.1 Correct what is out of date about Linux in `openspec/config.yaml` and `docs/development.md`; finish `docs/proton.md` (needs, folders, what umu downloads, limits); update `README.md` (table, Privacy). Verify: `grep -rn "only on Windows" docs openspec/config.yaml` shows nothing false.
- [x] 8.2 Add the note in `.changeset`, in English and Portuguese, `release: minor`. Verify: `scripts/gnb change-check` accepts it.
- [x] 8.3 Run the full tests of the changed packages, `scripts/gnb plugin-test` and `scripts/gnb check gamenode`. Compare the memory table of `docs/development.md` with a library without Windows games. Verify: all pass and the numbers are recorded.
- [x] 8.4 On real Linux, from the staged release: add a game, first start, starts without a network, play time, the app ends during play, backup and restore. Verify: the result, with what was not tried, is in `docs/linux-verification.md`.
- [ ] 8.5 From the AppImage, in a desktop session: the same, a clean quit during play, and a real installer. Verify: added to `docs/linux-verification.md`.
