# Spec Delta

## MODIFIED Requirements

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
- **WHEN** the user presses Ctrl+F in the library
- **THEN** the search of the library gets the focus

#### Scenario: Esc in the library
- **WHEN** several games are selected and the user presses Esc
- **THEN** the selection is cleared

#### Scenario: Shortcut while typing
- **WHEN** the library search has focus and the user types "f"
- **THEN** the letter is typed and the selected game's favorite does not change

#### Scenario: Toggle the details panel
- **WHEN** the user presses Ctrl+I with a game selected
- **THEN** the details panel closes, and pressing it again opens it

### Requirement: Command palette
Ctrl+K or the top-bar search SHALL open a command palette that searches games (title), actions (add DRM-free game, rescan, keyboard shortcuts, toggle grid or list, Your month, Your year) and Settings items. Results SHALL be grouped, navigable with the arrow keys, and run with Enter; on a game, Enter SHALL play or open it and Shift+F10 SHALL open its context menu. The palette SHALL trap focus and close with Escape like other overlays.

#### Scenario: Play from the palette
- **WHEN** the user presses Ctrl+K, types "ember" and presses Enter on an installed game
- **THEN** the palette closes and the game is launched

#### Scenario: Open a setting
- **WHEN** the user types "family" and picks Settings › Stores › Family member
- **THEN** Settings opens on that topic

#### Scenario: Search GameNode from the palette
- **WHEN** no game matches the text
- **THEN** the palette offers no search outside the library
