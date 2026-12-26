# Spec Delta

## MODIFIED Requirements

### Requirement: Add with a status and collections
Add to GameNode SHALL open a dialog where the user picks one status (Playing, Finished, Planned, Dropped or Ongoing) and any of their own GameNode collections. Confirming SHALL create the entry, with the console of an emulated game or else with platform PC, through GameNode's existing collection-entry API. Cancelling SHALL send nothing.

#### Scenario: Add a game as Playing to a collection
- **WHEN** the user picks Playing and one of their collections and confirms
- **THEN** the game is in their GameNode library as Playing, on PC, in that collection
- **AND** the detail pane shows the new status

#### Scenario: Collection sets the status
- **WHEN** a selected collection has a default status
- **THEN** the dialog shows that status, as GameNode will apply it, before the user confirms

#### Scenario: Request fails
- **WHEN** GameNode refuses the create request
- **THEN** a localized error is shown, the dialog keeps the user's choices, and the user can retry

#### Scenario: Add offline
- **WHEN** the user confirms while GameNode cannot be reached
- **THEN** the game shows the chosen status, and the application says that the addition is saved on this computer and goes to GameNode later

#### Scenario: Add an emulated game
- **WHEN** the user adds a matched Super Nintendo game to GameNode
- **THEN** the new entry has the platform Super Nintendo and not PC

#### Scenario: Detected as an emulated game and as a PC game
- **WHEN** a PC entry and an emulated entry match the same game, and the user adds both at once
- **THEN** the new entry has both platforms
