# Tasks

## 1. Enter, double click and the menu key

- [ ] 1.1 In `packages/views/values_tests.blood`, change the test for a game without a main action: Enter and a double click select it and open the details. It fails today.
- [ ] 1.2 Add the case of an installed DRM-free game whose file is missing, and of a running game.
- [ ] 1.3 Add `Row.play` from the engine rule, with a test in `packages/library/machine_tests.blood`.
- [ ] 1.4 Open the details when the action is not available (D1). Tests: 1.1 and 1.2.
- [ ] 1.5 In `packages/views/screen_tests.blood`, press Esc and then the menu key. Expect a menu for the focused game. It fails today.
- [ ] 1.6 Test that when the game leaves the list with an open menu, the shortcuts work again.
- [ ] 1.7 Change the menu key and the open menu (D2). Tests: 1.5 and 1.6.

## 2. Actions that are not available

- [ ] 2.1 In `packages/engine/recap_tests.blood` or the test of the diary, expect the availability in `DiaryView` for an installed, a missing and a running game. Then add the field, also in `packages/mock`.
- [ ] 2.2 Test the button of the diary: disabled with its reason for a game that is not installed. It fails today. Then change it.
- [ ] 2.3 Test "Not a game" without a verified session: disabled in the details, refused by the engine. It fails today. Then change both (D4).

## 3. Texts

- [ ] 3.1 Test in `packages/library/machine_tests.blood` that a match by the id of the store and one by title have different origins. Then add the origin (D5).
- [ ] 3.2 Test the three texts of the details, then change them.
- [ ] 3.3 Test `ago` with 59 minutes, 23 hours, 24 hours, 47 hours and 49 hours, in both languages. Then add the days.
- [ ] 3.4 Test the removal window in Portuguese for a game whose row is not visible: it shows the title. Then use `game_title` and the translated text.
- [ ] 3.5 Change the text for a store that could not be reached, and remove the number. Test: the notice has no digit.
- [ ] 3.6 Test the sync window on Linux, on Windows without a tray, and with the preference off: no text about the tray. Then add the conditions.
- [ ] 3.7 `scripts/gnb texts --check`

## 4. Filters and saved views

- [ ] 4.1 Test the filters without a store with shared games: "Family shared" is not there; with one, with a count, or with the filter on, it is. Then change it (D7).
- [ ] 4.2 Test that Tab reaches the menu button of a saved view, that Enter opens the menu, and that Escape gives the focus back. Then add the button (D8).
- [ ] 4.3 Test Shift+F10 on a saved view in the wide and in the narrow sidebar.

## 5. Checks

- [ ] 5.1 `scripts/gnb test gn.contract`, `scripts/gnb test gn.library`, `scripts/gnb test gn.engine`, `scripts/gnb test gn.views`
- [ ] 5.2 `scripts/gnb check gamenode` and `scripts/gnb check gn.demo`
- [ ] 5.3 Look at the changed screens in `gn.demo`, in both languages, with a wide and a narrow window.
- [ ] 5.4 On native Windows: the menu key of the keyboard in the library and on a saved view. Record it in `docs/windows-verification.md`.
