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
Unavailable manual entries SHALL remain visible with Locate executable and Remove actions. Repair SHALL retain identity, matches, playtime and backup history. Removal SHALL only remove the registration; it SHALL NOT delete installed game files, live saves or backup archives. Remove SHALL offer two explicit choices, each describing its consequence: remove and suppress rediscovery until explicitly reconsidered (the default), or only remove so a later scan can find it again. Removing a watch SHALL stop discovery without removing approved games.

#### Scenario: Move a game
- **WHEN** an executable has moved and the user locates its new path
- **THEN** the same entry becomes playable with its existing history and matches

#### Scenario: Remove a game registration
- **WHEN** the user removes a DRM-free entry with the default choice and the watched folder rescans
- **THEN** the entry is absent and is not suggested again until the user resets its ignored state or explicitly adds it
- **AND** the installation, saves and backup archives remain on disk

#### Scenario: Only remove
- **WHEN** the user chooses Just remove for an entry in a watched folder and the folder rescans
- **THEN** the installation can be discovered again
- **AND** the installation, saves and backup archives remain on disk

### Requirement: Custom cover for a DRM-free game
Game settings SHALL let the user choose a local image as a DRM-free game's cover. The image SHALL be copied into the application's cover cache, so moving or deleting the original does not affect it, and SHALL take precedence over the GameNode cover. The user SHALL be able to return to the GameNode cover. Files that are not a readable PNG, JPEG or WebP image SHALL be rejected with a localized error.

#### Scenario: Change the cover
- **WHEN** the user chooses Change cover and picks a PNG for a DRM-free game, then saves
- **THEN** the library, detail pane and dialogs show that image for the game, also after the original file is deleted

#### Scenario: Matched game with a custom cover
- **WHEN** a DRM-free game with a custom cover is matched to a GameNode game
- **THEN** the custom cover is still shown

#### Scenario: Back to the GameNode cover
- **WHEN** the user chooses Use the GameNode cover and saves
- **THEN** the custom image is no longer shown and the GameNode cover, or the title placeholder, is shown

#### Scenario: Unreadable image
- **WHEN** the chosen file is not a readable image
- **THEN** an error is shown and the cover is unchanged

#### Scenario: Cancel keeps the old cover
- **WHEN** the user picks an image and then cancels Game settings
- **THEN** the previous cover is still shown

### Requirement: Discovery review suggests matches and flags likely non-games
The discovered-games review SHALL show, for each candidate, its title, folder, chosen executable and the most confident GameNode match suggestion at 40% or more, or that there is none. Candidates without positive game evidence whose executable or folder looks like an installer, redistributable or tool SHALL be marked probably not a game and SHALL start unchecked; other candidates SHALL start checked.

#### Scenario: Suggested match
- **WHEN** a candidate "Moss & Machine" is discovered while GameNode can be reached
- **THEN** its row shows the suggested GameNode game with its year, and adding it applies that suggestion as an automatic match

#### Scenario: Probably not a game
- **WHEN** a candidate's only executable is `vc_redist.x64.exe` in an `Instaladores` folder
- **THEN** its row says probably not a game and it is unchecked

#### Scenario: Offline review
- **WHEN** GameNode cannot be reached while the review is open
- **THEN** rows show no suggestion and the review can still add or ignore candidates

### Requirement: Ignoring discoveries can allow rediscovery
Ignore selected SHALL hide the selected candidates from the review. When the user leaves "Allow rediscovery in future scans" checked, ignored candidates SHALL be forgotten so a later scan can propose them again; when unchecked, they SHALL stay ignored until the user resets ignored items.

#### Scenario: Ignore with rediscovery
- **WHEN** the user ignores a candidate with rediscovery allowed and the folder is scanned again
- **THEN** the candidate appears in the review again

#### Scenario: Ignore permanently
- **WHEN** the user ignores a candidate with rediscovery not allowed and the folder is scanned again
- **THEN** the candidate does not appear until ignored items are reset

### Requirement: Tracking conflicts show both entries
When a DRM-free registration would track a game already tracked by a store entry, the application SHALL show both entries side by side, with title, cover, source and the store entry's playtime or the registration's folder, and SHALL offer using the existing entry or moving tracking to the DRM-free registration. Either choice SHALL count playtime once.

#### Scenario: Conflict with a Steam game
- **WHEN** the user registers a DRM-free copy of a game already tracked through Steam with 15 hours
- **THEN** the dialog shows the Steam entry with 15 h and the DRM-free entry with its folder, and the chosen entry alone tracks future sessions

#### Scenario: Cancel the conflict
- **WHEN** the user cancels the conflict dialog
- **THEN** tracking stays with the store entry and the DRM-free registration is not saved

### Requirement: Discovery preferences
Two preferences SHALL control watched-folder discovery, both on by default: "Check when GameNode starts" reconciles every watched folder at start, and "Watch for changes in real time" monitors watched folders for filesystem changes while the application runs. With either off, folders SHALL still be checked on demand ("Check all now", per-folder "Check") and on rescans. Turning real-time watching off SHALL stop monitoring immediately.

#### Scenario: No check at startup
- **WHEN** "Check when GameNode starts" is off and the application starts
- **THEN** no watched folder is traversed at start, and the last check time is unchanged

#### Scenario: Real-time watching off
- **WHEN** "Watch for changes in real time" is off and a game is copied into a watched folder
- **THEN** nothing is discovered until the user checks the folder or all folders

#### Scenario: Turn real-time watching back on
- **WHEN** the user turns real-time watching on again
- **THEN** monitoring resumes and missed changes are reconciled in the background

### Requirement: Watched folder status
For each watched folder the application SHALL report the number of library entries it holds, the time of its last completed check, and whether it is being checked, available or unavailable, with the time it became unavailable. A single folder SHALL be checkable on its own, off the UI thread. An unavailable folder SHALL keep its entries and count, and SHALL NOT be checked until it is reachable again.

#### Scenario: Folder count and last check
- **WHEN** a check of `D:\Jogos` completes with 18 entries
- **THEN** the folder reports 18 games and the completion time

#### Scenario: Check one folder
- **WHEN** the user checks `E:\Itch` while other folders are idle
- **THEN** only `E:\Itch` is traversed, it reports checking until done, and the others keep their state

#### Scenario: Drive comes back
- **WHEN** an unavailable folder's drive is reconnected
- **THEN** the folder becomes available and is reconciled in the background
