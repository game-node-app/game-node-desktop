# Spec Delta

## ADDED Requirements

### Requirement: Game tools for Windows games on Linux
On Linux, the application SHALL offer game tools for installed games that do not run natively, with the same list of tools, cache, checks and undo
record as on Windows. It SHALL NOT offer them for a native or an emulated game, and SHALL refuse to install or update a tool there. When a game already has an installed tool, the application SHALL
still offer to remove it.

#### Scenario: A Windows game on Linux
- **WHEN** the user opens Game tools for a game that runs with Proton and installs OptiScaler
- **THEN** its files are placed beside the chosen executable, and removing it gives the folder back as it was

#### Scenario: A native game
- **WHEN** the user opens the menu or the details of a game that runs natively on Linux
- **THEN** Game tools is not there

#### Scenario: A game that became native
- **WHEN** a game got a tool and now runs natively
- **THEN** Game tools is there, and the tool can be removed but not updated

### Requirement: Wine loads the library of the tool
When the application starts a DRM-free Windows game with a tool on Linux, it SHALL set `WINEDLLOVERRIDES` so that Wine takes the library of the tool
before its own, and SHALL keep what the user set for the same variable. For a game that a store starts, the application SHALL show the launch options that the chosen
name needs, with a way to copy them, and SHALL NOT change the options of the store. It SHALL show nothing for `dxgi` and `d3d12`, which Proton takes from the folder of the game.

#### Scenario: DRM-free game with another name
- **WHEN** OptiScaler is installed as `winmm.dll` in a DRM-free game and the user starts it
- **THEN** the game starts with `winmm=n,b` in `WINEDLLOVERRIDES`

#### Scenario: The user set the same library
- **WHEN** the variables of the game have `WINEDLLOVERRIDES` with `winmm=b`
- **THEN** the value stays as the user wrote it

#### Scenario: Store game with another name
- **WHEN** the user chooses `winmm.dll` for a Steam game on Linux
- **THEN** the window shows `WINEDLLOVERRIDES="winmm=n,b" %command%` with a button that copies it

#### Scenario: Default name
- **WHEN** the name is `dxgi.dll`
- **THEN** the window shows no launch options

### Requirement: Changes in a game folder on Linux are safe
On Linux, the check for a running game SHALL also find a Windows program that runs in Wine from the game folder. An installation SHALL treat a file of the game whose name differs only in
case as the same file.

#### Scenario: The game runs in Wine
- **WHEN** a program of the game folder runs in Wine, started by any launcher
- **THEN** install, update and removal are refused, and no file changes

#### Scenario: Another case
- **WHEN** the folder has `DXGI.dll` and OptiScaler is installed as `dxgi.dll`
- **THEN** `DXGI.dll` is copied first and replaced, no second file is made, and the removal puts it back
