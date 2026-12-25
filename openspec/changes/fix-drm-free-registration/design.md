# Design

## Context

**The lost link.** `LocalGame.transferred` (`packages/store/types.blood:83`) is the key of the store entry whose play
a DRM-free game took over. It has two readers:

- `standing` (`packages/engine/measured.blood:72-73`) keeps the measured time here when the store has a counter.
- `transferred_keys` (`packages/engine/local.blood:638`, used in `play.blood`) stops tracking the store entry itself.

Only `resolve_claim` sets it (`local.blood:273`). Four places build a new `LocalGame` with an old id and forget it:

| Place | When | Also lost |
|---|---|---|
| `picked`, `local.blood:228-231` | the user locates the program again | |
| `take_identity`, `local.blood:214-222` | a removed game is picked again | |
| `take_offers`, `local.blood:421` | a folder check finds a removed game again | the custom cover |
| `reviewed`, `local.blood:485` | the user picks another program of a found game | the arguments |

`save_game`, `learned`, `remove_game` and the cover changes copy the old game (`..old`, `..g`) and are right.

After the loss `standing` answers `.Goes`, so `measured_plan` sends the sum of all sessions of the game, also the
ones from before. The counter of the store sees the same play and goes as the total of the store.

**The question that is not repeated.** `enriched` starts `.Infer` (`local.blood:569`). The worker answers only a
success (`localwork.blood:145-146`), and `tried` keeps the revision (`local.blood:544,553`), so `enrich` skips the
game until the library opens again. When the session is not verified, `enriched` does take the game out of `tried`
(`local.blood:568`), but nothing calls `enrich` when the session becomes verified. `.Suggest` turns a failure into
`best: .None` (`localwork.blood:154-155`), and `suggested` keeps that as the answer (`local.blood:599`).

**The editor.** The Save button sends `.All([.SaveEditor, .Hide])` (`packages/views/local_dialogs.blood:300`). The
engine can refuse: `save_game` for an old revision or a wrong cover (`local.blood:277-283`), `checked` for a wrong
path (`local.blood:287`). When `start` finds another change running, `save_game` returns without a word
(`local.blood:278`). `fill_editor` also writes all fields again whenever the revision changes, over what was typed.

## Goals / Non-Goals

**Goals:** one play counts once; no failure looks like an answer; typed text survives a refusal.

**Non-Goals:** a queue for changes of DRM-free games; a new column; a new way to answer a conflict.

## Decisions

### D1. One function says what a game keeps

`kept_from(old, new)` copies the id, the next revision, the custom cover and `transferred` from the old
registration. The four places use it. `picked` still adds the title and the arguments, and `reviewed` adds the
arguments. The link stays also when the new program lies outside the store folder: the old sessions are still in the
counter of the store.

Rejected: adding `transferred` in four places. The next field would be forgotten the same way.

### D2. A scan repairs damaged registrations

The database does not say that a link was there, because the loss wrote over the only place that had it. What can be
seen is the reason for the link: the program lies in the folder of an installed store game. `claim_of`
(`local.blood:244`) knows this already for a new game. Its search becomes `store_entry_of(c, executable)`.

When a scan ends (`local_scanned`), every active game with an empty `transferred` for which it finds an entry gets
that key. The revision stays, so the match stays valid. Then `measured_moved` starts a look. `measured_plan` sends
0 seconds for a sum that must not be at GameNode any more (`measured.blood:136-138`), so the server is corrected
without new code.

A game with the same position that was never linked is also reached: the store game was found after the DRM-free
game was added, and the user was never asked. Its time counts twice in the same way.

A damaged game whose program is now outside every store folder stays as it is. It looks the same as a second,
separate copy, whose time is right to send. Using "same catalog game as a store entry" as proof would take the
time of real copies away, so it is rejected. The release notes say that removing such a game takes its measured
time back from GameNode.

Rejected: a migration. It runs before any scan, and has nothing to read.

### D3. The questions wait in the engine

`enriched` puts what it learned (`Enriched`: id, revision, identity, store ids) in `Local.unasked`. `ask_matches`
sends all of them when an account or a guest may ask and `now >= next_match`. `local_tick` calls it, so a session that
becomes verified is seen in a second. `LocalEvent.InferFailed { ask }` puts the question back and sets
`next_match = now + 300`, the wait that `measured.blood` uses after a failure. The present checks for the
revision, the game and the account stay. `local_shown` empties the list, because `enrich` fills it for the new
account.

Rejected: taking the game out of `tried`. `enrich` would then read all program files and the manifest again
every five minutes without a network.

`Suggested` gets `failed` in place of `rejected`, true for every failure. `suggested` then keeps nothing and sets
`next_suggest = now + 300`; `ask_suggestion` waits for it.

### D4. The engine answers every Save

`LocalView` gets `edit_answers: u64` and `edit_error: Option<str>`, like `ratings_sent` and `rating_saved`. Each
`.Save` adds one, also when `start` finds another change; the error is then the new `LocalProblem.Busy`. That path
must not call `finish`, which would free the change of somebody else.

`save_editor` remembers the count. Until it changes, Save shows that it works and cannot be pressed. In `App.show`, a
new count without an error closes the editor. With an error the editor stays and shows the text above the fields,
and `notices` shows no toast for it. Closing the window during the wait only hides it: `DiscardCover` would delete the
file that the change is about to use. If the game is gone, the editor closes and the toast tells why.

`fill_editor` for a new revision writes only the fields whose **saved** value changed. So Locate executable still
fills its paths, a typed title stays, and the text survives a refusal with `Changed`.

Rejected: closing on `local.busy` going back to false. Snapshots are grouped, so the window may never see `busy`.

## Risks / Trade-offs

- A store plugin that reports a very wide folder could link a game that is separate. The same folder already
  raises the question for new games, and the effect is only that measured time stays on this computer.
- After the repair the total at GameNode goes down. That is the correction, and the release notes say so.

## Decided questions

- **Silent or asked?** Silent (D2), as the owner decided: the user chose this once for a damaged game, and either
  choice counts the play once.

## Notes from the implementation

- D1: a removed game that is picked again and keeps its link does not show the conflict window again: the user
  answered it for this game already.
- D3: the `.Infer` job carries the question (`ask: Enriched`), and `.InferFailed` also carries the account, so that
  a late failure for another account changes nothing. The wait is `MEASURED_RETRY` (300 seconds).
- D4: the answer `Busy` sets only `edit_error`, not `LocalView.error`, so no toast tells it; the editor shows it. The
  toast of a refusal is left out only while an open editor of a game that still exists waits for that answer.
- Tests: the link tests are a new test in `local_tests.blood`, not an extension of the claim test. The test lab of
  `engine_tests.blood` has a switch for "no network".
