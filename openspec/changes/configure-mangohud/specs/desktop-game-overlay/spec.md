# desktop-game-overlay

## Purpose

Lets the user show and configure MangoHud, the performance overlay of Linux games, from GameNode Desktop.

## ADDED Requirements

### Requirement: Where the overlay is offered
The application SHALL offer MangoHud only on Linux, for one installed game at a time, in the game menus, in "On this PC" of the detail pane and in Game settings.

#### Scenario: Installed game on Linux
- **WHEN** the user opens the menu of an installed game on Linux
- **THEN** the menu has "Overlay…", and it opens the MangoHud window of that game

#### Scenario: Not offered
- **WHEN** the application runs on Windows, the game is not installed, or several games are selected
- **THEN** there is no MangoHud item

### Requirement: Mode of a game
Each game SHALL be Off, use the Default profile, or have a Custom profile. A game SHALL be Off until the user chooses another mode.

#### Scenario: First custom profile
- **WHEN** the user chooses Custom for a game that never had a custom profile
- **THEN** the custom profile starts as a copy of the default profile

#### Scenario: Return to custom
- **WHEN** the user changes a game from Custom to Off or Default and later back to Custom
- **THEN** the former custom profile returns

### Requirement: Contents of a profile
A profile SHALL hold the metrics, one of eight positions, the layout, the text size, the background, the FPS limit, custom keyboard and controller shortcuts for showing/hiding the overlay and toggling the FPS limit, whether the overlay starts hidden, and up to 64 more MangoHud options as text.

#### Scenario: Default shortcuts
- **WHEN** a new default profile is created
- **THEN** the keyboard shortcut to show or hide the overlay is `F10`, the keyboard shortcut to toggle the FPS limit is `Ctrl + F10`, and both controller shortcuts are unset

#### Scenario: Independent keyboard and controller combinations
- **WHEN** the user binds a key combination (such as `Ctrl + F12`) on the keyboard and a button combination (such as `Menu + X`) on the controller for either action
- **THEN** both bindings are kept independently, clearing one does not clear the other, and either combination works during a game

#### Scenario: Controller toggles during a game
- **WHEN** the user presses the configured controller combination while a game runs with a GameNode-managed overlay (including while GameNode is unfocused or in the tray)
- **THEN** the overlay visibility or FPS limit toggles live without changing the saved profile

#### Scenario: Reset shortcuts
- **WHEN** the user activates Reset shortcuts
- **THEN** the keyboard shortcuts return to `F10` and `Ctrl + F10` and both controller shortcuts become unset

#### Scenario: Restore profile defaults
- **WHEN** the user activates Restore defaults for the default profile or a custom game profile
- **THEN** the entire profile (metrics, position, layout, text size, background, FPS limit, start hidden, keyboard and controller shortcuts, and extra options) returns to the built-in default values

#### Scenario: Copy the default profile
- **WHEN** the user activates Copy from default in the custom profile of a game
- **THEN** the profile of the game becomes a copy of the default profile, extra options included, and the default profile is unchanged

#### Scenario: A metric that depends on another
- **WHEN** the user turns on the temperature of the graphics card while its use is off
- **THEN** its use turns on too, and turning the use off turns off the metrics below it

#### Scenario: Model
- **WHEN** the user chooses "FPS only", "Basic" or "Detailed"
- **THEN** only the metrics change to those of the model, and the model shows as chosen while the metrics are equal to it

#### Scenario: More options win
- **WHEN** an option in the text sets a value that a control also sets
- **THEN** MangoHud uses the value of the text

#### Scenario: Invalid option
- **WHEN** a line of the text is not `name` or `name=value`
- **THEN** the text is not saved and the window says which line is wrong

### Requirement: Changes reach a running game
A change of a profile or of a mode SHALL apply without a Save button, and SHALL reach a running game that started with the overlay of GameNode. The text of more options SHALL need Save.

#### Scenario: Change during a game
- **WHEN** the user changes the FPS limit while such a game runs
- **THEN** the game uses the new limit without a restart

#### Scenario: Default profile
- **WHEN** the user changes the default profile
- **THEN** every game with the mode Default uses the new values, and games with Custom do not change

### Requirement: The user's own configuration file
The default profile SHALL be able to follow the file `MangoHud/MangoHud.conf` of the user's configuration folder. The application SHALL never write to that folder.

#### Scenario: Follow the file
- **WHEN** the file exists and the user chooses it as the default profile
- **THEN** games with the mode Default use the file from their next start, and the controls of the default profile are not shown

#### Scenario: The file is gone
- **WHEN** the chosen file no longer exists
- **THEN** games with the mode Default use the default profile of GameNode and Settings says so

### Requirement: Games that the application starts
A DRM-free game or an emulated game whose mode is not Off SHALL start with MangoHud and its profile. A missing MangoHud SHALL NOT stop the start.

#### Scenario: Windows game with Proton
- **WHEN** a DRM-free Windows game with the mode Default starts
- **THEN** it runs in Proton with MangoHud and the default profile

#### Scenario: MangoHud is not installed
- **WHEN** a game with the mode Custom starts and MangoHud is not installed
- **THEN** the game starts without the overlay, and the window and Settings say that MangoHud is not installed

#### Scenario: Emulator in a Flatpak
- **WHEN** the emulator of the game is a Flatpak
- **THEN** the game starts as before and the window says that MangoHud does not work there yet

#### Scenario: A plugin starts the game
- **WHEN** a plugin replaces the start of the game
- **THEN** the overlay is not added and the window says so

### Requirement: Activation in a store
For a game that a store starts, the application SHALL change the start in the store only after the user chooses "Activate in <store>" in the window of that game. One activation SHALL be enough for later changes of mode and profile.

#### Scenario: Activation
- **WHEN** the user chooses Custom for a store game and then activates it
- **THEN** the store starts that game with MangoHud and its profile

#### Scenario: Not activated
- **WHEN** the mode is not Off and the store does not have the change
- **THEN** the window and the detail pane say that activation is missing, and the game starts as before

#### Scenario: The store is open
- **WHEN** the store must be closed for the change and it is open
- **THEN** nothing changes, and the window asks to close it and offers "Try again"

#### Scenario: The user already has an overlay there
- **WHEN** the start of the game in the store already has MangoHud or gamescope that the application did not add
- **THEN** the application leaves it unchanged and says how to continue

#### Scenario: Store without support
- **WHEN** the store cannot change the start of a game, or it is a Flatpak
- **THEN** the window says so and has no controls for the profile

### Requirement: Off during a game
Off SHALL hide the overlay at once in a running game that the application started with MangoHud, and the next start SHALL have no MangoHud.

#### Scenario: Off while a DRM-free game runs
- **WHEN** the user chooses Off for a DRM-free game that runs with the overlay
- **THEN** the overlay is hidden, no other overlay of MangoHud takes its place, and the file of the game goes away after the game ends

### Requirement: Off in a store
Off SHALL hide the overlay of an activated store game at once, without a change in the store. The window SHALL then offer to remove the change from the store.

#### Scenario: Off
- **WHEN** the user chooses Off for an activated store game
- **THEN** the overlay is hidden, its FPS limit does not apply, and its toggle key does nothing

#### Scenario: Remove from the store
- **WHEN** the user then chooses "Remove from <store>" with the store closed
- **THEN** the start of the game in the store has nothing of the application, and the user's own text is as it was

### Requirement: Text to copy
For a store that takes launch options as text, the window SHALL let the user copy the text while activation is missing or fails.

#### Scenario: Copied text
- **WHEN** the user copies the text, puts it in the launch options of the store and opens the window again
- **THEN** the window shows the game as activated

### Requirement: Preview
The window and Settings SHALL show a preview of the profile with example values, and SHALL say that the values are examples.

#### Scenario: Preview follows the controls
- **WHEN** the user changes a metric, the position, the layout, the size or the background
- **THEN** the preview shows the change at once

### Requirement: Former MangoHud switch
A DRM-free game that had the former MangoHud switch on SHALL have the mode Default after the update.

#### Scenario: Update with the switch on
- **WHEN** a database with a game whose switch was on is opened
- **THEN** that game has the mode Default, and the default profile follows the user's own file when that file exists
