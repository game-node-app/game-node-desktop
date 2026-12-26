# Spec Delta

## MODIFIED Requirements

### Requirement: Add a game from one executable selection

The application SHALL offer Add game in the library toolbar and empty state. Selecting a valid
Windows game executable on Windows, or a game folder or executable on Linux, SHALL create a
playable DRM-free entry; a Linux folder SHALL yield its executable. Enrichment SHALL run in the
background and cancelling SHALL create nothing.

#### Scenario: Quick add
- **WHEN** the user chooses Add game and selects `F:\NonSteamLibrary\Celeste\Celeste.exe`
- **THEN** the entry is persisted and playable without a second metadata selection
- **AND** title inference, matching and save support are resolved asynchronously

#### Scenario: Add from a folder on Linux
- **WHEN** the user chooses Add game and selects `~/aoe2`, which contains `Empires2.exe` and maintenance executables
- **THEN** one playable entry is created with the game executable and a title from the executable or folder
- **AND** no title, match or runtime selection is required before the entry exists

#### Scenario: Several executables on Linux
- **WHEN** the chosen Linux folder contains more than one plausible game executable
- **THEN** the application asks which executable is the launch target and creates nothing until the user confirms

#### Scenario: No Windows game executable on Linux
- **WHEN** the chosen Linux folder contains no plausible Windows game executable
- **THEN** no entry is created and the add flow explains the problem

#### Scenario: Add offline
- **WHEN** a user, signed in or not, adds a game while offline
- **THEN** the entry is added with a local title and matching is tried again later
- **AND** Play explains any missing runtime instead of inventing one

#### Scenario: Invalid selection
- **WHEN** the selection is missing or is not a supported executable or game folder
- **THEN** no entry is created and the picker or add flow explains the problem

### Requirement: Watched folder discovery

On Windows, folder monitoring SHALL be opt-in. Recognized installations with positive game evidence
SHALL be added automatically using a preferred launch executable. Ambiguous or incomplete
discoveries SHALL appear as candidates until approved, showing title, folder, executable, evidence
and ambiguities with Add selected, Ignore and executable correction. Discovery SHALL never execute
candidates.

#### Scenario: Add a recognized installation
- **WHEN** a watched folder scan finds a recognized DRM-free installation that is not already registered or ignored
- **THEN** it is added to the library with a preferred executable, and matching and save-profile resolution begin in the background

#### Scenario: Preferred executable among multiple targets
- **WHEN** a recognized watched installation contains both 32-bit and 64-bit game executables
- **THEN** discovery selects a preferred executable and adds the game automatically, while Game settings lets the user switch to another detected executable

#### Scenario: Review ambiguous discoveries
- **WHEN** the user watches `F:\NonSteamLibrary` and discovery finds two plausible but ambiguously identified games
- **THEN** a review list offers both candidates and neither is tracked, launched or backed up before approval

#### Scenario: Background discovery
- **WHEN** an ambiguous or incomplete game installation is copied into a watched folder while the window is hidden
- **THEN** it becomes a pending review item without interrupting play or opening the window

## ADDED Requirements

### Requirement: Linux manual games use the Windows-game runtime

On Linux, manual DRM-free games SHALL support adding, editing, repairing, matching, covers, removing and
launching through `desktop-windows-game-runtime`. Watched-folder discovery, folder checks, save backups and game
tools SHALL remain Windows-only. Removing a registration SHALL keep the game files and prefix on disk.

#### Scenario: Launch a Linux manual game
- **WHEN** the user adds `~/aoe2/Empires2.exe` on Linux and confirms the required runtime downloads
- **THEN** Play prepares or reuses the profile and starts the game through the selected Proton runtime

#### Scenario: Windows-only controls stay hidden
- **WHEN** the user opens a Linux manual game or the Jogos DRM-free settings
- **THEN** watched-folder, folder-check, backup and game-tool controls are not offered

#### Scenario: Remove a Linux registration
- **WHEN** the user removes the Age of Empires II entry on Linux
- **THEN** the entry disappears from the library while `~/aoe2` and its Proton prefix stay on disk
