# Spec Delta

## RENAMED Requirements

- FROM: `### Requirement: Per-game local save protection dialog`
- TO: `### Requirement: Per-game save protection dialog`

## MODIFIED Requirements

### Requirement: Context menus
Each entry SHALL have a context menu, opened by right-click or by the keyboard menu key, grouped
into play, GameNode, organisation, tools and danger sections. It SHALL hold only the actions that
apply to that entry. Install SHALL be left out for a store without an install address, and Uninstall
in the store for a game that is not installed or whose store has no uninstall address.

#### Scenario: The actions of one game
- **WHEN** the menu opens on a matched, installed Steam game
- **THEN** it offers Play, Open install folder, Uninstall in the store, Edit on GameNode or Add to
  GameNode, Change match, the favourite action, Add to collection, Game tools, Game diary, View
  achievements and Hide from library

#### Scenario: A DRM-free game
- **WHEN** the menu opens on a DRM-free game
- **THEN** it offers Play, Game tools, Game diary, Game settings, Locate executable, Remove from
  library, Save protection, Match or Change match and Add to GameNode, and no Install

#### Scenario: Save protection of a store game
- **WHEN** the menu opens on an installed game of a store on Windows
- **THEN** it also offers Save protection, and for a game that is not installed it does not

#### Scenario: Several games
- **WHEN** several games are selected
- **THEN** Play, Game tools and Change match are not offered, while Add to GameNode, Change status,
  favourites, Add to collection and Hide from library are

### Requirement: Per-game save protection dialog
Opening save protection for a DRM-free game, or for an installed store game on Windows, SHALL load its backup history and display the active save profile title, the exact save folders, files, and registry keys being backed up, and the backup destination folder. Snapshots SHALL display human-readable sizes and offer a restore preview showing the targets to be replaced before confirmation.

#### Scenario: View configured save protection and folders
- **WHEN** the user opens Save protection for a DRM-free game with a resolved save profile
- **THEN** the modal displays the profile name, the resolved save file or folder paths and registry keys to be backed up, the backup archive destination, and automatically loads existing backup snapshots

#### Scenario: Store game without a profile yet
- **WHEN** the user opens Save protection for a store game that has no save profile
- **THEN** the modal says that nothing is configured, and Back up now looks for the saves of the game first

#### Scenario: Preview and confirm restore
- **WHEN** the user selects a backup snapshot to restore
- **THEN** the modal shows the target paths and registry keys that will be replaced after creating a recovery backup, and offers Cancel and Confirm restore
