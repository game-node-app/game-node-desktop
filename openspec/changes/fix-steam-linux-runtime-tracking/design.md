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

**Assumption for this change:** every Steam game on Linux is launched through Steam Linux Runtime
or Proton. The launch wrapper and the layer process are always in the process tree, and the game
id is available there — inherited in the environment or in the wrapper's `SteamLaunch AppId=`.
The layer/process tree is therefore the identification source for a Steam game; the location of a
game executable inside its install folder is not.

## Goals / Non-Goals

**Goals**

- Keep tool, runtime and Proton app records out of the library even when Valve ships new ids.
- Identify every Steam game through its Steam Linux Runtime or Proton layer/process tree, not
  through the game executable inside its install folder.
- Keep non-Steam and manual/DRM-free matching unchanged.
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

On Linux the adapter fills it for processes under a Steam `steamapps` tree and for the named
Steam runtime, Proton and Wine executables, which covers the game process and every layer process
that inherits its environment. It reads at most 64 KiB of `/proc/<pid>/environ` and
`/proc/<pid>/cmdline` and extracts, in order:

1. `STEAM_COMPAT_APP_ID=<digits>` from the environment;
2. `SteamAppId=<digits>`;
3. `SteamGameId=<digits>`;
4. `STEAM_COMPAT_DATA_PATH=.../compatdata/<digits>`;
5. `AppId=<digits>` in a command line that also contains `SteamLaunch`.

The source is `steam`; the value is a numeric id of at most ten digits. No other variable is read,
stored or logged, and an unreadable file simply yields `None`. Windows leaves the field `None`.

Evidence from a live Proton run (Balatro, `2379780`, Proton Experimental in Steam Linux Runtime
4.0): all 16 processes of the tree — `reaper`, `pv-adverb`, the `proton` loader, `wineserver`,
`winedevice.exe`, `xalia.exe`, `steam.exe` and the game — reported the same app id, and each also
carried `STEAM_COMPAT_TOOL_PATHS` naming `Proton - Experimental` and `SteamLinuxRuntime_4`. The
stored entry still said `Proton 9.0-203`, so the live environment, not the saved facts, is the
authority for a running game. The same variable gives the later execution-history change its live
tool label.

*Alternative considered:* matching the Wine prefix path directly in core. Rejected: core would
learn Steam's folder layout and would still need the environment read. Keeping the extraction in
the Linux adapter preserves the provider-agnostic core and lets the process facts remain typed.

*Alternative considered:* reading every process's environment each listing. Rejected: needless
privacy exposure and cost. Only compatibility-layer candidates are inspected.

### D3. The layer's app id is the only Steam game identity

`tracker::Entry` gains `provider: String` (filled from `StoredEntry.provider`), `store_id:
String` (filled from `StoredEntry.store_id`) and `requires_app_id: bool` (true for Steam entries
on Linux). Matching walks a process and its parents; at each step it first looks for an entry
whose `(provider, store_id)` equals `ProcessInfo.store_app` `(source, id)`. For an entry that
requires an app id, **only** this evidence can mark it running: the executable/folder rule SHALL
NOT identify a Steam game. This makes the Wine process,
the SLR wrapper and every descendant attribute to the game, never to the layer's tool, without
depending on where the game executable lives. A Steam game with no readable app id is not marked
rather than guessed.

Entries that do not require an app id — manual, DRM-free and other providers — keep the existing
executable/policy rules unchanged. The process attribution cache keeps the same identity `(pid,
created_at)` and is invalidated exactly as it is today.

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
- Missing or unreadable process environment: no `store_app`; a Steam entry is not marked, and
  non-Steam entries keep their executable rules.
- A process that reports an id no entry owns: not attributed.
- A tool that is still visible because no source can identify it: nothing is guessed; it may show
  until the static list or appinfo catches up.
- No new database column, no persisted process metadata and no write to Steam.

Diagnostics name the file or process class but never environment contents, command-line values or
credentials. Environment values are reduced to a numeric id before they leave the adapter.

## Risks / Trade-offs

- **Some Steam layer builds may not expose an id on every process** → the launch wrapper's
  `SteamLaunch AppId=` and `STEAM_COMPAT_DATA_PATH` are read as fallbacks across the process
  tree. A Steam game with no readable evidence stays unmarked by design, which is safer than a
  false attribution. Acceptance records which sources worked on the reference install.
- **Appinfo type may be missing for a newly shipped tool** → the static ids and the next scan
  update cover the known cases; an unknown tool may appear briefly.
- **`/proc/<pid>/environ` contents are sensitive** → the adapter reads a bounded prefix, extracts
  only the listed keys, discards the bytes and logs nothing.
- **More process metadata work per poll** → reading is limited to `steamapps/common`, the launch
  wrapper and compatibility-layer candidates and is bounded; the core matching remains linear in
  entries and processes.
- **A game exe under a Steam folder has no app id** → it is not marked as Steam-running; the
  layer/launch wrapper is the required evidence. This is the deliberate assumption of the change.

## Migration Plan

No storage migration. The core types are internal to the application; existing sessions, policy
mappings and manual registrations are unchanged. A scan or tracker refresh after the update
applies the new attribution. Rolling back keeps the stored facts and does not leave new data
behind.

## Testing Strategy

- Plugin fixtures: installed app with appinfo type `tool`, `config`, `dlc` and `game`; explicit
  ids; missing appinfo; catalog tool record.
- Linux adapter fixtures: process with `SteamAppId`, `SteamGameId`, compatibility path and
  `SteamLaunch AppId=`; unreadable/oversized metadata; a non-Steam process with no `store_app`.
- Tracker fixtures: Proton process under a Proton folder attributed to the game; native game under
  SLR attributed through its launch/layer tree; game and tool entries both present; app-id match
  beats exe; parent chain supplies the id; a Steam exe inside its folder with no app id is not
  marked; manual/DRM-free policy unchanged; PID reuse.
- Library/status-bar test: the running title is the game, not the layer.
- Acceptance: a real Linux Steam install with native, Proton, custom-Proton and new runtime apps;
  verify exclusions, running title, playtime start/stop, no writes and bounded reads.
