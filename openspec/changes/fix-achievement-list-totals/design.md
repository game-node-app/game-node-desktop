# Design

## Context

- `ach_open` (`packages/engine/achievements.blood:304-306`) sets `v.all = list.len()`,
  `v.unlocked = g.summary.unlocked` and `v.locked = v.all - v.unlocked`, all `u64`. Blood checks integer
  subtraction in development and release builds, so a negative result ends the program.
- `.ReadAchievements` in `packages/engine/keeper.blood:85-88` turns every failure of the read into `[]`.
- `ach_read` (`achievements.blood:277-283`) stores that `[]` as the list, and `ach_open` runs again.
- `ach_answer` puts the new summary in memory (`:240`) before the write is done (`:243`). `saved`
  (`keeper.blood:26`) does not write when an earlier read failed, and a write can fail. The core does not
  take the summary back, so memory and database can differ for the rest of the run.

So there are two ways to the crash:

1. The read fails, and the list is `[]`.
2. The read works, but the rows are missing or older than the summary. With 50 saved rows and 55 unlocked in
   memory the result is negative too. Reporting the failed read is therefore not enough.

Two smaller defects are in the same lines:

- When the store answers that a game has no achievements while its list is open, `c.ach.list` keeps the
  old rows.
- `ach_note` (`packages/views/achievement_dialog.blood:87`) says "No achievements match this filter" for a
  complete answer with an empty list.

## Audit of other unsigned subtractions

Checked by reading `packages/engine`, `views`, `library`, `contract`, `text` and `app`. "Safe" means that
both numbers have one source, or that a comparison protects the line.

| Place | Result |
| --- | --- |
| `engine/achievements.blood:306` list minus summary | **the defect** |
| `engine/achievements.blood:29` `ach_count` | safe: uses `min` |
| `engine/recap.blood:202`, `engine/diary.blood:172` unlocked and total | safe: no subtraction, both from the summary |
| `views/detail.blood:347`, `views/achievement_dialog.blood:109` percentages | safe: only multiply and divide, with a check for 0 |
| `views/detail.blood:485` `n - known`, `:513` `n - rows.len()` | safe: compared first |
| `views/plugins.blood:79` `all - own` | safe: one list, counted in the same call |
| `views/diary.blood:217`, `views/recap_card.blood:20` | safe: compared first |
| `views/matching.blood:115` | safe: the other branch of `n < len` |
| `views/library.blood:51`, `:414`, `views/catalog.blood:63`, `:158` | safe: bounded by the loop or a comparison |
| `library/view.blood:156` items minus waiting minus adding | safe: one list, and an item has one state |
| `library/selection.blood:51`, `:70` | safe: `min`, and the line that holds the position |
| `engine/tray.blood:27`, `engine/core.blood:571`, `views/share_dialog.blood:15`, `views/home_week.blood:46` | safe: index and length of one list |
| `engine/journal.blood:168`, `engine/report.blood:366`, `engine/captures.blood:43` | safe: compared first |
| `engine/summary.blood:69`, `:70`, `contract/summary.blood:33` | safe: a period has days, and the time is inside it |
| `engine/services.blood:109`, `library/machine.blood:734`, `contract/paths.blood` | safe: the end of the text is checked first |

Differences of play times and moments are `i64`. They may be negative without ending the app.

## Decisions

### D1. Counts from one source

When the list is here, `all` is its length, `unlocked` counts its unlocked rows, and `locked` is the
difference of these two. The dialog then always agrees with its rows, also when the saved list is older than
the summary. When the list is not here, `all` is `summary.total`, `unlocked` is
`min(summary.unlocked, summary.total)`, and `locked` is their difference.

*Rejected:* a subtraction that stops at 0. The app would survive and show "5 of 0 unlocked".
*Rejected:* keeping every list in memory. A library has too many, and memory is a feature here.

### D2. The answer of the read says whether it worked

The list of the `AchievementList` message becomes `Option<Vec<AchievementRecord>>`; `.None` is a failed
read. The worker still calls `unread`, so the user gets the known message about the database.

In the core, the list of the open dialog becomes an enum: `Waiting`, `Here(list)` and `Unreadable`.
`ach_read` acts only in `Waiting`:

| Answer | Next state |
| --- | --- |
| `.None` | `Unreadable` |
| no rows, but the summary has a total above 0 | `Unreadable`: the rows were never saved |
| rows | `Here` |

`ach_open` asks the database only in `Waiting`. This matters: `ach_read`, new pictures and answers of the
store all call `ach_open`, and asking again in `Unreadable` would never end. Closing the dialog, or opening another
game, starts with `Waiting`, so the user can try again.

A complete answer of the store gives `Here`, also after `Unreadable`. An answer that the game has no
achievements gives `Here([])`. A failed answer changes nothing.

*Rejected:* asking the store at once for an unreadable list. It adds a request with its own rules for limits
to a rare case. The list comes with the next usual refresh.

### D3. One flag in the contract

`AchievementListView` gets `unreadable: bool = false`. An empty `state` still means that the list loads.
`AchievementGameState` stays as it is: it is a word in the database, and an unreadable list is a fact of this
run only.

### D4. What the dialog says

`ach_note` decides in this order:

1. `unreadable`: the new text.
2. no `state`: "Loading achievements…".
3. `None`, or `Ready` with `all == 0`: "This game has no achievements."
4. `Failed` without rows: the texts of today.
5. no row after the filter: "No achievements match this filter."

In the first two cases the header and the filters show the counts of the summary, as the detail pane does.

New text: "The saved achievements of this game could not be read." / "Não foi possível ler as conquistas
salvas deste jogo."

### D5. The diary uses the same message

`diary_listed` (`packages/engine/diary.blood:52`) gets the same answer. With `.None` it keeps what it has. It
gets no new text, because the message about the database is on the screen.

## Risks

- After a failed write, the detail pane and the dialog can show different counts: the pane has the
  newer summary, and the dialog has the saved rows. Both are true for what they show, and the app
  has already said that a change was not saved.

## Open questions

None.
