# Spec Delta

## ADDED Requirements

### Requirement: Open the prefix of a game
On Linux, the details, the actions menu and the context menu of a game SHALL offer to open the folder
of its Wine or Proton prefix. This SHALL apply to a DRM-free Windows game and to a store game whose
plugin reports a prefix. A game without a prefix SHALL NOT have this action. The application SHALL
create the folder for a DRM-free game that has none yet, and SHALL NOT create the prefix of a store.

#### Scenario: DRM-free Windows game
- **WHEN** the user opens the prefix of a DRM-free Windows game from its details or a menu
- **THEN** the file manager shows the prefix that the game uses, also when the user chose another folder

#### Scenario: Store game
- **WHEN** a store plugin reports the prefix of a game and the user opens it
- **THEN** the file manager shows that prefix

#### Scenario: Prefix of a store is gone
- **WHEN** the reported folder does not exist any more or has no `drive_c`
- **THEN** nothing opens and no folder is created

#### Scenario: No prefix
- **WHEN** the game is a native program, has no known prefix, or the application runs on Windows
- **THEN** neither the details nor the menus offer the action
