# Spec Delta

## ADDED Requirements

### Requirement: Place of saves that did not exist yet
A rule can be made before the game writes its first save. The application SHALL then take the places of the saves from the first copy that has files, and show them.

#### Scenario: First save after the rule was made
- **WHEN** the application found no save files for a game, and a later copy has files
- **THEN** the window of the saves shows where they are, and no longer says that no place is known

### Requirement: Saves in the prefix of a store game
On Linux the application SHALL look for the saves of a store game in the prefix that its store names and in its folder. It SHALL NOT copy or restore them while a program uses that prefix, and SHALL refuse when it cannot know this.

#### Scenario: Steam game with Proton
- **WHEN** a Steam game with Proton writes its saves in the Documents folder of its prefix and ends
- **THEN** a copy has these saves

#### Scenario: Game is still open
- **WHEN** a program still runs in the prefix
- **THEN** nothing is copied or restored, and the reason is shown

### Requirement: Saves on removable disks
On Linux the application SHALL accept save places below `/run/media/<user>/<disk>`. Other places below `/run` SHALL stay refused, and each other rule for safe places SHALL still apply.

#### Scenario: SD card of a Steam Deck
- **WHEN** a game and its prefix are in a Steam library on an SD card
- **THEN** its saves are copied and restored

#### Scenario: Other place below run
- **WHEN** a rule names `/run/user/1000`
- **THEN** it is refused

### Requirement: File names of saves on Linux
On Linux the application SHALL copy and restore saves with `:` or control characters in their names. It SHALL show control characters in a visible form. On Windows, and in rules that are not full Linux paths, such names SHALL stay refused. Each other rule for safe places SHALL still apply.

#### Scenario: Colon in a name
- **WHEN** a Linux game has the save `slot: 1.sav`
- **THEN** the game is copied, and a restore brings the file back

#### Scenario: Hidden stream on Windows
- **WHEN** a rule or a restore target names `C:/Users/ana/Game/a.sav:x`
- **THEN** it is refused

#### Scenario: Name that Windows does not allow
- **WHEN** a cloud version from Linux with such a name is restored on Windows
- **THEN** the restore is refused with the reason, and nothing is written

### Requirement: Copies are checked before a restore
Before a restore the application SHALL check the selected copy and SHALL write nothing when a file of it is missing or a compressed copy is damaged. New copies SHALL be compressed. Copies in the older folder form SHALL stay readable and restorable beside new ones.

#### Scenario: Missing file in a copy
- **WHEN** a file of the selected copy is missing
- **THEN** the present saves are unchanged and the copy is shown as damaged

#### Scenario: Copies from before the update
- **WHEN** a game has copies from an older version of the application
- **THEN** the history lists them, and a restore of one works

### Requirement: A damaged history is not overwritten
When the record of a game's copies cannot be read, the application SHALL make no new copy there, SHALL leave each file in place, and SHALL offer to open the folder and to start a new history beside it.

#### Scenario: Unreadable record
- **WHEN** the record is damaged and a session ends
- **THEN** no copy is deleted, and the game shows the problem and both actions

## MODIFIED Requirements

### Requirement: Local save protection has independent controls
Automatic local backup SHALL default to enabled for supported, unambiguous profiles and SHALL be explained in game details. Settings SHALL expose the local backup destination and global automatic-backup control, with a per-game override. These controls SHALL be independent of Sync with GameNode and of a cloud for saves. The default destination SHALL be under GameNode's local application-data folder.

#### Scenario: Sync disabled
- **WHEN** Sync with GameNode is off and a supported game exits
- **THEN** automatic local backup can still run, and save data leaves the computer only when the user connected a cloud

#### Scenario: Backup disabled
- **WHEN** the user disables automatic backup globally or for one game
- **THEN** no new automatic job is run for affected games and existing backups remain available

### Requirement: Backup jobs are durable and report accurate outcomes
Backup work SHALL be serialized, cancellable and bounded, with retries for transient failures. A restart SHALL reconcile interrupted jobs and on-disk history without claiming success or creating duplicate snapshots for completed work. The UI SHALL show queued, running, unchanged, successful, partial and failed outcomes. A timeout, malformed output or per-file failure SHALL not be reported as full success.

#### Scenario: Disk full
- **WHEN** backup fails because its destination is full or unavailable
- **THEN** the previous usable history remains available and the UI offers retry after the problem is fixed

#### Scenario: Application interrupted
- **WHEN** GameNode stops during a backup and restarts
- **THEN** it reconciles that job with stored backups and retries only once the game is known to be stopped

#### Scenario: Game opened during a copy
- **WHEN** the game starts while its saves are copied
- **THEN** the version is marked as made while the game was open, the job is not successful, and a new copy follows after the game ends

### Requirement: Backup scope is local and specific
Backup and restore SHALL use only the selected installation's save profile and destination, including applicable Windows registry save data. They SHALL never request all games implicitly, use the cloud function of the backup program, alter a standalone Ludusavi configuration, or derive executable commands from manifest content. The destination SHALL not overlap live save sources or watched game installations. Copies SHALL leave the computer only as `desktop-cloud-saves` describes.

#### Scenario: Registry saves
- **WHEN** a selected profile includes a Windows registry save key
- **THEN** its data is included in backup and explicit restore without a manual export

#### Scenario: Unsafe destination
- **WHEN** a chosen backup destination overlaps a protected save source or installation
- **THEN** it is refused with a localized explanation before copying data

#### Scenario: No cloud connected
- **WHEN** the user did not connect a cloud
- **THEN** no save data leaves the computer

### Requirement: Restore after the prefix changed
When a backup comes from another prefix than the present one of the game, the application SHALL restore its files into the present prefix, show these targets first, and leave the registry files of the present prefix unchanged. When the present prefix does not exist, it SHALL refuse and write nothing.

#### Scenario: Another prefix
- **WHEN** the user changes the prefix folder and then restores an older backup
- **THEN** the files are in the new prefix, the old prefix is unchanged, and the preview said so

#### Scenario: Same prefix
- **WHEN** the prefix is the one of the backup
- **THEN** the restore also brings back the registry saves of the backup

#### Scenario: Present prefix is missing
- **WHEN** the present prefix does not exist
- **THEN** no file is written, and the application asks the user to start the game once
