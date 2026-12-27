# desktop-save-backups Specification

## Purpose

Protect the progress of DRM-free games, emulated games, and installed store games on Windows and Linux, with automatic versioned backups and explicit, recoverable restores, using maintained save-location metadata without requiring a separate application setup.

## Requirements

### Requirement: Backup support works after installation
The Windows and Linux packages SHALL each include a pinned compatible Ludusavi backup engine and baseline save manifest. Supported backup operations SHALL work offline without a separate Ludusavi installation. Missing or unusable backup components SHALL disable backup actions with a recoverable explanation while leaving play and tracking available.

#### Scenario: First use offline
- **WHEN** the packaged application is installed without internet access and a known game is added
- **THEN** its bundled save metadata and backup engine can be used without downloading executable code

#### Scenario: Engine failure
- **WHEN** the helper is missing, incompatible or cannot start
- **THEN** save protection shows an actionable error and the game remains launchable

### Requirement: Save manifests update without losing usable data
Save metadata updates SHALL use a fixed HTTPS source, validate before activation, and retain the last usable snapshot on failure. Updates SHALL run outside launch and backup critical paths. Cached metadata SHALL remain usable offline and a failed update SHALL not clear user save-profile choices.

#### Scenario: Invalid update
- **WHEN** a manifest update is malformed or cannot be downloaded
- **THEN** the previous valid manifest remains active and existing backup support is preserved

### Requirement: Save identity is independent of catalog matching
Each installation SHALL have a save profile distinct from its GameNode match. A unique strong manifest identity SHALL enable a supported profile automatically; ambiguity SHALL require user selection. The UI SHALL distinguish supported, needs selection, unsupported and no saves found. A GameNode rematch SHALL not silently retarget existing save protection or history.

#### Scenario: Catalog unavailable
- **WHEN** the manifest confidently identifies an added game while GameNode cannot be reached
- **THEN** local save protection works independently of catalog matching

#### Scenario: Correct the GameNode match
- **WHEN** the user changes an entry's GameNode game
- **THEN** its existing save profile and backup history stay unchanged and any alternative save profile requires a separate choice

#### Scenario: Multiple editions
- **WHEN** several manifest profiles plausibly describe an installation
- **THEN** automatic backup waits for profile selection and the UI presents the alternatives

### Requirement: Saves of store games
On Windows and Linux an installed game of any store SHALL have the same save protection as a DRM-free game. Its save profile SHALL be found in the save list by the store id, when the manifest of the store names its `save_list`, or by its title. The application SHALL look for it after the first play session of at least one minute, or when the user asks for a backup.

#### Scenario: First session of a store game
- **WHEN** an installed store game without a save profile exits after 40 minutes, and the save list knows it
- **THEN** its profile is set, and a backup is made when automatic backup is on

#### Scenario: Back up now
- **WHEN** the user chooses Back up now for a store game without a profile
- **THEN** the application looks for its saves first, and asks for a save location when the list does not know the game

#### Scenario: Not installed
- **WHEN** a store game is not installed on this PC
- **THEN** no save protection is offered for it

#### Scenario: Linux
- **WHEN** the application runs on Linux with the bundled Ludusavi binary
- **THEN** DRM-free, store, and emulator save protection works offline using Linux paths

### Requirement: Save locations can be corrected
The application SHALL let the user change or disable a save profile and configure explicit save files or folders when manifest support is absent or incorrect. Such changes SHALL preview the affected locations, invalidate pending jobs using old locations, and preserve previous backups under their original profile identity.

#### Scenario: Unsupported game
- **WHEN** a game has no manifest entry and the user selects its save folder
- **THEN** the application can protect that folder without requiring a GameNode match or edits to YAML

### Requirement: Local save protection has independent controls
Automatic local backup SHALL default to enabled for supported, unambiguous profiles and SHALL be explained in game details. Settings SHALL expose the local backup destination and global automatic-backup control, with a per-game override. These controls SHALL be independent of Sync with GameNode. The default destination SHALL be under GameNode's local application-data folder.

#### Scenario: Sync disabled
- **WHEN** Sync with GameNode is off and a supported game exits
- **THEN** automatic local backup can still run and no save data is uploaded

#### Scenario: Backup disabled
- **WHEN** the user disables automatic backup globally or for one game
- **THEN** no new automatic job is run for affected games and existing backups remain available

### Requirement: Real game exits trigger automatic backup
After an observed game with a save profile finishes, the application SHALL schedule one backup after a short settling interval and recheck that it is stopped. External launches SHALL receive the same protection. Checkpoints, session splitting, source changes, sign-out and application shutdown SHALL not masquerade as game exits. Failed or unobserved game starts SHALL not trigger backup.

#### Scenario: Desktop shortcut launch
- **WHEN** a game started from a desktop shortcut or from its store is observed running and then exits
- **THEN** a backup is scheduled even if the GameNode window was never shown

#### Scenario: Immediate restart
- **WHEN** the game restarts before its queued backup begins
- **THEN** that backup is deferred until the next stable stopped state

#### Scenario: Session split
- **WHEN** a running game's playtime session is split at 24 hours
- **THEN** no backup starts while the game remains running

### Requirement: Backup jobs are durable and report accurate outcomes
Backup work SHALL be serialized, cancellable and bounded, with retries for transient failures. A restart SHALL reconcile interrupted jobs and on-disk history without claiming success or creating duplicate snapshots for completed work. The UI SHALL show queued, running, unchanged, successful, partial and failed outcomes. A timeout, malformed output or per-file failure SHALL not be reported as full success.

#### Scenario: Disk full
- **WHEN** backup fails because its destination is full or unavailable
- **THEN** the previous usable history remains available and the UI offers retry after the problem is fixed

#### Scenario: Application interrupted
- **WHEN** GameNode stops during a backup and restarts
- **THEN** it reconciles that job with stored backups and retries only once the game is known to be stopped

### Requirement: Backups retain useful version history
The application SHALL offer Backup now when stopped and a history with timestamps, result and size. It SHALL retain a user-chosen number of successful changed snapshots per installation/profile (5, 10, 20 or 50; ten by default), avoid new versions for unchanged data, and keep histories separate for distinct installations. Failed backups SHALL not cause retention pruning of usable snapshots. Removing an entry SHALL not delete its archives.

#### Scenario: Unchanged save
- **WHEN** Backup now runs and the protected data has not changed
- **THEN** history reports unchanged without adding a redundant version

#### Scenario: Successful eleventh version
- **WHEN** an eleventh changed automatic backup succeeds with the default retention
- **THEN** the newest ten ordinary successful versions remain, with protected recovery snapshots retained separately

#### Scenario: Lower the retention
- **WHEN** the user changes retention from 20 to 5 for a game with twelve ordinary versions
- **THEN** nothing is deleted immediately, and the next successful changed backup keeps the newest five ordinary versions and every recovery snapshot

#### Scenario: Retention is per game
- **WHEN** the user sets retention to 50 for one game
- **THEN** other games keep their own retention

### Requirement: Restore is explicit and recoverable
Restore SHALL require the user to select a backup, preview its target files and registry keys, and confirm replacement. It SHALL require the game to be stopped, create and verify a recovery backup of existing affected data, and abort if that recovery step fails. Automatic restore SHALL not occur on launch. Restore SHALL preserve unrelated files and report partial failures accurately.

#### Scenario: Restore an older save
- **WHEN** the user selects a historical snapshot and confirms its preview while the game is stopped
- **THEN** the current affected saves are backed up before replacement and the recovery snapshot remains available

#### Scenario: Recovery backup fails
- **WHEN** current saves cannot be preserved before restore
- **THEN** restore does not begin and existing saves are left untouched

#### Scenario: Game starts during restore preparation
- **WHEN** the game becomes running before the restore write begins
- **THEN** restore is cancelled without replacing saves

### Requirement: Backup scope is local and specific
Backup and restore SHALL use only the selected installation's save profile and destination, including applicable Windows registry save data. They SHALL never request all games implicitly, enable cloud synchronization, alter a standalone Ludusavi configuration, or derive executable commands from manifest content. Manifest file rules SHALL be filtered to reject path traversal (`..`), UNC paths, dangerous system roots, broad wildcards, known sensitive user directories (such as SSH/GPG/cloud credentials, browser profiles, and GameNode's own data directory), and manifest Windows registry rules SHALL be restricted to safe game subtrees under `HKEY_CURRENT_USER\Software\...` (blocking sensitive OS keys such as `Run`, `RunOnce`, `Classes`, `Environment`, `Policies`, `Winlogon`, and `Explorer\Shell Folders`). The destination SHALL not overlap live save sources or watched game installations.

#### Scenario: Registry saves
- **WHEN** a selected profile includes a Windows registry save key
- **THEN** its data is included in backup and explicit restore without a manual export

#### Scenario: Unsafe destination
- **WHEN** a chosen backup destination overlaps a protected save source or installation
- **THEN** it is refused with a localized explanation before copying data

### Requirement: Local manifests are not implicit authority
A manifest found inside a game folder SHALL not be executed or automatically trusted to change backup/restore scope. Locally supplied save definitions SHALL require explicit location review before activation. Unknown manifest fields SHALL not break otherwise valid supported entries.

#### Scenario: Unexpected secondary manifest
- **WHEN** discovery finds `.ludusavi.yaml` inside a game installation
- **THEN** it cannot silently expand the selected save profile's backup or restore locations

### Requirement: Each backup version says why it exists
Each version in a game's backup history SHALL show when it was made and why: after a play session with that session's length, manual (Backup now), or recovery (made before a restore). A version whose origin the application did not record SHALL show only its time and size.

#### Scenario: After a play session
- **WHEN** an automatic backup runs after a 42-minute session and succeeds
- **THEN** its history row reads After a play session · 42 min with its time and size

#### Scenario: Recovery backup
- **WHEN** a restore creates a recovery backup of the current saves
- **THEN** that version is listed as Recovery backup with a distinct icon

#### Scenario: Unknown origin
- **WHEN** the history lists a version created before this information was recorded
- **THEN** the row shows its time and size and no reason

### Requirement: Backup history shows the space it uses
The save protection dialog SHALL show the total size of the game's listed backup versions, recovery snapshots included, and update it after each backup, restore or pruning.

#### Scenario: Space used
- **WHEN** a game's history lists twelve versions totalling 84 MB
- **THEN** the dialog shows 84 MB used in 12 copies

### Requirement: Default retention for new games
Settings SHALL set the default number of ordinary versions kept per game (5, 10, 20 or 50; ten by default). Games without their own retention choice SHALL use the default; a game's own choice SHALL take precedence. Lowering the default SHALL NOT delete anything immediately; pruning SHALL happen at each game's next successful changed backup.

#### Scenario: Change the default
- **WHEN** the user sets the default to 20 and one game has its own retention of 5
- **THEN** other games keep up to 20 versions after their next backup, and that game keeps 5

#### Scenario: Lower the default
- **WHEN** the default changes from 20 to 5 for a game with twelve versions and no own choice
- **THEN** nothing is deleted until that game's next successful changed backup, which keeps the newest five

### Requirement: Backup space used per game
The application SHALL report the total space used by local backups and, per game with backups, its space and number of versions, recovery snapshots included. Computing it SHALL run off the UI thread and SHALL refresh after backups, restores and pruning.

#### Scenario: Space after a backup
- **WHEN** a 40 MB version is added for a game
- **THEN** that game's space and version count and the total increase accordingly

#### Scenario: Removed game
- **WHEN** a game is removed but its archives remain
- **THEN** its backups still count toward the total and appear under the game's last known title

### Requirement: Open the folder of the copies
The window for the saves of a game SHALL open the folder with the copies: the folder of the last copy of
this game or, when there is none, the backup folder of the settings.

#### Scenario: A game with copies
- **WHEN** the user presses Open folder in the save window of a game with copies
- **THEN** the folder that holds the last copy opens

#### Scenario: The destination changed
- **WHEN** the last copy is in a former backup folder and the user presses Open folder
- **THEN** the former folder opens, because the copy is there
