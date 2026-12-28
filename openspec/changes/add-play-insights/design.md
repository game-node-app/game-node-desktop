# Design

## Context

See `proposal.md` for the reasons and `specs/` for the rules of each card. The present state in the code:

- `play_sessions` has every session. The core also holds all sessions of the open account in memory.
- `play_totals` has one row for each entry, and `save_totals` replaces it. `library_entries` has the only title of an entry, and `save_store` deletes the row when the entry goes.
- `summary_spans` leaves out every key without a row in the library, so the hours of removed games are missing today.
- The storage worker (`keeper.blood`) does one job after the other. A slow read delays the checkpoint of a running session.
- `adopt` moves the data of the guest table by table and then deletes the guest account, with a cascade. A table that `adopt` does not name loses its rows. `play_totals` is one of them today: its values are only read again.

### What was measured

On 2026-12-28 on the Linux computer of the maintainer, with a small release program in Blood 0.0.25, `sql.sqlite` with the options of the app and a cache of 2 MB. The data was synthetic: 500 games over ten years, in a table with the columns and the index of `play_sessions`. Middle value of five runs; the C engine (3.55.0, from Python) read the same files. This is not a measurement of the app or of Windows.

| Work | Blood, 10,000 | C, 10,000 | Blood, 100,000 | C, 100,000 |
| --- | --- | --- | --- | --- |
| Sum for each game | 1.7 ms | 2.6 ms | 17 ms | 34 ms |
| Sum for each game, last 90 days | 0.2 ms | 0.1 ms | 1.1 ms | 0.7 ms |
| Play by weekday and hour of the start | 5.2 ms | 5.2 ms | 51 ms | 55 ms |
| Leading game of each month, window function | 21 ms | 12 ms | 163 ms | 110 ms |
| Pauses between sessions, window function | 8.0 ms | 7.0 ms | 128 ms | 90 ms |
| Sessions split at quarter hours, recursive query | **refused** | 4.2 ms | **refused** | 21 ms |
| Read all sessions in order | 3.6 ms | 3.2 ms | 41 ms | 38 ms |
| **Read all sessions once and count grid, months and facts of games in Blood** | **7.5 ms** | | **142 ms** | |

10,000 sessions are 2.7 each day for ten years. The last row is a prototype of D4; its grid has the same sum as the recursive query of the C engine.

The SQLite of Blood is a separate program part (`bsqlite`), not the C library. Its README and the trial agree on two limits that matter here: it has no `WITH RECURSIVE`, and `'localtime'` is UTC unless one fixed offset is set, which cannot follow daylight saving time. The trial gave an offset of 0 where the place has -3 hours, **without an error**.

The statements that fill the new tables (D2) work in it: 26 ms with 10,000 sessions and 249 ms with 100,000, one time for each database.

## Goals / Non-Goals

**Goals:** no wait in the window; no delay of a checkpoint that a user can notice; no growth of the app in the tray; each rule in one tested place.

**Non-Goals:** a general query language, filters over the history, and moving the sessions out of the memory of the core.

## Decisions

### D1. SQLite only

The work above is fast enough, and the data is small. DuckDB would add a program part, a binding for Blood and memory for a volume that we do not have. Samples during play would change this, and they are out of scope.

### D2. Two tables in one migration

The next free number is 20 now. When another change takes it first, use the next one. `FRESH_SCHEMA` gets the same tables.

```sql
CREATE TABLE play_counter_readings (
    id INTEGER PRIMARY KEY,
    account_id TEXT NOT NULL REFERENCES accounts (id) ON DELETE CASCADE,
    entry_key TEXT NOT NULL,
    store_account_id TEXT CHECK (store_account_id <> ''),
    seconds INTEGER NOT NULL CHECK (seconds >= 0),
    read_at INTEGER NOT NULL
) STRICT;
CREATE INDEX play_counter_readings_by_entry ON play_counter_readings (account_id, entry_key, read_at);

CREATE TABLE played_games (
    account_id TEXT NOT NULL REFERENCES accounts (id) ON DELETE CASCADE,
    entry_key TEXT NOT NULL,
    title TEXT NOT NULL CHECK (title <> ''),
    PRIMARY KEY (account_id, entry_key)
) STRICT;
```

The migration fills the first table from `play_totals`, with no store account and the time of the migration. It fills the second one for the keys of `play_sessions`: the name in `library_entries`, or else the name in `games` of the last session with a match. A key without either gets no row.

`play_totals` stays as the present value. It is not a second truth for the history: it also has the date of the last play and the match, and the core loads it at the start. The history is not loaded at the start.

*Alternatives:* a value each day would write 365 rows a year for a game without play. A title in each session would repeat it and would not follow a new title.

### D3. Write both facts with the change that causes them

- `gn.store.Total` gets the store account and the time of the read. `save_totals` adds a reading in the same transaction, only when the last one of the entry has another value or account. A read without a known account counts as equal to the last account, so that a sign-out adds nothing.
- `save_session` puts the title into `played_games` from `library_entries` in the same transaction when there is no row yet. The core also sends the title with the first write of a session, because an entry can be newer than its row.
- `save_store` updates the titles of played entries that it writes, and does so before it deletes an entry.
- `adopt` moves readings with `UPDATE`, and titles with `INSERT OR IGNORE`.

### D4. One read for each part, in the storage worker

`StoreJob.ReadInsights` has the part, a number for the request, the time, and what only the core knows: the connected store accounts and the pairs of achievement id and entry for emulated games. The core drops an answer with an old number, as for the summary.

| Part | From the database | From the library in memory |
| --- | --- | --- |
| Stories | The hour grid, play for each month and game, and facts of plays for each game | Counters, statuses, moods, covers |
| Achievements | Unlocks inside plays, with the play between them | Covers |
| Backlog | Play for each game in 28, 84 and 90 days, and the first session | Sizes, shown play time, statuses, lengths, moods |

The SQL stays simple: one read of the sessions in the order of their start, without hidden games. The worker joins and counts them in Blood in one pass, and sends only the results to the core. This needs neither recursive queries nor window functions, and it was faster than the queries for the months and the pauses alone. The count is a function without I/O that gets rows, offsets and a fixed time, so tests need no database for the rules. Its rows leave the memory of the worker with the job. The rules that name, choose and round are in `packages/engine/insights.blood`.

*Alternative:* one SQL query for each card. It was measured too: slower in total, and the split at hours is not possible.

The queries leave out keys with the reason `hidden` in `set_aside_entries`. Entries with the reason `removed` stay in. Writes and reads share one queue, so a change that the user just made is in the answer.

*Alternative:* count from the sessions in memory, as the summary does. It needs no query, but the core would work through the full history between two messages, and later we want fewer sessions in memory, not more users of them.

### D5. Plays

A play joins sessions of one entry with less than 60 seconds between them. The 24-hour split has no gap, and a restart of a launcher has a short one. One function makes the plays for all cards. An open session ends at `checkpoint_at`.

Sleep of the computer ends a session after two minutes without a look. A nap of 3 to 15 minutes then looks like one more run. We accept this: the database does not know why a session ended.

### D6. The clock of the place

No query uses `localtime`. The worker asks `Clock.zone_offset`, as `zone_at` does for the summary, and the count adds the offset to each second. Weekday, hour and month come from that local time. Sessions are split at quarter hours of UTC: every present offset and each change of the clock falls on such an edge. The offset is kept for each quarter hour that a session touches at a change of the clock, and for the UTC day when both ends of that day have the same offset.

The grid covers 12 months because it tells present habits, not because of its cost. Eras split at the first second of each local month.

Play from a journey shows in the time zone of today. A correct answer needs an offset in each session, which is out of scope.

### D7. The page

`packages/views/insights.blood` draws `Snapshot.insights` with `gn.uikit.segments` for the parts. The contract has one type for each card, and each card is `Ready`, `TooLittle` with what is there and what is necessary, or absent while loading. A part is counted when it opens, and again after a session ends or is corrected, a game is hidden or achievements change. A checkpoint does not start a count.

The files `insights_stories.blood` and `insights_backlog.blood` beside it draw the cards of the parts. Each card gives its answer as a picture with few words, with the covers of the games and the `HUE_*` colours of the theme; what it counts opens from an info button. The fingerprint has 7 rows and 24 columns. The part of the day gives the hue, one of four, and the play gives the light; the grounds are flat, without gradients; the value of the chosen cell is text. It is one stop for Tab, and the arrow keys move inside it. Eras are a shelf of covers, newest first, as wide as their months, and only the covers in view are drawn. Before the first screen work, read `DESIGN.md`; it gets a paragraph about this page.

Leave out of statistics uses the present change that hides an entry, which works with a key alone.

### D8. The summary keeps its way

The summary goes on counting from memory. `summary_spans` changes one rule: a key without a row in the library counts unless it is hidden. The core gets the kept titles with the play data of the account, only for keys without an entry, so the memory grows by the removed games only.

## Risks / Trade-offs

- [The app, Windows or a slow disk is slower than the trial] → Task 2.7 measures the app with 10,000 and 100,000 sessions. The limit is 50 ms for one job with 10,000 sessions, about six times the trial. When a job is slower, find the cause before release; do not add a table of totals.
- [SQL that works in another SQLite gives a wrong answer or an error here] → Try each new statement in Blood. A trial in Python or the `sqlite3` program is no proof.
- [One job with 100,000 sessions holds the storage worker for about 150 ms] → A checkpoint waits that long, which nobody sees. The window does not wait for the worker.
- [The user takes a guess for a fact] → Minimum data, the word "estimate", and the number of games left out are requirements, not hints.
- [A label hurts, such as Left behind] → The words describe the play and not the person. A review of both languages is in the tasks.
- [Titles of removed games stay] → The user can leave a game out, and `docs/privacy.md` says that titles stay on this computer. Hidden games are in no card.
- [Session ids are not the edge between plays] → D5 is in one place, and all cards use it.
- [Counter history grows] → A row needs a changed value. 20 changes each day are about 7,300 rows a year.

## Migration Plan

Step 1 goes out first, because the counter history cannot be made later. The app makes its usual copy before the migration. An older app refuses the newer data; the way back is that copy. Steps 2 and 3 have no migration, so the page can go away again without a change of the data. Archive the change after step 3.
