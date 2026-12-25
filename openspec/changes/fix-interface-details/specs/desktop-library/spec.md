# Spec Delta

## ADDED Requirements

### Requirement: The menu key acts on the focused game
The menu key and Shift+F10 in the library SHALL open the menu of the focused game and select it when it is
not in the selection. When there is no game to show, no menu SHALL open. A menu whose games leave the view
SHALL close and give the keyboard back to the library.

#### Scenario: After Escape
- **WHEN** the user clears the selection with Escape and presses Shift+F10
- **THEN** the focused game is selected and its menu opens

#### Scenario: The game leaves the view
- **WHEN** the menu of a game is open and the game leaves the view
- **THEN** the menu closes and the shortcuts of the library work

### Requirement: Shared games are a filter only where they exist
The filter for shared games SHALL be offered only when a store of the library names shared access, when
there are shared games, or while this filter is on.

#### Scenario: No store with shared games
- **WHEN** no store names shared access and the user opens the filters
- **THEN** the availability choices hold no shared games

#### Scenario: The filter is on
- **WHEN** the filter is on and the store with shared games is turned off
- **THEN** the filter is still offered, so that the user can turn it off

### Requirement: Notices do not promise an unknown time
When a store cannot be reached, the notice SHALL say that the application tries again with the next check,
SHALL offer to try now, and SHALL NOT give a time that the application does not know.

#### Scenario: A store cannot be reached
- **WHEN** the catalogue of a store cannot be read because the store cannot be reached
- **THEN** the notice names the store, says that the games are still available, and gives no number of
  minutes

### Requirement: The removal window names the game
The window that removes a game from the library SHALL name this game, also when its row is not in the
present view. A general name SHALL be in the language of the interface.

#### Scenario: The row is not visible
- **WHEN** the window is open in Portuguese and a filter hides the row of the game
- **THEN** the title of the window still has the name of the game and no English words around it
