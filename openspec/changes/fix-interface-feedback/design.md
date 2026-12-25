# Design

## Context

### Folder buttons

`Command.OpenFolder` (`contract/command.blood:203`) expects the key of a game, and `engine/core.blood:377` looks for this key. `views/local_dialogs.blood:122` and `views/save_dialog.blood:231` send a path. No game has such a key, so nothing happens.

### Success before the result

| Place | Message | What can happen after it |
| --- | --- | --- |
| `views/app.blood:438` | "saved" for the backup settings | the engine is busy and ignores the command, or `.SettingsChecked` has an error (`engine/saves.blood:271`) |
| `views/app.blood:463-468` | signed out of the store | the credential could not be deleted (`.Forgotten { ok: false }`, `engine/accounts.blood:177`) |
| `views/settings_library.blood:421` | tool cache cleared | ignored while a tool is installed (`engine/tools.blood:79`); a file that cannot be deleted is not reported (`engine/toolwork.blood:86`) |
| `views/settings_library.blood:203` | "Show hidden games" | this is only the label of the button, also when no game was hidden |
| `views/settings.blood:316`, `:321` | the label of the switch | the setting may not be saved; then there is already an error message |

### Dependence on the visible rows

`library.rows` has only the rows that the present search, filters and groups show.

- `views/shell.blood:307`: the status bar looks for the running game in these rows.
- `views/shell_dialogs.blood:30`: a game that is not installed gets "Install" only if its row is visible and owned. Shared games and stores without an install address are also wrong.
- `views/achievement_dialog.blood:97-100`: the title comes from the row, else it is empty.

### Captures

`engine/share.blood:20`: `.Send` returns when captures are being sent. Lines 21-31 have more silent returns: no connection, no match, a caption that is too long, a game that is gone, and no picture that this user saw. `views/share_dialog.blood` shows the progress only when the captures are of the same game; for another game it shows the form with an active Send.

## Goals / Non-Goals

**Goals:** every button does something or says why not; success means success.

**Non-Goals:** a new system of messages.

## Decisions

### D1. The removal window sends the key, the save window gets its own command

`local_dialogs` sends the key of the game. For copies there is a new input `LocalInput.OpenBackups(owner)`. The engine finds the folder: that of the last copy, else the one of the settings.

*Alternative considered:* let `OpenFolder` accept a path. The interface could then ask the engine to open any path. Today it can only name things that the engine knows.

### D2. Results are counters in the snapshot

Each of the three actions gets a small result in the snapshot: a number that grows, and an optional problem. `notices.blood` compares the number with the last one that it saw and shows the message. Captures, copies and favourites already work in this way.

- **Backup settings:** the counter grows at `.SettingsChecked`. The draft stays open with its values until then, and also after an error. When the engine is busy, the Save button is disabled with the reason.
- **Store sign-out:** the message comes with `.Forgotten`. With `ok: false` it is an error that says that the sign-in data could not be deleted.
- **Tool cache:** the worker answers with the number of files that it could not delete. The button is disabled while a tool is installed.

*Alternative considered:* the interface compares old and new values, for example "the cache is empty now". This cannot tell a failure from a slow answer.

### D3. No message for a switch

The two switches in Settings lose their message. "Show hidden games" (`ResetExcluded`) also has none; the games appear. The snapshot gets the number of games that were left out, and the button is disabled when it is 0.

*Alternative considered:* a message "saved" for each switch. `DESIGN.md` says that settings apply at once, and the other switches are quiet.

### D4. The engine gives the facts, not the rows

- `LibraryView.running`: key, title and start of the running games, the newest first, from all entries. The status bar shows the first. Hidden games are included: the user started the game.
- `PaletteEntry` gets `action: Option<LaunchKind>` and the state "running". It uses the same rule as the main button of a game, moved to the engine side.
- `AchievementListView` gets `title`.

*Alternative considered:* give the interface all rows. For a library with thousands of games this costs memory with each snapshot.

### D5. Captures: one job at a time, and it is said

The window of another game shows a line "Other captures are being sent" and Send is disabled until the job ends. The picked pictures and the caption stay.

If the engine refuses `.Send`, it sets `share_refused` with a number and a reason, which becomes an error message. It must not replace the view of the job that runs. The reasons are: another job runs, not connected or not matched (the present reasons), a caption that is too long, and pictures that are not available any more.

*Alternative considered:* a queue. It needs a second view of progress and a way to stop each job. The wait is normally short.

### D6. Problem reports are not changed

It was asked if the facts of a problem report can have the name of a game, because `report_facts` (`engine/report.blood:349`) uses a cleaner without titles. The problem of a plugin in the snapshot is always one of the codes that the app itself sets (`api`, `platform`, `changed_files`, `start`, `crashed`; `engine/pluginstate.blood:71`, `:401`, `:434-446`). The text of a plugin goes to the log, and the log part is cleaned with the choice of the user. So no title can come in through this way, and there is nothing to fix.

## Risks / Trade-offs

- **The message comes a moment later.** This is intended. The buttons show that the work runs.
- **More fields in each snapshot.** The list of running games is almost always empty or has one item.
