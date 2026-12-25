# Tasks

## 1. Folder buttons

- [ ] 1.1 In `packages/views/screen_tests.blood`, press "Open folder" in the removal window and expect `OpenFolder` with the key of the game. It fails today.
- [ ] 1.2 Send the key. Test: 1.1.
- [ ] 1.3 In `packages/engine/local_tests.blood`, test `OpenBackups`: the folder of the last copy, the folder of the settings without a copy, and nothing for an unknown game.
- [ ] 1.4 Add the command to the contract, the engine and `packages/mock`, and use it in the save window. Test: 1.3 and a press in `screen_tests.blood`.

## 2. Messages after the result

- [ ] 2.1 Test in `packages/views/app_tests.blood` that saving the backup settings shows no message before the result, success after it, and only the error after a refusal. It fails today.
- [ ] 2.2 Add the result to the snapshot, show it, and keep the draft after an error. Test: 2.1.
- [ ] 2.3 Test that Save is disabled with a reason while the engine is busy, then add it.
- [ ] 2.4 Test the store sign-out for both answers of `.Forgotten`, in the engine and in the interface. Then change it.
- [ ] 2.5 Test the tool cache: a file that cannot be deleted gives an error message; the button is disabled while a tool is installed. Then change it.
- [ ] 2.6 Remove the messages of the two switches and of "Show hidden games", and disable this button when no game was left out (D3). Test: a press gives the command and no message; with the number 0 the button is disabled.
- [ ] 2.7 Add the new texts in English and Portuguese. Test: `scripts/gnb texts --check`.

## 3. Facts from the engine

- [ ] 3.1 In `packages/library/machine_tests.blood`, start a game and set a search that hides its row. Expect the game in `running`. Also with a closed group and a hidden game.
- [ ] 3.2 Add `LibraryView.running` and use it in the status bar. Test: 3.1, and a screen test without rows.
- [ ] 3.3 Extend the palette test in `packages/views/summary_tests.blood`: owned, shared, without an install address, and running games, each with an empty list of rows.
- [ ] 3.4 Add the action to `PaletteEntry`, with one rule for the palette and the main button. Test: 3.3.
- [ ] 3.5 Add `title` to `AchievementListView`, in the engine and in `packages/mock`. Test: the window has the title when the row is not visible.

## 4. Captures

- [ ] 4.1 In `packages/engine/recap_tests.blood`, send captures of a second game while the first are sent. Expect a refusal with its reason and an unchanged first job. It fails today.
- [ ] 4.2 Add one test for each other reason of D5.
- [ ] 4.3 Add `share_refused` and its message. Tests: 4.1 and 4.2.
- [ ] 4.4 Test in `packages/views/screen_tests.blood` that Send of another game is disabled with the line, that the picked pictures stay, and that Send works after the job. Then change the window.

## 5. Checks

- [ ] 5.1 `scripts/gnb test gn.contract`, `scripts/gnb test gn.library`, `scripts/gnb test gn.engine`, `scripts/gnb test gn.views`
- [ ] 5.2 `scripts/gnb texts --check`
- [ ] 5.3 `scripts/gnb check gamenode` and `scripts/gnb check gn.demo`
- [ ] 5.4 On native Windows: open both folders, and clear the tool cache while one of its files is open in another program. Record it in `docs/windows-verification.md`.
