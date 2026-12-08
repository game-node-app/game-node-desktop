# Tasks

## 1. Steam plugin: read the local app cache

- [x] 1.1 Extend the plugin's `Files` port with a bounded binary stream (`open` returning
  `Read + Seek`, plus a bounded read for small text files) and implement it for `StdFiles` and the
  test `MemoryFiles`; reject files larger than the documented cap and paths that are not regular
  files. Verify: `CARGO_NET_OFFLINE=true CARGO_INCREMENTAL=0 cargo test --locked -p
  gamenode-plugin-steam` passes the port tests, including a directory, a symlink and an
  over-budget file.
- [x] 1.2 Add the `appinfo` reader for the current v41 layout: header and string table, per-app
  entries, binary KeyValues with nesting, size and byte budgets, and early exit when every wanted
  app id was seen. Verify: reader unit tests cover a hand-built v41 fixture (native, Windows-only,
  dual-build, tool name), an unknown magic, a truncated file, an overrunning entry length and a
  deep blob; each produces the documented error and never panics or allocates past the cap.
- [x] 1.3 Read the compatibility sources beside the app cache: `config/config.vdf`
  `CompatToolMapping` (per app and `0`), `userdata/<account>/config/compat.vdf`
  `platform_overrides` (resolved to the most recently used account, like the playtime counter;
  `src` is the installed build platform), the Steam root's `compatibilitytools.d/**/compatibilitytool.vdf` display names, and
  `steamapps/compatdata/<appid>/version`. Tools installed outside the root are named by their
  sanitized mapping id. Verify: fixtures cover a per-app override, the global default, a forced
  platform, two accounts with different overrides, a custom tool inside and outside the root, and
  a malformed file; each unreadable source is logged and skipped while the rest is still read.

## 2. Steam plugin: resolve and report execution facts

- [x] 2.1 Keep the owning Steam root and library folder with each scanner record, resolve the
  installed platform and effective tool with the precedence in design D3 (ignoring shared, DLC and
  OS-less depots), derive `execution`, `execution_tool`, `execution_short`, `native_build` and
  `windows_build` only for Linux and only when known, and sanitize/bound tool names. Verify:
  `cargo test --locked -p gamenode-plugin-steam` passes resolution tests for native, Proton,
  dual-build forced to Proton, custom tool, a native game with a shared depot, unknown appinfo,
  stale override and Windows platform; no field is emitted for an unknown fact and no control
  character reaches a field.
- [x] 2.2 Make the scan resilient end to end: a missing, malformed or unsupported file leaves the
  facts absent, the games still scan, and no Steam file is written and no network client is used.
  Verify: a scan with every auxiliary path unreadable returns the same game records with no
  execution fields; `rg -n "reqwest|SteamClient" crates/plugin-steam/src/discovery` shows no
  network use in the scan path.
- [x] 2.3 Document the file layout, precedence, field names (including the short native badge
  form and its fallback), supported appinfo version (currently v41; the acceptance run records
  the observed magic), the root-only custom-tool lookup with its mapping-id fallback, the
  last-known retention, budgets and fallbacks in `docs/steam-linux-execution.md`, and verify the
  documented field names match the constants the plugin emits with a test that reads the
  document's field table.
- [x] 2.4 Keep an in-memory last-known fact map per Steam root and reuse it when a required source
  is unreadable or unsupported; replace it when every source is read, and drop entries for games
  no longer installed. Verify: tests cover a good scan, a degraded scan that keeps the badge, a
  degraded first scan with no facts, a readable scan that updates and removes facts, and a plugin
  restart that starts empty.

## 3. Provider details action

- [x] 3.1 Add `details: Option<UriAction>` to the provider manifest and `Provider::details_uri`
  using the existing template and encoding rules, reject an executable details declaration, and
  reject invalid declarations with the same diagnostics as `launch` and `install`. Verify:
  `cargo test --locked -p gamenode-core` passes manifest tests for a valid details template, an
  invalid scheme, a duplicate field, an executable details action and an absent action.
- [x] 3.2 Add the details open path through `LaunchKind` and the engine's URI opening, keeping
  Play, Install, recipe selection and running checks unchanged; declare
  `details = { uri = "steam://nav/games/details/{id}" }` in `providers/steam.toml`. Verify:
  `cargo test --locked -p gamenode-app` passes an open-details test for Steam (opens the expected
  URI, no process start, no install, no write) and the existing Play/Install tests still pass.

## 4. Core library: execution view and facet

- [x] 4.1 Parse the documented record fields into `ExecutionView` (including the short native
  badge form) and expose it as `Row.execution` and through `DetailView`, ignoring unknown modes,
  values and extra fields. Verify: `cargo test --locked -p gamenode-core` passes parsing tests for
  native, native without a short form, Proton, custom tool, missing tool name, conflicting values
  and an entry with no fields.
- [x] 4.2 Add `ExecutionFilter` to `LibraryFilters` and its matching, faceted counts, chip,
  clearing and serialization, with `serde(default)` so older layouts and saved views load with no
  execution filter. `Unknown` matches entries from a provider that reports execution elsewhere but
  not for that entry, so Epic and DRM-free rows are not selected. Verify: core tests cover Native,
  Proton, Unknown with a mixed-provider library, alternatives inside the facet, intersection with
  store/availability, counts, clearing, layout round-trip, saved-view round-trip and loading a
  layout written before the facet existed.
- [x] 4.3 Offer the facet only when at least one loaded row reports execution, and offer
  `Unknown` only when a provider that reports execution has at least one row without facts. Verify:
  view tests cover a Windows-like library with no facet, a mixed Linux library with an Unknown
  option, an all-known library without one, and an Epic row that is never selected by Unknown.

## 5. UI: badge, section and facet

- [x] 5.1 Add the list-row and grid-cover badges (native short form with proper-name fallback,
  Proton tool name, Proton fallback, no facts) plus the `Native build available` hint in Proton
  rows, with the accessible label, tooltip, truncation and unchanged geometry; keep the grid title
  below the cover. Verify: `pnpm --dir ui test --run src/components/ui` and
  `pnpm --dir ui test --run src/features/library` pass badge tests for list and grid, the hint,
  the short-form and proper-name fallbacks, keyboard and screen-reader labels, and no overlap with
  installed/shared/hidden flags.
- [x] 5.2 Add the Execution section to the detail pane for native and Proton entries (and no
  section for an entry without facts), with the cross-build sentence and the Open in Steam action
  wired to the details command, disabled with a reason when unavailable. Update the UI
  `LaunchKind` type, the launch progress/error copy and fixtures for the new details kind. Verify:
  `pnpm --dir ui test --run src/features/library` passes detail tests for native, Proton with
  native available, native with Windows available, the no-section unknown case, and opening
  details (success and handler failure).
- [x] 5.3 Add the Execution facet to the filter popover and the active-filter chips, with counts,
  search, clearing and persistence through the existing saved-view and layout paths. Verify:
  `pnpm --dir ui test --run src/features/library` passes filter tests for selection, combination,
  counts, chip removal, clear-all, hidden facet without data and restore after restart.
- [x] 5.4 Add en and pt-BR copy and Linux mock fixtures with native, Proton, custom-tool,
  dual-build and unknown entries; verify key and placeholder parity with
  `pnpm --dir ui test --run src/i18n/i18n.test.ts`, then check the list, grid, filter and detail
  in the Vite preview with `VITE_UI_MOCK=1 pnpm --dir ui dev` and record the visual result.

## 6. Documentation and acceptance

- [x] 6.1 Link the new contract from `docs/providers.md` and describe what the library now shows
  and what it does not claim (no ProtonDB rating, no runtime management, no config writes); verify
  the links resolve and the Vite Mock section in `docs/development.md` still matches the fixtures.
- [x] 6.2 Add the Linux acceptance checklist to `docs/steam-acceptance.md` and record a real run in
  `docs/linux-verification.md`: a native game with its runtime, a Proton game with its version, a
  Windows-only game using the default Proton tool, a dual-build game, a forced platform, a custom
  tool, a game never launched and an unreadable app cache. Confirm whether the installed Steam
  client writes `compat.vdf` platform overrides, record the observed `appinfo.vdf` magic/version
  (currently v41) and the custom-tool location, and verify each item names the observed mode/tool
  and that Steam's files were not modified.

## 7. Integration verification

- [x] 7.1 Run the full checks: `cargo test --locked -p gamenode-plugin-steam`, `cargo test --locked
  -p gamenode-core`, `cargo test --locked -p gamenode-app`, `cargo fmt --check` and
  `pnpm --dir ui test --run`; confirm the Windows cross-check still compiles with
  `cargo xwin check --locked -p gamenode-app --target x86_64-pc-windows-msvc` and record the
  results.
- [x] 7.2 Confirm the privacy and safety properties from the design: no network in the scan path,
  no write under the Steam folder (compare a before/after checksum of `config/config.vdf` and
  `compat.vdf`), a bounded read on a large real `appinfo.vdf`, and no UI-thread blocking while a
  scan runs.

## Workflow follow-up

- Plan and execute `fix-steam-linux-runtime-tracking` next: its proposal is queued and its
  design, specs and tasks are the next planning session. It fixes runtime/Proton tool apps
  appearing as games and attributes Proton processes to the game that is actually running.
- Archive the change after `redesign-desktop-library` is archived and the project's review
  requirements are satisfied.
- Verify the archived result: the new requirements are in `openspec/specs/desktop-providers` and
  `openspec/specs/desktop-library`, and `openspec validate --strict` passes.


## Verification — 2026-12-08

- `CARGO_NET_OFFLINE=true CARGO_INCREMENTAL=0 cargo test --locked -p gamenode-plugin-steam`:
  156 passed, 2 ignored (the real-cache readers).
- `cargo test --locked -p gamenode-core`: 734 library tests and 8 serialization tests passed.
- `cargo test --locked -p gamenode-app --lib`: 1,115 passed.
- `cargo fmt --all -- --check` passed.
- `deno ... tsc --noEmit` and `deno ... vitest run --no-file-parallelism`: 1,391 UI tests
  passed. The default parallel order exposed an existing locale-order flake in
  `App.integration.test.tsx`; it passes in the serial run and in isolation.
- `cargo xwin check --locked -p gamenode-app --target x86_64-pc-windows-msvc` passed.
- Real Steam cache: v41 in the native and Flatpak roots; Dota 2 reported `native` +
  `sniper 3.0`, Stardew Valley `native` + `scout 1.0`, TBH: Task Bar Hero `proton` +
  `Proton-LayeredOverlay` with no native build. Custom tools were found under the Steam root.
- `VITE_UI_MOCK=1` Vite preview showed the native and Proton badges on the grid; the list,
  detail and filter surfaces are covered by the component tests. The in-app browser pane was
  not attached in this environment.
- Discovery has no network client (`rg` found none); the appinfo reader is bounded, the scan
  runs on a worker and no Steam file was written.
