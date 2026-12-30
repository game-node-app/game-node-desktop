# Spec Delta

## Purpose

Run DRM-free Windows games on Linux with Proton from GameNode, with a Proton version, a prefix and options that the user controls, without a need for Steam or another launcher.

## ADDED Requirements

### Requirement: Play starts a Windows program with Proton
On Linux, Play on a DRM-free entry whose executable is a Windows program SHALL start it with Proton, in its working directory and with its arguments. It SHALL work without Steam. A native program SHALL start as before. On Windows, nothing SHALL change.

#### Scenario: Play a Windows game
- **WHEN** the user chooses Play on a DRM-free entry for `/games/Celeste/Celeste.exe` on Linux
- **THEN** the program starts with Proton, in the working directory of the entry and with its arguments

#### Scenario: Steam is not installed
- **WHEN** Steam is not on the computer and the user chooses Play
- **THEN** the game starts with Proton

#### Scenario: Native program
- **WHEN** the executable of the entry is a native Linux program
- **THEN** it starts directly and no prefix is created

#### Scenario: GameNode quits during play
- **WHEN** the user quits GameNode while the game runs
- **THEN** the game goes on

### Requirement: The Proton version is chosen by the user
The application SHALL list the Proton versions on this computer and let the user choose a default and a different one for each game. A folder SHALL be a version only when it has the files of one. Without a choice, the version SHALL be Automatic, which gets a current Proton when none is there.

#### Scenario: Default version
- **WHEN** the user chooses GE-Proton11-20 as the default and a game has no version of its own
- **THEN** the game starts with GE-Proton11-20

#### Scenario: Version of one game
- **WHEN** a game has its own version and the default changes
- **THEN** the game keeps its own version

#### Scenario: Add a folder
- **WHEN** the user adds a folder that holds Proton versions
- **THEN** its versions are listed, and a folder without any is refused with an explanation

### Requirement: A missing version is never replaced silently
When the chosen Proton version is no longer on the computer, the application SHALL NOT start the game with another one. It SHALL say which version is missing and offer to choose another.

#### Scenario: Version was deleted
- **WHEN** the user chooses Play and the folder of the chosen version is gone
- **THEN** nothing starts, and a notice names the version and opens the settings of the game

### Requirement: Each game has its own prefix
Each Windows game SHALL have its own prefix unless the user chooses a folder for it. The prefix SHALL keep its place when the title, the executable or the match changes. The user SHALL be able to open its folder.

#### Scenario: First start
- **WHEN** a game without a chosen folder starts for the first time
- **THEN** a prefix is created for it, and no other game uses it

#### Scenario: Existing prefix
- **WHEN** the user chooses a folder that is already a prefix
- **THEN** the game uses it with what is in it

#### Scenario: Unusable folder
- **WHEN** the chosen folder cannot be written
- **THEN** the settings are not saved and the editor says why

### Requirement: Removing a game keeps its prefix
Removing a DRM-free entry SHALL NOT delete its prefix, and the removal window SHALL say where it stays. When the same installation comes back to the library, it SHALL use that prefix again.

#### Scenario: Remove and add again
- **WHEN** the user removes a Windows game and later adds the same executable
- **THEN** the game has its former prefix, with its saves

### Requirement: Options of a Windows game
Game settings SHALL offer, for a Windows program on Linux, the Proton version, the prefix folder, environment variables, GameMode and a detailed log. GameMode SHALL be available only when it is installed. A change SHALL apply at the next start. MangoHud SHALL NOT be an option of this list: Game settings SHALL open its own window, which the capability `desktop-game-overlay` describes.

#### Scenario: Environment variable
- **WHEN** the user adds `DXVK_HUD` with the value `fps` and starts the game
- **THEN** the game has that variable

#### Scenario: Reserved or invalid name
- **WHEN** the user enters `WINEPREFIX`, or a name with a space
- **THEN** the settings are not saved and the editor says which name cannot be used

#### Scenario: GameMode is not installed
- **WHEN** GameMode is not on the computer
- **THEN** its option is disabled and says so

#### Scenario: Native program
- **WHEN** the entry is a native program, or the application runs on Windows
- **THEN** these options are not shown

### Requirement: The preparation of a start is visible
From Play until a program of the game runs, the application SHALL show that Proton is being prepared and that a first start can download files. It SHALL keep responding, and the user SHALL be able to cancel. This time SHALL NOT count as play.

#### Scenario: First start downloads files
- **WHEN** the first start downloads the runtime for four minutes and the game then opens
- **THEN** the preparation is shown for that time, and the play session starts when the game opens

#### Scenario: Cancel
- **WHEN** the user cancels during the preparation
- **THEN** the start ends, no session is recorded and no backup is made

### Requirement: A failed start is explained
When a start ends before the game runs, the application SHALL say that it failed and offer the log of that start. It SHALL name the cause when it knows it, such as a missing Python 3. The log of a start SHALL replace the one before. Values of environment variables SHALL NOT be written to the log of the application.

#### Scenario: Proton ends early
- **WHEN** the start ends with an error before a program of the game runs
- **THEN** a notice says that the game did not start and opens its log

#### Scenario: Python is missing
- **WHEN** Python 3 is not on the computer
- **THEN** nothing starts and the notice says what to install

#### Scenario: No network at the first start
- **WHEN** the needed files are not on the computer and there is no network
- **THEN** the notice says that the first start needs a network

### Requirement: Run another program in the prefix
For a Windows game on Linux the application SHALL let the user run another `.exe`, `.msi` or `.bat` file in its prefix, open the Wine configuration, and install components with winetricks by their names. These programs SHALL use the Proton version of the game and SHALL NOT count as play.

#### Scenario: Install an update
- **WHEN** the user runs a patch installer in the prefix of a game
- **THEN** it runs with the Proton version of that game and no play session starts

#### Scenario: The game is running
- **WHEN** the game runs
- **THEN** these actions are not available and say why

### Requirement: Games that come as an installer
When the executable of an entry looks like an installer, the application SHALL say that the user can run it and then locate the installed game. Locating an executable inside the prefix SHALL keep the entry, its prefix and its options.

#### Scenario: Install and locate
- **WHEN** the user adds `setup.exe`, runs it, and locates the installed game inside the prefix
- **THEN** the same entry starts the installed game in the same prefix
