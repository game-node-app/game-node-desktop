# Design

## Context

Today `manual` is a built-in provider (`packages/engine/local.blood`, `localwork.blood`) whose
registrations live in `local_games` and are launched on Windows by `Desk.spawn`. On Linux
`pick_game`, save protection and watched folders are disabled, the DRM-free provider lists
nothing, and the screens hide the panel with `has_local` (`snap.info.windows`).

The Linux runtime pieces already available in the repository are `gn.os.Desk.spawn`,
`gn.os.Desk.processes` with environment-variable rules, `gn.net.Http` downloads with progress
slots, `gn.os.Desk.unpack` for 7z/zip archives, and the existing data paths and SQLite migration
pattern. See `proposal.md` for motivation and the delta specs for observable requirements.

## Goals / Non-Goals

**Goals**

- Reuse the existing manual provider, database identities, matching, covers, sessions and
  measured playtime for Linux Windows games.
- Keep runtime selection, downloads and compatibility defaults in one testable place without
  putting a store name or a tool name into the screens.
- Make every managed download verifiable, consented, cancellable and safe against malicious
  archives.
- Keep the UI thread empty of I/O and let workers end when a job is done.

**Non-Goals**

- Reimplementing `umu-launcher`, `pressure-vessel` or Proton.
- Bundling UMU, Python or Proton in the GameNode installer, or hosting mirrors.
- Changing Windows launch, watched folders, save backups, game tools or store plugins.
- Automatically choosing a per-game compatibility experiment beyond the stored profile and UMU's
  own `GAMEID`/`STORE`/protonfixes behavior.
- Cleaning Windows game folders or circumventing CD/DRM checks.

## Decisions

### D1. Extend the built-in manual provider, not a new store or plugin

A Linux game added from `~/aoe2` has the same identity needs as a Windows DRM-free game:
`manual:<installation id>`, stable executable identity, title and match separate, playtime,
sessions and diary. Keep `manual` and `Registration` as the source of truth, and add a per-game
runner profile beside it. A plugin would not own the provider id `manual` or the local UI, and
would duplicate launch and matching paths. The engine and contract still contain no store name;
UMU/Proton are generic runtime details, not a store.

`LocalView` gains capability flags (`games_supported`, `watches_supported`,
`backups_supported`). Windows keeps all three; Linux sets `games_supported` true and keeps
folder monitoring, save protection and game tools hidden. Screens stop using `info.windows`
as the test for whether manual games exist.

### D2. A pure `gn.runner` package and engine worker

Add `packages/runner` with namespace `gn.runner` for:

- the pinned catalog of managed UMU, standalone Python and Proton assets, with target selectors
  (architecture, libc), URL, size, SHA-256, license and source;
- pure target selection (Linux arch/libc to Python asset), toolchain order and validation rules;
- pure launch composition (environment, arguments, prefix path, `GAMEID`, `STORE` and the
  non-secret process marker) and profile defaults.

The engine owns `Core` state (`Runtime` in `gn.engine`, contract views/commands, and a worker
in `runtimework.blood` using `gn.os`/`gn.net`/`std.sys`). The views only render the snapshot and
send `Command.Runtime(...)` / `Command.Local(...)`; they never touch files, network or
processes. This mirrors the existing `tools`/`toolwork` split.

**Alternative considered:** put the whole runtime in the views or in a plugin. Rejected: the
views cannot do I/O, and a store plugin is the wrong ownership model.

### D3. Resolution order and pinned catalogs

The runtime worker resolves the toolchain per launch in the specified order: usable system
`umu-run` (absolute path, bounded `--help`/validation run, no shell); system `python3` >= 3.10
plus managed UMU zipapp; managed standalone Python matching arch/libc plus managed UMU zipapp.
System tools are never modified. A missing target or failed check falls through to the next
candidate; an unsupported architecture/libc fails with the detected target before any download.

The catalog (UMU zipapp, Python standalone builds and Proton builds) is compiled into the app
from a pinned manifest and changes only with an app release. At minimum it contains the current
UMU release, standalone CPython builds for supported Linux targets (including glibc and musl
where a build exists) and the default UMU-Proton build; other upstream open-source Proton builds
may be listed with their source and license. **Dynamic "latest" GitHub queries are avoided** so a
mutable upstream tag cannot change what GameNode downloads. The manifest is testable data, not a
network call.

UMU still downloads the Steam Linux Runtime into its standard UMU data location because that is
its own runtime contract; GameNode passes `PROTONPATH` for the managed Proton build it owns.
GameNode does not mirror or redistribute the Steam Runtime, and documents the extra location in
the consent/settings text. The worker uses `gn.net.Http` file downloads with bounded size,
progress slots and the cancellation exchange pattern already used for app updates.

### D4. Private runtime storage and safe extraction

Managed components live under the application data directory:

- `runtimes/umu/<version>/`
- `runtimes/python/<version>/<target>/`
- `runtimes/proton/<source>/<version>/`
- `prefixes/<installation id>/` (default prefix; an explicit profile path is also allowed)
- staging under `private/runtime-staging/` with owner-only permissions

Downloads go to a temporary file, are checked against the pinned size/SHA-256, extracted with a
new tar/tar.gz/tar.xz capability in the `gn.os` archive layer (same traversal, symlink and total
size limits as `unpack.c`, refusing absolute paths, `..`, links and device entries), and only
then renamed into place. Any failure removes the partial work. Startup removes leftover staging
and never reports an incomplete runtime as installed. Runtime records are saved only after the
atomic rename and file check.

### D5. Proton runtime ownership and removal

GameNode downloads and manages the extracted Proton build selected by the user, and passes its
directory as `PROTONPATH`. The worker keeps the full build on disk once per source/version and
shares it across games; each game has its own prefix. A runtime referenced by a running game
cannot be removed or replaced. Removing a runtime removes its extracted managed directory and
record; it does not silently delete game prefixes or game files. The UI shows source, version,
size, license and default choice.

### D6. Profiles, add-from-folder and database shape

Add a `RunnerProfile` contract type keyed by manual installation id with runtime selection
(empty means Auto), `umu_id` (default `umu-default`), `store` (default `none`), prefix path and
ordered environment overrides. Existing `Registration.arguments` and executable fields stay as
they are. Game settings on Linux shows the runner section; edits are saved separately from the
existing executable/title editor but use the same revision/busy protections. Environment names
are validated (non-empty, no `=`/NUL) and overrides are passed only to the launch child.

On Linux, `LocalInput.PickGame` calls the worker with the native folder picker. The worker walks
the chosen folder with bounded depth/entries, finds Windows `.exe` files regardless of the POSIX
execute bit, excludes maintenance/installer candidates using the existing rules, and returns
candidates. One candidate creates the entry directly; several are shown for confirmation; none
shows a localized error. Linux title inference uses file/folder names and context because the
Linux file inspector has no PE product metadata.

Storage adds relational rows, not JSON columns:

- a runner-profile table keyed by `local_games.id` (runtime id, `umu_id`, `store`, prefix);
- an environment-override table with `(game_id, position, name, value)` and cascade delete;
- a managed-runtime table keyed by kind/source/version/target with path, SHA-256, install time
  and a default-choice table or unique partial index;
- ordered migration plus `gn.store.Change` cases and round-trip tests in `store_tests.blood`.

### D7. Launch flow, status and early failure

`Core.launch` on Linux manual games routes to a runtime launch job instead of `LocalJob.Launch`.
If components are missing, the snapshot exposes the exact download offer; nothing is fetched
until `ConfirmLaunchDownloads`. After confirmation, the worker resolves the toolchain, downloads
and extracts in stages, creates the prefix directory, composes the environment and starts
`umu-run` with an absolute program and argument list, no shell. Progress and cancellation events
update `LaunchStatus`/`RuntimeView`; cancelling before start removes partial work and starts no
game. Once the marked game process is seen the launch status clears; subsequent launches use the
installed files offline.

The runner is started through `gn.os` with a short supervisor that observes whether the runner
exits before the game process appears; an early exit reports a localized launch failure, while a
successful handover ends the supervisor so it does not hold a worker for hours. Captured startup
output is bounded and stored only for diagnostics, never as a session.

### D8. Process attribution and playtime

The launch environment sets `GAMENODE_MANUAL_GAME=<installation id>`. On Linux, `play.blood`
adds a built-in manual process rule (no store-specific code) for Wine/Proton executables under
the managed runtime or Wine program names, reading that environment variable. The rule outputs
`manual:<id>`, matching the manual entry key; existing `by_app` ownership then starts/ends the
session and diary/playtime aggregation without path matching. Unrelated Wine processes have no
marker and never match. The marker is not a credential and is not written to logs or the database.

### D9. Licensing and notices

UMU-Launcher is GPLv3 (compatible with GameNode's GPL-3.0-only); Python is PSF-2.0; Proton
builds combine BSD-3-Clause, LGPL-2.1, zlib, MIT and other component licenses. GameNode does not
bundle or mirror these components in this change: it displays license/source/size before
consent, keeps the downloaded component's license files beside it, and lists installed managed
components in Settings › About. If a future change bundles them, it must add the notices and
LGPL/source obligations to `licenses/` and the installed build. No Valve/Steam trademark is used
to imply endorsement.

## Risks / Trade-offs

- [Upstream asset names or hashes change] → Pinned catalog and asset tests; no mutable latest
  lookup; updates arrive with an app release and an explicit user action.
- [Standalone Python works only on matching libc/arch] → Detect target first, include only
  catalog entries for known targets, fall back to system Python, and fail clearly rather than
  download an incompatible build.
- [Supply-chain risk from downloading executables] → HTTPS pinned URLs, SHA-256 and size checks,
  archive traversal/link rejection, private directories, explicit consent, no PATH changes, no
  shell.
- [First launch downloads hundreds of MB / long progress] → Workers, stage progress, cancel,
  atomic cleanup, clear disk-size text; later launches offline; cached Proton shared across games.
- [Proton compatibility varies by game] → Default profile plus editable `GAMEID`, `STORE`,
  environment overrides and runtime version; never claim every game works without overrides.
- [Process attribution misses or over-counts] → Environment marker plus Wine/Proton rule; only
  marked processes count; tests cover unrelated Wine processes and game exit; no session is
  fabricated on runner failure.
- [GPL/LGPL obligations if another build is bundled later] → Download-at-runtime now, notices
  shown; a future bundled distribution must update the license inventory and source offer.
- [Large runtime/prefix storage] → Shared runtime store, per-game prefix, sizes and removal
  controls; removal never touches game files or unrelated prefixes.

## Migration Plan

1. Add the new `gn.store` migration (runner profile, environment overrides, managed runtimes and
   default selection) with round-trip tests; existing databases copy automatically before the
   migration and reject in older binaries as before.
2. Add `gn.runner` catalog/rules and `gn.os` target/archive/path capabilities with tests; no
   Windows code path changes.
3. Add engine `Runtime` state/worker/messages and contract views/commands; wire Linux manual add
   and launch; keep Windows using the existing local launch path.
4. Add Linux process rule/marker, settings and game settings UI, consent/progress dialogs,
   notices and bilingual texts.
5. Update docs, README platform table, specs and automated tests; record any real Linux game run
   in `docs/linux-verification.md` only after running it.
6. Rollback: the feature is additive and Windows paths are untouched. Downgrading below this
   schema follows the existing policy (older binaries refuse the newer schema); managed runtime
   files remain in the data directory until removed by the user or an app task.
