# Proposal

## Planning status

This proposal is the **next change to plan and execute after
`add-steam-linux-execution-view`**. Only the proposal is authored now: the design, spec deltas and
tasks are deliberately left for the next planning session so they can be based on that change's
final field contract and on the same reference Linux install. The evidence and scope below are
recorded so the next session starts here instead of re-diagnosing.

## Why

On Linux, a running Steam game is reported as the Steam Linux Runtime or Proton instead of the
game, and the runtime itself appears in the library as a game. The execution view change only
labels games that are already in the library; it does not fix either symptom. Two independent
causes produce them today.

**The tool list is stale, so tools become games.** The Steam provider excludes non-game apps with a
static `exclude_ids` list in `providers/steam.toml`. On the reference install, Steam currently has
these tool apps installed in a library folder:

- `4183110` — Steam Linux Runtime 4.0
- `4628710` — Proton 11.0

Neither id is in `exclude_ids` (which ends at Proton 10.0, `3658110`). The scan therefore returns
both as installed records, the catalog keeps them, and the library shows them as games. The same
list feeds the tracker, so the runtime can become the running entry. `docs/providers.md` already
calls the list best effort and a one-line change when Valve ships a new build; this is exactly
that drift.

**Processes are matched by executable path, which Proton games do not satisfy.** The tracker builds
`Entry { install_dir }` from installed entries and attributes a process when
`/proc/<pid>/exe` is under an entry's install folder, with a parent-chain fallback:

- A **native** game under Steam Linux Runtime starts as
  `reaper → SteamLinuxRuntime.../_v2-entry-point → game ELF`. The game ELF matches the game
  entry, but the wrapper matches the runtime entry as well. Both entries become running, and the
  status bar/tray take the first running entry by key (`running_title`), which is often the runtime
  id (for example `steam:4183110` sorts before `steam:570`).
- A **Proton** game has no Linux executable under the game folder. The game runs as a Windows PE
  inside `wine64`/`wine64-preloader`, whose executable lives under the Proton tool's install
  folder. The tracker can only match the Proton entry; the game entry is never attributed.

This is the gap the Linux milestone already names: "Wine/Proton processes matched through the
prefix's drive mapping". It is not implemented in `crates/core/src/tracker` or
`crates/platform/src/processes/linux.rs`, which read only `exe_path` and `parent`.

## What Changes

- **Tool apps stop being games.** Add the current runtime and Proton ids (`4183110`, `4628710`) and
  keep the list accurate, with a regression test built from real app manifests. Evaluate deriving
  SteamPlay tools and non-game app types from `appinfo` so the next runtime does not need a manual
  entry; until that is trusted, the static list remains the fallback.
- **Proton processes belong to the game.** Attribute a Wine process to the library entry of the app
  it hosts, using the Steam app id visible in its environment (`SteamAppId`/`SteamGameId`) and, as
  a fallback, the `AppId=` on the `SteamLaunch` command line or the `compatdata/<appid>` prefix.
  Native executable matching stays as it is.
- **The game wins over its tool.** When more than one entry is running, the status bar, tray
  tooltip, notifications and the running state prefer the actual game; a runtime or Proton entry
  never wins. A tool entry that is no longer in the library cannot be shown at all.
- **Evidence, tests and acceptance.** Process-tree fixtures for a native game under SLR, a Proton
  game under the same runtime, two games at once, and a native game plus its runtime. A Linux
  acceptance pass records `native`, `Proton`, dual-build and custom-tool cases, plus the new
  runtime/Proton ids seen in the store.

Out of scope: tracking Wine/Proton games from launchers other than Steam (Heroic, Lutris), the
Proton runner itself, launch behavior, playtime accounting changes beyond attribution, and a
library UI redesign.

## Ordering

1. Implement and archive `add-steam-linux-execution-view`.
2. Plan this change: design, delta specs for `desktop-providers`, `desktop-playtime` and
   `desktop-library`, and tasks, against the final execution-field contract.
3. Implement and archive it. If `redesign-desktop-library` still has not archived, keep this
   change behind it so the running-title and library deltas do not overlap.

The short-term exclusion fix can land first inside this change; the Proton attribution should not
be split into an unplanned follow-up because excluding Proton entries without it would make a
Proton game report no running game at all.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `desktop-providers`: Steam tools, runtimes and redistributables never become game records, and
  the exclusion list is verified against the installed app manifests.
- `desktop-playtime`: a running Wine/Proton process is attributed to the game it hosts, and the
  running set and title prefer the game over a runtime or tool entry.
- `desktop-library`: the status bar, tray and running state name the game, never the tool it runs
  through.

## Impact

- `providers/steam.toml`: add `4183110` (Steam Linux Runtime 4.0) and `4628710` (Proton 11.0),
  plus a regression test; possibly derive tool ids from `appinfo` later.
- `crates/plugin-steam`: if the exclusion becomes appinfo-driven, report the tool app ids or a
  non-game type from the scan.
- `crates/platform/src/processes/linux.rs`: expose the process command line and/or environment
  (currently only the resolved executable and parent are read).
- `crates/core/src/tracker`: match by Steam app id/prefix, keep the exe/parent fallback, and add
  the game-over-tool preference for the running title.
- `crates/app/src/engine/playtime.rs`: feed the extra process facts and the app-id mapping into
  the tracker.
- `ui`: the status bar, tray tooltip and running labels use the preferred game entry.
- Docs: `docs/providers.md`, `docs/steam-acceptance.md`, `docs/linux-verification.md` and the
  README/troubleshooting note about runtimes appearing in the library.
- Windows behavior is unchanged; nothing writes to the Steam folder and no network request is
  added.
