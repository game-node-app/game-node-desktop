# Tasks

## 1. The engine

- [x] 1.1 In `packages/engine/local_tests.blood`, send `AddWatch` with `windows: false`. Expect the message, no job for a dialog and no saved folder. It fails today.
- [x] 1.2 Refuse `AddWatch` and an answer of its dialog on Linux (D3). Test: 1.1.
- [x] 1.3 In `packages/engine/tool_tests.blood`, send open, install and update with `windows: false`. Expect a refusal and no job; and expect that a tick asks for no releases. It fails today.
- [x] 1.4 Add the case of a game with an installed tool: the window opens and Remove works, Install does not.
- [x] 1.5 Add the check to the tool commands and to `tool_tick` (D3, D4). Tests: 1.3 and 1.4.

## 2. DRM-free games in the interface

- [x] 2.1 In `packages/views/screen_tests.blood`, draw the app menu, the sidebar, the first page and the palette with `windows: false` and test that no `PickGame` or `AddWatch` is offered; with `windows: true` they are. It fails today.
- [x] 2.2 Leave out the offers (D1). Test: 2.1.
- [x] 2.3 Test the first-run guide: two steps with the numbers 1 and 2 on Linux, three on Windows. Then change it (D6).
- [x] 2.4 Add the introduction without a folder in English and Portuguese. Test: `scripts/gnb texts --check`.

## 3. Tools in the interface

- [x] 3.1 Test both menus and the details with `windows: false`: no "Game tools"; with an installed tool, it is there. Then change them.
- [x] 3.2 Test the tool window on Linux: only Remove is offered. Then change it.
- [x] 3.3 Test the Tools page on Linux: the label "not available", the explanation, and the cache only when it is not empty. Then change it, with the explanation in both languages.

## 4. The search in Settings

- [x] 4.1 Test on Linux that the search does not find `settings.general.startWithWindows`, `settings.drmFree.addFolder` and `settings.backups.destination`, and still finds the copies of the database and all four topics by their title. It fails today.
- [x] 4.2 Test on Windows without a tray that the rows of the start are not found.
- [x] 4.3 Give the rows their conditions (D5), also for the settings items of the palette. Tests: 4.1 and 4.2.

## 5. Checks

- [x] 5.1 `scripts/gnb test gn.engine` and `scripts/gnb test gn.views`
- [x] 5.2 `scripts/gnb texts --check`
- [x] 5.3 `scripts/gnb check gamenode`
- [x] 5.4 `scripts/gnb plugin-test`, because plugins use the same tool functions
- [ ] 5.5 On native Linux with an empty data folder: first-run guide, app menu, sidebar, palette, a game menu and the search in Settings. Record it in `docs/linux-verification.md`.
- [ ] 5.6 On native Windows: the same places still have their offers. Record it in `docs/windows-verification.md`.
