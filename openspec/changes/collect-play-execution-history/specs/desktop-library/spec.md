# Spec Delta

## ADDED Requirements

### Requirement: Detail pane shows the game's play history

For an installed entry with recorded plays, the detail pane SHALL show a history section with the
latest 20 plays, each with its date, duration and execution summary, plus a per-mode total over the
recorded history. It SHALL load through a local command when the entry is selected, SHALL show an
empty state when no play is recorded, and SHALL clear the previous account's history when the
account changes.

#### Scenario: Proton plays
- **WHEN** the selected game has plays recorded through Proton 11.0
- **THEN** each row shows the date, duration and `Proton 11.0`

#### Scenario: Native and Proton
- **WHEN** the history holds both native and Proton plays
- **THEN** the section shows a per-mode total such as `12 h 30 min native · 4 h Proton`

#### Scenario: No recorded play
- **WHEN** the selected game has never been recorded running
- **THEN** the section shows an empty state and no fabricated duration

#### Scenario: Account switches
- **WHEN** another account signs in while a game is selected
- **THEN** the section is cleared until that account's history loads
