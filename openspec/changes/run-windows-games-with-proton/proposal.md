# Proposal

## Why

A Linux user can have legally owned Windows games outside Steam, Epic and other stores, such as
a CD install copied from Windows to `~/aoe2`. GameNode lists and launches DRM-free games on
Windows, but on Linux the DRM-free provider lists nothing and GameNode runs no Windows game.
Wine/Proton needs a runtime container, a prefix and compatibility defaults; without a managed
runtime the user must set up another launcher or run `umu-run` by hand.

## What Changes

- Enable manual DRM-free games on Linux. `Add game` accepts a game folder (or executable), finds
  plausible Windows `.exe` files in a bounded scan, and creates the same `manual:<id>` entry used
  on Windows, with title inference, matching, covers, editing, repair and remove. Watched folders,
  folder checks, save backups and game tools stay Windows-only.
- Add an app-owned Windows game runtime for Linux, built on the `umu-launcher` runtime adapter
  and Proton. GameNode detects a usable system `umu-run`, a system Python with the verified UMU
  zipapp, or a verified standalone Python matching the Linux architecture and libc, in that
  order. Nothing is downloaded or executed without confirmation.
- Manage downloadable Proton runtimes from a pinned catalog with source, version, size and
  SHA-256. The first stable UMU-Proton build is the default; other compatible open-source Proton
  builds MAY be offered. GameNode stores extracted runtimes under its data folder, shows progress
  and cancellation, validates archives, and never replaces a runtime used by a running game.
- Give every Linux manual game an automatic launch profile: newest installed default runtime,
  per-game prefix, working directory, stored arguments, `GAMEID=umu-default`, `STORE=none`, and
  optional per-game runtime, `GAMEID`, `STORE` and environment overrides in Game settings.
- Launch through `umu-run` with absolute paths and no shell. First launch prepares missing tools,
  Proton runtime, Steam Runtime (through UMU) and prefix outside the UI thread; later launches
  work offline. Launch status reports the current stage, allows cancellation before the game
  starts, and reports localized failures.
- Mark launched game processes with a non-secret environment value so Linux process tracking
  attributes only the game's Proton processes to its manual entry, including sessions, diary and
  measured playtime. Generic Wine/Proton processes do not count as the game.
- Persist runner settings, environment overrides and managed runtime records in relational tables
  with a migration and round-trip tests. Show runtime controls in Settings › Jogos DRM-free and
  component licenses/sources before download and in About.
- Update `desktop-drm-free-games`, `desktop-providers`, `desktop-library`, `desktop-settings`,
  `desktop-local-state` and `desktop-game-matching` so they describe Linux manual games and the
  runtime without claiming Windows-only features on Linux.

## Out of scope

- Changing Windows DRM-free games, their watched folders, backups, game tools or launch path.
- Store plugins and store-managed Proton: Steam, Epic, Heroic and Lutris keep their own launch
  and Proton rules. GameNode does not take over the Epic launcher's Proton.
- Watched-folder discovery, folder checks, save backups and game tools on Linux.
- Installing Windows games from CDs or stores, circumventing CD/DRM protection, or modifying
  game files. The user supplies an installed game folder and a supported executable.
- Bundling UMU, Python or Proton in the installer, mirroring downloads, arbitrary runtime URLs,
  installing system packages, or changing the user's Python or PATH.
- Producing or signing GameNode's own Proton build; the catalog uses upstream open-source
  releases and preserves their licenses and notices.
- macOS, non-x86-64 Linux targets without a matching managed build, and PC ports.

## Capabilities

### New Capabilities

- `desktop-windows-game-runtime`: Linux tool/runtime discovery and verified provisioning, Proton
  catalog and downloads, per-game runner profiles, launch progress and process attribution for
  manual Windows games.

### Modified Capabilities

- `desktop-drm-free-games`: adding from a folder/executable on Linux and keeping Windows-only
  discovery, monitoring and backup features scoped to Windows.
- `desktop-providers`: the DRM-free provider lists approved manual registrations on Linux and
  starts Linux manual games through their approved runner.
- `desktop-library`: Play on a Linux manual game starts through the selected runtime and reports
  runtime preparation progress.
- `desktop-settings`: the Jogos DRM-free panel is available on Linux with add-game and runtime
  controls, while watched folders and save backups remain Windows-only; About includes managed
  runtime notices.
- `desktop-local-state`: persist runner settings, environment overrides, selected runtimes and
  managed runtime records with ordered migrations.
- `desktop-game-matching`: title inference on Linux uses executable/file names and installation
  context, and does not assume Windows-only PE metadata or save-list evidence.

## Impact

- New `packages/runner`: runtime catalog data and pure rules for tool resolution order, Linux
  target matching, launch environment/argument composition and profile defaults.
- `packages/contract`, `packages/engine`, `packages/views`, `packages/uikit`, `packages/i18n`:
  runtime views/commands, add-from-folder flow, game runner settings, runtime downloads/removals,
  launch consent/progress, notices and localized texts.
- `packages/store`: migration and changes/tests for per-game runner/profile data, environment
  rows and managed runtime records; no JSON or lists in a column.
- `packages/os`: private runtime/prefix paths and Linux architecture/libc detection; process
  reading already supports environment markers.
- `packages/engine/play.blood`: Linux process attribution for manual Proton games; existing
  store process rules stay unchanged.
- `packages/gamenode/assets/notices.txt` and `licenses/`: UMU, Python and Proton notices/source
  information when managed components are described.
- `README.md`, `docs/development.md`, `docs/linux-verification.md` and a new
  `docs/windows-games-linux.md`: platform table, runtime cache/download rules, license sources and
  verification notes.
- No store name, address or rule is added to the engine, contract or views.
