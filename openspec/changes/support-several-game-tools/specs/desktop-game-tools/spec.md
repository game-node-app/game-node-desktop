# Spec Delta

## MODIFIED Requirements

### Requirement: A built-in list of tools
The application SHALL keep a list of supported tools in its own code. One entry SHALL name the
tool's `id`, display name, license, source address, the repository of each channel, the archive
formats it accepts, how it is placed in a game folder, and its own names and limits, so that the cache, the executable
resolution, the checks, the stop guard and the undo record are the same for every tool.

#### Scenario: OptiScaler at start
- **WHEN** the application starts
- **THEN** the list holds `optiscaler` with its GPL-3.0 license, its source address, the Stable and
  Nightly repositories, the way it is installed, and the proxy file names it accepts

#### Scenario: Another tool later
- **WHEN** another tool with the same way of installing is added to the list
- **THEN** it uses the same cache, resolver, checks, stop guard and undo record, with no table of its
  own in the database

#### Scenario: MFG Unlocker at start
- **WHEN** the application starts
- **THEN** the list also holds `mfg-unlocker` with its license, its source address, a Stable repository, no Nightly, its own proxy file names with `version.dll` first, and the mark that it is experimental

### Requirement: Anti-cheat detection and explicit warning before install
Before installing any tool into a game, the application SHALL inspect the game's `install_dir` for EasyAntiCheat or BattlEye files/folders and check the bundled anti-cheat blocklist. When anti-cheat is detected, the UI SHALL display a prominent warning explaining the ban risk and SHALL require explicit user confirmation before proceeding with installation. The warning and the confirmation SHALL be the same for every tool.

#### Scenario: Game folder contains EasyAntiCheat or BattlEye
- **WHEN** the user opens the Tools modal or clicks Install on a game whose folder contains `EasyAntiCheat` (`EasyAntiCheat_EOS.exe`, `EasyAntiCheat_x64.dll`) or `BattlEye` (`BEService.exe`, `BEClient_x64.dll`), or is on the blocklist
- **THEN** a prominent anti-cheat warning names the detected anti-cheat system and blocks installation until the user explicitly confirms the risk

#### Scenario: Clean single-player game folder
- **WHEN** a game has no anti-cheat markers in its folder and is not on the blocklist
- **THEN** installation proceeds without an anti-cheat warning dialog

#### Scenario: Another tool in the same game
- **WHEN** the user selects OptiScaler or MFG Unlocker for a game with a detected anti-cheat system
- **THEN** both show the same warning, and each can be installed after the user confirms the risk

### Requirement: Tool update preferences
"Check for updates automatically" (on by default) SHALL let the application refresh each tool's available releases in the background at start and at most once a day, and tell the user when a newer stable release exists for an installed tool; it SHALL NOT download or install anything. "Default channel" (Stable by default) SHALL preselect the channel when installing a tool in a game for the first time.

#### Scenario: New stable release
- **WHEN** automatic checks are on and a newer stable OptiScaler release is published than the one installed in a game
- **THEN** the game's tool view shows that an update is available, and nothing is downloaded until the user confirms

#### Scenario: Automatic checks off
- **WHEN** automatic checks are off
- **THEN** release lists are fetched only when the user opens a tool view or asks to check

#### Scenario: Default channel Nightly
- **WHEN** the default channel is Nightly and the user opens Install for a game without the tool
- **THEN** Nightly is preselected and the user can still choose Stable

#### Scenario: Default channel Nightly and a tool without it
- **WHEN** the default channel is Nightly and the user selects a tool that has only Stable releases
- **THEN** Stable is used and no channel choice is shown

## ADDED Requirements

### Requirement: Choose between the tools of a game
Game tools SHALL show one card for each supported tool with its state in this game. One card SHALL be open, with the actions and options of its tool. It SHALL be the one of an installed tool, or else the first one. A selection SHALL use the version, channel, DLL name and program of that tool when it is installed, or else its defaults, and SHALL clear a confirmation given for another tool.

#### Scenario: Select another tool
- **WHEN** the user confirmed the anti-cheat warning for OptiScaler and then selects another tool
- **THEN** the versions and DLL names of that tool are shown, and the confirmation is gone

#### Scenario: Open a game that has a tool
- **WHEN** only MFG Unlocker is installed in the game and the user opens Game tools
- **THEN** the card of MFG Unlocker is open, with its installed version, DLL name and program

#### Scenario: The options
- **WHEN** the user opens Game tools and nothing needs a choice
- **THEN** the channel, version, DLL name and program are in closed options, and the tool can be installed without them

#### Scenario: A choice is needed
- **WHEN** the DLL name is taken by another tool, or no program was found
- **THEN** the options are open, and the window gives the reason

#### Scenario: A newer version
- **WHEN** a newer version than the installed one is known for its channel
- **THEN** the main action updates to that version, and names it

#### Scenario: Work in progress
- **WHEN** an install, update or removal runs
- **THEN** another tool cannot be selected until it ends

### Requirement: A file in a game folder belongs to one tool
The application SHALL refuse to install or update a tool when one of its files would replace a file that another tool installed, also when the names differ only in case or another library entry has the same folder. It SHALL name the other tool and SHALL change no file.

#### Scenario: The same DLL name
- **WHEN** one tool is installed as `winmm.dll` and the user installs another tool as `winmm.dll` beside the same program
- **THEN** the installation is refused with the name of the first tool, and both the folder and the record of the first tool stay as they were

#### Scenario: Different DLL names
- **WHEN** two tools that can be together are installed with different DLL names and are removed in any order
- **THEN** each removal takes only the files of its own tool, and the folder is byte-identical to its first state after the last one

#### Scenario: OptiScaler and MFG Unlocker together
- **WHEN** OptiScaler is installed as `dxgi.dll` and the user installs MFG Unlocker as `version.dll` in the same game
- **THEN** the installation goes on, and the game shows both tools

### Requirement: MFG Unlocker in its standalone form
The application SHALL offer MFG Unlocker on Windows and for Windows games on Linux, as one library beside a 64-bit program. It SHALL say that the tool is experimental, is for games with DLSS Frame Generation and is not for online games. It SHALL NOT place the files for games without DLSS.

#### Scenario: Install with the default name
- **WHEN** the user installs MFG Unlocker in a 64-bit game without anti-cheat
- **THEN** only `version.dll` is added beside the chosen program, from a package whose SHA-256 is the published one

#### Scenario: A 32-bit program
- **WHEN** the chosen program is a 32-bit one
- **THEN** the installation is refused with that reason, and no file changes

#### Scenario: Packages of the first versions
- **WHEN** the release list has packages with another name, such as `RTXMFG-v1.4.2.zip`
- **THEN** those versions are not offered

#### Scenario: Removal after the game ran
- **WHEN** the game made the folder `MFG-Unlocker` with settings and logs, and the user removes the tool
- **THEN** the library goes, the folder with the settings stays, and the window said so before

### Requirement: Tools can need variables on Linux
On Linux, the application SHALL start a DRM-free game with the libraries and variables that all its installed tools need, and a variable that the user set SHALL win. For a game that a store starts, the launch options to copy SHALL have what the installed tools and the selected one need. A tool that needs nothing SHALL add nothing.

#### Scenario: MFG Unlocker in a DRM-free game
- **WHEN** MFG Unlocker is installed as `version.dll` in a DRM-free Windows game and the user starts it
- **THEN** the game starts with `version=n,b` in `WINEDLLOVERRIDES` and with `PROTON_NVIDIA_NVCUDA=1`

#### Scenario: MFG Unlocker in a store game
- **WHEN** MFG Unlocker is installed as `version.dll` in a Steam game and its card is open
- **THEN** the window shows `PROTON_NVIDIA_NVCUDA=1 WINEDLLOVERRIDES="version=n,b" %command%` with a button that copies it

#### Scenario: A name that Proton takes itself
- **WHEN** MFG Unlocker is installed as `dxgi.dll` in a Steam game and its card is open
- **THEN** the window shows `PROTON_NVIDIA_NVCUDA=1 %command%`

#### Scenario: The user set the variable
- **WHEN** the variables of a DRM-free game have `PROTON_NVIDIA_NVCUDA=0`
- **THEN** the game starts with the value of the user

### Requirement: A library that was removed at once
After an installation places its files, the application SHALL check that the main library is there and equal to the one of the package. If it is not, the application SHALL give the folder back as it was and SHALL say that security software may have blocked the file. It SHALL NOT tell the user to turn protection off.

#### Scenario: Security software takes the file
- **WHEN** the main library is gone when the installation checks it
- **THEN** no part of the tool stays, files of the game are back, and the window shows the reason
