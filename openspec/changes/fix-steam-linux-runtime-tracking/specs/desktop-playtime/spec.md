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

Every Steam game on Linux is launched through Steam Linux Runtime or Proton. Its store app id
SHALL be read from the launch/layer process tree — `SteamAppId`, `SteamGameId`,
`SteamLaunch AppId=` or `STEAM_COMPAT_DATA_PATH` — and used to mark the game. A Steam game SHALL
NOT be identified by an executable under its install folder. Without that evidence it SHALL NOT
be marked. A compatibility layer is not a plugin runtime session.

#### Scenario: A Proton game runs
- **WHEN** Wine processes run under a Proton tool folder while reporting the game's Steam app id
- **THEN** the game's entry is running and the Proton tool is not

#### Scenario: A native game runs under Steam Linux Runtime
- **WHEN** a native game's executable and its runtime wrappers run
- **THEN** the game's entry is running through the layer evidence and the runtime is not a running game

#### Scenario: The id comes from the parent
- **WHEN** the game or Wine child has no app id but its `SteamLaunch` parent reports `AppId=<id>`
- **THEN** the parent chain attributes the child to that game

#### Scenario: A custom Proton tool
- **WHEN** a game runs through a compatibility tool declared under `compatibilitytools.d`
- **THEN** the game is running and the custom tool is not a running game

#### Scenario: A Steam exe without layer identity
- **WHEN** a process runs from a Steam game folder but no layer or parent reports an app id
- **THEN** the Steam game is not marked running

#### Scenario: Non-Steam games
- **WHEN** a manual or DRM-free game runs
- **THEN** the existing executable and policy rules still identify it
