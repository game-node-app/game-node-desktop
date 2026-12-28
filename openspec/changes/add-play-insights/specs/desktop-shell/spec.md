# Spec Delta

## ADDED Requirements

### Requirement: Open Insights from the shell
The sidebar SHALL hold Insights directly below Home, also when it is narrow, and SHALL mark it while the page is open. The command palette SHALL have an action with the same name. Both SHALL be there for a user who is signed in and for a guest. The app menu SHALL NOT repeat it.

#### Scenario: From the sidebar
- **WHEN** the user chooses Insights in the sidebar
- **THEN** the Insights page opens with its first part, and the item is marked

#### Scenario: From the palette
- **WHEN** the user types "insights" in the palette and presses Enter on that action
- **THEN** the palette closes and the Insights page opens
