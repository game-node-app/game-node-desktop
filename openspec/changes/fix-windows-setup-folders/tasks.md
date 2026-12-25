# Tasks

## 1. The folder

- [ ] 1.1 In `packages/setup/files_tests.blood`, add a table test for `clean_dir`: `D:\Games\GameNode\`, `D:/Games/GameNode`, `D:\\Games\\\GameNode` and `\\server\share\GameNode\` give the clean form.
- [ ] 1.2 Add the refused cases: empty, `GameNode`, `D:GameNode`, `D:\`, `\\server\share`, `D:\a\..\b`, `D:\Games"`.
- [ ] 1.3 Write `clean_dir` and `Trouble.BadFolder`. Test: 1.1 and 1.2.
- [ ] 1.4 Add the text `setup.badFolder` in English and Portuguese. It names the form to use, such as `D:\Games\GameNode`. Test: `scripts/gnb texts --check`.
- [ ] 1.5 Use `clean_dir` in `wish`, before any other step, also with `--update`. Test: `scripts/gnb check gn.setup`.
- [ ] 1.6 Test that `same_path` accepts a stored location with a `\` at the end. It fails today. Then compare cleaned forms.
- [ ] 1.7 Make the comparison in `running` a pure function (program path, folder) and test it with a drive in small letters and with a folder whose name only starts the same.

## 2. Leaving the folder

- [ ] 2.1 Make `step_aside` answer with the new place or a failure, with the two targets as arguments. Test with a first target that cannot be used: the program is in the second one.
- [ ] 2.2 Test that when both targets fail nothing changed in the app folder.
- [ ] 2.3 Write it (D3). Tests: 2.1 and 2.2.

## 3. The order of the removal

- [ ] 3.1 Move the order into one function that gets its steps, and test it: a failed `take_away` gives no `forget`, and the uninstaller is in its place again.
- [ ] 3.2 Test that a second try after that failure removes everything.
- [ ] 3.3 Use the function in `uninstall`. Tests: 3.1 and 3.2.

## 4. The sweep

- [ ] 4.1 Add a test for the rule of `--sweep`: only a full path with the exact file name is accepted.
- [ ] 4.2 Add `--sweep` and start it after case 2 of D3. It shows no window and asks nothing.

## 5. Checks

- [ ] 5.1 `scripts/gnb test gn.setup`
- [ ] 5.2 `scripts/gnb texts --check`
- [ ] 5.3 `scripts/gnb check gamenode`, and build the Windows setup
- [ ] 5.4 On native Windows with two drives: first show the present failure of an uninstall from the second drive. Then, with the new build, install with `--dir D:\...\` while the app is open, update, and uninstall from "Installed apps" and with `--quiet`. Check the entry, the folders and the file beside the folder.
- [ ] 5.5 On native Windows: keep one file of the app open, uninstall, see the error, close the file and uninstall again from "Installed apps". Record 5.4 and 5.5 in `docs/windows-verification.md`.
