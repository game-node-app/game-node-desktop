# Spec Delta

## ADDED Requirements

### Requirement: Windows games on Linux are known by a mark
On Linux a DRM-free Windows game SHALL be running while a Windows program that GameNode started for it runs, whatever the path of its process. The preparation of Proton, its services and other programs in the prefix SHALL NOT count. The game SHALL still be known after GameNode restarts.

#### Scenario: Launcher starts the game
- **WHEN** the started program opens the real game and exits
- **THEN** the entry stays running until the game exits

#### Scenario: Two games with the same Proton
- **WHEN** two Windows games run with the same Proton version
- **THEN** each has its own session

#### Scenario: GameNode restarts during play
- **WHEN** GameNode is closed and opened while the game runs
- **THEN** the entry is running again

#### Scenario: A service stays
- **WHEN** the game exits and only services of Wine are left
- **THEN** the session ends

#### Scenario: Started elsewhere
- **WHEN** the user starts the same program with another launcher
- **THEN** no session starts for the DRM-free entry
