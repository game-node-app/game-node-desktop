# Spec Delta

## Purpose

This delta adds two Linux install options to the PC ports flow: a remembered preference for the
kind of Linux build an install uses, and an opt-in search for the player's own copy of a game
inside folders the player lists. Windows behavior is unchanged.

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
- **THEN** the host installs the AppImage

#### Scenario: Preferred kind absent

- **WHEN** the remembered preference is *Extracted files* and a release publishes only a Linux AppImage
- **THEN** the host installs the AppImage instead of reporting that no asset exists

### Requirement: Guided setup asks for the user's own files

For each setup file in the merged recipe, the install SHALL show its label and prompt and ask the user to choose a file or folder of the declared kind and extensions. A slot that can be produced from console packages SHALL open on its package choice, with the extracted-folder choice as a visible, keyboard-operable alternative. Required slots SHALL block the install until filled. Optional slots SHALL be skippable. The application SHALL NOT download game content and SHALL NOT suggest sources outside the user's own files. On the user's request, and only inside the folders the user listed in Settings, it MAY search the user's own files and offer the matches as choices (see *Copy search is opt-in and limited to listed folders*); it SHALL NOT contact an external source to find or suggest game content.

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

The host SHALL remember how a Linux port install should be taken: *Automatic* (default), *AppImage* or *Extracted files* (archive). The preference SHALL only order assets the host can already install, and SHALL NOT change the release, the asset filter, the architecture ranking or availability. When the preferred kind is absent, selection SHALL fall back to *Automatic*. Availability and the plan SHALL use the same preference. Windows SHALL ignore it.

#### Scenario: Automatic

- **WHEN** the preference is *Automatic* and a release has a Linux AppImage and a Linux tar.gz
- **THEN** asset selection is identical to the ranking that existed before this preference

#### Scenario: Preference never blocks an entry

- **WHEN** the preference is *AppImage*, a release has only a Linux zip, and the entry was installable before
- **THEN** the entry stays installable and reports no new block reason

#### Scenario: Preferred kind cannot run on the host

- **WHEN** the preference is *AppImage*, the only AppImage is built for ARM64, a Linux x86_64 zip exists, and the host is x86_64
- **THEN** the host installs the zip instead of reporting the architecture reason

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

### Requirement: Copy search is opt-in and limited to listed folders

Guided setup SHALL search for a slot's copy only in folders the user lists in Settings. A master switch, off by default, SHALL gate every search; while off, no folder is read. The list SHALL hold at most ten folders, each enabled or not. Settings SHALL pre-list Downloads and the home folder as *Suggested*, enabled until changed, and the user SHALL be able to uncheck, remove or add folders. The manual picker SHALL always remain available.

#### Scenario: Switch off

- **WHEN** the copy-search switch is off and the user opens a slot
- **THEN** no search entry point starts a scan and the manual picker works as today

#### Scenario: Suggested folders removed

- **WHEN** the user unchecks Downloads and Home and adds one folder
- **THEN** only that folder is searched

#### Scenario: No listed folder

- **WHEN** the switch is on and the user removes every folder
- **THEN** the search reports that no folder is listed and offers to open Settings, without reading any path

#### Scenario: Ten folders listed

- **WHEN** the list already holds ten folders
- **THEN** adding another folder is unavailable and the panel explains the limit

#### Scenario: Same folder twice

- **WHEN** the user adds a folder already in the list
- **THEN** the duplicate is refused and the existing entry is kept

### Requirement: Each search folder has its own search mode

Every listed folder SHALL carry one of three modes — *Quick search*, *Normal search* or *Deep search* — that sets how deep and how much that folder's walk reads, and SHALL default to *Normal search*. The three modes SHALL be the only choices, and no folder SHALL carry a numeric depth or entry value. A change SHALL apply to that folder's next search without changing the other folders, and one folder reaching its mode's limits SHALL NOT shorten another folder's walk.

#### Scenario: Different modes

- **WHEN** one folder is set to *Quick search* and another to *Deep search*, and the copy sits deeper than the quick mode reaches
- **THEN** the quick folder stops at its own limits and the deep folder is walked deeper

#### Scenario: Limit reached in one folder

- **WHEN** a folder reaches its mode's entry limit before a second folder starts
- **THEN** the second folder is still searched with its own mode

### Requirement: Nested search folders are searched once

When an enabled folder is inside another enabled folder, the parent's walk SHALL skip the nested folder and its children, and the nested folder SHALL be walked as its own entry with its own mode. The rule SHALL hold regardless of the order the folders were added. A nested folder that is listed but disabled SHALL NOT be skipped by its parent. Two entries naming the same folder SHALL NOT both run.

#### Scenario: Suggested Home and Downloads

- **WHEN** Home and Downloads are enabled and Downloads is inside Home
- **THEN** Home's walk skips Downloads and Downloads is walked with its own mode

#### Scenario: Child added later

- **WHEN** the user adds a subfolder of an already listed folder
- **THEN** the parent stops visiting that subfolder and the new entry walks it

#### Scenario: Nested folder disabled

- **WHEN** a nested folder is listed but disabled
- **THEN** the parent walks it as part of the parent's search

#### Scenario: Three levels

- **WHEN** A contains B and B contains C, all enabled
- **THEN** A skips B and C, and B skips C, so each file is visited by one walk

#### Scenario: Same folder listed twice

- **WHEN** two entries name the same folder through different lexical paths, such as with `.` or a trailing separator
- **THEN** the folder is walked once and its files are not reported twice

### Requirement: An empty quick search offers a wider search

When a search returns no candidate and an enabled folder is in *Quick search*, the result SHALL offer to switch those folders to *Deep search* and re-run, as a persisted change. It SHALL also offer to add a folder while fewer than ten are listed; with ten, only the deeper-search offer appears. With no folder in *Quick search*, neither offer appears and the manual picker remains.

#### Scenario: Quick search finds nothing

- **WHEN** a slot's search runs with a *Quick search* folder and returns no candidate
- **THEN** the result offers *Deep search* and the add-folder action

#### Scenario: Ten folders and an empty quick search

- **WHEN** the same empty search happens with ten folders listed
- **THEN** only the *Deep search* action is offered

#### Scenario: Already deep

- **WHEN** every enabled folder is in *Normal search* or *Deep search* and the search is empty
- **THEN** no deeper-search action is offered and the user can pick the file manually

### Requirement: Copy search is bounded, read-only and on demand

A search SHALL start only on the user's request for one slot, SHALL read only the enabled listed folders, and SHALL limit depth, visited entries and results. It SHALL NOT follow symbolic links, SHALL skip unreadable folders, SHALL stop when the user cancels, SHALL NOT write to the searched folders, and SHALL NOT persist results.

#### Scenario: Deep tree

- **WHEN** a listed folder holds thousands of nested files and the wanted copy is not among the visited entries
- **THEN** the search stops at that folder's mode limits and reports no match instead of running unbounded

#### Scenario: Symbolic link loop

- **WHEN** a listed folder contains a symbolic link pointing to one of its ancestors
- **THEN** the search does not follow it and terminates

#### Scenario: Unreadable folder

- **WHEN** a listed folder or one of its children cannot be read
- **THEN** the search skips it and continues with the remaining folders

#### Scenario: User cancels

- **WHEN** the user cancels a search in progress
- **THEN** the search stops and the slot is left unchanged

### Requirement: Copy search skips delivery partials

A search SHALL NOT descend into a `.gamenode-partial` folder and SHALL NOT return a `.gamenode-copy-*` file, so an unfinished plugin delivery is never offered as the user's copy.

#### Scenario: Partial in Downloads

- **WHEN** Downloads holds a plugin delivery partial with the slot's extension under `.gamenode-partial`
- **THEN** the search does not return it

#### Scenario: Interrupted promotion copy

- **WHEN** a listed folder holds a `.gamenode-copy-*` file left by an interrupted delivery
- **THEN** the search does not return it

### Requirement: Copy search results are suggestions

A search SHALL return a short ranked list of candidates with their paths and source folder. The user SHALL choose one explicitly, and the chosen path SHALL go through the same slot validation, accepted checksums and placement rules as a manual pick. The host SHALL NOT select, copy or place a candidate on its own.

#### Scenario: Match accepted

- **WHEN** the user selects a found copy that satisfies the slot's extensions or `contains` markers
- **THEN** the slot shows the accepted selection and the install can start

#### Scenario: Match rejected by checksum

- **WHEN** the user selects a found copy whose checksum is not one the catalog accepts
- **THEN** the slot reports the same rejection a manual pick would and the install stays blocked

#### Scenario: Search closed without a choice

- **WHEN** the user closes the search without choosing a match
- **THEN** the slot keeps whatever selection it had before
