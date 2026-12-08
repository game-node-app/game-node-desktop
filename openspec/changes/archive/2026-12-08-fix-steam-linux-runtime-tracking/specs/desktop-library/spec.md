# Spec Delta

## ADDED Requirements

### Requirement: Running title names the game

The status bar, tray tooltip and notifications SHALL name a running game entry, never a Steam
runtime or Proton tool entry. When several games run, the existing deterministic order chooses
one; a tool entry SHALL never be selected while a game is running.

#### Scenario: A Proton game is running
- **WHEN** the status bar or tray shows the running game while Proton hosts it
- **THEN** the name is the game, not the Proton tool

#### Scenario: A native game is running
- **WHEN** a native game runs inside Steam Linux Runtime
- **THEN** the name is the game, not the runtime

#### Scenario: Two games are running
- **WHEN** two game entries are running at once
- **THEN** the existing deterministic first-entry order selects one game and never a tool
