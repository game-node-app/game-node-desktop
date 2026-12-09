# Tasks

## 1. Name the live layer in the process tree

- [ ] 1.1 Extend `StoreApp` with `layer: Option<StoreLayer>` (`runtime`, `tool`, `mode`) in
  `crates/core/src/ports`, update every constructor and fixture to pass `None`/an explicit layer.
  Verify: `cargo test --locked -p gamenode-core -p gamenode-platform -p gamenode-app --lib` passes.
- [ ] 1.2 Build the layer in `crates/platform/src/processes/linux.rs` from
  `STEAM_COMPAT_TOOL_PATHS` (Proton tool basename plus `SteamLinuxRuntime*` runtime), falling back
  to the executable's runtime folder, with `mode` from the tool kind and sanitized labels. Verify:
  adapter tests cover Proton + runtime, runtime only, a `compatibilitytools.d` tool, missing paths
  with a runtime executable, a non-Steam process, and a label over the 64-byte cap.
- [ ] 1.3 Document the layer keys and label normalization in `docs/steam-runtime-tracking.md`, with
  the live Proton Example (`Proton - Experimental` + `SteamLinuxRuntime_4`).

## 2. Record a history row per play

- [ ] 2.1 Add `PlayExecution`, `ExecutionFacts` and `ExecutionSnapshot` in `crates/core`, and
  `tracker::Entry.execution` fed by the app from `StoredEntry.fields` (`execution`,
  `execution_short`, `execution_tool`). Verify: unit tests parse Proton, native, custom and absent
  fields without guessing.
- [ ] 2.2 Emit `PlayStarted`, `PlayCheckpoint` and `PlayStopped` from the tracker: start when the
  entry enters the active set, checkpoint on each tick, stop when it leaves. A daily split SHALL
  NOT start a new row. Verify: `cargo test --locked -p gamenode-core` covers a counter-backed
  entry (row, no session), a measurable entry (row and session), a 30-hour play (one row), a manual
  stop and an exit.
- [ ] 2.3 Fix the snapshot at start with live evidence first, then the entry's configured facts,
  then `unknown`/`none`. Verify: tracker tests for Proton live, native live, configured fallback,
  no evidence, and that a later listing cannot change the recorded row.
- [ ] 2.4 Close open history rows at their checkpoint on startup, like sessions. Verify: a
  recovery test with an open row and a later start time.

## 3. Persist and read history locally

- [ ] 3.1 Add the `play_executions` migration and `PlaytimeStore` methods to open, checkpoint,
  close and read history, with the 500-row per-account retention that never deletes an open row.
  Verify: migration tests on an existing database, insert/checkpoint/close, retention and account
  isolation.
- [ ] 3.2 Write the tracker effects from `crates/app/src/engine/playtime.rs` on the storage worker,
  mark the selected entry's history stale when its running state changes, and prove no request is
  made while recording and reading with sync on. Verify: `cargo test --locked -p gamenode-app
  --lib` plus a fake-API assertion of zero calls.
- [ ] 3.3 Add the async `play_history(entry_key)` command and its protocol types, returning the
  latest 20 rows and the per-mode summary for the signed-in account. Verify: command tests for a
  known entry, an unknown entry and an account switch.

## 4. Show the history

- [ ] 4.0 Settle the surface with the open decision in `design.md`: the detail pane keeps a compact
  preview and the full list opens in a `FloatingModal` (or a dedicated view it hosts). Update the
  `desktop-library` delta and the mock before implementing.
- [ ] 4.1 Add the history section to the library detail pane: rows with date, duration and
  `Native · sniper 3.0` / `Proton 11.0`, the per-mode total, an empty state and translations.
  Verify: `pnpm --dir ui test --run` covers rows, summary, empty state and account switch; `tsc -b`
  is clean.
- [ ] 4.2 Serve the command in `VITE_UI_MOCK=1`, invalidate the query when the entry stops running
  and keep the grid/list snapshot free of history rows. Verify: mock scenario and a component test
  for the post-play refresh.

## 5. Integration and acceptance

- [ ] 5.1 Run `cargo test --locked -p gamenode-plugin-steam`, `-p gamenode-core`, `-p
  gamenode-platform`, `-p gamenode-app`, the UI suite, `cargo fmt --check` and `cargo clippy -- -D
  warnings`; record the results.
- [ ] 5.2 Run `cargo xwin check --locked -p gamenode-app --target x86_64-pc-windows-msvc` and
  confirm Windows records `unknown`/`none` with no layer.
- [ ] 5.3 On the reference Linux install, record a native play (sniper), a Proton play and a
  custom-tool play; confirm each row's mode, runtime and tool, the per-mode summary, restart
  recovery, retention and that no request or Steam write happens.
- [ ] 5.4 Update `docs/steam-runtime-tracking.md`, `docs/steam-acceptance.md` and
  `docs/linux-verification.md` with the observed labels and the acceptance result.

## Workflow follow-up

- Archive this change after the implementation, the Linux acceptance and the docs are complete.
