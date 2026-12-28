# Spec Delta

## ADDED Requirements

### Requirement: The prefix of a game
On Linux a record MAY have the field `wine_prefix` with the full path of the Wine prefix of the game. The application SHALL use it only to find and restore saves and to see whether the prefix is in use. It SHALL ignore a value that is not a full path or not the folder of a prefix. Steam, Heroic and Lutris SHALL give it for games that run with Wine or Proton.

#### Scenario: Steam game with Proton
- **WHEN** Steam has a prefix for an installed Windows game, also in a library on another disk
- **THEN** the record names the `pfx` folder of that game

#### Scenario: Game never started
- **WHEN** the prefix does not exist yet
- **THEN** the record has no `wine_prefix`, and a later scan adds it

#### Scenario: Native game
- **WHEN** a Linux game runs without Wine
- **THEN** its record has no `wine_prefix`
