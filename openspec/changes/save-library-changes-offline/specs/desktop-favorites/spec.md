# Spec Delta

## MODIFIED Requirements

### Requirement: Pending favorites retry
A favorite change that cannot be sent SHALL stay applied locally and SHALL be retried when sync is active again, when GameNode can be reached again, or at the next library sync. A game that is not in the GameNode library SHALL stay pending until the game is added, then sync without a further user action.

#### Scenario: Offline change
- **WHEN** the user favorites a game while GameNode is unreachable
- **THEN** the star stays filled locally and the change is retried later

#### Scenario: Sync turned on later
- **WHEN** the user turns sync on after favoriting games while it was off
- **THEN** the pending favorites are sent

#### Scenario: Game not in the GameNode library
- **WHEN** the user favorites a matched game that is not in their GameNode library
- **THEN** the star stays filled locally and the change is kept pending

#### Scenario: Game added later
- **WHEN** the user adds that game to their GameNode library
- **THEN** its pending favorite is sent without the user toggling it again
