# Tasks

Group 1 is the GameNode server, 2 to 8 are phase 1 of the app, 9 to 12 are phase 2, 13 to 16 are phase 3. Each phase ends with its
own check and note.

## 1. GameNode server (`game-node-server`)

These tasks are part of applying this change. They are done in the other repository, in a worktree and branch from its current
`origin/main`, and end with a pull request there (design D22).

- [x] 1.1 Write `docs/retroachievements-wire-contract.md` in this repository from design D14, and use the same field names and status codes on the server; verify each one against the server DTOs
- [x] 1.2 Hash table of a console with a daily cache, `ETag` and the old table on a failure; server tests for 200, 304, an unknown console and RetroAchievements not answering
- [x] 1.3 Progress of one game by its RetroAchievements id, with shared answers for a minute; server tests for connected, not connected, unknown game, no achievements and 429
- [x] 1.4 One rule in `PlaytimeService` when play time is written (design D17); tests for both orders of arrival, equal totals, two platforms and a game with only one source
- [x] 1.5 Leave every reader as it is, and give the other source its row back after a correction, a withdrawal or a move; tests for these, for periods and for the import of RetroAchievements while the row is of the desktop
- [x] 1.6 Update the server spec `playtime-history` and generate `server_swagger.json`; verify that `openspec validate` passes there and that the file has only the changes of this work
- [x] 1.7 Run `bun run test`, `test:typecheck`, `lint` and the integration tests of play time; all pass
- [x] 1.8 Open the pull request in `game-node-server`, with a link to this change and the deploy order; verify that its checks pass


## 2. Phase 1: definitions and rules

- [x] 2.1 Make `packages/emulation` with `consoles.json` and `emulators.json` for the eight emulators, with the GameNode platform ids of the server list (`retroachievements-platforms.ts`) and Switch; verify that `scripts/gnb check gn.emulation` passes
- [x] 2.2 Add `scripts/gnb emulators [--check]` to `packages/devtool` and to CI: unknown consoles, `{game}` not exactly once, double ids and empty lists are errors, and a file format of a RetroAchievements console that is not in the list of formats of design D21; verify with a test for each error
- [x] 2.3 Title, region and revision from a file name; tests with dump names, names without brackets and names in Portuguese and Japanese
- [x] 2.4 Group tracks and discs (`.cue`, `.gdi`, `.m3u`, `Disc N`); tests for each scenario of "Read the game folders" and for a list that names a file outside its folder
- [x] 2.5 Guess the console of a folder and of its subfolders; test with the folder names of ES-DE
- [x] 2.6 Choose the emulator and make the argument list, with cores and Flatpak; tests for every scenario of "Which emulator starts a game" and for the path with special characters
- [x] 2.7 Add the MIT notices of Playnite and ES-DE to `licenses/`; verify that the staged app shows them
- [x] 2.8 Write `docs/emulators.md` (fields, how to add an emulator or a console) and the package map in `docs/development.md`; verify by adding a made-up emulator with only the guide

## 3. Phase 1: database

- [x] 3.1 Add the migration and the cases of `gn.store.Change` for the tables of design D12; verify with round trips in `store_tests.blood` and an upgrade from the version before
- [x] 3.2 Save the platforms of a new entry in the waiting changes; verify that an old row without platforms reads as PC

## 4. Phase 1: find and read

- [x] 4.1 Search the installed emulators and cores on a worker, on Windows and Linux; tests with temporary folders for `PATH`, AppImage, Flatpak and two copies, and one that proves that no program is started
- [x] 4.2 Read the game folders on a worker with the limits of design D5; tests for links, nested folders, an unreadable folder and a search that is not complete
- [x] 4.3 Engine state for emulators, folders and games in `packages/engine/emulation.blood`: choose, edit, remove, bring back; tests for each scenario, also that a failed search removes nothing
- [x] 4.4 Repair moved files by name and size; tests for one and for two candidates
- [x] 4.5 Register the provider `emulated` and refuse it as a `provider_id` in `packages/plugin` and the engine; tests for both
- [x] 4.6 Describe the reserved id in `docs/plugins.md`; verify that the text agrees with the check of 4.5

## 5. Phase 1: start and play time

- [x] 5.1 Let `.StartGame` answer with the process id; verify with a test of the job
- [x] 5.2 Start emulated games with the checks right before; tests for a missing file, a missing emulator and a choice that is gone
- [x] 5.3 Give processes to the started game in `packages/engine/play.blood`; tests for the scenarios of "Emulated games are known by their start", a process id that is used again, and the emulator inside a store folder
- [x] 5.4 Send emulated time with its console and update `docs/playtime-wire-contract.md`; tests for the console, for a DRM-free game, which stays PC, and offline
- [ ] 5.6 Check the app against a server with the change of group 1: the time counts once
- [ ] 5.5 Check with a real Flatpak whether `--filesystem=…:ro` narrows a wider permission, and write the result in `docs/linux-verification.md`; when it does, use it only without a permission

## 6. Phase 1: matching and GameNode

- [x] 6.1 Use the consoles for the platform filter of the match dialog; the present GameCube and Wii tests still pass, and a new one covers a third console
- [x] 6.2 Match new games in the background by title and console; tests for each scenario of "Match emulated games by title and console" and "Many new games are looked up slowly", also without a connection
- [x] 6.3 Send the platforms of a new entry in `Api.create_entry` and the outbox; tests for one console, PC, both, and an addition that waited offline
- [x] 6.4 Check with a local server that a request has only the title; verify in `gn.pluginlab` or the engine tests

## 7. Phase 1: screens

- [x] 7.1 Add the contract types and commands, and fictional data in `gn.mock`: games of three consoles, a missing emulator, a missing disk, no emulator; verify with `scripts/gnb build gn.demo --dev`
- [x] 7.2 Settings, page "Emulators": emulators, folders, choice for each console; screen tests for the first scenarios of "Painel Emuladores"
- [x] 7.3 Dialogs for a folder, a folder with consoles and another emulator, with `gn.uikit`; screen tests for the keyboard, Escape and the error texts
- [x] 7.4 Library: console in list, card, details and search; emulator in the details with a way to change it; why Play is not available; how time counts; screen tests
- [x] 7.5 Take game tools, Install and Uninstall out of the menus and details of emulated games, and until their phases also save protection and achievements, also out of the search for saves after a session; tests for the menu and the engine
- [x] 7.6 Texts in English and Portuguese and the icons; `scripts/gnb texts --check` and `icons --check` pass, and no text speaks of legality or origin

## 8. Phase 1: check and release

- [x] 8.1 Run the tests of all changed packages, `scripts/gnb check gamenode`, `scripts/gnb plugin-test` and the cross-build for Windows; all pass
- [x] 8.2 Start one game with RetroArch and with PPSSPP on Windows, and record the versions and results in `docs/windows-verification.md`
- [ ] 8.7 Do the same with DuckStation, PCSX2, Dolphin, Ryujinx, Eden and Citron
- [ ] 8.3 Start one game with each of the eight emulators on Linux, with at least one Flatpak and one AppImage, in `docs/linux-verification.md`
- [x] 8.4 Measure the memory with 5,000 emulated games in the tray and in the window, and add it to the table in `docs/development.md`; without emulated games it is as before
- [x] 8.5 Check that the pull request of 1.8 is merged and deployed; do not release phase 1 before
- [x] 8.6 Add the note in `.changeset` in English and Portuguese, and update the scope in `openspec/config.yaml` and `docs/development.md`; `scripts/gnb change-check` passes

## 9. Phase 2: recognise games

- [x] 9.1 Take the hash part of rcheevos, libchdr and bzip2 into `packages/romhash/third_party` at fixed versions with their licenses; verify the build on Linux and the cross-build for Windows
- [x] 9.2 Make `gamenode-romhash` with the lines of design D13; tests with small images made by the test for a cartridge, a disc, `.chd`, arcade, a cut file and a wrong file type
- [x] 9.3 Add the readers for `.zip`, `.7z`, `.cso`, `.zso`, `.ciso`, `.gz`, `.ecm`, `.pbp` of PlayStation and the track lists; a test for each that the hash is that of the plain image, and one with a damaged file
- [x] 9.4 Add the readers for `.gcz`, `.wbfs`, `.wia` and `.rvz` for GameCube; tests for each compression, small chunks, the padding from a seed and a damaged file, each against the plain image
- [x] 9.5 Add Wii partitions to `.wia` and `.rvz`: hash blocks, exceptions and encryption; tests with a made-up disc and key that compare each byte with the plain image
- [x] 9.6 Let `scripts/gnb emulators --check` read the list of formats from the program sources; verify that a format without a reader fails
- [x] 9.7 Put the program into `scripts/gnb stage`, the setup program and the AppImage; verify that the staged app finds it
- [x] 9.8 Queue, two-minute limit, pause during a game and restart after a fault in the engine; tests with a program that hangs and one that ends
- [x] 9.9 Download, keep and look up the tables; tests for 304, offline with and without a table, and that no request has a hash
- [x] 9.10 Migration for the hash, the time of the file and the id; add the hash to the repair of renamed files; tests for both
- [x] 9.11 Console Arcade with the titles of the table; tests for a known and an unknown code, and that no title search is made for the second

## 10. Phase 2: match and achievements

- [x] 10.1 Match by category 1003 before the title; tests for each scenario of "Match emulated games by RetroAchievements id"
- [x] 10.2 Read the progress in `packages/account`; tests with a local server for each status of the contract
- [x] 10.3 Add the source `emulated` to `packages/engine/achievements.blood`; tests for select, exit, no background reads, 429, another account, sign-out, and the present tests of the stores

## 11. Phase 2: screens

- [x] 11.1 Achievements in the details, the full list and the recap for emulated games, with not connected, guest and unknown; screen tests and data in `gn.mock`
- [x] 11.2 Open the page of the game and the connections page of GameNode; tests for the addresses
- [x] 11.3 Number of files that are not compared yet on the page "Emulators"; screen test
- [x] 11.4 Texts in English and Portuguese; `scripts/gnb texts --check` passes

## 12. Phase 2: check and release

- [ ] 12.1 Compare the hashes of real files of each supported console with those that RetroArch or the emulator shows, and one GameCube and one Wii game as `.iso` and as `.rvz` with Dolphin; record the list in the verification guides
- [ ] 12.2 With a real account: unlock an achievement in two emulators, see it in the recap, and see the time once on the profile; record it
- [x] 12.3 Measure the memory of the app while and after 1,000 files are read; it goes back to the value before
- [x] 12.4 Run the checks of 8.1 and add the note in `.changeset`; all pass

## 13. Phase 3: games opened outside GameNode

- [x] 13.1 Give the entry for the arguments of emulator processes in `packages/os` on Linux and Windows; tests with a program that gets a path with spaces and other alphabets, and `gn.fieldlab` on Windows
- [x] 13.2 Use it in `attribute` after the start; tests for each scenario of "Emulated games opened outside GameNode", and that no argument reaches the log or a report
- [x] 13.3 Read the time records of RetroArch before and after a run; tests for one game, two games, two files with one name, a record that is off, and a time longer than the run
- [x] 13.4 Update the text on how time counts, and `docs/emulators.md`; the screen test of 7.4 fits

## 14. Phase 3: import

- [x] 14.1 Read `.lpl` files, also with a game inside an archive and with files that are gone; tests with made-up playlists
- [x] 14.2 Read the game folder from the settings of ES-DE and EmuDeck on both systems; tests with made-up settings and with none
- [x] 14.3 Offer both on the page "Emulators" with the dialog of 7.3, and save a closed offer; screen and engine tests, also that no foreign file changes

## 15. Phase 3: saves

- [x] 15.1 Add the places for saves to the definitions, with the folder from `retroarch.cfg`; tests for each emulator with temporary folders
- [x] 15.2 Owners `emulated:<id>` and `emulator:<id>` in the backup engine, and the check for running processes of the emulator; tests for each scenario of `desktop-save-backups`, and the present backup tests
- [x] 15.3 Dialog texts for shared saves and the preview of a restore, in both languages; screen tests

## 16. Phase 3: check and release

- [x] 16.1 On Windows, open a RetroArch game without GameNode, restart GameNode during a game, and open a game whose path RetroArch does not tell; record the sessions in `docs/windows-verification.md`
- [ ] 16.5 On Windows, open a game from a real launcher and choose one in the menu of RetroArch; do 16.1 on Linux
- [x] 16.2 On Windows, back up and restore the saves of a RetroArch game; record it
- [ ] 16.6 Do the same with the other seven emulators
- [ ] 16.3 Import a real RetroArch, ES-DE and EmuDeck setup; record it
- [x] 16.4 Run the checks of 8.1 and add the note in `.changeset`; all pass
