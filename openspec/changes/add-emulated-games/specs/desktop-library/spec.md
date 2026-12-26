# Spec Delta

## MODIFIED Requirements

### Requirement: Play and Install actions
Play SHALL open the launch address of the store's manifest, or start the approved program of a
DRM-free game or of the record of a store game, or the emulator of an emulated game, without a shell. Install SHALL open the install address of the
manifest and SHALL be unavailable for a DRM-free or emulated entry. Both SHALL show progress until the system
takes the request, and a failure SHALL show a localized error.

#### Scenario: Play from the detail pane
- **WHEN** the user presses Play on a Steam game
- **THEN** Steam is asked to run that game and GameNode stays open

#### Scenario: Double-click or press Enter on a playable game in the library
- **WHEN** the user double-clicks a playable game tile in grid view or row in list view, or focuses it and presses Enter
- **THEN** that game is selected and launched immediately

#### Scenario: Double-click or press Enter on an unplayable game in the library
- **WHEN** the user double-clicks or presses Enter on a game whose Play action is unavailable (such as a running game or a DRM-free entry with a missing executable)
- **THEN** that game is selected and its detail pane opens showing why Play is unavailable

#### Scenario: Program named by a store
- **WHEN** the record of a store game names a program as its launch target
- **THEN** Play is unavailable until the user approves that program in the detail pane, and starts it
  after that

#### Scenario: Close the window after Play
- **WHEN** the user presses Play and then closes the GameNode window
- **THEN** the game keeps being tracked while GameNode runs in the background

#### Scenario: Unmatched manual game
- **WHEN** the user presses Play on an unmatched DRM-free game
- **THEN** its executable is started and no metadata dialog blocks play

#### Scenario: Executable fails to start
- **WHEN** Windows refuses to start the executable
- **THEN** launch progress clears with a localized error and no running state or backup is fabricated

#### Scenario: Emulated game
- **WHEN** the user presses Play on an emulated game whose emulator is available
- **THEN** the emulator starts with that game, without a question before the first start

## ADDED Requirements

### Requirement: The console is visible
An emulated game SHALL show its console in the list, on the card and in the details, and the search of the library SHALL
find it by the name of the console. The details SHALL also show the emulator that starts it and offer to change it.

#### Scenario: Same game on two consoles
- **WHEN** the library has the same title for Super Nintendo and for Game Boy Advance
- **THEN** the two entries can be told apart in the list and on the cards

#### Scenario: Find by console
- **WHEN** the user searches for `playstation 2`
- **THEN** the emulated PlayStation 2 games are found

#### Scenario: Open the folder
- **WHEN** the user chooses to open the folder of an emulated game
- **THEN** the folder of its file opens
