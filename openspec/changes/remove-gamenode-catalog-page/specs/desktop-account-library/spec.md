# Spec Delta

## MODIFIED Requirements

### Requirement: Explicit editing of a detected game
The application SHALL offer Edit for a matched entry already in the GameNode library, filled with its
status and its collections. Confirming SHALL write those choices and keep the platforms and the
completion date as they were read. The GameNode library SHALL be read only to show the state of the
games that have a local entry; a game that exists only at GameNode SHALL NOT become an entry.

#### Scenario: Edit an existing detected game
- **WHEN** the user changes a detected game’s status and collections and confirms Edit
- **THEN** those choices are saved and the game remains editable
- **AND** its platforms and completion date are preserved according to the server’s status rules

#### Scenario: Edit save fails
- **WHEN** GameNode refuses an edit
- **THEN** the choices are retained for retry

#### Scenario: Edit offline
- **WHEN** the user confirms an edit while GameNode cannot be reached
- **THEN** the choices show at once and wait until they can be sent

#### Scenario: Existing collections cannot be loaded
- **WHEN** the dialog cannot load all existing collection choices
- **THEN** saving is disabled until the collections can be loaded

#### Scenario: Account-only games stay out of the library
- **WHEN** the account library contains a game that no local entry is matched to
- **THEN** it is not listed in the library
