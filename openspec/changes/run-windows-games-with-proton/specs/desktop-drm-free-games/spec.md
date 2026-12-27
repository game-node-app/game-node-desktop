# Spec Delta

## ADDED Requirements

### Requirement: The game settings have parts
The settings of a DRM-free game SHALL show first what every game has: title, cover, program, folder and arguments. The options of Proton and the ones that few games need SHALL each have a part of their own. When a value is refused, the part that has it SHALL come to the front.

#### Scenario: Native program
- **WHEN** the user opens the settings of a game that does not run with Proton
- **THEN** there is no part for Proton

#### Scenario: Refused variable
- **WHEN** the user saves a variable that cannot be used
- **THEN** the part with the variables is shown with the reason

#### Scenario: Missing version
- **WHEN** a game did not start because its Proton version is gone and the user opens its settings from the notice
- **THEN** the part of Proton is shown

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
