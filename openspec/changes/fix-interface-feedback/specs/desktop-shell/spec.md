# Spec Delta

## ADDED Requirements

### Requirement: The status bar does not depend on the view
The status bar SHALL name a running game also when a search, a filter, a collapsed group or the hidden
state of the game keeps its row out of the library. With several running games it SHALL name the one that
started last.

#### Scenario: A search hides the running game
- **WHEN** a game is running and the user searches for another one
- **THEN** the status bar still shows the title and the session time of the running game

### Requirement: The palette names the real action
For each game the command palette SHALL offer the action that the main button of this game has: Play,
Install or only Open. The present search, filters and groups of the library SHALL NOT change it.

#### Scenario: A game that the filter hides
- **WHEN** the library shows only installed games and the palette finds an owned game that is not
  installed, from a store that can install
- **THEN** the palette offers Install

#### Scenario: A store that cannot install
- **WHEN** the palette finds a game that is not installed, from a store without an install address
- **THEN** the palette offers Open

### Requirement: Success is told after the result
The application SHALL show a message of success for an action only after the action succeeded. A failed
action SHALL show only the failure. An action that cannot start now SHALL be disabled with its reason, or
answered with a message, and SHALL NOT be ignored in silence.

#### Scenario: Captures of two games
- **WHEN** captures of one game are being sent and the user opens the send window of another game
- **THEN** the window says that other captures are being sent, Send is disabled until they are done, and
  the picked captures stay

#### Scenario: The engine refuses to send captures
- **WHEN** captures cannot be sent because they are not available any more
- **THEN** a message says so and nothing is sent

#### Scenario: The tool cache is only partly cleared
- **WHEN** a file of the tool cache cannot be deleted
- **THEN** the message says that not everything was deleted, and no message of success appears
