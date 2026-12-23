# desktop-shell Specification

## Purpose

Provide the native GameNode Desktop shell that hosts authentication and foundation settings on Windows and Linux, using the shared brand without importing web product features.

## Requirements

### Requirement: Foundation shell and navigation
The application SHALL provide a native window drawn without the OS title bar, with its own top bar, sidebar, main view and status bar. The top bar SHALL show the GameNode wordmark, a command-search field, the GameNode sync status, the signed-in user's account menu, and minimize, maximize or restore, and close controls; empty top-bar space SHALL move the window and double-clicking it SHALL maximize or restore. The signed-in main view SHALL be the library described by `desktop-library`. Settings/About SHALL open as the modal described by `desktop-settings`, over the main view, without replacing it. The app menu SHALL include Add a game, Rescan, Settings, Keyboard shortcuts, About and licenses, Sign out and Quit. Quit in the app menu SHALL stop the application, while closing the window, including with the top bar's close control, follows `desktop-lifecycle`.

#### Scenario: Signed-in foundation
- **WHEN** a valid session becomes available
- **THEN** the top bar identifies the signed-in user and the main view displays the library of installed games
- **AND** the user can open Settings/About, rescan, open the keyboard shortcuts, and invoke sign-out or Quit through the app menu

#### Scenario: Signed-out foundation
- **WHEN** the application has no usable session
- **THEN** it offers browser sign-in and access to Settings/About
- **AND** it does not display a signed-in user's identity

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
The screens SHALL send commands to the engine and draw the snapshot that it publishes. The engine SHALL do its work on worker threads and SHALL publish coalesced snapshots. No file I/O, SQLite access, process inspection, network request, or image decoding SHALL run on the UI thread.

#### Scenario: Rapid state updates while interacting with the shell
- **WHEN** the engine publishes several snapshot updates during a library scan or authentication verification
- **THEN** the UI receives coalesced snapshot updates without blocking user input, menu navigation, or window resizing

### Requirement: English and Brazilian Portuguese
The application SHALL provide English and Brazilian Portuguese translations for every foundation screen, app menu, and user-facing status or error. The interface language SHALL follow the "Language" preference: System language (the default) selects the OS language when supported and otherwise English; English or Português (Brasil) selects that language regardless of the OS. Changing the preference SHALL switch the interface immediately without restarting the application or interrupting running games, and SHALL be kept across restarts.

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
The shell SHALL provide keyboard access to sign-in, app navigation, including the sidebar destinations, Settings controls, sign-out, and Quit with visible focus. It SHALL also provide global shortcuts: Ctrl+K command palette, Ctrl+, Settings, F5 rescan, Ctrl+Q quit, Ctrl+F library search, Ctrl+Shift+F filters, Ctrl+L grid or list, Ctrl+I details panel, Enter play, F favorite, Shift+F10 context menu, Ctrl+A select all, Shift+S sort direction, Esc clear selection, and ? keyboard shortcuts. Shortcuts that type characters SHALL NOT fire while a text field has focus.

#### Scenario: Complete foundation navigation by keyboard
- **WHEN** the user operates the application with the keyboard
- **THEN** they can reach and activate every foundation action and identify the focused control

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
- **THEN** the tray menu's Open and Quit items and its tooltip are in Brazilian Portuguese, and the running game's title is unchanged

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

### Requirement: Status bar
A status bar SHALL show each connected store's state (synced with its relative time, checking, session expired, unreachable), the watched folders' last check, and the running game with its session time. Each store item SHALL use an icon and text, not color alone.

#### Scenario: Healthy and expired stores
- **WHEN** Steam synced two minutes ago and Epic's session expired
- **THEN** the status bar shows "Steam · synced 2 min ago" with a success icon and "Epic · session expired" with a warning icon

#### Scenario: Running game
- **WHEN** a game is running
- **THEN** the status bar shows its title and session time, updated every minute

### Requirement: Command palette
Ctrl+K or the top-bar search SHALL open a command palette that searches games (title), actions (add DRM-free game, rescan, search GameNode, keyboard shortcuts, toggle grid or list) and Settings items. Results SHALL be grouped, navigable with the arrow keys, and run with Enter; on a game, Enter SHALL play or open it and Shift+F10 SHALL open its context menu. The palette SHALL trap focus and close with Escape like other overlays.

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
Notifications SHALL appear in a corner region announced to assistive technology, in success, danger, info or progress tones, with an optional body, up to two actions and a progress bar. Success and info notifications SHALL close by themselves after 6 seconds unless hovered or focused; danger and progress notifications SHALL stay until closed or finished.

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
