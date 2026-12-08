# Proposal

## Planning status

Fully planned: this proposal is followed by `design.md`, delta specs and `tasks.md`. It builds on
the shipped `fix-steam-linux-runtime-tracking` change, which identifies a Linux Steam game by the
app id its runtime or Proton layer reports.

## Why

The execution facts are known per installed game, but nothing durable records them per play.
`StoredEntry.fields` holds the current `execution`, `execution_tool` and `execution_short`; that is
the game's configuration, not what happened during a session, and a later scan can overwrite it.

The playtime tables cannot answer the question either:

- `playtime_sessions` is written only for providers without a store counter, or when the Internal
  preference is selected. The spec forbids measured sessions while a counter provider is on Store,
  which is the default for Steam.
- `playtime_totals` holds one cumulative number per game, so it says nothing about individual
  plays or how they ran.

So today a Steam game's history is one opaque total. History cannot be reconstructed later: a play
that was never recorded is gone.

This change records every play locally — including counter-backed Steam games — with the execution
mode, runtime and tool that hosted it, and shows that history to the user in the game's detail pane.
It is local-only and does not change totals, submissions or measured sessions.

## What Changes

- **Every play gets a local history row.** When a tracked game starts, record one row per play for
  the signed-in account: library key, matched game, source, platform 6, start and last checkpoint.
  This includes counter-backed providers, where no measured session is recorded, so the row is
  history only and never feeds totals or submissions.
- **The row names how the play ran.** Capture an immutable execution snapshot at play start:
  `mode` (`native`, `proton`, `unknown`), a normalized `runtime` (`sniper`, `scout`, `steamrt4`),
  a normalized `tool` label (`Proton 11.0`, `GE-Proton10-25`, `Proton-LayeredOverlay`) and
  `evidence` (`live` or `configured`). Live layer evidence wins; the entry's stored facts are the
  fallback; neither yields `unknown` rather than a guess.
- **Live evidence comes from the same process tree.** The Linux adapter already reads the app id; it
  additionally names the layer from `STEAM_COMPAT_TOOL_PATHS`, which the live Proton run reported
  as `Proton - Experimental:SteamLinuxRuntime_4`.
- **The user can see their own history.** The game's detail pane gains a history section: the most
  recent plays with date, duration and `Native · sniper 3.0` / `Proton 11.0` summary, plus a
  per-mode total for the recorded history. The section is loaded on selection through a local
  command, not embedded in the library snapshot.
- **Storage and retention are bounded.** A new local table behind an ordered migration, with at
  most 500 rows per account, oldest pruned first, and never a running play.
- **Nothing leaves the machine.** No new request, no sync payload change, no removal of rows.

## Out of scope

- Sending history or aggregates to GameNode, consent/revocation UI, server contract and offline
  upload — the later `report-play-execution-telemetry` change.
- Replacing or retrofitting `playtime_totals`; the selected source still decides shown playtime.
- Non-Steam launchers (Heroic, Lutris), the Proton runner as an entry, and launch behavior.
- Reconstructing plays that happened before this change or before the game was tracked.
- A global cross-game history browser or charts beyond the per-game detail summary.

## Ordering

1. This change: local history collection, read path and detail-pane view.
2. `report-play-execution-telemetry`: explicit consent, server contract, aggregation, revocation.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `desktop-playtime`: every play, including a counter-backed one, is recorded in a local history
  with an immutable execution snapshot, and the history is bounded and never sent.
- `desktop-local-state`: play history lives in its own table added by an ordered migration, and
  existing sessions and totals upgrade untouched.
- `desktop-library`: the detail pane shows the selected game's recorded plays and a per-mode
  summary, loaded locally on selection.

## Impact

- `crates/core/src/ports`: `StoreApp` gains the normalized layer (runtime and tool) read from the
  process tree; `ProcessInfo` keeps carrying it.
- `crates/platform/src/processes/linux.rs`: extract and normalize `STEAM_COMPAT_TOOL_PATHS`.
- `crates/core/src/tracker`: emit play-history start/stop effects for every entry, including
  counter-backed ones, and carry the execution snapshot from the matched process or entry facts.
- `crates/core/src/playtime`: the history row type, per-mode summary and retention rule.
- `crates/app/src/engine`: write and read history on the storage worker; expose a selection-time
  command for one entry's history.
- `crates/platform`: new table, migration, queries and migration tests.
- `crates/api`: unchanged; a test SHALL assert that a recorded play makes no request.
- `ui`: detail-pane history section, i18n strings, mock data and Tests.
- Docs: new/extended tracking guide, Linux acceptance record and `docs/development.md` only if the
  mock needs describing.
