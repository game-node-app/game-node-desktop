# Spec Delta

## MODIFIED Requirements

### Requirement: Play and Install actions
Play SHALL open the launch address of the store's manifest, or start the approved program of a
DRM-free game or of the record of a store game, without a shell; on Linux a DRM-free game starts
through its Windows-game runner. Install SHALL open the install address of the manifest and SHALL be
unavailable for a DRM-free entry. Both SHALL show progress until the system takes the request or the
game starts, and a failure SHALL show a localized error.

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
- **THEN** on Windows its executable starts, or on Linux its Windows-game runtime prepares and starts it, and no metadata dialog blocks play

#### Scenario: First Play on Linux prepares the runner
- **WHEN** the user presses Play on a Linux manual game before its tools or runtime are installed
- **THEN** launch progress shows the preparation stages and the game starts only after the user confirms required downloads and the runner is ready

#### Scenario: Executable fails to start
- **WHEN** Windows refuses to start the executable, or on Linux the runner fails before the game starts
- **THEN** launch progress clears with a localized error and no running state or backup is fabricated
