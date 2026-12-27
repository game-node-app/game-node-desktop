# Spec Delta

## ADDED Requirements

### Requirement: Windows programs are programs on Linux
On Linux a file SHALL be a supported executable when it may be executed, or when it is a Windows program with the ending `.exe`, whatever its permissions. A file with that ending SHALL be a program only when its content is a Windows program. The application SHALL NOT change the permissions of the file.

#### Scenario: Program from an archive
- **WHEN** the user selects a `.exe` without the permission to execute
- **THEN** the entry is added and playable

#### Scenario: Not a program
- **WHEN** the user selects a text file named `game.exe`
- **THEN** no entry is created and the add flow explains the problem

### Requirement: Discovery finds Windows games on Linux
On Linux, watched folders SHALL find installations with Windows programs with the same evidence and filters as native ones. When an installation has a native and a Windows program for the game, discovery SHALL prefer the native one and keep the other as a choice.

#### Scenario: Windows installation
- **WHEN** a watched folder on Linux gets a recognised game that has only `.exe` programs
- **THEN** the game is added with its preferred program, and its installers and tools are not

#### Scenario: Both builds
- **WHEN** a recognised installation has a native program and a `.exe`
- **THEN** the native program is preferred, and Game settings can switch to the other
