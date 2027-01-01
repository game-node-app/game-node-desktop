# desktop-windows-game-overlay Specification

## Purpose

Lets the user show and configure RivaTuner Statistics Server (RTSS), a performance overlay for games on Windows, from GameNode Desktop.

## Requirements

### Requirement: Where RTSS is offered
The application SHALL offer RTSS only on Windows, for one installed game at a time, in the game menus, in "On this PC" of the detail pane and in Game settings.

#### Scenario: Installed game on Windows
- **WHEN** the user opens the menu of an installed game on Windows
- **THEN** the menu has "Overlay…", and it opens the RTSS window of that game

#### Scenario: Not offered
- **WHEN** the application runs on Linux, the game is not installed, or several games are selected
- **THEN** there is no RTSS item

### Requirement: RTSS belongs to the user
The application SHALL use only an RTSS that the user installed, SHALL NOT install or update it, and SHALL say what is missing.

#### Scenario: Not installed or too old
- **WHEN** RTSS is not installed, or its version is too old
- **THEN** the window and Settings say so, offer the download page and "Check again", and games start as before

#### Scenario: Not running
- **WHEN** RTSS is set up and does not run
- **THEN** the window says that the overlay does not show until RTSS runs, and offers to start it while no game runs

### Requirement: Setup of RTSS
The application SHALL set up RTSS only after the user chooses it and confirms, with one administrator request. The confirmation SHALL say what changes in RTSS and that the present layout is replaced and kept. The setup SHALL turn off the statistics that RTSS shows by itself, and the confirmation SHALL say it.

#### Scenario: Setup
- **WHEN** the user confirms the setup and allows the administrator request
- **THEN** RTSS is ready for every game, and later changes of the look need no other request

#### Scenario: Request refused
- **WHEN** the user refuses the administrator request
- **THEN** nothing changes in RTSS and the window offers the setup again

#### Scenario: A game runs
- **WHEN** the user chooses the setup or the removal while a game runs
- **THEN** nothing changes and the window asks to close the game first

#### Scenario: Shortcut in use
- **WHEN** RTSS already uses Ctrl+Shift+F12 for another action, or has no free place for the shortcut
- **THEN** nothing changes and the window says what to change in RTSS

### Requirement: Removal from RTSS
The user SHALL be able to take the setup out of RTSS with one administrator request. The values from before the setup SHALL return.

#### Scenario: Remove
- **WHEN** the user chooses "Remove from RTSS" and allows the request
- **THEN** the former layout and settings of RTSS are back, and the former FPS limits too

#### Scenario: The user changed RTSS later
- **WHEN** the user changed one of these settings in RTSS after the setup
- **THEN** the removal keeps the value of the user

#### Scenario: A game profile that the user saved
- **WHEN** GameNode made the RTSS profile of a game, and the user saved that profile in RTSS later
- **THEN** the removal keeps the profile and takes out only the FPS limit of GameNode

### Requirement: Mode of a game on Windows
Each game SHALL be Off, use the Default profile, or have a Custom profile. A game SHALL be Off until the user chooses another mode. The window SHALL say that some online games do not accept an overlay.

#### Scenario: First custom profile
- **WHEN** the user chooses Custom for a game that never had a custom profile
- **THEN** the custom profile starts as a copy of the default profile, and the FPS limit is "Same as default" when the program has no limit in RTSS

#### Scenario: Return to custom
- **WHEN** the user changes a game from Custom to another mode and later back
- **THEN** the former custom profile returns

#### Scenario: Copy the default profile
- **WHEN** the user activates Copy from default in the custom profile of a game
- **THEN** the profile of the game becomes a copy of the default profile, and the FPS limit of the game in RTSS does not change

### Requirement: Contents of a profile on Windows
A profile SHALL hold the metrics that RTSS can show, one of eight positions, the layout, the text size, the background, whether the overlay starts hidden, an FPS limit, and a keyboard and a controller shortcut to show or hide it.

#### Scenario: Metrics
- **WHEN** the user opens a profile on Windows
- **THEN** the metrics are those of the MangoHud profile without Wine/Proton and battery, and there is no field for more options

#### Scenario: Sensor without a value
- **WHEN** the computer does not give the value of a chosen metric
- **THEN** the other metrics still show

#### Scenario: Preview
- **WHEN** the user changes a metric or the look
- **THEN** the preview shows the change at once and says that its values are examples

### Requirement: The overlay follows the game
When a game with the mode Default or Custom starts, RTSS SHALL show its profile, from any store and without a change in the store. After the game ends, the overlay of the application SHALL be empty.

#### Scenario: Game of a store
- **WHEN** a store starts a game with the mode Custom
- **THEN** the game shows its custom profile

#### Scenario: Play from the application
- **WHEN** the user starts from the application a game with an overlay that asks for administrator rights
- **THEN** the game shows its profile

#### Scenario: Game that is Off
- **WHEN** the only running game has the mode Off
- **THEN** the application shows no overlay in it

#### Scenario: Two games
- **WHEN** two games with an overlay run
- **THEN** both show the profile of the game that is in front

### Requirement: Changes reach a running game on Windows
A change of the look or of the mode SHALL apply without a Save button and without an administrator request, and SHALL reach a running game. Windows does not let the
application reach RTSS while a program with administrator rights is in front; then the change SHALL arrive when another window is in front, and the window SHALL say so.

#### Scenario: Change during a game
- **WHEN** the user changes the metrics or the position while the game runs
- **THEN** the game shows the change without a restart

#### Scenario: Game with administrator rights
- **WHEN** a game that runs as administrator is in front and the layout changes
- **THEN** the game shows the change after another window was in front

#### Scenario: Off during a game
- **WHEN** the user chooses Off while the game runs
- **THEN** the overlay goes away at once

#### Scenario: RTSS cannot show the overlay
- **WHEN** a game runs and RTSS is not installed, not set up or not running
- **THEN** the window does not say that changes show in the game

### Requirement: Applying an FPS limit on Windows
An FPS limit SHALL change only after "Apply" and an administrator request. The application SHALL report success only when RTSS kept the limit.

#### Scenario: Apply
- **WHEN** the user chooses a limit, chooses "Apply" and allows the request
- **THEN** the limit is active, also in a game that already runs

#### Scenario: Refused or not kept
- **WHEN** the user refuses the request, or RTSS did not keep the limit
- **THEN** the former limit stays and the application says so

### Requirement: Default FPS limit on Windows
The default profile SHALL have an FPS limit, which is the global limit of RTSS. The application SHALL say that it also applies to games that are Off and to other 3D programs.

#### Scenario: Default limit
- **WHEN** the user applies 60 in the default profile
- **THEN** every game without a limit of its own keeps to 60 FPS, with one administrator request for all of them

### Requirement: FPS limit of one game on Windows
A Custom profile SHALL offer "Same as default", "No limit" and the limit values. It SHALL start with the limit that RTSS already has for the program, or with "Same as default".

#### Scenario: Limit set in RTSS before
- **WHEN** the program of the game already has a limit of its own in RTSS
- **THEN** the window shows that limit and offers to use the default limit

#### Scenario: Own limit
- **WHEN** the default limit is 60 and the user applies 30 to a game
- **THEN** that game keeps to 30 FPS and the others keep to 60

#### Scenario: No limit
- **WHEN** the default limit is 60 and the user applies "No limit" to a game
- **THEN** that game has no limit

#### Scenario: Program not known
- **WHEN** the application does not know the program of the game yet
- **THEN** the control is off and says to open the game once

#### Scenario: Same program name
- **WHEN** another game has a program with the same name
- **THEN** the window says that both games share the limit

#### Scenario: Another mode
- **WHEN** a game with its own limit changes to Off or Default
- **THEN** the window says that this limit is still active and offers to use the default limit

### Requirement: Show and hide during a game on Windows
The keyboard and the controller shortcut of the profile SHALL show or hide the overlay during a game without a change of the profile. The FPS limit SHALL stay active while the overlay is hidden.

#### Scenario: Toggle
- **WHEN** the user presses the shortcut during a game with an overlay, also while the application is in the tray
- **THEN** the overlay hides, and the same shortcut shows it again

#### Scenario: Combination in use
- **WHEN** the user chooses a combination that another program uses
- **THEN** the application says why the combination does not work

#### Scenario: Reserved combination
- **WHEN** the user presses Ctrl+Shift+F12 in a shortcut field
- **THEN** the shortcut does not change to this combination
- **AND** the application says that it is reserved, unless RTSS takes the keys first
