# desktop-big-picture

## ADDED Requirements

### Requirement: MangoHud screens in Big Picture
On Linux, Big Picture SHALL edit the default MangoHud profile in **Settings → Overlay** and one game's profile in its **MangoHud** screen, opened from **Game Options** for an installed game and from the MangoHud row of Game Settings. The screens SHALL show a 16:9 preview with example values, the current mode and store actions, and SHALL send the same MangoHud commands as the desktop window.

#### Scenario: Game screen with the mode deck
- **WHEN** the user opens the MangoHud screen of an installed game on Linux
- **THEN** the screen shows the preview of the profile, a deck with Off, Default profile and Custom, and the controls of the chosen mode
- **AND** the user can change the mode and the profile with the controller or a mouse without a Save button

#### Scenario: Default profile in Settings
- **WHEN** the user opens **Settings → Overlay** in Big Picture
- **THEN** the screen shows the source of the default profile and its profile controls, and changes apply to every game that uses the default profile

#### Scenario: Not offered
- **WHEN** MangoHud is not offered on this computer or the game is not installed
- **THEN** Big Picture has no MangoHud item for that game, and no overlay topic for the default profile

#### Scenario: Store state actions
- **WHEN** the store state needs an action, such as activation, a retry, a copy of the launch options or removal from the store
- **THEN** the screen shows the status card and the same action rows as the MangoHud window

#### Scenario: Leaving the screen
- **WHEN** the user leaves the game MangoHud screen, changes Big Picture's tab or exits Big Picture
- **THEN** the engine MangoHud window closes

#### Scenario: Ultrawide
- **WHEN** Big Picture renders the MangoHud screen at 3440×1440
- **THEN** an Overlay details card shows the example values and a summary of the profile beside the controls

#### Scenario: Custom shortcuts in Big Picture
- **WHEN** the user edits the overlay toggle or FPS limit shortcuts in Big Picture
- **THEN** the user can capture independent keyboard and controller combinations in a capture modal, clear a focused binding with X, reset shortcuts, copy the default profile into a custom game profile, and restore the entire profile to defaults after confirmation
