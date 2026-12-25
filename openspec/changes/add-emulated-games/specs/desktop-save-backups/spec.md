# Spec Delta

## ADDED Requirements

### Requirement: Saves of emulated games
On Windows an emulated game SHALL have save protection when the places for the saves of its emulator are known. Where the
emulator has a save file for each game, the backup SHALL belong to the game. Where several games share memory cards or a
folder, it SHALL belong to the emulator, and the dialog SHALL say so. Save states SHALL NOT be copied.

#### Scenario: Save file of one game
- **WHEN** a game played with RetroArch ends and its save file has the name of the game
- **THEN** only that save file is copied, in the history of that game

#### Scenario: Shared memory cards
- **WHEN** a PlayStation 2 game ends
- **THEN** the memory cards of PCSX2 are copied once, in a history that all its games show

#### Scenario: Places not known
- **WHEN** the user added the emulator with the form
- **THEN** save protection asks for the place of its saves before the first copy

#### Scenario: Linux
- **WHEN** the application runs on Linux
- **THEN** no save protection is offered for emulated games

### Requirement: Restore of shared saves
Before the restore of a backup that belongs to an emulator, the preview SHALL say that it replaces the saves of all games
of that emulator. The restore SHALL need that no game of the emulator runs and that the emulator is closed.

#### Scenario: Emulator is open
- **WHEN** the emulator is open without a game that GameNode knows, and the user confirms a restore
- **THEN** nothing is replaced, and the app asks the user to close the emulator

#### Scenario: Two games end
- **WHEN** two games of the same emulator end one shortly after the other
- **THEN** one backup of the shared saves is made after both ended
