# Spec Delta

## ADDED Requirements

### Requirement: A failed preference goes back alone
When saving a preference fails, or the system refuses to apply it, the application SHALL put back only that preference, on the screen and in the saved data, and SHALL keep every other setting changed since. If the user has already chosen another value for it, that value SHALL stay. After a failure, the start entry of Windows SHALL be written again to agree with the saved preference. Correcting a failure SHALL NOT start another correction.

#### Scenario: Windows refuses the start entry
- **WHEN** the user turns "Start with Windows" on, then turns the status bar off, and the start entry cannot be written
- **THEN** "Start with Windows" goes back to off with a message, and the status bar stays off
- **AND** both values are the same after a restart

#### Scenario: Another choice in the meantime
- **WHEN** the change to one language fails after the user chose a second language
- **THEN** the second language stays

#### Scenario: Only the saved data fails
- **WHEN** the start entry was written but the preference could not be saved
- **THEN** the preference goes back and the application writes the start entry again with the old value
