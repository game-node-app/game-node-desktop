# Spec Delta

## MODIFIED Requirements

### Requirement: The app menu
The app menu of the top bar SHALL hold Home, Library, Your month, Your year, Rescan library, Settings, Keyboard shortcuts, About and licenses, Sign out while a user is signed in or Sign
in for a guest, Quit GameNode and, where DRM-free games are supported, Add a game. Quit SHALL stop the application; closing the window with the top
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

#### Scenario: On Linux
- **WHEN** the user opens the app menu on Linux
- **THEN** the menu holds no Add a game item

### Requirement: Command palette
Ctrl+K or the top-bar search SHALL open a command palette that searches games (title), actions (rescan, search GameNode, keyboard shortcuts, toggle grid or list, Your month, Your year and, where DRM-free games are supported, add DRM-free game) and Settings items. Results SHALL be grouped, navigable with the arrow keys, and run with Enter; on a game, Enter SHALL play or open it and Shift+F10 SHALL open its context menu. The palette SHALL trap focus and close with Escape like other overlays.

#### Scenario: Play from the palette
- **WHEN** the user presses Ctrl+K, types "ember" and presses Enter on an installed game
- **THEN** the palette closes and the game is launched

#### Scenario: Open a setting
- **WHEN** the user types "family" and picks Settings › Stores › Family member
- **THEN** Settings opens on that topic

#### Scenario: Search GameNode from the palette
- **WHEN** no game matches the text and the user picks Search “text” on GameNode
- **THEN** the catalog view opens with the text in its search

#### Scenario: DRM-free games on Linux
- **WHEN** the user types "DRM" in the palette on Linux
- **THEN** no action to add a DRM-free game is offered
