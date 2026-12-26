# Spec Delta

## Purpose

Run manually added Windows games on Linux through UMU-Launcher and Proton, with verified runtime provisioning, per-game compatibility settings and reliable launch and playtime tracking.

## ADDED Requirements

### Requirement: Resolve a Linux Windows-game toolchain in order

Before launching a manual Windows game on Linux, the application SHALL choose the first usable toolchain:
system `umu-run`; system Python >= 3.10 with the managed UMU zipapp; or managed standalone Python matching
the detected architecture and libc with the managed UMU zipapp. It SHALL NOT modify PATH or system Python.

#### Scenario: System UMU is available
- **WHEN** a compatible `umu-run` is found on the system and launches successfully in validation
- **THEN** the game uses that `umu-run` and downloads no UMU or Python

#### Scenario: System Python is enough
- **WHEN** no compatible `umu-run` exists but system `python3` is at least 3.10
- **THEN** the application downloads only the verified UMU zipapp and runs it with the system interpreter

#### Scenario: Managed Python fallback
- **WHEN** neither system `umu-run` nor a suitable system Python exists
- **THEN** the application uses the verified standalone Python entry for the detected architecture and libc

#### Scenario: No matching target
- **WHEN** the architecture or libc has no standalone Python entry in the catalog
- **THEN** nothing is downloaded and the launch reports an actionable unsupported-system error

### Requirement: Confirm and verify managed downloads

Managed downloads SHALL require explicit user consent showing origin, version, license, source link and
approximate size. They SHALL use pinned HTTPS URLs and SHA-256 values, install only into private
application directories, and reject checksum mismatches and unsafe archive paths.

#### Scenario: First download needs consent
- **WHEN** a launch needs a component that is not installed
- **THEN** the application shows what will be downloaded and where it comes from, and downloads nothing until confirmed

#### Scenario: User declines
- **WHEN** the user declines the download
- **THEN** no download or process starts, no files change, and the game remains launchable later

#### Scenario: Bad download
- **WHEN** a download fails its SHA-256 check, exceeds its size limit, or contains an absolute path, `..` or a symlink outside the target
- **THEN** the partial files are removed and the launch reports that the component could not be installed

#### Scenario: Offline without a component
- **WHEN** the user confirms a download while offline
- **THEN** the application reports the network failure and leaves the installed tools unchanged

### Requirement: Detect Linux target before standalone Python

The application SHALL detect the Linux architecture and libc before offering a standalone Python build. The
catalog SHALL select a build for that target; a missing or unsupported target SHALL fail before any download.

#### Scenario: glibc x86-64
- **WHEN** the system is Linux x86-64 with glibc
- **THEN** only the glibc x86-64 build is offered and verified

#### Scenario: musl or other architecture
- **WHEN** a catalog entry exists for the detected libc and architecture
- **THEN** that entry is selected; when no entry exists, the user sees the detected target and is not offered an incompatible build

### Requirement: Manage Proton runtimes

On Linux the application SHALL offer Proton builds from a pinned catalog with source, version, size, license
and SHA-256. The newest stable UMU-Proton build SHALL be the default; the user SHALL be able to download,
select a per-game version and remove unused managed runs. A runtime in use by a running game SHALL NOT be removed.

#### Scenario: Download the default runtime
- **WHEN** a Linux manual game first launches with runtime Auto and no Proton build is installed
- **THEN** the application offers the default UMU-Proton catalog entry, verifies it and extracts it under the application data folder

#### Scenario: Choose another installed runtime
- **WHEN** another installed Proton build is selected for one game
- **THEN** only that game uses it and other games keep their own choice

#### Scenario: Runtime in use
- **WHEN** the user tries to remove a runtime while a game using it is running
- **THEN** removal is refused with a clear message and the runtime stays installed

#### Scenario: Corrupt runtime archive
- **WHEN** a Proton archive has a bad checksum or an unsafe path
- **THEN** it is not registered as installed and its partial directory is removed

### Requirement: Per-game launch profile

Every Linux manual game SHALL keep a runner profile: runtime choice, prefix folder, working directory,
arguments, `GAMEID`, `STORE` and environment overrides. The defaults SHALL be Auto, an isolated prefix under
application data, `GAMEID=umu-default` and `STORE=none`; the user SHALL be able to edit them and repair SHALL preserve them.

#### Scenario: Defaults on first launch
- **WHEN** a Linux game folder is added and Play is pressed without opening advanced settings
- **THEN** the game uses the default runtime, an isolated prefix and the default UMU values, and can start after required downloads are confirmed

#### Scenario: Change compatibility settings
- **WHEN** the user selects another runtime, changes `GAMEID` or `STORE`, or adds an environment override
- **THEN** the next launch uses the saved values and an invalid or missing runtime is shown before launch

#### Scenario: Repair keeps settings
- **WHEN** the executable is moved and repaired
- **THEN** the runtime, prefix, arguments, profile and environment overrides are preserved

#### Scenario: Running game blocks edits
- **WHEN** a game using a runtime is running
- **THEN** changing its runner settings or removing its runtime is unavailable until the game ends

### Requirement: Launch through UMU outside the UI thread

Play SHALL prepare missing tools, Proton runtime, Steam Runtime (through UMU) and the prefix in a worker,
then start `umu-run` through an absolute path without a shell. Launch status SHALL show preparation stages,
allow cancellation before the game starts, clear once it starts, and report localized failures.

#### Scenario: First launch prepares components
- **WHEN** the user confirms the required downloads and Play
- **THEN** progress shows each preparation stage, the game starts once ready, and the window stays responsive

#### Scenario: Cancel during preparation
- **WHEN** the user cancels launch preparation before the game starts
- **THEN** no game process starts and partial downloads are cleaned up

#### Scenario: Later offline launch
- **WHEN** the tools, runtime and prefix are already installed and the network is unavailable
- **THEN** the game starts normally without downloading anything

#### Scenario: Runner fails
- **WHEN** `umu-run` or the runtime exits with an error before the game starts
- **THEN** launch status clears with a localized error naming the failed stage and no session is created

### Requirement: Attribute Proton processes to the manual game

A Linux manual game launch SHALL pass a non-secret environment marker. Process tracking SHALL attribute
Wine/Proton processes carrying that marker to the manual entry, and SHALL NOT attribute unrelated Wine or
Proton processes to it.

#### Scenario: Game runs through Proton
- **WHEN** the launched game's Wine/Proton processes are visible with the marker
- **THEN** only that manual entry is running, its session starts, and diary and measured playtime use the same entry

#### Scenario: Another Wine program
- **WHEN** another Wine/Proton program runs without the marker
- **THEN** it does not start or extend a session for the manual game

#### Scenario: Game exits
- **WHEN** all marked processes exit
- **THEN** the session ends once and its playtime is saved

### Requirement: Show managed component licenses and sources

Before a managed component is downloaded and in Settings › About after installation, the application SHALL
show its name, version, license, source link and retained license files. It SHALL NOT bundle or mirror a
component without the notices and source obligations of its license.

#### Scenario: License shown before download
- **WHEN** the consent dialog offers UMU, Python or Proton
- **THEN** the dialog names the component's license and source and links to the license text

#### Scenario: About after installation
- **WHEN** a managed component is installed and the user opens Settings › About
- **THEN** its installed version and notices are available alongside the application notices
