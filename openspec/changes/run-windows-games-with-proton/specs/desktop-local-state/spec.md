# Spec Delta

## ADDED Requirements

### Requirement: Persist Proton choices
Local storage SHALL keep the default Proton version, the folders that the user added, and for each DRM-free game its version, prefix, environment variables and options. They SHALL belong to the user of the computer, not to a GameNode account, and SHALL stay when the game is removed from the library.

#### Scenario: Restart
- **WHEN** the user sets options and variables for a game and restarts
- **THEN** all of them are back, with the variables in the same order

#### Scenario: Database from an older version
- **WHEN** the application opens a database without these tables
- **THEN** every present registration is kept and has the default options
