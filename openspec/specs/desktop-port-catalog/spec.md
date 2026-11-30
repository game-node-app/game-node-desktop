# desktop-port-catalog Specification

## Purpose
Let people browse the community native PC ports and decompilation projects that run on Windows. Show which ones GameNode can install and what each needs from the user, and keep that information available offline, credited to its source and corrected by GameNode where the source is incomplete.

## Requirements

### Requirement: Catalog comes from the public upstream API
The host SHALL read the port catalog from the public Quiver Catalog API using only unauthenticated read-only GET requests over HTTPS. It SHALL page through the full listing, read an entry's releases and withdrawals when they are needed, and send no account, device or GameNode identifiers. It SHALL NOT call any upstream endpoint that writes, reports or reviews.

#### Scenario: First catalog fetch
- **WHEN** a signed-in user opens PC ports and no cached catalog exists
- **THEN** the host pages through the upstream listing in the background and shows entries once the first complete snapshot is stored
- **AND** the requests carry no authorization header, cookie or GameNode identity

#### Scenario: No write calls
- **WHEN** the user installs, cancels or fails an install
- **THEN** the application does not send a check, download-problem, review or other write request to the upstream

### Requirement: Catalog is cached and refreshed in the background
The host SHALL store the last complete catalog snapshot locally and show it immediately on later visits, including offline. It SHALL refresh automatically at most once per day while the application runs, and on demand through a Refresh action. A refresh SHALL replace the cached snapshot only after it completes and validates. Refreshing SHALL NOT block the UI.

#### Scenario: Offline visit
- **WHEN** the user opens PC ports without network access after a successful earlier fetch
- **THEN** the cached catalog is shown with the time it was last updated

#### Scenario: Refresh fails halfway
- **WHEN** a refresh loses its connection after some pages
- **THEN** the previous snapshot remains in use unchanged and the view reports that the refresh failed

#### Scenario: Daily refresh
- **WHEN** the cached snapshot is older than one day and the application is running
- **THEN** the host refreshes it in the background without user action

### Requirement: Degrade safely when the upstream changes or is unavailable
The host SHALL validate upstream responses against the fields it relies on. It SHALL skip individual entries it cannot interpret and SHALL treat an empty, unparseable or rejected listing as a failed refresh. When no usable snapshot exists, PC ports SHALL explain that the catalog is unavailable and offer Retry. Installed ports and their library entries SHALL keep working regardless.

#### Scenario: Unknown fields or entry shape
- **WHEN** the upstream adds fields or returns one entry missing its releases
- **THEN** unknown fields are ignored, that one entry is omitted, and the rest of the catalog updates

#### Scenario: Upstream blocks access
- **WHEN** the upstream answers every request with an error or an unexpected document
- **THEN** the cached snapshot stays in use, or the view shows the unavailable state with Retry if none exists
- **AND** installed ports remain launchable from the library

### Requirement: GameNode overlay corrects and extends entries
The application SHALL merge a GameNode overlay into the catalog, matched by the upstream's stable catalog id. The overlay SHALL be able to add or replace setup recipes, executable roles, extraction steps, GameNode game ids and edition notes, and hide an entry. A bundled overlay SHALL always be available, and a newer one from the GameNode repository SHALL replace it when it validates.

#### Scenario: Recipe added by the overlay
- **WHEN** the upstream entry for Lantern Engine has no setup files and the overlay defines a required game folder
- **THEN** the merged entry shows guided setup and asks for that folder during install

#### Scenario: Hidden entry
- **WHEN** the overlay marks a catalog id as hidden
- **THEN** that entry is not listed and cannot be installed, while an existing installation stays in the library

#### Scenario: Remote overlay is invalid
- **WHEN** the fetched overlay fails to parse or validate
- **THEN** the application keeps using the newest valid overlay it already has

### Requirement: Host-compatible entries are listed
PC ports SHALL list every merged entry that is not hidden and that supports the running platform, including entries without a setup recipe. On Windows an entry supports the platform when it supports Windows. On Linux an entry is listed when it supports Linux or Windows, so Linux-only entries are listed and Windows-only entries stay visible as blocked entries. macOS builds SHALL NOT list the catalog. The overlay SHALL NOT drop an entry for lacking Windows support before this platform rule is applied. Each entry SHALL show its name, original game, source console, project, and whether it offers guided setup, has a verified release, is pre-release only, or is already installed.

#### Scenario: Entry without a recipe
- **WHEN** an entry supports the running platform and has no setup files in the upstream or the overlay
- **THEN** it is listed without the guided-setup label and can still be installed

#### Scenario: Linux-only entry on Linux
- **WHEN** an entry supports only Linux and the application runs on Linux
- **THEN** it is listed and appears under the Native Linux filter

#### Scenario: Linux-only entry
- **WHEN** an entry supports only Linux and the application runs on Windows
- **THEN** it is not listed

### Requirement: Browse with grid, list, search and filters
PC ports SHALL offer grid and list views that are virtualized, keyboard-navigable and use the library's tile and selection treatment. It SHALL offer text search over names and game titles and filters for source console, guided setup, verified release and installed. Missing art SHALL fall back to a titled placeholder. The view and filters SHALL be remembered.

#### Scenario: Find a port
- **WHEN** the user types `bloodborne` in the search field
- **THEN** only entries whose name or game title matches are shown, without blocking input

#### Scenario: Filter to guided setup
- **WHEN** the user enables the guided setup filter and selects the PlayStation 4 console filter
- **THEN** only PlayStation 4 entries with a setup recipe are shown, with a visible way to clear the filters

#### Scenario: Restart keeps the view
- **WHEN** the user switches PC ports to list view, applies a filter and restarts the application
- **THEN** PC ports opens in list view with the same filter

### Requirement: Detail pane explains what an install needs
Selecting an entry SHALL show a detail pane with artwork, description, original game, developer, project source link, the licence when the overlay records one, the release that would be installed with its date and verification state, and each file or folder the user must supply with any accepted versions its recipe lists. The release file shown, including its name, size, checksum state and malware-scan state, SHALL be the asset that the install would select for the running platform, using the same selection the install plan uses. When no asset can be selected, the pane SHALL show the reason for the running platform. The pane SHALL list the platforms the entry supports and SHALL offer Install, or Open in library when the entry is installed.

#### Scenario: Inspect a guided entry
- **WHEN** the user selects an entry whose recipe requires a PS4 game folder
- **THEN** the pane lists that requirement, any accepted versions its recipe lists, and whether a console package can be used instead

#### Scenario: Installed entry
- **WHEN** the selected entry was installed by GameNode
- **THEN** the pane shows the installed version and folder and offers Open in library instead of Install

#### Scenario: Open the source
- **WHEN** the user activates the project source link
- **THEN** it opens in the system browser

#### Scenario: Linux shows the Linux asset
- **WHEN** the application runs on Linux and the selected release has `game-win64.zip` flagged by the malware scan and a clean `game-x86_64.AppImage`
- **THEN** the pane shows the AppImage's name, size and checksum state, shows no malware warning, and Install asks for no malware confirmation

### Requirement: Catalog source is credited as text
PC ports SHALL show the text "Port catalog by quiverlauncher.com" in the catalog view and in the detail pane, with a link that opens the site in the system browser. The application SHALL NOT display Quiver logos or icons or suggest that Quiver endorses GameNode. Each entry SHALL credit its port project and author as the upstream names them.

#### Scenario: Credit is visible
- **WHEN** the user opens PC ports
- **THEN** the credit text and link are visible without scrolling, and no Quiver logo is shown

### Requirement: Port catalog strings are translated
Every PC ports screen, filter, status, guided-setup step and error SHALL be available in English and Brazilian Portuguese. Port names, game titles, descriptions, recipe labels and release notes from the upstream SHALL be shown as received.

#### Scenario: Brazilian Portuguese catalog
- **WHEN** the application runs with a Brazilian Portuguese OS locale
- **THEN** PC ports controls and messages use Brazilian Portuguese, and entry descriptions and recipe labels are unchanged

### Requirement: Platform availability comes from the selected release
The host SHALL derive each entry's availability on the running platform from the selected release's assets and the recipe's requirements, using the same asset selection as the install plan. `supportedOS` SHALL only decide whether an entry is listed and how it is labelled before its release is known. An entry with no usable asset for the running platform SHALL be reported blocked with a reason instead of being treated as installable.

#### Scenario: Upstream claims Linux but the release has no Linux asset
- **WHEN** an entry lists Linux in `supportedOS` and its selected release contains only Windows assets
- **THEN** once the release details load, the entry is blocked on Linux with the no-Linux-asset reason, its Windows asset is never offered, and Install stays disabled

#### Scenario: Release has a native Linux asset
- **WHEN** the selected release contains a supported Linux asset and the recipe has no Linux-unavailable requirement
- **THEN** the entry is confirmed native on Linux and Install is enabled

#### Scenario: Linux asset only in an unsupported format
- **WHEN** the release's only Linux asset is a `.deb` or another format the host does not install
- **THEN** the entry is blocked on Linux with the unsupported-format reason

### Requirement: Availability is declared until release details load
Because the catalog listing carries no release assets, availability SHALL have three states: *declared* from `supportedOS` before the release details load, *native* when a supported asset exists and the recipe can run on the running platform, and *blocked* with a reason. The UI SHALL distinguish declared from native, SHALL enable Install only for native entries, and SHALL re-evaluate an entry when its release details arrive.

#### Scenario: Details not loaded yet
- **WHEN** a Linux entry declares Linux support and its release details have not loaded
- **THEN** the entry is labelled as declared for Linux and Install is not enabled until the details confirm a native asset

### Requirement: Linux platform filter separates native and Windows-only entries
The Linux catalog SHALL provide a persisted platform filter with **All** (the default), **Native Linux** and **Windows-only**. Native Linux SHALL show entries declared or native on Linux; Windows-only SHALL show entries without Linux support or blocked for lacking a Linux asset. An unknown stored value SHALL fall back to All. The filter SHALL only narrow the displayed list. Windows builds SHALL NOT show it.

#### Scenario: Filter native Linux
- **WHEN** the user selects Native Linux
- **THEN** only entries that support Linux remain visible, and the selection persists across restarts

#### Scenario: Filter Windows-only
- **WHEN** the user selects Windows-only on Linux
- **THEN** entries without Linux support remain visible and blocked, with the Windows-only explanation

#### Scenario: Unknown stored value
- **WHEN** the stored platform filter has a value this build does not know
- **THEN** the catalog opens with All selected

### Requirement: Blocked entries remain browsable and never install
A blocked entry SHALL remain selectable. Its detail pane SHALL show the platforms it supports and a translated reason Install is unavailable: Windows-only (Proton is not supported), no Linux asset, unsupported Linux format, a recipe that needs the Windows console-package tool, or a recipe not reviewed for Linux. Browsing a blocked entry SHALL NOT start a download, extraction, process launch or library registration, and the host SHALL refuse an install request for it before any such work.

#### Scenario: Windows-only entry on Linux
- **WHEN** the user opens an entry with no Linux support on Linux
- **THEN** the entry is visible, Install is disabled, and the pane explains that it is Windows-only and Proton is not supported

#### Scenario: Recipe requires console extraction
- **WHEN** an entry's only way to fill a required slot on Linux is the Windows console-package extraction tool
- **THEN** the entry is blocked with the console-extraction reason before any install starts
