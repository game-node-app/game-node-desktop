# desktop-big-picture Specification

## Purpose

Provide a fullscreen, controller-first Big Picture ("Tela grande") interface for GameNode Desktop on
Linux and Windows over the existing engine `Snapshot` and `Command` contract, without duplicating
business logic or blocking the UI thread.

## Requirements

### Requirement: Entering and exiting Big Picture mode
The user SHALL be able to enter and exit Big Picture mode from the desktop top bar or app menu, via
`F11` (synchronized with native window fullscreen), via the `--big-picture` startup flag, via the
controller Guide button, automatically at startup when `big_picture_on_start` is enabled, or
automatically when a controller connects while `big_picture_on_gamepad` is enabled. Exiting Big
Picture SHALL restore the desktop shell and leave fullscreen.

#### Scenario: Toggle with F11 or menu
- **WHEN** the user opens Big Picture from the app menu or presses `F11`
- **THEN** the window enters fullscreen and renders the Big Picture interface
- **AND** pressing `F11` again or choosing "Exit Big Picture" in the Quick Menu restores the desktop shell

#### Scenario: Automatic entry on controller connection
- **WHEN** `big_picture_on_gamepad` is enabled and a controller transitions from disconnected to connected
- **THEN** the application enters Big Picture mode automatically and switches button prompts to the detected controller family when `big_picture_glyphs` is `Auto`

### Requirement: Controller, keyboard, and pointer navigation
Every Big Picture screen, drawer, modal, and text entry flow SHALL be operable with a gamepad
(D-pad / stick directions with auto-repeat, A/B/X/Y, LB/RB, LT/RT, Menu, View, Guide) as well as
keyboard equivalents and mouse clicks. Focus SHALL be marked by a 4 px brand-orange ring with a 4 px
gap without scaling covers or shifting sibling layout. Every scrollable list, grid, and drawer SHALL
automatically scroll to keep the focused item completely visible inside its viewport. The mouse wheel
SHALL move the focus of the list, and each page above a main section SHALL have a Back button that a
mouse can use. While a drawer, a question or the on-screen keyboard is open, the page below it SHALL
NOT react to the pointer or to keys.

#### Scenario: Navigate main sections, filter tabs, and scrollable lists
- **WHEN** the user presses `RB`/`LB` in the top navigation bar
- **THEN** focus switches between Home, Library, Insights, and Search
- **AND** pressing `LT`/`RT` or moving horizontally across Library scope chips immediately updates the active backend scope and displayed games
- **AND** pressing `Down` through drawers (such as Game Options) or long lists (such as Get Proton) scrolls the list smoothly so the focused item remains visible inside the viewport

#### Scenario: Use only a mouse
- **WHEN** the user opens a page such as Settings, a diary or the achievements with a mouse
- **THEN** the wheel goes through its list, a click chooses an item, and the Back button returns to the page before

#### Scenario: Click beside an open question
- **WHEN** a drawer, a question or the on-screen keyboard is open and the user clicks on the page below it
- **THEN** nothing on that page is activated

### Requirement: Big Picture screens, drawers, and states
Big Picture SHALL provide controller-adapted views for Home (Continue playing rail + What do I play
now? draw and 7-day activity), Library (scope chips, cover grid, Sort & Filter drawer, empty state),
Game Page (hero artwork, stats, captures, Achievements, Diary, Pictures with live preview loading
for both Cover and Artwork, Match, Share, Game Settings, Game Tools with full catalog sidebar
covering OptiScaler, MFG Unlocker, and any future tool plus `LT`/`RT` switching and anti-cheat risk
toggle, Save protection), Search (inline on-screen keyboard and live results), Insights (Stories,
Achievements, Backlog, Your Month/Year), Settings (including the Big Picture topic), Add Game
(controller-navigable file browser, discovered games, connect store), Quick Menu (running-game and
idle states), reusable on-screen keyboard modal, option picker drawer, and full-screen states
(launching, launch failed, session recap, newer cloud saves conflict, offline badge, controller
disconnected notice).

#### Scenario: Controller file browser adds a DRM-free game
- **WHEN** the user opens the Big Picture file browser through `Command.Browse`
- **THEN** directory listing runs on a background engine worker without blocking the UI thread
- **AND** choosing an executable or folder routes into the existing local game, emulator folder, or picture handlers

#### Scenario: Running game Quick Menu
- **WHEN** the user opens the Quick Menu while a game is running
- **THEN** the drawer shows the running game, elapsed time, and quick actions
- **AND** "Close game" appears only when the running game is a stoppable DRM-free registration

#### Scenario: Game Options hides install-only actions for uninstalled games
- **WHEN** the user opens the Game Options drawer for a store game that is not installed on this PC
- **THEN** Game tools, Save protection, and Uninstall are omitted from the drawer and `GameTools` cannot be opened for that game

#### Scenario: Prompts for the keyboard
- **WHEN** no controller is connected and `big_picture_glyphs` is `Auto`, or the user chose the keyboard
- **THEN** each prompt names the key that does the action and looks like a key, not like a controller button

#### Scenario: Type with a physical keyboard
- **WHEN** the Search section or the on-screen keyboard is open and the user types on a physical keyboard
- **THEN** the characters, Space and Backspace change the text
- **AND** the prompts name the keys that work during typing
- **AND** Escape leaves the Search section for Home

#### Scenario: Write and change notes of the diary
- **WHEN** the user opens the diary of a game that has notes
- **THEN** all notes are shown, the newest first, and each can be read and changed
- **AND** closing this diary does not close or change the diary that is open in the desktop window

#### Scenario: Send captures
- **WHEN** the user opens the Share page of a game
- **THEN** the user can choose the captures, write a caption, choose who sees them, mark a spoiler, and send
- **AND** the page shows the progress and the reason when a capture is not sent

#### Scenario: Bring a saved copy back
- **WHEN** the user confirms that a copy of the saves replaces the present saves
- **THEN** the app first examines the copy, and restores it only when this is complete and has no error
- **AND** nothing is restored when the user leaves the page before that

#### Scenario: Nothing to show in the Library
- **WHEN** the scope or the filters leave no game in the Library
- **THEN** the empty state has an action that shows all games again

#### Scenario: Folder that cannot be read
- **WHEN** the file browser cannot read a folder, or the folder has nothing to show
- **THEN** the page says so, and the user can go to another folder

#### Scenario: Confirm emulator folders and existing store games
- **WHEN** the user picks an emulator folder, or picks a DRM-free executable inside an installed store game's folder, from Big Picture
- **THEN** Big Picture shows a controller-accessible confirmation modal to choose folders and consoles or resolve the existing store entry without leaving Big Picture

#### Scenario: Return to a part of Insights
- **WHEN** the user goes from one part of Insights to another and back
- **THEN** each part shows its own data, and never the data of the part before it

#### Scenario: Artwork after a restart
- **WHEN** the application starts again, also without a connection
- **THEN** each game whose artwork was downloaded before shows it from this computer, without a new download

### Requirement: Responsive and ultrawide layout
Big Picture SHALL scale cleanly across 1280×800 handheld displays (6 grid columns), 1920×1080 TVs
(8 grid columns), 4K displays, and ultrawide monitors (aspect ratio ≥ 2.0, such as 3440×1440). On
ultrawide monitors, Library SHALL show a side game preview pane, Game Page SHALL show a compact
content-sized achievements/sessions/notes side panel only when real data exists, nested drawers
SHALL appear side-by-side, and Settings SHALL show a contextual help card. Hero backdrops SHALL use
1080p landscape artwork (`t_1080p`, upgrading legacy low-resolution cached files in place when
online) and SHALL NOT stretch portrait covers across wide hero banners.

#### Scenario: Ultrawide 3440×1440 layout
- **WHEN** Big Picture renders at 3440×1440
- **THEN** scaling derives from display height (`h / 1080`) and ultrawide side panels are enabled

### Requirement: Persistent Big Picture preferences
The database schema SHALL persist `big_picture_on_start`, `big_picture_on_gamepad`,
`big_picture_display`, `big_picture_text_size`, `big_picture_glyphs`, `big_picture_rumble`,
`big_picture_margin`, and `big_picture_reduce_motion` across restarts via relational columns in
`app_preferences` (schema migration 23), editable from both desktop Settings and Big Picture
Settings.

#### Scenario: Preferences round-trip
- **WHEN** the user changes Big Picture preferences and restarts the application
- **THEN** all eight Big Picture preference values are restored from SQLite

### Requirement: Motion and Reduce motion
Big Picture and the desktop window SHALL show changes of place and state with short transitions: pages, dialogs
and loaded pictures fade in, the Big Picture focus ring glides to the control that gets the focus, drawers slide,
and lists scroll smoothly to the focus. A transition SHALL NOT delay an input, SHALL go on from where it is when a
new input changes it, and SHALL end, so that a window at rest draws no frames. `big_picture_reduce_motion` SHALL
turn every transition off in both modes.

#### Scenario: A drawer opens and closes
- **WHEN** the user opens and then closes a Big Picture drawer
- **THEN** it slides in from the right edge, keeps its content while it slides out, and is then gone

#### Scenario: Focus moves in the middle of a transition
- **WHEN** the user presses a direction while the focus ring still moves
- **THEN** the focus is on the new control at once and the ring goes there from where it is

#### Scenario: Reduce motion
- **WHEN** "Reduce motion" is on
- **THEN** pages, drawers, dialogs, the focus ring and scrolling are at their final place in the first frame, in Big Picture and in the desktop window

### Requirement: Native Linux and Windows gamepad and display support
The OS layer SHALL poll controllers non-blockingly and enumerate connected displays natively on both
Linux (evdev supporting `ABS_BRAKE`/`ABS_GAS`, `ABS_Z`/`ABS_RZ`, `BTN_TL2`/`BTN_TR2`, `KEY_BACK`,
`KEY_HOMEPAGE`, and driver-aware `BTN_X`/`BTN_Y` vs `BTN_WEST`/`BTN_NORTH` face button mapping
across Xbox, PlayStation, and Nintendo drivers, plus sysfs/DRM EDID) and Windows (XInput + Win32
`EnumDisplayMonitors`), keeping CPU and memory overhead minimal when idle or in the tray.

#### Scenario: Controller disconnect during Big Picture
- **WHEN** a previously connected controller disconnects while Big Picture is active
- **THEN** a non-destructive "Controller disconnected" modal informs the user and clears automatically on reconnect or keyboard dismissal
- **AND** the drawer, question or text that was open before the notice is there again, with what the user typed

#### Scenario: Big Picture on a chosen display
- **WHEN** the user selects a display for Big Picture in Settings and opens Big Picture, or changes the selected display while Big Picture is open
- **THEN** the fullscreen window covers that display on Wayland, X11, and Windows
- **AND** when the chosen display is no longer connected, Big Picture opens on the window's current display
- **AND** opening Settings reads the connected displays again so a display turned on after startup appears in the list

### Requirement: RTSS screens in Big Picture
On Windows, Big Picture SHALL edit the default RTSS profile in **Settings → Overlay** and one game's profile in its **RTSS** screen, opened from **Game Options** of an installed game. The screens SHALL show the preview, the state of RTSS and its actions, and SHALL work with a controller.

#### Scenario: Game screen
- **WHEN** the user opens the RTSS screen of an installed game
- **THEN** the screen shows the preview, the modes Off, Default profile and Custom, and the controls of the chosen mode

#### Scenario: Administrator request
- **WHEN** the user chooses the setup, the removal or an FPS limit
- **THEN** the screen first says that Windows will ask for permission and that this may need a mouse or a keyboard

#### Scenario: Not offered
- **WHEN** the application runs on Linux, or the game is not installed
- **THEN** Big Picture has no RTSS item for that game
