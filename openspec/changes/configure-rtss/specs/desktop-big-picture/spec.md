# desktop-big-picture

## ADDED Requirements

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
