# Spec Delta

## ADDED Requirements

### Requirement: DRM-free games are offered only on Windows
On a system without support for DRM-free games, no menu, page or guide SHALL offer to add a game by its
executable or to watch a folder. The application SHALL refuse such a request without a file dialog and
without saving a folder.

#### Scenario: The first page on Linux
- **WHEN** the user looks at the first page, the sidebar and the empty library on Linux
- **THEN** none of them offers to add a game or to choose a folder

#### Scenario: A request that comes anyway
- **WHEN** the engine receives the request to watch a folder on Linux
- **THEN** it answers that this is not available on this system, opens no dialog and saves nothing
