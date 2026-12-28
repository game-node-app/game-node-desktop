# Proposal

## Why

The app measures each session, but it shows only the last days, one diary for each game and the summary of a month or a year. It cannot tell the user their habits, their long story with a game, or what waits in the backlog. It also loses facts that nothing can bring back: the former values of the store counters, and the title of a game that leaves the library.

## What Changes

The work has three steps, all in one pull request.

**1. Keep the facts**

- The app keeps each change of a store counter with its time. Until now a new value replaced the old one.
- The app keeps the title of each game that was played here, also after the game leaves the library.
- The summary of a month or a year counts games that left the library. Hidden games stay out.

**2. Personal stories:** a new page, Insights, with

- **Gaming fingerprint:** play by weekday and hour, with a short label.
- **Game eras:** the game that led each time of the history.
- **Relationships:** new, steady, on and off, honeymoon, left behind or finished.
- **Comebacks:** games that the user played again after a long pause.
- **One more run:** games that the user starts again soon after the end.

**3. Achievements and backlog:** the same page gets

- **Achievement pace:** unlocks for each hour, the longest dry spell and the play with the rarest unlock.
- **Finish forecast:** an estimated date for the main story.
- **Drop-off point:** the play time near which the user usually stops, by mood and length.
- **Disk rent:** the space of installed games against their play in the last 90 days.
- **Backlog clock:** the time that unplayed games need at the present pace.

Each card says what it counts, and what it still needs when there is too little data.

## Out of scope

- DuckDB or another database. SQLite is enough for this data; see `design.md`.
- Samples during play: processor, graphics card, frame rate, input, focus or energy.
- Prices, purchase dates, launch failures and a mood after a session.
- A page or chart for the counter history. This change only starts to keep it.
- The source, computer and time zone of a session, a history of corrections, and sessions of other computers.
- Sending any of this to GameNode, and a picture to share.
- A new export of the history. The daily copies of the data hold the new tables.

## Capabilities

### New Capabilities

- `desktop-insights`: the Insights page, its ten statistics, the data that each one needs, and its privacy.

### Modified Capabilities

- `desktop-playtime`: the changes of a store counter are kept.
- `desktop-local-state`: the titles of played games are kept for each account.
- `desktop-summary`: games that left the library count.
- `desktop-shell` and `desktop-library`: the sidebar and the command palette open Insights.
- `desktop-home`: the week leads to Insights, and one card offers it when there is enough play.

## Impact

- Packages: `store` (two migrations, new reads), `engine`, `contract`, `views`, `i18n`, `mock`, `demo`, and `uikit` only when an icon is missing.
- Documents: `DESIGN.md`, `docs/development.md`, `docs/privacy.md`, and one note in `.changeset` for each step.
- No new dependency, network request, permission or plugin field.
- An older version of the app refuses the new form of the data, as with each migration. The copy before the update is the way back.
