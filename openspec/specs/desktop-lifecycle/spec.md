# desktop-lifecycle Specification

## Purpose

Integrate GameNode Desktop into Windows and Linux as a per-user application with one running instance and reliable delivery of launches and browser authentication callbacks.

## Requirements

### Requirement: Installable Windows and Linux builds
CI SHALL produce unsigned, per-user-installable application artifacts for Windows and Linux. Installation SHALL provide the binary, bundled assets and license notices, and an application entry point without requiring administrator privileges. The Windows programs SHALL need only libraries that Windows includes or that the package brings. The installed application SHALL register itself for `app.gamenode://` when a sign-in starts.

#### Scenario: Install a CI artifact
- **WHEN** a user installs the Windows or Linux CI artifact
- **THEN** they can open the application from its registered entry point, and during a sign-in the OS can deliver a GameNode scheme URL to it
- **AND** fonts, logos, translations, and About/license information are present in the installed application

#### Scenario: Windows without the Visual C++ runtime
- **WHEN** a user runs the setup on a Windows that does not have `VCRUNTIME140.dll`
- **THEN** the setup, the application and its plugins start

### Requirement: One running application instance
The application SHALL permit one running instance per OS user. A later ordinary launch SHALL request that the existing instance show its window and then exit without initializing a second application session.

#### Scenario: Launch twice
- **WHEN** a user launches the installed application while it is already running
- **THEN** the existing window is raised or requests attention under the compositor's rules
- **AND** no second window, database owner, or independent authenticated application session is created

#### Scenario: Concurrent startup
- **WHEN** two launches occur at nearly the same time
- **THEN** exactly one becomes the application owner and the other hands its request to that owner

### Requirement: Deliver GameNode callback URLs
The registered Windows and Linux URI handlers SHALL deliver the complete GameNode callback as data to the owning instance. If no instance is running, the URI handler SHALL start one. Delivery SHALL NOT interpret callback content as shell commands or authenticate without the desktop-auth checks.

#### Scenario: Callback while sign-in is pending
- **WHEN** the browser opens an `app.gamenode://` callback while the application has a pending sign-in
- **THEN** the callback reaches the existing instance for validation and the forwarding process exits
- **AND** the full URL and credential are excluded from application and installer diagnostics

#### Scenario: Callback launches a stopped application
- **WHEN** a scheme URL starts the application with no instance running
- **THEN** the application opens and validates it as an incoming callback
- **AND** it rejects authentication if no matching pending attempt exists

#### Scenario: Invalid or hostile payload
- **WHEN** another process supplies a malformed URL or a payload containing shell syntax
- **THEN** the application rejects unsupported data without executing it or modifying the active session

### Requirement: Close returns to the background
On Windows and on Linux desktops that provide a StatusNotifierItem tray, while the "Closing the window minimizes to the tray" preference is on (the default), closing the window SHALL hide it and keep the application running with tracking and the tray icon. While the preference is off, or when the desktop provides no tray, closing the window SHALL end the application as Quit does. Either way it SHALL save window geometry and layout as closing did before.

#### Scenario: Close the window during play
- **WHEN** the tray preference is on and the desktop provides a tray, and the user closes the window while a game is running
- **THEN** the window disappears, the tray icon stays, and the game's play keeps being tracked

#### Scenario: Close with the tray preference off
- **WHEN** the user has turned the tray preference off and closes the window while a game is running
- **THEN** the session ends at that time, state is saved, the tray icon disappears and no GameNode process remains

#### Scenario: Close on Linux without a tray
- **WHEN** the desktop provides no tray and the user closes the window on Linux
- **THEN** the application stops and releases single-instance resources

### Requirement: Quit ends the application
Quit in the app menu and in the tray menu SHALL end any open session at that moment, save state, release single-instance resources and stop the process.

#### Scenario: Quit from the tray
- **WHEN** the user chooses Quit in the tray menu while a game is running
- **THEN** the session ends at that time, the tray icon disappears and no GameNode process remains

### Requirement: Start in the background
Started with `--background`, the application SHALL start tracking and show the tray icon without opening a window. A login start SHALL pass `--background` only while the "Start minimized to the tray" preference is on; while it is off, a login start SHALL open the window. Opening GameNode from the tray, the Start menu or a shortcut SHALL show the window. Starting without `--background` SHALL show the window as before.

#### Scenario: Start at login
- **WHEN** start minimized is on and the user signs in to Windows
- **THEN** GameNode is running with its tray icon and no window
- **AND** the library is scanned and installed games are tracked

#### Scenario: Start at login with the window
- **WHEN** start minimized is off and the user signs in to Windows
- **THEN** GameNode starts with its window open and tracking running

#### Scenario: Open from the Start menu while in the background
- **WHEN** GameNode is running in the background and the user opens it from the Start menu
- **THEN** the existing instance shows its window and no second instance starts

#### Scenario: Second background start
- **WHEN** GameNode is already running and another instance is started with `--background`
- **THEN** the second instance exits without showing the window of the running one

### Requirement: Autostart at login
On Windows, while "Start with Windows" is on, the application SHALL write a value under the `Run` key
of the current user, with its own path and, only while start minimized is on, `--background`. On Linux,
while "Start at login" is on, the application SHALL write `gamenode-desktop.desktop` under
`$XDG_CONFIG_HOME/autostart` (or `~/.config/autostart`) with its own path, `--appimage-extract-and-run`
when running extracted, and `--background` only while start minimized is on. On both platforms it SHALL
write the entry again at each start and remove it when the preference is turned off.

#### Scenario: First start after install
- **WHEN** the installed application starts for the first time
- **THEN** a `Run` value for the current user starts GameNode with `--background` at the next login, without administrator rights

#### Scenario: Disabled in Windows settings
- **WHEN** the user disables GameNode in Windows' Startup apps settings and GameNode starts again
- **THEN** GameNode remains disabled there and does not start at the next login

#### Scenario: Moved installation
- **WHEN** the application is started from a new location
- **THEN** the `Run` value points to the new executable

#### Scenario: Turn autostart off in Settings
- **WHEN** the user turns "Start with Windows" off
- **THEN** the `Run` value is removed immediately, it is not written again at later starts, and turning the preference on writes it again

#### Scenario: Start minimized changes
- **WHEN** the user turns "Start minimized to the tray" off while autostart is on
- **THEN** the `Run` value is rewritten without `--background`

#### Scenario: Uninstall
- **WHEN** the user runs the uninstaller
- **THEN** the `Run` value is removed

### Requirement: Tray icon
While the application runs on Windows, or on Linux with a StatusNotifierItem tray, it SHALL show a tray icon with GameNode's icon. Activating the icon SHALL show the window. Its menu SHALL name the running game with its start time, list up to five recently played games, and offer Open GameNode and Quit. Its tooltip SHALL name the running game while one is running.

#### Scenario: Open from the tray
- **WHEN** the user clicks the tray icon while the window is hidden
- **THEN** the window is shown and brought to the front

#### Scenario: Tooltip during play
- **WHEN** a detected game is running
- **THEN** the tray icon's tooltip names that game

#### Scenario: Two running games
- **WHEN** two games are running
- **THEN** the menu and the tooltip name the one that started last

### Requirement: Recent games in the tray menu
The tray menu SHALL list the games that were played last, the newest first, when they are installed, not hidden and not running, and can start. A click SHALL start the game as Play does, without opening the window. When the start needs the user or fails, the window SHALL open at the details of the game. Two games with one title SHALL carry the name of their store.

#### Scenario: Start a recent game
- **WHEN** the user clicks a game in the tray menu while the window is hidden
- **THEN** the game starts and the window stays hidden

#### Scenario: The start fails
- **WHEN** a game chosen in the tray menu cannot start
- **THEN** the window opens at its details, which say why

#### Scenario: Program without approval
- **WHEN** the chosen game has a launch program that the user has not approved
- **THEN** nothing starts and the window opens at the details of the game

#### Scenario: Nothing played yet
- **WHEN** no game was played
- **THEN** the menu holds Open GameNode and Quit and no game

### Requirement: The tray follows the taskbar
When Windows makes its taskbar after the application started, or makes it again, the application SHALL
add its tray icon and SHALL then treat the tray as available. Close to the tray and the start options in
Settings SHALL follow this state without a restart. The change alone SHALL NOT show or hide the window.

#### Scenario: The app starts before the taskbar
- **WHEN** the application starts with Windows before the taskbar is ready, and the taskbar comes later
- **THEN** the tray icon appears, and closing the window keeps the application in the tray when the user
  chose that

#### Scenario: Explorer starts again
- **WHEN** Explorer ends and starts again while the application is in the tray
- **THEN** the icon and its menu are there again and the application keeps running
