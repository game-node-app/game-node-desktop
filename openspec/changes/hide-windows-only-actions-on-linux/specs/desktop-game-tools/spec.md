# Spec Delta

## ADDED Requirements

### Requirement: Game tools are offered only on Windows
On a system without support for game tools, the menus and the details of a game SHALL NOT offer them, and
the application SHALL refuse to install, update or fetch them. When a game already has an installed tool,
the application SHALL still offer to remove it.

#### Scenario: A game on Linux
- **WHEN** the user opens the menu or the details of a game without a tool on Linux
- **THEN** Game tools is not there, and the application does not look for new versions of tools

#### Scenario: A tool from an earlier version
- **WHEN** a game on Linux has a tool that an earlier version of the application installed
- **THEN** Game tools opens for this game and offers only to remove the tool
