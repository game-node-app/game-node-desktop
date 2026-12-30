# desktop-game-tools Specification

## Purpose

Install, update and remove tools of others, today OptiScaler, in the folder of a Windows game, on Windows and on Linux. Releases come from fixed sources, the user is warned about anti-cheat, and removing a tool gives the game folder back as it was.

## Requirements

### Requirement: A built-in list of tools
The application SHALL keep a list of supported tools in its own code. One entry SHALL name the
tool's `id`, display name, license, source address, the repository of each channel, the archive
formats it accepts, and how it is placed in a game folder, so that the cache, the executable
resolution, the checks, the stop guard and the undo record are the same for every tool.

#### Scenario: OptiScaler at start
- **WHEN** the application starts
- **THEN** the list holds `optiscaler` with its GPL-3.0 license, its source address, the Stable and
  Nightly repositories, the way it is installed, and the proxy file names it accepts

#### Scenario: Another tool later
- **WHEN** another tool with the same way of installing is added to the list
- **THEN** it uses the same cache, resolver, checks, stop guard and undo record, with no table of its
  own in the database

### Requirement: Target executable and deployment directory resolution
Before installing or inspecting tools for any installed library entry (`steam:<id>`, `manual:<id>`, or other providers), the application SHALL resolve candidate Windows executables inside `install_dir` and select a preferred main executable using manual registration settings, Ludusavi launch hints, non-launcher role, 64-bit PE architecture, and path depth. When multiple candidates exist, the user SHALL be able to override the target executable.

#### Scenario: Unreal Engine game with root bootstrap and Shipping binary
- **WHEN** a game's `install_dir` contains both a root `Game.exe` launcher/bootstrap and `Game/Binaries/Win64/Game-Win64-Shipping.exe`
- **THEN** the resolver selects `Game/Binaries/Win64/Game-Win64-Shipping.exe` as the default target executable and lists both candidates so the user can override the choice if needed

#### Scenario: Target path escaping the game folder is rejected
- **WHEN** a candidate executable or its parent directory resolves through a symlink or junction outside the game's canonical `install_dir`
- **THEN** the target is rejected and no tool files are written outside `install_dir`

#### Scenario: Uninstalled games do not offer Game tools
- **WHEN** a store game is not installed on this PC (`installed` is false)
- **THEN** desktop details, desktop menus, and Big Picture Game Options SHALL NOT offer Game tools, and the engine SHALL reject `Tool.Open` for that game

### Requirement: Anti-cheat detection and explicit warning before install
Before installing any tool into a game, the application SHALL inspect the game's `install_dir` for EasyAntiCheat or BattlEye files/folders and check the bundled anti-cheat blocklist. When anti-cheat is detected, the UI SHALL display a prominent warning explaining the ban risk and SHALL require explicit user confirmation before proceeding with installation.

#### Scenario: Game folder contains EasyAntiCheat or BattlEye
- **WHEN** the user opens the Tools modal or clicks Install on a game whose folder contains `EasyAntiCheat` (`EasyAntiCheat_EOS.exe`, `EasyAntiCheat_x64.dll`) or `BattlEye` (`BEService.exe`, `BEClient_x64.dll`), or is on the blocklist
- **THEN** a prominent anti-cheat warning names the detected anti-cheat system and blocks installation until the user explicitly confirms the risk

#### Scenario: Clean single-player game folder
- **WHEN** a game has no anti-cheat markers in its folder and is not on the blocklist
- **THEN** installation proceeds without an anti-cheat warning dialog

### Requirement: Release channel fetching and content-addressed archive caching
The application SHALL fetch the Stable and Nightly releases over HTTPS only from the repositories
that the entry of the tool names, validating every redirect hop against trusted GitHub hosts over HTTPS
before fetching the next target. A release SHALL provide a valid published SHA-256 digest before its
archive is downloaded or deployed. A downloaded `.7z` or `.zip` archive SHALL be kept under
`<data_dir>/tools/cache/<tool_id>/<channel>/<version>/`, checked against its published SHA-256 digest,
and unpacked by the application itself (enforcing entry limits, actual unpacked byte limits, and rejecting
symlinks and Windows reparse points), so that it serves every game and works offline.

#### Scenario: Select Stable or Nightly version and cache archive
- **WHEN** the user selects `Stable` or `Nightly` for OptiScaler and installs version `v0.7.9`
- **THEN** the `.7z` release asset is downloaded over HTTPS from the declared GitHub repository (validating each redirect hop), verified against its published SHA-256 digest, cached on disk, and extracted without invoking external archive executables

#### Scenario: Install an already-cached version on a second game or offline
- **WHEN** a tool version's archive is already present in the local cache and matches the release's published SHA-256 digest
- **THEN** installing that version on another game uses the cached archive immediately without a network download

#### Scenario: Corrupted, mismatched, or unverified download is rejected
- **WHEN** a release has no published SHA-256 digest, a redirect points outside trusted GitHub HTTPS hosts, a downloaded archive fails SHA-256 verification, or it fails archive integrity checks
- **THEN** the partial/corrupt file is deleted (or no download is started), no files are written to the game folder, and a localized error is shown

### Requirement: No change while the game runs
Before it installs, updates, moves or removes a tool, the application SHALL list the processes and SHALL refuse the change when a program runs inside `install_dir`, or when the processes cannot be listed. A file of the game that has the name of the proxy DLL SHALL be copied before it is replaced, and SHALL come back when the tool is removed.

#### Scenario: Attempt to install or uninstall while game is running
- **WHEN** the user triggers tool install, update, or uninstall while the game is running
- **THEN** the action is refused with a reason stating that the game must be closed first, and no files in the game folder are modified

#### Scenario: The game has a file with the proxy name
- **WHEN** OptiScaler is installed as `dxgi.dll` in a folder that already has a `dxgi.dll`
- **THEN** the file of the game is copied first, and removing OptiScaler puts it back

### Requirement: Transactional installation and byte-identical uninstallation
Tool installation SHALL back up any overwritten files to `<data_dir>/private/tool-backups/<entry_key>/<tool_id>/` before deployment, place the tool's main DLL as the chosen proxy filename (`dxgi.dll` default, or wiki fallback) alongside `OptiScaler.ini` and support files (without scripts), and record SHA-256 digests in a `record.json` there before the first change, for byte-identical uninstall or rollback.

#### Scenario: Install then uninstall OptiScaler leaves game folder byte-identical
- **WHEN** OptiScaler is installed into a game folder (including when the game folder already had an existing `dxgi.dll` or `amd_fidelityfx_dx12.dll`) and is then uninstalled
- **THEN** every newly added OptiScaler file is removed, every pre-existing file is restored from backup with identical SHA-256 digests, and the game folder is byte-identical to its state before installation

#### Scenario: Rollback on mid-install failure
- **WHEN** extracting or writing a file fails partway through tool installation
- **THEN** all files written during that attempt are removed, any overwritten pre-existing files are restored from backup, and no partial installation record is committed

#### Scenario: The application stops during an installation
- **WHEN** the application ends before an installation is complete
- **THEN** the next start takes the half installation back with its record

### Requirement: Updating or switching tool versions preserves user configuration
When updating an installed tool, switching between `Stable` and `Nightly`, or changing its proxy DLL filename, the application SHALL remove obsolete files from the prior tool version while preserving user-modified configuration files (`OptiScaler.ini`) by default and retaining the original pre-tool game file backups for future uninstallation.

#### Scenario: Update OptiScaler version while keeping edited OptiScaler.ini
- **WHEN** the user has edited `OptiScaler.ini` after installing OptiScaler `v0.7.7` and updates to a newer `Stable` or `Nightly` version
- **THEN** the proxy DLL and bundled libraries are updated to the new release, obsolete files from `v0.7.7` are removed, the user's edited `OptiScaler.ini` is preserved, and the original pre-OptiScaler game file backups remain intact for future uninstallation

#### Scenario: Switch proxy DLL filename on an installed game
- **WHEN** OptiScaler is installed as `dxgi.dll` and the user switches the proxy filename to `winmm.dll`
- **THEN** `dxgi.dll` is removed (or any pre-existing original `dxgi.dll` is restored), any pre-existing `winmm.dll` is backed up, and OptiScaler's main binary is placed as `winmm.dll`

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

### Requirement: Cached versions are listed
The application SHALL list each cached tool archive with its tool, version, channel, size, whether its SHA-256 digest was verified, and whether any game uses it, together with the cache total. Clearing the cache SHALL keep its existing guarantees for installed tools and rollback backups.

#### Scenario: List the cache
- **WHEN** the cache holds OptiScaler 0.7.4 (installed in a game), 0.7.3 and a nightly
- **THEN** the list shows three versions with their sizes, marks 0.7.4 in use and the nightly as Nightly, and the total equals the sum

#### Scenario: Unverified archive
- **WHEN** a cached archive's release did not publish a digest
- **THEN** its entry does not claim SHA-256 verification

### Requirement: Verified means compared with the release

The application SHALL require a published SHA-256 digest from the release before downloading or deploying a tool
package, and SHALL show a cached tool package as verified only when its SHA-256 digest matched the digest that the
release published.

#### Scenario: Release without a digest

- **WHEN** the user tries to install a release that publishes no SHA-256 digest
- **THEN** installation is refused with a checksum error before downloading or modifying the game folder

#### Scenario: Release with a digest

- **WHEN** a downloaded package has the digest that its release published
- **THEN** the package is accepted and the list of the cache calls it verified

#### Scenario: Package of an earlier version

- **WHEN** a cached package has only a digest from an earlier version of the application
- **THEN** it is not called verified until it is compared with a published release digest
