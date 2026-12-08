# Tasks

## 1. Stop showing Steam tools as games

- [x] 1.1 Add `4183110` (Steam Linux Runtime 4.0) and `4628710` (Proton 11.0) to
  `providers/steam.toml` and extend the bundled-manifest test so both ids are excluded from the
  installed scan and the owned catalog. Verify: `cargo test --locked -p gamenode-core
  providers::registry` and `cargo test --locked -p gamenode-plugin-steam` pass, including a
  fixture that would otherwise produce both records.
- [x] 1.2 Expose the appinfo `common.type` through the compatibility context and make the Linux
  scan drop `tool`, `config` and `dlc` records after the explicit `exclude_ids` check. A `game`
  type stays, and a missing or unsupported appinfo falls back to the static list. Verify:
  `cargo test --locked -p gamenode-plugin-steam` covers a tool record, a config record, a DLC
  record, a game record, a missing appinfo and a catalog id; no non-game fixture reaches the
  returned records.
- [x] 1.3 Update `docs/providers.md`'s exclude-list section with the two ids, the appinfo type
  fallback and the catalog/non-Linux static rule; verify the links resolve and the documented
  behavior matches the test fixtures.

## 2. Read the store app a compatibility-layer process hosts

- [ ] 2.1 Add the typed `StoreApp { source, id }` value and `ProcessInfo.store_app` in
  `crates/core/src/ports`, then update every constructor (Windows, Linux, tests and scripted
  process fixtures) to pass `None`. Verify: `cargo test --locked -p gamenode-core` and
  `cargo test --locked -p gamenode-app --lib` pass.
- [ ] 2.2 In the Linux process adapter, extract the Steam app id for processes under a Steam
  `steamapps/common` tree, the launch/reaper wrapper and compatibility-layer processes, from
  `SteamAppId`, `SteamGameId`, `STEAM_COMPAT_DATA_PATH` or a `SteamLaunch AppId=` command line,
  bounded to 64 KiB per file, numeric values only and with no logging of other environment
  contents. Verify: focused adapter tests cover each source, a non-Steam process, an unreadable
  file, an oversized file and no id.
- [ ] 2.3 Document the extraction order, candidate rule, bounds and privacy rule in a new
  `docs/steam-runtime-tracking.md`, linked from `docs/providers.md`; verify the document names the
  exact fields the adapter emits with a test or a checked example.

## 3. Attribute the process to the game and keep the game's title

- [ ] 3.1 Add `Entry.store_id` fed from `StoredEntry.store_id` and `Entry.requires_app_id` for
  Steam entries. For those entries only `ProcessInfo.store_app` may mark a game running; the
  executable/folder rule shall not identify a Steam game. Match the app id through the process
  and parent chain before other rules, and keep non-Steam/manual entries on the existing rules.
  Verify: `cargo test --locked -p gamenode-core` covers a Proton process under a Proton folder, a
  native game under SLR via its layer tree, a parent `SteamLaunch` id, a game-versus-tool match, a
  Steam exe with no app id staying unmarked, PID reuse and unchanged manual policies.
- [ ] 3.2 Feed the store id from `crates/app/src/engine/playtime.rs` and verify the status
  bar/tray running title names the game for a Proton process and a native runtime process, and
  never a tool when both are present. Verify: `cargo test --locked -p gamenode-app --lib` and the
  core running-title tests pass.
- [ ] 3.3 Add the Linux acceptance checklist results to `docs/steam-acceptance.md` and
  `docs/linux-verification.md`: native, default Proton, custom Proton, new runtime/Proton ids,
  start/stop and no Steam writes.

## 4. Integration verification

- [ ] 4.1 Run `cargo test --locked -p gamenode-plugin-steam`, `cargo test --locked -p
  gamenode-core`, `cargo test --locked -p gamenode-app`, `cargo fmt --check` and the UI suite;
  record the results.
- [ ] 4.2 Run `cargo xwin check --locked -p gamenode-app --target x86_64-pc-windows-msvc` and
  confirm Windows process fixtures still pass with `store_app = None`.
- [ ] 4.3 On the reference Linux Steam install, confirm Steam Linux Runtime 4.0 and Proton 11.0
  are absent from the library, a Proton game's row and status bar name the game, the native game
  shows its game entry, and a scan/tracking cycle writes nothing under the Steam folder.

## Workflow follow-up

- Archive this change after the implementation and the Linux acceptance result are complete.
