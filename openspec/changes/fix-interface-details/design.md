# Design

## Context

| # | Place | Now |
| --- | --- | --- |
| 1 | `views/app.blood:566`, `views/labels.blood:30` | `launch_or_install` does nothing when there is no main action. For an installed game whose file is missing or not approved it sends Play, which fails. |
| 2 | `views/app.blood:397`, `views/game_menus.blood:14` | The menu opens when a game has the focus, but it draws only selected and visible games. After Esc nothing is selected. `App.covered()` (`views/app.blood:238`) sees an open menu and blocks the shortcuts. |
| 3 | `views/diary.blood:139` | Play is always active when the game does not run. `DiaryView` has no information about it. |
| 4 | `views/detail.blood:310` | "Not a game" has no condition. The choice is stored only on this computer, so it works offline. To take it back, the match window is necessary, and that is blocked offline. |
| 5 | `views/library.blood:347` | The text gets the fixed number "2". The app asks again with each scan, at most 30 minutes later (`engine/play.blood:8`, `:443`). |
| 6 | `views/detail.blood:296` | Every automatic match is "by title and year". `library/machine.blood:229` matches by the id of the store, `:233` by title; both give `MatchSource.Automatic`. |
| 7 | `views/local_dialogs.blood:110` | `"this game"` is fixed in the code. It is seen when the row of the game is not visible. |
| 8 | `views/labels.blood:117` | `ago` has no unit above hours. |
| 9 | `views/shell_dialogs.blood:264` | The text about the tray looks only at `background_supported`, not at the system or at the user's preference. |
| 10 | `views/filters.blood:28-32` | "Family shared" is always in the list. |
| 11 | `views/shell.blood:244` | The menu of a saved view opens only with the right mouse button. |

## Goals / Non-Goals

**Goals:** each point is correct with the smallest change.

**Non-Goals:** a new design of these screens.

## Decisions

### D1. Enter and double click use the same answer as the button

`Row` gets `play: Availability` from the present rule of the engine (`play_of`). When the main action is not available, the app selects the game and opens its details, where the reason already is. The palette and the round button of a tile use the same function.

The present test in `views/values_tests.blood:35-57` expects that nothing is sent for such a game. It describes the error and must change.

*Alternative considered:* a message with the reason. `desktop-library` already asks for the details, and there the user can also repair the cause.

### D2. The menu key works like the right mouse button

It selects the focused game first, if this game is not in the selection. The menu opens only when at least one of the selected games is visible. Also, an open menu that has nothing to draw closes itself, so a game that leaves the list with an open menu does not block the keyboard.

*Alternative considered:* only the check in `covered()`. The keyboard would work, but the menu key would still do nothing.

### D3. The diary gets `play: Availability`

The engine fills it with the rule of the details. The button stays visible, disabled, with the reason under it, as `DESIGN.md` says.

### D4. "Not a game" needs a verified session

The button is disabled like its neighbour "Match…", with the same reason below them. The engine refuses it too. A user who uses the app without an account keeps the present behaviour of the other match actions.

*Alternative considered:* keep it offline and add an offline way to take it back. This needs a new control for a rare case. `desktop-game-matching` already says that match actions explain why they are not available.

### D5. A third origin of a match

`MatchSource` gets `StoreId`; `Automatic` becomes `Title`. Texts: "Matched by the id of the store", "Matched by title and year", "Chosen by you". The origin is computed with each view and is not stored, so there is no migration.

### D6. Texts

- 5: "We'll try again with the next check. Your games are still available." The button "Try now" stays. *Alternative considered:* the real time. It would change while the user reads it, and it depends on other scans.
- 7: the present function `game_title` finds the title in the list of all games. If it finds none, a translated "this game" is used.
- 8: from 24 hours, "1 day ago" and "{} days ago"; in Portuguese "há 1 dia" and "há {} dias", as the other texts of the status bar.
- 9: the text appears only on Windows, with a tray, and when the preference to close to the tray is on.

### D7. When "Family shared" is offered

When a store in the list names shared games (`shared_label`), when the count is not zero, or when the filter is on. The last one lets the user turn it off.

### D8. A menu button for saved views

A small button "More" at the end of the row, visible with the pointer over the row or with the focus in it. It is reached with Tab, and Shift+F10 on the row opens the same menu. The right mouse button stays. In the narrow sidebar there is no room for the button; the menu key works there.

*Alternative considered:* only the menu key. Nobody would find it.

## Risks / Trade-offs

- **`Row` gets one more small field.** Compare the memory with the table in `docs/development.md` for a large library.
- **Many small points in one change.** Each has its own tasks and can be a commit of its own.
