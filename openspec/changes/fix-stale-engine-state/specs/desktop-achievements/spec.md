# Spec Delta

## ADDED Requirements

### Requirement: A refresh keeps the other waiting reads
Refreshing the achievements of a game SHALL ask for that game first and SHALL keep every other game that waits. A game selected after a refresh, also while a read is running or the store is not connected, SHALL move ahead of the background reads and SHALL NOT take the place of another waiting game.

#### Scenario: Refresh and select during a read
- **WHEN** a background read is running, the user refreshes one game and then selects another waiting game
- **THEN** both are asked for before the background games, and every other waiting game is still asked for
