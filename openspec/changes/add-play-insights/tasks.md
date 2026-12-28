# Tasks

Each group has its own commits and its own note in `.changeset`, and all groups are in one pull request. Do them in order. Use `-k` while you work, and run the full tests of the changed packages and `scripts/gnb check gamenode` once before the end of each group.

## 1. Keep the facts

- [x] 1.1 Add the migration of D2, the same tables in `FRESH_SCHEMA`, and the fill from old data. Verify: `store_tests.blood` with an upgrade from the shape before it: a counter becomes one reading, titles come from the library and from `games`, a session without a title stays, and a new and an upgraded database have the same tables.
- [x] 1.2 Add the store account and the read time to `gn.store.Total`, and write readings in `save_totals`. Verify: store tests for a higher, equal and lower value, another account, an unknown account and a restart; an engine test that the counters of a connected store carry its account.
- [x] 1.3 Write titles in `save_session` and `save_store` as in D3. Verify: store tests for a first session, a new title, an entry that a scan removes, and a removed DRM-free and emulated game.
- [x] 1.4 Move both tables in `adopt`. Verify: a store test with a guest and an account that share one entry; no reading is lost and the title of the account stays.
- [x] 1.5 Load the titles of played games without an entry, and count these games in the summary as in D8. Verify: `summary_tests.blood` and `screen_tests.blood` for a removed game in the hours, the list and the picture, a hidden removed game, an unknown title, and that the row opens no diary.
- [x] 1.6 Say in `docs/privacy.md` that counter changes and titles stay on this computer, and add the note (`release: patch`). Verify: `scripts/gnb change-check` passes.

## 2. Stories

- [x] 2.1 Add the read of the sessions to `packages/store/insights.blood`, and the count of D4 to D6 as a function without I/O. Verify: a store test that hidden games stay out and removed ones stay in, and tests of the count for a gap of 59 and 60 seconds, a 24-hour split, an open session, a session over an hour, midnight and a month, a place with a 30-minute difference, both changes of the clock inside a session, and a place that is not UTC, so that a missing offset fails.
- [x] 2.2 Add the card types to `gn.contract` and the rules of Stories to `packages/engine/insights.blood`. Verify: tests for each scenario of Fingerprint, Eras, Relationships, Comebacks and One more run, with the exact limits and one step on each side.
- [x] 2.3 Add `ReadInsights`, the number of a request, the new count after a change, the failure, and the end when the page closes. Verify: engine tests for a late answer, a change of account, a hidden game, a corrected session, a checkpoint that starts no count, a failed read, and no result left after Close.
- [x] 2.4 Read `DESIGN.md`, then draw the page with its three parts, the cards of Stories and their loading, too little and failure states. Until group 3, show only Stories without the choice of parts. Verify: screen tests for each state, a narrow window, the arrow keys in the fingerprint, the text for a screen reader and going back.
- [x] 2.5 Add Insights to the app menu and the palette, and Leave out of statistics with Undo. Verify: screen tests for both ways to the page, and an engine test that hides a removed game and takes it back.
- [x] 2.6 Add texts in both languages, the mock and the states of `gn.demo`; read all labels in both languages for tone. Verify: `scripts/gnb texts --check`, `scripts/gnb icons --check` and `scripts/gnb build gn.demo --dev`.
- [x] 2.7 Measure each job in the app with 10,000 and 100,000 sessions, and the memory before, during and after the page. Verify: each job is at most 50 ms with 10,000 sessions, the tray is not larger than the table in `docs/development.md`, and the results are written there with the computer and system.
- [x] 2.8 Update `DESIGN.md`, `docs/development.md` and `docs/privacy.md`, and add the note (`release: minor`). Verify: `scripts/gnb change-check` passes.

## 3. Achievements and backlog

- [x] 3.1 Add the read of unlocks inside plays, with the store accounts and the emulated pairs of D4. Verify: store tests for an unlock at the first and last second of a play, one outside, five at one second, another account, no known rarity, a hidden game and two files of one emulated game.
- [x] 3.2 Add the rules of Achievement pace. Verify: engine tests for each scenario, nine and ten unlocks, and play before the first and after the last unlock, which is no dry spell.
- [x] 3.3 Add the read of play in 28, 84 and 90 days, and the rules of Finish forecast, Drop-off point, Disk rent and Backlog clock. Verify: engine tests for each scenario and limit, an even number of games for the middle value, missing size, length and play time, and no division by zero.
- [x] 3.4 Draw both parts and the choice of parts. Verify: screen tests for each state, the number of games left out, the keyboard, and that no card can remove a game.
- [x] 3.5 Add texts, mock and demo states. Verify: the commands of 2.6.
- [x] 3.6 Measure the jobs of both parts as in 2.7, update the documents, and add the note (`release: minor`). Verify: the limits of 2.7 and `scripts/gnb change-check`.

## 4. Checks of the whole

- [x] 4.1 Open the page on native Linux and native Windows with a copy of real data, a guest and an account, offline. Verify: `docs/linux-verification.md` and `docs/windows-verification.md` say what was tried and what was not.
- [x] 4.2 Update from the last release with real data, then restore the copy from before the update. Verify: sessions, counters and titles are complete after both.

## 5. A page to look at

- [x] 5.1 Add the chart hues to the theme and a colour to `choice_chip`, then draw the cards of the three parts again with covers and shapes. Verify: the screen tests of Insights, with the filter of the relationships, the info button and the arrow keys of the eras.
- [x] 5.2 Move the explanations behind info buttons and shorten the texts in both languages. Verify: `scripts/gnb texts --check`.
- [x] 5.3 Look at each part in the demo with much and little data, in both languages, narrow and wide, and in the program on native Linux. Verify: `docs/linux-verification.md`.

## 6. Easy to find

- [x] 6.1 Put Insights below Home in the sidebar and take it out of the app menu, and add its link to the week on Home. Verify: a screen test for each way in and back.
- [x] 6.2 Offer it once on Home when the fingerprint is ready, and keep in the database that the user saw it. Verify: an engine test at the limits, with overlapping, old and hidden sessions, and the store tests of the migration.

## Workflow follow-up

- Archive the change after group 4.
