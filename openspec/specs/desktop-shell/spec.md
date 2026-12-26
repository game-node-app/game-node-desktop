# desktop-shell Specification

## Purpose

Provide the native GameNode Desktop shell that hosts sign-in, Home, the library and settings on Windows and Linux, using the shared brand without importing web product features.

## Requirements

### Requirement: Foundation shell and navigation
The application SHALL open a native window drawn without the title bar of the system, with its own top
bar, sidebar, main view and status bar. The top bar SHALL show the wordmark, a command search, the
connection to GameNode, the account menu, and the controls to minimize, maximize or restore and
close. The main view SHALL start on Home, or on the library when "Open in" says so, and Settings
SHALL open as the modal of `desktop-settings` over it.

#### Scenario: Signed-in foundation
- **WHEN** a valid session becomes available
- **THEN** the top bar identifies the signed-in user and the main view displays Home or the library
- **AND** the user can open Settings/About, rescan, open the keyboard shortcuts, and invoke sign-out or Quit through the app menu

#### Scenario: Without an account
- **WHEN** the application starts and nobody is signed in
- **THEN** it opens the guest library with a Sign in button in the top bar and access to Settings/About
- **AND** it does not display a signed-in user's identity

#### Scenario: Sign-in page
- **WHEN** the user chooses Sign in, or signs out
- **THEN** the sign-in page offers sign-in in the browser and going on without an account

#### Scenario: Quit versus close
- **WHEN** the user chooses Quit in the app menu on Windows
- **THEN** the application stops, whereas closing the window with the top bar's close control would have kept it running in the background

#### Scenario: Settings keep the main view
- **WHEN** the user opens Settings/About from the sidebar or the app menu while the library is shown
- **THEN** the library stays in place behind the settings modal and is shown unchanged when the modal closes

#### Scenario: Move and maximize the window
- **WHEN** the user drags empty top-bar space, then double-clicks it
- **THEN** the window moves with the pointer, then toggles between maximized and its normal size, and the maximize control's icon and label follow the state

### Requirement: Library strings are translated
Every library, detail pane, match and Add to GameNode screen, menu, status and error SHALL be available in English and Brazilian Portuguese, using the same language selection as the rest of the shell. Game titles, collection names and other data from GameNode or the store SHALL be shown as received.

#### Scenario: Brazilian Portuguese library
- **WHEN** the application runs with a Brazilian Portuguese OS locale
- **THEN** the library toolbar, sidebar, detail pane, dialogs and errors use Brazilian Portuguese, and game titles are unchanged

### Requirement: GameNode Version 3.0 theme
The shell SHALL use the Version 3.0 values recorded in `DESIGN.md`, bundled Roboto, and GameNode logos. The settings modal and shell dialogs follow Figma section `4987:10202`. Colors, radii and shadows SHALL come from the theme of the control package, and desktop adaptations SHALL be documented. Figma layouts SHALL guide visual treatment without adding web product features.

#### Scenario: Review the theme against its source
- **WHEN** the sign-in shell, library, menus, and Settings/About are reviewed
- **THEN** their theme values can be traced to a recorded Version 3.0 source node/style, a recorded settings-modal or library-redesign source node/variable, or an explicitly documented desktop adaptation
- **AND** Roboto and brand assets remain available without a network connection

#### Scenario: Reference screens show later or excluded features
- **WHEN** a Version 3.0, settings-modal or library-redesign reference includes social content, premium plans, profile editing, sample data or design annotations
- **THEN** only its applicable visual treatment and the behavior specified by the desktop capabilities are used in the desktop shell

### Requirement: Accessible overlay dialogs and primitives
All modal windows, dialogs, and popup overlays (including settings, match confirmation, game tools, local game management, and sync explanations) SHALL use the shared overlay controls, which keep keyboard focus inside and close with Escape or a click outside. Icons SHALL be Tabler icons.

#### Scenario: Opening and navigating overlay dialogs
- **WHEN** an overlay dialog or modal is opened via keyboard or mouse
- **THEN** keyboard focus is trapped within the dialog container
- **AND** pressing Escape dismisses the dialog and restores focus to the triggering element
- **AND** icons within the dialog come from the shared icon set

### Requirement: Remember window geometry
The application SHALL restore the saved normal window size, maximized state, and position where the window system permits positioning. Invalid or unavailable geometry SHALL fall back to usable geometry on an available display.

#### Scenario: Restart after resizing
- **WHEN** the user resizes or moves the window, exits, and reopens the application
- **THEN** its last normal size and maximized state are restored
- **AND** its position is restored where supported by the active window system

#### Scenario: Saved display is unavailable
- **WHEN** a saved position is outside the available displays or the compositor controls positioning
- **THEN** the application opens a reachable window without failing startup

### Requirement: The UI and the engine do not block each other
The screens SHALL send commands to the engine and draw the snapshot that it publishes. The engine SHALL do its work on worker threads and SHALL publish coalesced snapshots. No file I/O, SQLite access, process inspection, network request, or image decoding SHALL run on the UI thread. To start or stop a game and to list the running programs SHALL NOT wait for a network request of other work.

#### Scenario: Play while a server does not answer
- **WHEN** hundreds of pictures and other requests wait for servers that do not answer, and the user starts a game
- **THEN** the game starts, and the running programs are listed, before any of those requests ends

#### Scenario: Rapid state updates while interacting with the shell
- **WHEN** the engine publishes several snapshot updates during a library scan or authentication verification
- **THEN** the UI receives coalesced snapshot updates without blocking user input, menu navigation, or window resizing

### Requirement: The app menu
The app menu of the top bar SHALL hold Home, Library, Your month, Your year, Add a game, Rescan
library, Settings, Keyboard shortcuts, About and licenses, Sign out while a user is signed in or Sign
in for a guest, and Quit GameNode. Quit SHALL stop the application; closing the window with the top
bar's close control SHALL follow `desktop-lifecycle`.

#### Scenario: Quit from the menu
- **WHEN** the user chooses Quit GameNode
- **THEN** the application stops, whatever the preference for the tray says

#### Scenario: Without an account
- **WHEN** no user is signed in
- **THEN** the menu says Not signed in and holds Sign in in the place of Sign out, and the rest of the
  items stay

#### Scenario: Your month
- **WHEN** the user chooses Your month
- **THEN** the summary of the present month opens

### Requirement: English and Brazilian Portuguese
The application SHALL provide English and Brazilian Portuguese for every screen, menu and message.
The language SHALL follow the preference: System language, the default, takes the language of the
system when it is one of the two and otherwise English. A change SHALL apply at once, without a
restart and without stopping a running game, and SHALL be kept across restarts.

#### Scenario: Brazilian Portuguese desktop
- **WHEN** the application starts with a Brazilian Portuguese OS locale and the language preference at System language
- **THEN** sign-in, the empty library, Settings/About, menus, and foundation errors use Brazilian Portuguese

#### Scenario: Unsupported language
- **WHEN** the application starts with an unsupported OS language and the language preference at System language
- **THEN** user-facing foundation text uses English without exposing translation identifiers

#### Scenario: Choose a language
- **WHEN** the OS is in English and the user chooses Português (Brasil) in Settings while a game is running
- **THEN** the open Settings modal, the library and the menus switch to Brazilian Portuguese at once, the game keeps being tracked, and the next start also uses Brazilian Portuguese

### Requirement: About and credential-storage disclosure
Settings/About SHALL display the application version, the repository's GPL-3.0-only license, and the bundled dependencies' and assets' license notices. Settings SHALL identify the active session credential-storage method, including a clear disclosure when Linux uses a user-only file.

#### Scenario: About is available offline
- **WHEN** the user opens Settings/About without network access
- **THEN** the installed version and bundled license information are available

#### Scenario: Linux fallback is active
- **WHEN** Linux has no Secret Service and session persistence uses the fallback file
- **THEN** Settings explains that the session token is stored in a file readable only by the current user

### Requirement: Keyboard access
The shell SHALL reach every action from the keyboard, with a visible focus ring, and SHALL provide
`Ctrl+K` for the command palette, `Ctrl+H` for Home, `Ctrl+,` for Settings, `F5` to rescan, `Ctrl+Q`
to quit, `Ctrl+F` for the search, `Ctrl+Shift+F` for the filters, `Ctrl+L` for grid or list, `Ctrl+I`
for the detail pane, `Enter` to play, `F` for favourites, `Shift+F10` for the context menu, `Ctrl+A`
to select all, `Shift+S` for the sort direction, `Esc` to go back and `?` for the shortcut list.

#### Scenario: Complete foundation navigation by keyboard
- **WHEN** the user operates the application with the keyboard
- **THEN** they can reach and activate every foundation action and identify the focused control

#### Scenario: Open the store page of a game
- **WHEN** the user presses Ctrl+Enter with one game selected in the library
- **THEN** the page of the game opens in its store when the store has a details address

#### Scenario: Search in the catalog
- **WHEN** the user presses Ctrl+F in Explore GameNode
- **THEN** the catalog search gets the focus

#### Scenario: Esc in the library
- **WHEN** several games are selected and the user presses Esc
- **THEN** the selection is cleared

#### Scenario: Shortcut while typing
- **WHEN** the library search has focus and the user types "f"
- **THEN** the letter is typed and the selected game's favorite does not change

#### Scenario: Toggle the details panel
- **WHEN** the user presses Ctrl+I with a game selected
- **THEN** the details panel closes, and pressing it again opens it

### Requirement: Playtime and background strings are translated
The tray menu and tooltip, the Running indicator, the sync setting and its explanation, the Store/Internal preference and its help, and playtime errors SHALL be available in English and Brazilian Portuguese, using the same language selection as the rest of the shell. Game titles in the tray tooltip SHALL be shown as received.

#### Scenario: Brazilian Portuguese tray
- **WHEN** the application runs in the background with a Brazilian Portuguese OS locale
- **THEN** the texts of the tray menu and its tooltip are in Brazilian Portuguese, and the titles of games are unchanged

### Requirement: Sync controls are keyboard accessible
The "Sync with GameNode" switch in Settings and the actions of its first-run explanation SHALL be reachable and operable by keyboard with visible focus, and the explanation SHALL trap focus and close with Escape like the other overlays.

#### Scenario: Keep sync on by keyboard
- **WHEN** the first-run explanation is shown and the user presses Tab and Enter
- **THEN** focus moves between its actions visibly and the chosen action is applied

### Requirement: Playtime source control
Settings SHALL expose the global Store/Internal source choice with visible keyboard focus,
immediate application and explanatory text that games without store counters use Internal.

#### Scenario: Select Internal with keyboard
- **WHEN** the user focuses the source choice and selects Internal by keyboard
- **THEN** the preference is applied and persisted immediately

### Requirement: Sync state in the top bar
The top bar SHALL show in one place whether the app is syncing or checking the library, is up to date, or
is offline, for an account and for a guest. The search SHALL keep its place when this state changes. The
state SHALL open a panel with the check of each source and Rescan.

#### Scenario: Check in the background
- **WHEN** the periodic scan starts and ends
- **THEN** only the state in the top bar and in the status bar changes, and the search and page stay in place

#### Scenario: See what is checked
- **WHEN** the user presses the state in the top bar
- **THEN** a panel shows each source with its state and its count, and offers Rescan

### Requirement: Status bar
A status bar SHALL show each connected store's state (synced with its relative time, checking, session expired, unreachable), the watched folders' last check, and the running game with its session time. It SHALL say when play time is not counted now. Each store item SHALL use an icon and text, not color alone. An item that starts or ends a check SHALL NOT move the items after it.

#### Scenario: Healthy and expired stores
- **WHEN** Steam synced two minutes ago and Epic's session expired
- **THEN** the status bar shows "Steam · synced 2 min ago" with a success icon and "Epic · session expired" with a warning icon

#### Scenario: Running game
- **WHEN** a game is running
- **THEN** the status bar shows its title and session time, updated every minute

#### Scenario: Processes cannot be listed
- **WHEN** two listings of the processes fail in a row
- **THEN** the status bar says that play time is not counted now, until a listing works again

### Requirement: Command palette
Ctrl+K or the top-bar search SHALL open a command palette that searches games (title), actions (add DRM-free game, rescan, search GameNode, keyboard shortcuts, toggle grid or list, Your month, Your year) and Settings items. Results SHALL be grouped, navigable with the arrow keys, and run with Enter; on a game, Enter SHALL play or open it and Shift+F10 SHALL open its context menu. The palette SHALL trap focus and close with Escape like other overlays.

#### Scenario: Play from the palette
- **WHEN** the user presses Ctrl+K, types "ember" and presses Enter on an installed game
- **THEN** the palette closes and the game is launched

#### Scenario: Open a setting
- **WHEN** the user types "family" and picks Settings › Stores › Family member
- **THEN** Settings opens on that topic

#### Scenario: Search GameNode from the palette
- **WHEN** no game matches the text and the user picks Search “text” on GameNode
- **THEN** the catalog view opens with the text in its search

### Requirement: Keyboard shortcuts dialog
Pressing ? outside a text field, or choosing Keyboard shortcuts in the app menu or palette, SHALL open a dialog listing the shortcuts by General, Library and Selected game, with their keys.

#### Scenario: Open the shortcuts
- **WHEN** the user presses ? in the library
- **THEN** the keyboard shortcuts dialog opens and Escape closes it with focus restored

### Requirement: Notifications
Notifications SHALL appear in a corner region announced to assistive technology, in success, danger, info or progress tones, with an optional body, up to two actions and a progress bar. Success and info notifications SHALL close by themselves after 6 seconds unless hovered or focused; danger and progress notifications SHALL stay until closed or finished. They SHALL appear above a message of the page and SHALL NOT cover it.

#### Scenario: Add with Undo
- **WHEN** an add to GameNode completes
- **THEN** a success notification names how many games were added and offers Undo and View on GameNode

#### Scenario: Launch failure
- **WHEN** a game fails to start because its executable is missing
- **THEN** a danger notification says so with Locate executable and View log, and stays until closed

### Requirement: Status bar visibility preference
The user SHALL be able to hide or show the status bar with the "Show status bar" preference, which is on by default and kept across restarts. While it is off, the status bar SHALL NOT be rendered and the library SHALL use the freed height.

#### Scenario: Hide the status bar
- **WHEN** the user turns "Show status bar" off in Settings
- **THEN** the status bar disappears immediately and stays hidden after a restart

#### Scenario: Show it again
- **WHEN** the user turns "Show status bar" on
- **THEN** the status bar appears with its current information

### Requirement: The status bar does not depend on the view
The status bar SHALL name a running game also when a search, a filter, a collapsed group or the hidden
state of the game keeps its row out of the library. With several running games it SHALL name the one that
started last.

#### Scenario: A search hides the running game
- **WHEN** a game is running and the user searches for another one
- **THEN** the status bar still shows the title and the session time of the running game

### Requirement: The palette names the real action
For each game the command palette SHALL offer the action that the main button of this game has: Play,
Install or only Open. The present search, filters and groups of the library SHALL NOT change it.

#### Scenario: A game that the filter hides
- **WHEN** the library shows only installed games and the palette finds an owned game that is not
  installed, from a store that can install
- **THEN** the palette offers Install

#### Scenario: A store that cannot install
- **WHEN** the palette finds a game that is not installed, from a store without an install address
- **THEN** the palette offers Open

### Requirement: Success is told after the result
The application SHALL show a message of success for an action only after the action succeeded. A failed
action SHALL show only the failure. An action that cannot start now SHALL be disabled with its reason, or
answered with a message, and SHALL NOT be ignored in silence.

#### Scenario: Captures of two games
- **WHEN** captures of one game are being sent and the user opens the send window of another game
- **THEN** the window says that other captures are being sent, Send is disabled until they are done, and
  the picked captures stay

#### Scenario: The engine refuses to send captures
- **WHEN** captures cannot be sent because they are not available any more
- **THEN** a message says so and nothing is sent

#### Scenario: The tool cache is only partly cleared
- **WHEN** a file of the tool cache cannot be deleted
- **THEN** the message says that not everything was deleted, and no message of success appears

### Requirement: Relative times use days
A relative time of 24 hours or more in the status bar and in Settings SHALL be given in whole days, in the
language of the interface.

#### Scenario: Two days
- **WHEN** a store was synced 49 hours ago
- **THEN** the interface says "2 days ago" in English and "há 2 dias" in Portuguese

### Requirement: The sync window tells the truth about the tray
The window that explains the sync SHALL say that the application keeps running after the window closes only
when this is true: on Windows, with a tray icon, and with the preference to close to the tray on.

#### Scenario: Close to the tray is off
- **WHEN** the preference to close to the tray is off and the user opens the window about the sync
- **THEN** the window does not speak of the tray
