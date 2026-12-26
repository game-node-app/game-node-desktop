# Tasks

## 1. Enter, double click and the menu key

- [x]  In `packages/views/values_tests.blood`, change the test for a game without a main action: Enter and a double click select it and open the details. It fails today.
- [x]  Add the case of an installed DRM-free game whose file is missing, and of a running game.
- [x]  Add `Row.play` from the engine rule, with a test in `packages/library/machine_tests.blood`.
- [x]  Open the details when the action is not available (D1). Tests: 1.1 and 1.2.
- [x]  In `packages/views/screen_tests.blood`, press Esc and then the menu key. Expect a menu for the focused game. It fails today.
- [x]  Test that when the game leaves the list with an open menu, the shortcuts work again.
- [x]  Change the menu key and the open menu (D2). Tests: 1.5 and 1.6.

## 2. Actions that are not available

- [x]  In `packages/engine/recap_tests.blood` or the test of the diary, expect the availability in `DiaryView` for an installed, a missing and a running game. Then add the field, also in `packages/mock`.
- [x]  Test the button of the diary: disabled with its reason for a game that is not installed. It fails today. Then change it.
- [x]  Test "Not a game" without a verified session: disabled in the details, refused by the engine. It fails today. Then change both (D4).

## 3. Texts

- [x]  Test in `packages/library/machine_tests.blood` that a match by the id of the store and one by title have different origins. Then add the origin (D5).
- [x]  Test the three texts of the details, then change them.
- [x]  Test `ago` with 59 minutes, 23 hours, 24 hours, 47 hours and 49 hours, in both languages. Then add the days.
- [x]  Test the removal window in Portuguese for a game whose row is not visible: it shows the title. Then use `game_title` and the translated text.
- [x]  Change the text for a store that could not be reached, and remove the number. Test: the notice has no digit.
- [x]  Test the sync window on Linux, on Windows without a tray, and with the preference off: no text about the tray. Then add the conditions.
- [x]  `scripts/gnb texts --check`

## 4. Filters and saved views

- [x]  Test the filters without a store with shared games: "Family shared" is not there; with one, with a count, or with the filter on, it is. Then change it (D7).
- [x]  Test that Tab reaches the menu button of a saved view, that Enter opens the menu, and that Escape gives the focus back. Then add the button (D8).
- [x]  Test Shift+F10 on a saved view in the wide and in the narrow sidebar.

## 5. Checks

- [x]  `scripts/gnb test gn.contract`, `scripts/gnb test gn.library`, `scripts/gnb test gn.engine`, `scripts/gnb test gn.views`
- [x]  `scripts/gnb check gamenode` and `scripts/gnb check gn.demo`
- [x] 5.3 Look at the changed screens in `gn.demo`, in both languages, with a wide and a narrow window.
- [ ] 5.4 On native Windows: the menu key of the keyboard in the library and on a saved view. Record it in `docs/windows-verification.md`.
