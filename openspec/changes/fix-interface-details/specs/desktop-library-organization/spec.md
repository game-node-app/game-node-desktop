# Spec Delta

## ADDED Requirements

### Requirement: The menu of a saved view works without a mouse
Each saved view in the sidebar SHALL have a visible button for its menu when the pointer or the focus is
on it, and the menu SHALL open from the keyboard. In the narrow sidebar, the menu key on the view SHALL
open it.

#### Scenario: Rename with the keyboard
- **WHEN** the user moves the focus to a saved view with Tab, reaches its menu button and presses Enter
- **THEN** the menu with Rename and Delete opens, and Escape gives the focus back to the button

#### Scenario: Narrow sidebar
- **WHEN** the sidebar is narrow and the user presses Shift+F10 on a saved view
- **THEN** the same menu opens
