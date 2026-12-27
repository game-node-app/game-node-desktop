# Spec Delta

## ADDED Requirements

### Requirement: Saves inside a prefix
For a DRM-free Windows game on Linux, the application SHALL look for saves in the prefix of that game and in its folder, and SHALL NOT look in the prefix of another game. Saves in the registry of Windows SHALL be in the backup when the profile names them.

#### Scenario: Saves in the user folder of Windows
- **WHEN** a game with a known profile writes its saves below `drive_c/users` of its prefix
- **THEN** a backup has these files and a restore puts them back

#### Scenario: Prefix does not exist yet
- **WHEN** the game never started
- **THEN** the search for saves ends without an error and is done again after play

### Requirement: No copy while the prefix is in use
A backup or a restore of a DRM-free Windows game on Linux SHALL NOT run while a program that GameNode started runs in its prefix. When this cannot be known, it SHALL be refused.

#### Scenario: Game is open
- **WHEN** the user asks for a backup while the game runs
- **THEN** nothing is copied and the reason is shown

#### Scenario: Configuration tool is open
- **WHEN** a restore is confirmed while `winecfg` runs in the prefix
- **THEN** nothing is written and the reason is shown

### Requirement: Restore after the prefix changed
When the prefix of a game is not the one of a backup, the application SHALL refuse the restore, name the folder of the backup and write nothing.

#### Scenario: Another prefix
- **WHEN** the user changes the prefix folder and then asks to restore an older backup
- **THEN** no file is written, and the window names the prefix that the backup belongs to

### Requirement: A save folder that the user chose
For a DRM-free game the user SHALL be able to choose the folder of the saves, also when no profile is known for the game. The backup SHALL have every file in that folder and in its subfolders.

#### Scenario: Game without a known profile
- **WHEN** no profile fits a DRM-free game and the user chooses its save folder
- **THEN** the application can back up that folder and restore it

#### Scenario: Files directly in the folder
- **WHEN** the chosen folder has files directly in it and in a subfolder
- **THEN** a backup has both

#### Scenario: Rule of an emulator or of an older profile
- **WHEN** a save rule names everything below a folder (`folder/**`)
- **THEN** a backup also has the files directly in that folder

#### Scenario: No save folder is known
- **WHEN** the user opens the saves window of a game without a known save folder
- **THEN** the window says so and offers to choose the folder, and does not show the protection as active

### Requirement: Copies are shown without opening the saves window
The page of a DRM-free game and the diary of a game SHALL show the save copies that exist, also after a restart of the application.

#### Scenario: After a restart
- **WHEN** the application starts and the user selects a game that has three copies
- **THEN** its page says three copies, without the saves window

### Requirement: Manifest file rules stay in safe places
Manifest file rules SHALL be filtered to reject path traversal (`..`), UNC paths, dangerous system roots, broad wildcards and known sensitive user directories (such as SSH/GPG/cloud credentials, browser profiles, and GameNode's own data directory). The one exception to the data directory SHALL be the prefix that the application made for the selected Windows game on Linux, and every other check SHALL apply below that prefix.

#### Scenario: Rule for a sensitive folder
- **WHEN** a manifest names a folder of credentials or a path with `..`
- **THEN** the rule is refused and nothing there is copied

#### Scenario: Prefix in the data directory
- **WHEN** a Windows game on Linux keeps its saves in the prefix that the application gave it
- **THEN** its backup has them, and a rule that names the prefix of another game or another part of the data directory is refused

### Requirement: Save rules stay in the prefix of the game
Paths of saves SHALL be compared without links. A rule or a chosen folder that has the whole prefix of the game, or its links to other drives (`dosdevices`), SHALL be refused, because the backup program follows links. The place of a prefix that the user chose SHALL NOT be checked for sensitive names; the names below it SHALL be.

#### Scenario: Data directory behind a link
- **WHEN** the data directory is a link to a folder on another drive
- **THEN** the saves in the prefix of the game are copied and restored, and the rest of the data directory stays closed

#### Scenario: The whole prefix as the save folder
- **WHEN** the user chooses the prefix of the game, or a folder that contains it, as the save folder
- **THEN** the application refuses it and asks for the folder of the saves in the prefix

### Requirement: Manifest registry rules stay with the game
Manifest Windows registry rules SHALL be restricted to safe game subtrees under `HKEY_CURRENT_USER\Software\...`, and SHALL NOT name sensitive OS keys such as `Run`, `RunOnce`, `Classes`, `Environment`, `Policies`, `Winlogon` and `Explorer\Shell Folders`.

#### Scenario: Rule for a key of the system
- **WHEN** a manifest names the `Run` key or a key outside `HKEY_CURRENT_USER\Software`
- **THEN** the rule is refused and the key is not copied

## MODIFIED Requirements

### Requirement: Backup scope is local and specific
Backup and restore SHALL use only the selected installation's save profile and destination, including applicable Windows registry save data. They SHALL never request all games implicitly, enable cloud synchronization, alter a standalone Ludusavi configuration, or derive executable commands from manifest content. The destination SHALL not overlap live save sources or watched game installations.

#### Scenario: Registry saves
- **WHEN** a selected profile includes a Windows registry save key
- **THEN** its data is included in backup and explicit restore without a manual export

#### Scenario: Unsafe destination
- **WHEN** a chosen backup destination overlaps a protected save source or installation
- **THEN** it is refused with a localized explanation before copying data
