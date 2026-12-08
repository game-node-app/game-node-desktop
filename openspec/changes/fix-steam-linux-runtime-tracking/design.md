# Design

## Context

See `proposal.md` for the two symptoms. The current implementation:

- `providers/steam.toml` excludes a static list of Steam tools, runtimes and Proton builds. The
  execution-facts change already parses the local v41 `appinfo.vdf` for installed apps, including
  `common.type` and `extended.compat_tools`.
- `crates/platform/src/processes/linux.rs` lists processes with only `(pid, created_at,
  exe_path, parent)`. `crates/core/src/tracker` attributes an entry when the executable path is
  under its install folder, walking the parent chain when a wrapper hands off to a child.
- `crates/app/src/engine/playtime.rs` feeds `Entry { key, install_dir, source, counter, game_id,
  title }`; the tracker's running set drives the library rows and `running_title`.
- Proton's Wine processes execute under the Proton tool's install folder, so no process has an
  executable under the game folder. Native games under Steam Linux Runtime also run runtime
  wrapper processes under the runtime folder.

## Goals / Non-Goals

**Goals**

- Keep tool, runtime and Proton app records out of the library even when Valve ships new ids.
- Attribute a Proton-hosted game to its own library entry, not to the Proton tool.
- Keep native executable matching and every manual/DRM-free policy unchanged.
- Keep the running title on the game, with deterministic behavior when several games run.
- Read only the minimum process metadata, never retain or log unrelated environment values.

**Non-Goals**

- Tracking games from non-Steam launchers (Heroic, Lutris, Bottles).
- Proton/Wine configuration, launch behavior or Proton runner management.
- Solving every unknown compatibility-layer variant; the fallbacks below cover the common
  Steam/Wine shapes.
- Reading another user's processes or environment.

## Decisions

### D1. Two exclusion layers: explicit ids and appinfo type

`providers/steam.toml` gains `4183110` (Steam Linux Runtime 4.0) and `4628710` (Proton 11.0).
The static list remains authoritative for catalog records and non-Linux scans, where appinfo is
not read.

On Linux the scan also skips an installed record whose appinfo `common.type` is `tool`, `config`
or `dlc`. This is narrower than "not game" so a `game` (or `demo`) type is never hidden by the
rule. A missing appinfo entry, an unsupported appinfo format or a non-Steam record falls back to
the static list; it never turns an unknown type into an exclusion. The existing
`exclude_ids` check stays in front of the type check.

*Alternative considered:* deriving the whole list from appinfo. Rejected for now because catalog
records do not have appinfo and Windows has no appinfo path; a missing cache would make tools
reappear. The two layers each cover what the other cannot.

### D2. A process can report the store app it hosts

`crates/core/src/ports/mod.rs` gains a small typed value:

```rust
pub struct StoreApp { pub source: String, pub id: String }
pub struct ProcessInfo {
    // existing pid, created_at, exe_path, parent
    pub store_app: Option<StoreApp>,
}
```

On Linux the adapter fills it only for processes that can be a compatibility-layer participant:
the executable path or basename matches Wine/Proton/Steam Linux Runtime, or the command line
contains `SteamLaunch`. It reads at most 64 KiB of `/proc/<pid>/environ` and `/proc/<pid>/cmdline`
and extracts, in order:

1. `SteamAppId=<digits>` from the environment;
2. `SteamGameId=<digits>`;
3. `STEAM_COMPAT_DATA_PATH=.../compatdata/<digits>/...`;
4. `AppId=<digits>` in the `SteamLaunch` command line.

The source is `steam`; the value is a numeric id. No other variable is read, stored or logged, and
an unreadable file simply yields `None`. Windows leaves the field `None`.

*Alternative considered:* matching the Wine prefix path directly in core. Rejected: core would
learn Steam's folder layout and would still need the environment read. Keeping the extraction in
the Linux adapter preserves the provider-agnostic core and lets the process facts remain typed.

*Alternative considered:* reading every process's environment each listing. Rejected: needless
privacy exposure and cost. Only compatibility-layer candidates are inspected.

### D3. App-id evidence wins over executable-folder evidence

`tracker::Entry` gains `store_id: String` (filled from `StoredEntry.store_id`). Matching walks a
process and its parents; at each step it first looks for an entry with the same
`(source, store_id)` as `ProcessInfo.store_app`, then applies the existing executable/policy
rules. This makes a Wine process under the Proton folder attribute to the game, and a native
game's app-id-bearing wrapper attribute to the game rather than the runtime. The process
attribution cache keeps the same identity `(pid, created_at)` and is invalidated exactly as it is
today.

The existing exe/parent rules remain the fallback for native games and DRM-free/manual entries.
A process with no `store_app` never gains an attribution from one.

### D4. Tool apps are not entries, so the running title cannot name them

The library title uses the existing first running installed entry. With D1, a tool is not an
installed entry; with D3, the game is the attributed entry. The title thus names the game. No
separate tool-preference flag is needed, and the library's deterministic first-entry order is
kept for more than one running game.

A stale or unknown app that remains in the library can still be matched by its own executable;
that is the same behavior as today and is outside this change. The acceptance pass checks the
known new ids and a fresh appinfo type.

### D5. Failure stays local and silent

- Missing or unreadable appinfo: static `exclude_ids` only.
- Missing or unreadable process environment: no `store_app`; the exe/parent fallback runs.
- A process that reports an id no entry owns: not attributed.
- A tool that is still visible because no source can identify it: nothing is guessed; it may show
  until the static list or appinfo catches up.
- No new database column, no persisted process metadata and no write to Steam.

Diagnostics name the file or process class but never environment contents, command-line values or
credentials. Environment values are reduced to a numeric id before they leave the adapter.

## Risks / Trade-offs

- **Some Proton builds may not expose `SteamAppId` on every Wine process** → the parent-chain
  `SteamLaunch AppId=` and `STEAM_COMPAT_DATA_PATH` fallbacks cover those shapes; a process with
  no evidence stays unattributed, which is safer than a false positive. Acceptance records which
  sources worked on the reference install.
- **Appinfo type may be missing for a newly shipped tool** → the static ids and the next scan
  update cover the known cases; an unknown tool may appear briefly.
- **`/proc/<pid>/environ` contents are sensitive** → the adapter reads a bounded prefix, extracts
  only the listed keys, discards the bytes and logs nothing.
- **More process metadata work per poll** → reading is limited to compatibility-layer candidates
  and bounded; the core matching remains linear in entries and processes.
- **A native game plus its runtime wrapper both match while the runtime entry is stale** → the
  static/appinfo exclusion removes the runtime entry, and the app-id evidence prefers the game if
  both remain.

## Migration Plan

No storage migration. The core types are internal to the application; existing sessions, policy
mappings and manual registrations are unchanged. A scan or tracker refresh after the update
applies the new attribution. Rolling back keeps the stored facts and does not leave new data
behind.

## Testing Strategy

- Plugin fixtures: installed app with appinfo type `tool`, `config`, `dlc` and `game`; explicit
  ids; missing appinfo; catalog tool record.
- Linux adapter fixtures: process with `SteamAppId`, `SteamGameId`, compatibility path and
  `SteamLaunch AppId=`; unreadable/oversized metadata; a non-candidate process with no
  `store_app`.
- Tracker fixtures: Proton process under a Proton folder attributed to the game; native game under
  SLR; game and tool entries both present; app-id match beats exe; parent chain supplies the id;
  manual/DRM-free policy unchanged; PID reuse.
- Library/status-bar test: the running title is the game, not the layer.
- Acceptance: a real Linux Steam install with native, Proton, custom-Proton and new runtime apps;
  verify exclusions, running title, playtime start/stop, no writes and bounded reads.
