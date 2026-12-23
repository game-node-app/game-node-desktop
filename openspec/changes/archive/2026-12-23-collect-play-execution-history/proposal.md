# Proposal

**What happened:** dropped. It reached the proposal only, with no design, delta or tasks. This build
keeps the execution facts of a game as one `execution` value on its row
(`packages/contract/library.blood`) and shows them in the library; it keeps no history of past
executions.

## Planning status

This proposal is the **next change to plan after `fix-steam-linux-runtime-tracking`**. Only the
proposal is authored now: design, spec deltas and tasks are left for the next planning session so
they can build on that change's final layer-detection contract and on the same reference Linux
install. Everything below is recorded so the next session starts here.

## Why

The execution facts are already known per installed game, but nothing durable records them per
play. Today:

- The Steam scan persists `execution` (`native`/`proton`), `execution_tool` (for example
  `Steam Linux Runtime 3.0`, `Proton 11.0-100`, `Proton-LayeredOverlay`), `execution_short`
  (`sniper 3.0`, `scout 1.0`), `native_build` and `windows_build` in `StoredEntry.fields`. This is
  the current configuration of a game, not what happened during a play.
- `gamenode_core::playtime::Session` carries only `id`, `account_id`, `entry_key`, `game_id`,
  `source`, `platform_id`, `started_at`, `checkpoint_at`, `ended_at`, persisted in
  `playtime_sessions` (`crates/platform/migrations/0003_playtime.sql`).
- `tracker::Entry` is built in `crates/app/src/engine/playtime.rs` from `StoredEntry` without the
  execution fields, so the tracker and the session it opens cannot see them.
- The scan can change between two plays — a newly installed Proton build, a user switching a game
  from Proton to native — so the current entry facts cannot be used afterwards to reconstruct how
  an earlier session ran.

History is only ever available from the moment recording starts: sessions that predate this change
cannot be backfilled, because nothing recorded them.

The scope is deliberately **collection only**. The remote boundary is unchanged: sync submits
provider totals through `PlaytimeApi::submit` (`gameId`, `platformId`, `source`,
`totalPlaytimeSeconds`, `lastPlayedDate`), and measured sessions have no sender. Adding fields to a
session therefore cannot leak to GameNode, which makes this a safe preparatory step for a later,
consented telemetry change.

## What Changes

- **One immutable execution snapshot per measured session.** When a session opens, record how that
  play ran: `mode` (`native`, `proton`, `unknown`), the layer `runtime` (normalized, for example
  `sniper`, `scout`, `steamrt4`), the `tool` label (normalized version of the compatibility tool or
  runtime that hosted it) and the `evidence` (`live` from the running layer tree, or `configured`
  from the entry's stored facts). A session is never updated afterwards with a later scan.
- **Live evidence first, stored facts second.** The layer tree that
  `fix-steam-linux-runtime-tracking` reads for attribution also names the layer in use. When that
  evidence exists, the snapshot comes from it; otherwise it falls back to the entry's `execution*`
  fields. A game with neither is recorded as `unknown`, never guessed.
- **Daily splits and resumes copy the snapshot.** A session that crosses a day boundary, or is
  recovered after a restart, keeps the same execution facts so one play does not change mode
  mid-session.
- **Local-only storage.** New nullable columns on `playtime_sessions` (and the matching core
  fields) behind an ordered migration; existing rows read back as `unknown`/`configured` absence.
  No UI, no totals change, no new database table, no network request.
- **Bounded, non-identifying labels.** Only the enumeration and short normalized version labels are
  stored. No path, prefix, `compatdata` folder, environment value, command line, account or
  hardware detail is retained.

## Out of scope

- Sending these facts to GameNode, consent/revocation UI, server contract, aggregation, retention
  policy or offline upload queue — that is the following change.
- Any library, status bar, tray or detail-pane presentation of the runtime; the execution view
  already covers configured facts.
- Non-Steam launchers (Heroic, Lutris), the Proton runner as an entry, launch behavior, playtime
  totals, drifting, and rebuilding history that was never recorded.
- Changing existing table semantics, totals, or the sync payload.

## Ordering

1. Implement, verify and archive `fix-steam-linux-runtime-tracking`; it defines the live layer
   evidence this change records.
2. Plan and implement this change. Collection starts here; nothing before it is recoverable.
3. Then plan `report-play-execution-telemetry`: explicit consent, server contract for per-session
   execution facts, aggregation by game/mode/runtime and revocation.

Keeping collection separate from reporting means the local schema and the live detection can be
validated on the reference install before any new data category leaves the machine.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `desktop-playtime`: a measured session records the execution mode, runtime and tool that hosted
  it, fixed at session start and preserved across daily splits and recovery.
- `desktop-local-state`: the playtime session schema gains nullable execution columns through an
  ordered migration, and existing rows keep working with no execution facts.

## Impact

- `crates/core/src/playtime/mod.rs`: add the snapshot to `Session` (mode, runtime, tool, evidence).
- `crates/core/src/tracker/mod.rs`: build the snapshot when a session opens, from live evidence when
  available and entry facts as fallback; copy it on daily split and recovery.
- `crates/core/src/tracker/runtime_sessions.rs`: keep the runtime snapshot consistent with the
  entry that opens the session.
- `crates/app/src/engine/playtime.rs`: pass the stored execution fields into `tracker::Entry`.
- `crates/plugin-steam` (or the attribution source settled by the previous change): expose the
  normalized layer/tool label used for live evidence.
- `crates/platform`: new `playtime_sessions` columns, migration, `open_session`/`sessions` mapping;
  new migration tests for an existing database.
- `crates/api`: no change; the submitter keeps sending totals only.
- Specs: delta for `desktop-playtime` and `desktop-local-state`.
- Tests: session snapshot from live and configured evidence, unknown case, daily split, restart
  recovery, migration of an old database, and a test asserting the sync payload is unchanged.
