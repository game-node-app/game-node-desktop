# Spec Delta

## ADDED Requirements

### Requirement: Open the folder of the copies
The window for the saves of a game SHALL open the folder with the copies: the folder of the last copy of
this game or, when there is none, the backup folder of the settings.

#### Scenario: A game with copies
- **WHEN** the user presses Open folder in the save window of a game with copies
- **THEN** the folder that holds the last copy opens

#### Scenario: The destination changed
- **WHEN** the last copy is in a former backup folder and the user presses Open folder
- **THEN** the former folder opens, because the copy is there
