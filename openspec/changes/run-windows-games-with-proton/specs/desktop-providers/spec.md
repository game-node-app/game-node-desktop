# Spec Delta

## MODIFIED Requirements

### Requirement: The DRM-free provider is part of the application
The application SHALL have one provider of its own, not a plugin: id `manual`, display name
DRM-free, playtime source `manual`. On Windows and Linux its scan SHALL read approved local
registrations; on other systems it SHALL list nothing. Its ids SHALL be installation identities
rather than catalog or save-manifest ids. Unapproved folder discoveries SHALL never be scanner
records. It SHALL not declare a store counter, an install action or an account.

#### Scenario: Scan manual registrations
- **WHEN** a scan runs after an executable was manually added
- **THEN** its `manual:<installation id>` entry appears alongside Steam entries without requiring another picker interaction

#### Scenario: GameNode identity changes
- **WHEN** the GameNode match or Ludusavi profile changes
- **THEN** the provider id, installation id and `manual` playtime source stay unchanged

#### Scenario: DRM-free outside Windows
- **WHEN** the application runs on Linux after a game was added from a folder or executable
- **THEN** the DRM-free provider lists its `manual:<installation id>` entry and Settings shows the DRM-free panel

### Requirement: Approved URI and executable game launch
Play, Install, Uninstall and Details SHALL open only the address of the store's own manifest, as one
argument without a shell. Play SHALL also start a game without a shell: the approved executable of a
DRM-free game on Windows, its approved Windows-game runner on Linux, or an approved store `target`.
DRM-free entries SHALL have no Install action; checks repeat before each start.

#### Scenario: Play a Steam game
- **WHEN** the user plays a detected Steam game
- **THEN** the OS opens `steam://rungameid/<id>` with the registered Steam handler

#### Scenario: Install through the store client
- **WHEN** the user chooses Install for a Steam game
- **THEN** the OS opens `steam://nav/games/details/<id>` and the application writes nothing to game folders

#### Scenario: Handler is missing
- **WHEN** the OS has no handler for the scheme or opening fails
- **THEN** the application shows a localized error naming the store and the library is unchanged

#### Scenario: Direct executable launch
- **WHEN** the user plays an available DRM-free entry on Windows
- **THEN** its approved executable is started with its stored argument list and working directory without invoking a shell

#### Scenario: Linux manual game launch
- **WHEN** the user plays an available DRM-free entry on Linux
- **THEN** it starts through its approved Windows-game runner without invoking a shell

#### Scenario: Program named by a store
- **WHEN** the user plays a game for the first time whose record names a `target`
- **THEN** the application shows the program and starts it only after the user approves it

#### Scenario: Escaping the registered folder
- **WHEN** an executable resolves through a replaced junction or symbolic link outside its registered game folder
- **THEN** launch is refused and the entry offers repair
