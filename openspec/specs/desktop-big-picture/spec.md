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
gap without scaling covers or shifting sibling layout.

#### Scenario: Navigate main sections and open a game
- **WHEN** the user presses `RB`/`LB` in the top navigation bar
- **THEN** focus switches between Home, Library, Insights, and Search
- **AND** pressing `A` on a game cover opens its Game Page and pressing `Menu` opens its Game Options drawer

### Requirement: Big Picture screens, drawers, and states
Big Picture SHALL provide controller-adapted views for Home (Continue playing rail + What do I play
now? draw and 7-day activity), Library (scope chips, cover grid, Sort & Filter drawer, empty state),
Game Page (hero artwork, stats, captures, Achievements, Diary, Pictures, Match, Share, Game Settings,
Tools, Save protection), Search (inline on-screen keyboard and live results), Insights (Stories,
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

### Requirement: Responsive and ultrawide layout
Big Picture SHALL scale cleanly across 1280×800 handheld displays (6 grid columns), 1920×1080 TVs
(8 grid columns), 4K displays, and ultrawide monitors (aspect ratio ≥ 2.0, such as 3440×1440). On
ultrawide monitors, Library SHALL show a side game preview pane, Game Page SHALL show an
achievements/diary side panel, nested drawers SHALL appear side-by-side, and Settings SHALL show a
contextual help card.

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

### Requirement: Native Linux and Windows gamepad and display support
The OS layer SHALL poll controllers non-blockingly and enumerate connected displays natively on both
Linux (evdev + sysfs/DRM EDID) and Windows (XInput + Win32 `EnumDisplayMonitors`), keeping CPU and
memory overhead minimal when idle or in the tray.

#### Scenario: Controller disconnect during Big Picture
- **WHEN** a previously connected controller disconnects while Big Picture is active
- **THEN** a non-destructive "Controller disconnected" modal informs the user and clears automatically on reconnect or keyboard dismissal
