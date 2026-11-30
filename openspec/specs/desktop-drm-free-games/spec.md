# desktop-drm-free-games Specification

## Purpose

Make locally installed DRM-free Windows games easy to add, identify, launch and maintain, automatically adding recognized games while routing ambiguous discoveries through review so unrelated programs stay out of the library.

## Requirements

### Requirement: Add a game from one executable selection
The application SHALL offer Add game in the library toolbar and empty state. Selecting a valid Windows game executable SHALL create a playable DRM-free entry without requiring a title, GameNode match or save profile. Enrichment SHALL run in the background. Cancelling SHALL create nothing.

#### Scenario: Quick add
- **WHEN** the user chooses Add game and selects `F:\NonSteamLibrary\Celeste\Celeste.exe`
- **THEN** the entry is persisted and playable without a second metadata selection
- **AND** title inference, matching and save support are resolved asynchronously

#### Scenario: Add offline
- **WHEN** a signed-in user with a cached library selects an executable while offline
- **THEN** the entry is added and playable with a local title and matching is retried when access is verified

#### Scenario: Invalid selection
- **WHEN** the selection is missing, is a directory, or is not a supported executable
- **THEN** no entry is created and the picker or add flow explains the problem

### Requirement: Installation identity survives repairs
Each manual installation SHALL have a stable provider-local identity independent of its title, executable path and GameNode match. Re-adding the same canonical executable SHALL select its existing entry. Different installations SHALL remain separate even when they match the same GameNode game.

#### Scenario: Duplicate selection
- **WHEN** an executable already added is selected through a different path spelling or junction
- **THEN** the application selects the existing entry without duplicating it

#### Scenario: Two copies
- **WHEN** two different installations of the same game are added
- **THEN** each has its own launch settings, identity and backup history

### Requirement: Editable executable and tracking settings
A DRM-free entry SHALL expose its title, game folder, executable, working directory, argument list and tracked game executables for editing. Simple adds SHALL infer usable defaults. Ambiguous game-folder or executable choices SHALL remain visible and correctable; a watched library root SHALL NOT become a game's tracking folder.

#### Scenario: Nested executable
- **WHEN** a game is added from `F:\NonSteamLibrary\Foo\Binaries\Win64\Foo.exe`
- **THEN** the application proposes the evidenced game root when available and otherwise uses a conservative folder
- **AND** the user can correct the root and working directory without recreating the entry

#### Scenario: Launcher needs configuration
- **WHEN** the selected executable starts another game executable that cannot be identified reliably
- **THEN** the entry stays launchable and exposes a way to select the actual game executable for tracking

### Requirement: Watched folder discovery
Folder monitoring SHALL be opt-in. Recognized installations with positive game evidence SHALL be added to the library automatically using a preferred launch executable. Ambiguous or incomplete discoveries SHALL appear as candidates outside the library until the user approves them. The review SHALL show the inferred title, folder, executable, recognition evidence and ambiguities, and SHALL support Add selected, Ignore and executable correction. Discovery SHALL never execute candidates.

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

### Requirement: Discovery filters non-game executables
Discovery SHALL require positive game evidence beyond an `.exe` extension or fuzzy folder-name similarity. Known setup, uninstall, updater, crash reporter, redistributable and support-tool candidates SHALL be excluded as primary games. Several possible launch targets in one installation SHALL remain one game installation; discovery SHALL select a preferred executable when evidence allows and otherwise create one unresolved candidate for review.

#### Scenario: Installer beside the game
- **WHEN** a recognized game folder contains a game executable, `unins000.exe` and a redistributable installer
- **THEN** discovery excludes the maintenance executables as games and adds only the recognized game using its preferred executable when available

#### Scenario: Unknown folder
- **WHEN** a folder contains only unidentified executables and no positive game evidence
- **THEN** it is omitted from game candidates and Add game remains available for explicit selection

#### Scenario: Several launch targets need review
- **WHEN** an installation has several plausible game executables and evidence cannot determine a preferred launch target
- **THEN** one review item asks the user to choose a launch target before adding, and the targets do not appear as separate games

### Requirement: Folder monitoring is bounded and resilient
Monitoring SHALL process only selected roots, coalesce filesystem events and reconcile missed events on startup and rescan. Work SHALL remain off the UI thread with bounded traversal and cancellation. Overlapping roots SHALL not duplicate candidates. Inaccessible folders and links outside selected roots SHALL not trigger unbounded scans or deletion of existing entries.

#### Scenario: Large copy operation
- **WHEN** hundreds of files arrive in a watched folder
- **THEN** discovery coalesces events while the library remains responsive and each installation appears at most once

#### Scenario: Drive unplugged
- **WHEN** a watched drive becomes unavailable
- **THEN** the folder is shown as unavailable, entries and review decisions are retained, and discovery resumes after reconnection

### Requirement: Repair and remove local entries
Unavailable manual entries SHALL remain visible with Locate executable and Remove actions. Repair SHALL retain identity, matches, playtime and backup history. Removal SHALL only remove the registration and suppress rediscovery until explicitly reconsidered; it SHALL NOT delete installed game files, live saves or backup archives. Removing a watch SHALL stop discovery without removing approved games.

#### Scenario: Move a game
- **WHEN** an executable has moved and the user locates its new path
- **THEN** the same entry becomes playable with its existing history and matches

#### Scenario: Remove a game registration
- **WHEN** the user removes a DRM-free entry and the watched folder rescans
- **THEN** the entry is absent and is not suggested again until the user resets its ignored state or explicitly adds it
- **AND** the installation, saves and backup archives remain on disk

### Requirement: Port installs create DRM-free entries
A completed port install SHALL create a DRM-free entry with the same identity, launch, tracking, playtime, backup, repair and removal behaviour as an entry added by hand. The entry SHALL record its port provenance: catalog id, port name, installed release version and install folder. It SHALL be listed under the DRM-free provider.

#### Scenario: Port entry behaves like a manual entry
- **WHEN** a port install completes and the user opens the entry's settings
- **THEN** its title, folder, executable, working directory, arguments and tracked executables are editable as for any DRM-free entry

#### Scenario: Provenance is shown
- **WHEN** the user selects a port-installed entry in the library
- **THEN** the detail pane shows the port name and installed version with a link to its PC ports entry

### Requirement: Port entries launch through the launcher and track gameplay
When the port overlay names a launcher executable and gameplay executables, the entry SHALL launch the launcher and SHALL track play time while a gameplay executable runs. When it names neither, the registered executable SHALL be both launched and tracked. Recipe arguments SHALL be prepended to any arguments the user adds.

#### Scenario: Launcher starts the game
- **WHEN** the user plays a Lantern Engine entry, the launcher starts, and the launcher then starts `Bloodborne.exe`
- **THEN** the session is attributed to the entry while `Bloodborne.exe` runs

#### Scenario: Recipe argument and user argument
- **WHEN** a recipe passes `--iso <path>` and the user adds `--fullscreen`
- **THEN** the port starts with `--iso <path> --fullscreen`

### Requirement: Removing a port entry keeps its files
Removing a port-installed entry SHALL follow the same rules as removing any DRM-free entry: it SHALL remove only the registration and SHALL NOT delete the install folder, copied game files, saves or backups. The removal confirmation SHALL show the install folder with an Open folder action. Watched-folder discovery SHALL NOT suggest the removed port again until reconsidered.

#### Scenario: Remove a port
- **WHEN** the user removes a port-installed entry and confirms
- **THEN** the entry disappears from the library, the install folder and its copied dump remain on disk, and PC ports shows the entry as not installed
