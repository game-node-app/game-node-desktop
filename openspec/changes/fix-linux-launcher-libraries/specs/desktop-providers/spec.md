## ADDED Requirements

### Requirement: Heroic in more than one place

The Heroic provider SHALL read every folder of Heroic that its manifest names before it decides about a game. For a game in
more than one folder it SHALL give one record: an installed one before one that is only in a library, and one whose install
folder exists before one whose folder is missing. Between equal records the first folder SHALL win.

#### Scenario: Old files of the package next to the Flatpak

- **WHEN** a game is only in the old library of the package and is installed in the Flatpak
- **THEN** the game is shown as installed, with the folder of the Flatpak

#### Scenario: An old installation that was deleted

- **WHEN** both places say that a game is installed and only the folder of the Flatpak exists
- **THEN** the record has the folder of the Flatpak

#### Scenario: Two good installations

- **WHEN** both places have the game with an existing folder
- **THEN** the game comes once, with the folder of the first place

### Requirement: Excluded ids are no installed games

The application SHALL leave out each record of a scan whose id is in the `exclude_ids` of the store's manifest. An entry that
an earlier scan made for such an id SHALL NOT be shown as installed any more, and its sessions SHALL be kept.

#### Scenario: A scan with an excluded id

- **WHEN** a scan answers with an id that the manifest excludes
- **THEN** no entry is made for it, and the other games of the scan are shown

#### Scenario: An entry from before

- **WHEN** an entry exists for an id that a new version of the manifest excludes
- **THEN** after the next scan it is not in the installed games and cannot be running

### Requirement: Store launchers are no games of the package manager

The package manager provider SHALL exclude the packages of Steam, Heroic and Lutris, although their desktop entries have the
category Game.

#### Scenario: Steam from the package manager

- **WHEN** Steam is installed as a package of the distribution
- **THEN** Steam is not a game in the library, and its open window counts no play time
