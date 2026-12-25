# Spec Delta

## ADDED Requirements

### Requirement: The diary offers Play only when it works
The diary of a game SHALL offer Play under the same conditions as the detail pane. When Play is not
available, the button SHALL be disabled and the reason SHALL be near it.

#### Scenario: A game that is not installed
- **WHEN** the user opens the diary of a game that was uninstalled
- **THEN** Play is disabled, and the diary says that the game is not installed
