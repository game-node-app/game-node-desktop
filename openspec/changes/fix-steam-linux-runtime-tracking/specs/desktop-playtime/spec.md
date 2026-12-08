# Spec Delta

## RENAMED Requirements

- FROM: `### Requirement: Tracking is Windows-only in the MVP`
- TO: `### Requirement: Tracking runs on Windows and Linux`

## MODIFIED Requirements

### Requirement: Tracking runs on Windows and Linux

Process tracking SHALL run on Windows and Linux. On other platforms the application SHALL report
tracking as unavailable, record no sessions and continue to work otherwise. A Linux process
listing SHALL expose only the current user's process metadata, and compatibility-layer evidence
SHALL follow the app-id requirement below.

#### Scenario: Windows
- **WHEN** an account's library is open on Windows
- **THEN** installed games are tracked as before

#### Scenario: Running on Linux
- **WHEN** the application runs on Linux
- **THEN** the process adapter runs, a native game is tracked and a compatibility-layer game is attributed to its game entry

#### Scenario: Another platform
- **WHEN** the application runs on a platform without a process adapter
- **THEN** no entry is shown as running, no session is recorded, and the library still works

## ADDED Requirements

### Requirement: Compatibility-layer games are attributed by store app id

On Linux a process hosted by a platform compatibility layer SHALL be attributed to the game whose
store app id it reports — from `SteamAppId`/`SteamGameId`, `SteamLaunch AppId=` or its
compatibility prefix — before executable-folder matching. The game, not the layer's tool, SHALL be
running. Without that evidence the existing folder and parent rules SHALL apply; unreadable
metadata SHALL mark nothing. A compatibility layer is not a plugin runtime session.

#### Scenario: A Proton game runs
- **WHEN** Wine processes run under a Proton tool folder while reporting the game's Steam app id
- **THEN** the game's entry is running and the Proton tool is not

#### Scenario: A native game runs under Steam Linux Runtime
- **WHEN** a native game's executable and its runtime wrappers run
- **THEN** the game's entry is running and the runtime is not a running game

#### Scenario: The id comes from the parent
- **WHEN** the Wine child has no app id but its `SteamLaunch` parent reports `AppId=<id>`
- **THEN** the parent chain attributes the child to that game

#### Scenario: A custom Proton tool
- **WHEN** a game runs through a compatibility tool declared under `compatibilitytools.d`
- **THEN** the game is running and the custom tool is not a running game

#### Scenario: No evidence
- **WHEN** neither the process nor its parent reports a store app id
- **THEN** only the existing executable and folder rules apply, and nothing is attributed by guess

#### Scenario: Unreadable metadata
- **WHEN** the process environment or command line cannot be read
- **THEN** no compatibility-layer attribution is made and the process does not start a session by itself
