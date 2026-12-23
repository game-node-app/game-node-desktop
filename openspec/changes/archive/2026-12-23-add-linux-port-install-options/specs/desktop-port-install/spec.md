# Spec Delta

## Purpose

This delta adds two Linux install options to the PC ports flow: a remembered preference for the
kind of Linux build an install uses, and a search for the player's own copy of a game inside
folders the list holds. Windows behavior is unchanged.

## MODIFIED Requirements

### Requirement: Native Linux installs use Linux assets

On Linux the host SHALL install AppImages, bare executables, zip and 7z archives, tar and gzip/xz/zstd/bzip2-compressed tar archives, and `.deb` data archives, SHALL reject other formats with a translated reason until they are supported, and SHALL reject Windows-only assets before download. When a release offers more than one asset the host can install, the host SHALL apply the remembered install format preference (see *Linux install format preference*) after the format and host-architecture checks and before the architecture ranking. After copying or extracting the asset, the host SHALL make the registered executable executable before validation. The result SHALL follow the same provenance, playtime, cancellation, recovery and no-partial-registration rules as Windows.

#### Scenario: Linux AppImage release

- **WHEN** the selected release contains a verified Linux AppImage and the recipe has no Linux-unavailable requirement
- **THEN** the host installs it in the chosen folder, makes it executable, validates it and registers the DRM-free entry

#### Scenario: Linux zip release

- **WHEN** the selected Linux asset is a zip whose game binary has no execute permission recorded or whose archive format records none
- **THEN** after extraction the registered executable is executable and the install registers it instead of failing validation

#### Scenario: Windows-only release

- **WHEN** the selected release contains only Windows assets
- **THEN** the host refuses the Linux install before downloading and reports the Windows-only reason

#### Scenario: Preferred kind chosen from two installable assets

- **WHEN** a release publishes a Linux AppImage and a Linux tar.gz for the host architecture, and the remembered preference is *AppImage*
- **THEN** the host installs the AppImage, and the fallback rules of *Linux install format preference* apply when the preferred kind is absent

### Requirement: Guided setup asks for the user's own files

For each setup file in the merged recipe, the install SHALL show its label and prompt and ask the user to choose a file or folder of the declared kind and extensions. A slot that can be produced from console packages SHALL open on its package choice, with the extracted-folder choice as a visible, keyboard-operable alternative. Required slots SHALL block the install until filled. Optional slots SHALL be skippable. The application SHALL NOT download game content and SHALL NOT suggest sources outside the user's own files. On the user's request, and only inside the folders the list holds and leaves enabled (edited in Settings or in the install dialog), it MAY search the user's own files and offer the matches as choices (see *Copy search is limited to listed folders*); it SHALL NOT contact an external source to find or suggest game content.

#### Scenario: Required folder

- **WHEN** a recipe requires a game folder and the user has not chosen one
- **THEN** Install stays disabled with a caption naming the missing folder

#### Scenario: Package-capable slot

- **WHEN** a recipe slot can be produced from console packages and the user has not chosen a source
- **THEN** the slot shows the base-package choice first and offers the extracted folder as the other choice of the same control

#### Scenario: Optional file

- **WHEN** a recipe slot is marked not required
- **THEN** the user can continue without choosing it

#### Scenario: Search stays inside the listed folders

- **WHEN** the user asks for a copy search for a slot
- **THEN** the host reads only the enabled folders listed in Settings and offers only files or folders it found there, without contacting an external source

## ADDED Requirements

### Requirement: Linux install format preference

The host SHALL remember how a Linux port install should be taken: *Automatic* (default), *AppImage* or *Extracted files* (archive). The preference SHALL only order installable, checksummed assets, and SHALL NOT change the release, the asset filter, the architecture ranking or availability. When no asset of the preferred kind qualifies, selection SHALL prefer a checksummed asset and otherwise fall back to *Automatic*. Availability and the plan SHALL agree. Windows SHALL ignore it.

#### Scenario: Automatic

- **WHEN** the preference is *Automatic* and a release has a Linux AppImage and a Linux tar.gz
- **THEN** asset selection is identical to the ranking that existed before this preference

#### Scenario: Preference never blocks an entry

- **WHEN** the preference is *AppImage*, a release has only a Linux zip, and the entry was installable before
- **THEN** the entry stays installable and reports no new block reason

#### Scenario: Preferred kind cannot run on the host

- **WHEN** the preference is *AppImage*, the only AppImage is built for ARM64, a Linux x86_64 zip exists, and the host is x86_64
- **THEN** the host installs the zip instead of reporting the architecture reason

#### Scenario: Preferred kind without a checksum

- **WHEN** the preference is *AppImage*, the release's AppImage has no checksum and a zip has one
- **THEN** the host installs the zip instead of failing the install with the missing-checksum reason

#### Scenario: Extracted files covers every archive format

- **WHEN** the preference is *Extracted files* and the release publishes a `.deb` and an AppImage for the host
- **THEN** the host installs the `.deb`

#### Scenario: A bare executable is neither kind

- **WHEN** the preference is *AppImage* and the release publishes only a bare Linux executable
- **THEN** the host installs the executable instead of reporting that no asset exists

#### Scenario: Detail pane and plan agree

- **WHEN** the preference is *AppImage* and the entry's details are loaded
- **THEN** the asset named by the detail pane is the asset the install plan selects

#### Scenario: Windows install

- **WHEN** the running platform is Windows
- **THEN** the preference is not applied and asset selection is unchanged

### Requirement: Copy search is limited to listed folders

On Linux builds, guided setup SHALL search only in the folders the list holds and leaves enabled. A master switch, on by default, SHALL gate searches. The list SHALL hold at most ten folders and SHALL refuse one that is a symbolic link, resolves to the app-data folder, is the filesystem root, or resolves inside `/proc`, `/sys` or `/dev`. Settings SHALL pre-list Downloads as *Suggested*, enabled. A disabled folder SHALL NOT be read inside an enabled one. The manual picker SHALL stay available.

#### Scenario: First open

- **WHEN** the user opens Ports for the first time
- **THEN** the switch is on, and Downloads is listed as *Suggested* and enabled with no other folder

#### Scenario: Install before opening Settings

- **WHEN** the player opens a searchable slot before changing anything in Settings
- **THEN** guided setup offers *Search my folders* and searches the suggested Downloads folder

#### Scenario: Switch off

- **WHEN** the copy-search switch is off and the user opens a slot
- **THEN** no search entry point starts a scan and the manual picker works as today

#### Scenario: Suggested folder removed

- **WHEN** the user removes Downloads from the list and adds one folder
- **THEN** only that folder is searched

#### Scenario: Disabled folder inside an enabled one

- **WHEN** the user lists and enables the home folder, and lists Downloads but disables it
- **THEN** the search reads the home folder without reading Downloads or its children

#### Scenario: Folder on another disk

- **WHEN** the user adds `/mnt/games`
- **THEN** the folder is accepted and searched like any other listed folder

#### Scenario: Add a folder from the search

- **WHEN** the player searches and wants another folder
- **THEN** the search panel offers *Add folder*, which opens the native picker and re-runs the search with that folder enabled

#### Scenario: Edit the list in the install dialog

- **WHEN** the player opens the search for a slot
- **THEN** the dialog lists every effective folder — the GameNode defaults and the ones the player added — with an enable toggle and a remove action, plus *Add folder*, and re-runs the search after a change

#### Scenario: No listed folder

- **WHEN** the switch is on and the user removes every folder
- **THEN** the search reports that no folder is listed and offers to add a folder or open Settings, without reading any path

#### Scenario: No enabled folder

- **WHEN** the switch is on and every listed folder is unchecked
- **THEN** the search reports that no folder is enabled and reads no path

#### Scenario: Ten folders listed

- **WHEN** the list already holds ten folders
- **THEN** adding another folder is unavailable and the panel explains the limit

#### Scenario: Same folder twice

- **WHEN** the user adds a folder already in the list
- **THEN** the duplicate is refused and the existing entry is kept

#### Scenario: Folder inside the app data

- **WHEN** the user adds, or a patch names, the app-data folder or one of its children
- **THEN** the entry is refused

#### Scenario: Symbolic link to the app data

- **WHEN** a patch names a folder that is a symbolic link resolving to the app-data folder
- **THEN** the entry is refused, and a stored entry that became such a link is not read

#### Scenario: System folder

- **WHEN** a patch names `/`, `/proc`, `/sys`, `/dev` or a folder inside the last three
- **THEN** the entry is refused

### Requirement: Copy search is bounded, read-only and on demand

A search SHALL run on request only, for one slot, over enabled folders. Each folder SHALL use the same depth and entry budget; one folder's limits SHALL NOT shorten another, and the search SHALL keep at most the capped number of candidates while it walks, never stopping a walk. A directory reachable from two folders SHALL be read once. It SHALL NOT follow symbolic links, SHALL skip unreadable folders, SHALL stop on cancel, SHALL NOT write or persist results, and SHALL NOT log searched paths.

#### Scenario: Deep tree

- **WHEN** a listed folder holds thousands of nested files and the wanted copy is not among the visited entries
- **THEN** the search stops at that folder's limits and reports no match instead of running unbounded

#### Scenario: Limit reached in one folder

- **WHEN** a folder reaches the entry limit before a second folder starts
- **THEN** the second folder is still searched with its own budget

#### Scenario: Result cap reached

- **WHEN** one folder alone fills the search's result cap
- **THEN** the remaining folders are still walked, and their matches appear only as far as the cap allows

#### Scenario: Enabled folder inside another enabled folder

- **WHEN** the home folder and Downloads inside it are both enabled
- **THEN** each file is read once, and Downloads is walked with its full depth from its own entry

#### Scenario: Symbolic link loop

- **WHEN** a listed folder contains a symbolic link pointing to one of its ancestors
- **THEN** the search does not follow it and terminates

#### Scenario: Unreadable folder

- **WHEN** a listed folder or one of its children cannot be read
- **THEN** the search skips it and continues with the remaining folders

#### Scenario: User cancels

- **WHEN** the user cancels a search in progress
- **THEN** the search stops, returns no candidate, and the slot is left unchanged

#### Scenario: Empty result

- **WHEN** a search returns no candidate
- **THEN** the result offers to add a folder while fewer than ten are listed, and always offers the manual picker

### Requirement: One copy search runs at a time

The host SHALL run at most one copy search at a time across the application. A new search request SHALL cancel the running search, discard its results, and start the requested one.

#### Scenario: Second search while one runs

- **WHEN** a search is running and the user asks for another slot's copy, in the same setup or another one
- **THEN** the running search stops, its results are discarded, and the requested search starts

### Requirement: Copy search skips hidden and app-data folders and delivery partials

A search SHALL NOT descend into a directory whose name starts with `.`, into the GameNode app-data folder, into a `.gamenode-partial` folder, or return a `.gamenode-copy-*` file, so private folders, the host's own data and an unfinished plugin delivery are never offered as the user's copy. A hidden folder the user adds as a root SHALL be searched; its hidden children SHALL NOT be.

#### Scenario: Hidden folder under an enabled folder

- **WHEN** an enabled folder contains a hidden directory, such as `.ssh`
- **THEN** the search does not read it or its children

#### Scenario: App data under an enabled home folder

- **WHEN** an enabled folder contains the GameNode app-data folder
- **THEN** the search does not read the app-data folder or its children

#### Scenario: Partial in Downloads

- **WHEN** Downloads holds a plugin delivery partial with the slot's extension under `.gamenode-partial`
- **THEN** the search does not return it

#### Scenario: Interrupted promotion copy

- **WHEN** a listed folder holds a `.gamenode-copy-*` file left by an interrupted delivery
- **THEN** the search does not return it

### Requirement: Copy search results are suggestions

A search SHALL return a short ranked list with each candidate's path, source folder and, for files, size. The host SHALL keep the candidates and identify each by an opaque ID. The user SHALL choose one explicitly, and the host SHALL NOT select, copy or place a candidate on its own.

#### Scenario: Match accepted

- **WHEN** the user selects a found copy that satisfies the slot's extensions or `contains` markers
- **THEN** the slot shows the accepted selection and the install can start

#### Scenario: Match rejected by checksum

- **WHEN** the user selects a found copy whose checksum is not one the catalog accepts
- **THEN** the slot reports the same rejection a manual pick would and the install stays blocked

#### Scenario: Search closed without a choice

- **WHEN** the user closes the search without choosing a match
- **THEN** the slot keeps whatever selection it had before

### Requirement: An accepted candidate is re-checked

The acceptance request SHALL name a candidate ID, never a path. The host SHALL refuse an ID that is not from the latest search for that slot and, before accepting, SHALL re-check that the candidate is not a symbolic link, is not in the app-data folder and is inside an enabled folder. The accepted path SHALL then go through the same slot validation and checksums as a manual pick; placement stays in the install job.

#### Scenario: Path not from the search

- **WHEN** an acceptance request names an unknown ID or carries a path instead of an ID
- **THEN** the host refuses it without reading the path

#### Scenario: Candidate replaced after the search

- **WHEN** a found file is replaced by a symbolic link before the user accepts it
- **THEN** the acceptance is refused
