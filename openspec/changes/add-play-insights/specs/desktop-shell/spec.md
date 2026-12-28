# Spec Delta

## ADDED Requirements

### Requirement: Open Insights from the shell
The app menu SHALL hold Insights after Your year, and the command palette SHALL have an action with the same name. Both SHALL be there for a user who is signed in and for a guest.

#### Scenario: From the menu
- **WHEN** the user chooses Insights in the app menu
- **THEN** the menu closes and the Insights page opens with its first part

#### Scenario: From the palette
- **WHEN** the user types "insights" in the palette and presses Enter on that action
- **THEN** the palette closes and the Insights page opens
