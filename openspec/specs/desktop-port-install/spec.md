# desktop-port-install Specification

## Purpose
Install a community native PC port on Windows from the user's own game files, verify what is downloaded, place or extract the files the port needs, and leave a launchable DRM-free library entry. GameNode never supplies game content.

## Requirements

### Requirement: Only safe releases are installed by default
An install SHALL use the release the upstream marks as verified for the entry, or the overlay's pinned release when it names one. It SHALL never install a withdrawn release. When the asset selected for the running platform has a verified checksum that changed upstream, or a malware scan flagged it, the install SHALL need an explicit confirmation naming the risk. Flags on assets for other platforms SHALL NOT trigger or replace that confirmation. An entry with no verified release SHALL show why Install is unavailable.

#### Scenario: Verified release
- **WHEN** the user installs an entry whose verified release is v0.9.38
- **THEN** that release's asset for the running platform is downloaded even if newer unverified releases exist

#### Scenario: Withdrawn release
- **WHEN** the release the overlay pins has been withdrawn upstream
- **THEN** Install is unavailable and the pane shows the withdrawal reason

#### Scenario: Changed upstream file
- **WHEN** the selected asset has only an unverified checksum
- **THEN** the install asks for confirmation before downloading and checks the file against that checksum

#### Scenario: Flag on another platform's asset
- **WHEN** the application runs on Linux, the release's Windows asset is flagged by the malware scan and its Linux AppImage is clean
- **THEN** the Linux install starts without a malware confirmation

### Requirement: Downloads are verified before use
The host SHALL download release assets and helper tools over HTTPS only. It SHALL choose the asset for the running platform (Windows on Windows, Linux on Linux) by first keeping the assets for that operating system, then applying the entry's asset filter, then keeping only formats the host can install on that platform, and only then ranking by architecture. A release whose best-architecture asset is unsupported SHALL still install a supported asset when one exists. It SHALL verify the SHA-256 checksum before extracting and SHALL discard a file that fails. Verified downloads SHALL be cached so a retry does not download them again.

#### Scenario: Checksum mismatch
- **WHEN** a downloaded asset's SHA-256 differs from the expected checksum
- **THEN** the file is deleted, nothing is extracted and the install fails with a message saying the download could not be verified

#### Scenario: Retry after a later failure
- **WHEN** an install fails after its asset was verified and the user retries
- **THEN** the cached verified asset is reused

#### Scenario: Format is checked before architecture
- **WHEN** a Linux release has `game-x86_64.rpm` and `game-x86_64.AppImage` and the host does not install rpm packages
- **THEN** the AppImage is selected and the install does not fail with an unsupported format

### Requirement: User chooses the install folder
Before installing, the user SHALL choose a parent folder through the platform's folder picker. On Linux the picker SHALL use the desktop portal or an equivalent native dialog; when no picker can open, the setup SHALL say so and accept a typed absolute path validated by the host. Install SHALL stay disabled until a parent folder is chosen, and the application SHALL NOT offer an enabled Install on a platform where no folder can be chosen. The port SHALL be installed in a subfolder named from the recipe's folder name or the entry name. The application SHALL remember the last parent folder. It SHALL refuse a target that is not empty, lies inside another library entry's game folder, or lacks the free space the release, recipe and supplied packages need, counting a package slot's extraction estimate. A refusal SHALL be reported with a translated reason. The same picker rules SHALL apply to supplied files and folders and to picking an executable after install.

#### Scenario: Choose a folder
- **WHEN** the user installs Bloodborne's port and chooses `D:\Ports`
- **THEN** the port is installed under a new `D:\Ports\<folder name>` subfolder and `D:\Ports` is offered first next time

#### Scenario: Folder is not empty
- **WHEN** the resolved install subfolder already contains files
- **THEN** the install does not start and asks the user to choose another folder

#### Scenario: Not enough space
- **WHEN** the target volume has less free space than the asset, its extracted size and the supplied files need
- **THEN** the install does not start and states how much space is required

#### Scenario: Linux folder picker
- **WHEN** the user presses Choose folder on Linux
- **THEN** a native folder dialog opens, and the chosen folder becomes the parent folder

#### Scenario: No picker available on Linux
- **WHEN** no desktop portal or native dialog can open
- **THEN** the setup explains that the picker is unavailable and accepts a typed absolute path, and Install stays disabled until a valid folder is given

### Requirement: Release archives are extracted safely
The host SHALL extract release archives in-process into the install folder. It SHALL reject entries with absolute paths, parent traversal, links that escape the folder, or a total size above a fixed limit. It SHALL apply the recipe's files to add after extraction. A failed extraction SHALL remove everything it wrote.

#### Scenario: Path traversal
- **WHEN** an archive contains an entry named `..\..\Windows\evil.dll`
- **THEN** extraction stops, the partial install is removed and the error is reported

#### Scenario: Portable marker
- **WHEN** the recipe lists `portable.txt` in its files to add
- **THEN** an empty `portable.txt` exists in the install folder after extraction

### Requirement: Guided setup asks for the user's own files
For each setup file in the merged recipe, the install SHALL show its label and prompt and ask the user to choose a file or folder of the declared kind and extensions. A slot that can be produced from console packages SHALL open on its package choice, with the extracted-folder choice as a visible, keyboard-operable alternative. Required slots SHALL block the install until filled. Optional slots SHALL be skippable. The application SHALL NOT download, search for or suggest sources of game content.

#### Scenario: Required folder
- **WHEN** a recipe requires a game folder and the user has not chosen one
- **THEN** Install stays disabled with a caption naming the missing folder

#### Scenario: Package-capable slot
- **WHEN** a recipe slot can be produced from console packages and the user has not chosen a source
- **THEN** the slot shows the base-package choice first and offers the extracted folder as the other choice of the same control

#### Scenario: Optional file
- **WHEN** a recipe slot is marked not required
- **THEN** the user can continue without choosing it

### Requirement: Supplied files are validated
A supplied file SHALL be accepted when its SHA-1 or SHA-256 matches any accepted hash, or when the slot lists no hashes. A supplied folder SHALL be accepted when it contains every declared marker file and its marker hashes match when given. Hashing SHALL run in the background with progress. A rejected choice SHALL name the accepted versions.

#### Scenario: Wrong file for a recipe that lists hashes
- **WHEN** a recipe lists accepted hashes for a slot and the user picks a file that matches none of them
- **THEN** the choice is rejected and the message names the accepted versions

#### Scenario: Port decides which edition it runs
- **WHEN** a folder slot lists marker files and no hashes, and the user picks a folder that has every marker
- **THEN** the choice is accepted without checking the game's edition or version

#### Scenario: Packages picked as a folder
- **WHEN** a package-capable folder slot is filled in folder mode and the chosen folder directly holds `.pkg` files
- **THEN** the choice is rejected and the message points at the slot's package option instead of only naming the missing marker

#### Scenario: Large file hashing
- **WHEN** the user picks a multi-gigabyte disc image
- **THEN** hashing shows progress and the window stays responsive

### Requirement: Supplied files are placed or passed as the recipe says
An accepted supplied file or folder SHALL be copied to the recipe's destination under the declared root (the port folder, roaming data, settings or local data), or passed to the port by flag, positional argument or environment variable. The user's original files SHALL never be moved or modified. Copies SHALL be verified after writing.

#### Scenario: Copy to a destination
- **WHEN** a recipe places the game folder at `CUSA03173` under the port folder
- **THEN** the folder is copied there with progress, verified, and the user's source folder is unchanged

#### Scenario: Pass by flag
- **WHEN** a recipe passes a disc image with the flag `--iso`
- **THEN** the library entry's arguments include `--iso` followed by the image path and no copy is made

### Requirement: Console packages can be extracted with a pinned tool
When the overlay lets a folder slot be produced from console packages, the user SHALL be able to choose the base package and, where required, its update. The host SHALL download the pinned tool from its fixed GitHub release, verify its SHA-256 and run it without a shell, with arguments built only from validated paths. When the template has no `{update}`, the host SHALL run it for each package and merge the update over the base. The merged result SHALL be validated as a supplied folder.

#### Scenario: Extract a PS4 package
- **WHEN** the user chooses a base `.pkg` and its update `.pkg` for a PS4 game slot
- **THEN** the tool extracts the base into the staging folder and the update into a separate temporary folder, the update files replace or join the base at the same relative paths, the temporary folder is removed, and the merged folder is checked against the slot's markers and any hashes it lists and placed as the recipe says

#### Scenario: Update extraction escapes the game folder
- **WHEN** the update tree contains a symbolic link, a reparse point or a path that resolves outside the game folder
- **THEN** the merge is refused, the staging folder and temporary update folder are removed, and the install fails

#### Scenario: Tool fails
- **WHEN** the extraction tool exits with an error or the merged folder fails validation
- **THEN** the staging folder and temporary update folder are removed and the install fails with the tool's last output available in details

### Requirement: A required package update is enforced
A package choice that omits the update its recipe requires SHALL be refused before any job starts, with a translated reason naming the update.

#### Scenario: Required update missing
- **WHEN** a package slot's recipe names a required update and the user chooses only the base package
- **THEN** the install does not start and states which update package is required

### Requirement: Installs run as cancellable background jobs
Each install SHALL run as a background job with phases (download, verify, extract, supplied files, register), a progress figure and a cancel action. Jobs SHALL continue while the window is hidden. Cancelling or failing SHALL remove the install folder and staging data that the job created and SHALL leave no library entry.

#### Scenario: Cancel during copy
- **WHEN** the user cancels while a dump is being copied
- **THEN** copying stops, the files the job created are removed and no library entry is added

#### Scenario: Close the window during an install
- **WHEN** the user closes the window on Windows while an install runs
- **THEN** the install continues and its result is shown when the window opens again

### Requirement: Interrupted installs are recovered on start
On startup, the host SHALL find install jobs left unfinished by a crash or Quit. It SHALL remove their partial files and staging data, keep verified cached downloads, and mark them as interrupted with a Retry action. An install whose library registration had already been committed SHALL be kept as completed.

#### Scenario: Quit during extraction
- **WHEN** the application quits while a release is being extracted and starts again
- **THEN** the partial install folder is removed and PC ports shows the install as interrupted with Retry

### Requirement: A completed install becomes a library entry
A completed install SHALL register one DRM-free entry whose executable is the overlay's launch executable for the running platform or the first preferred executable for the running platform that exists. On Linux the preferred-executable match SHALL ignore case, and when no preferred executable matches and the installed asset is a single AppImage or bare executable, that file SHALL be the executable. Its arguments SHALL come from the recipe, and its gameplay and launcher executables from the overlay entries for the running platform; Windows executable names SHALL NOT be used on Linux. The entry SHALL be selected in the library on request. Installing the same entry again into another folder SHALL create a separate installation.

#### Scenario: Lantern Engine install
- **WHEN** Lantern Engine finishes installing on Windows
- **THEN** the library has a Bloodborne DRM-free entry whose launcher is the Lantern Engine launcher and whose gameplay executable is `Bloodborne.exe`

#### Scenario: Preferred executable is missing
- **WHEN** none of the preferred executables exists after extraction of an archive
- **THEN** the install completes, asks the user to pick the executable inside the install folder, and registers the entry with that choice

#### Scenario: Versioned AppImage on Linux
- **WHEN** the recipe prefers `devilutionx.appimage` and the installed file is `devilutionx-1.5.5-x86_64.AppImage`
- **THEN** the AppImage is registered as the executable without asking the user

#### Scenario: Overlay names only Windows executables
- **WHEN** the overlay names `Lantern.exe` as launcher for Windows and gives no Linux launcher
- **THEN** a Linux install does not look for `Lantern.exe` and does not track it for playtime

### Requirement: Self-updating ports are left alone
GameNode SHALL NOT update, overwrite or verify the files of an installed port after the install completes. A port that updates itself SHALL keep its registration, and repair SHALL handle an executable that moved. PC ports SHALL show when a newer verified release exists and SHALL offer the project page to update it.

#### Scenario: Port updated itself
- **WHEN** Lantern Engine replaces its own files through its launcher
- **THEN** GameNode does not restore or flag the changed files, and the library entry still launches it

#### Scenario: Newer release exists
- **WHEN** the catalog's verified release is newer than the installed version
- **THEN** the detail pane says an update is available and links to the project instead of reinstalling over the folder

### Requirement: Native Linux installs use Linux assets
On Linux the host SHALL install AppImages, bare executables, zip and 7z archives, tar and gzip/xz/zstd/bzip2-compressed tar archives, and `.deb` data archives, SHALL reject other formats with a translated reason until they are supported, and SHALL reject Windows-only assets before download. After copying or extracting the asset, the host SHALL make the registered executable executable before validation. The result SHALL follow the same provenance, playtime, cancellation, recovery and no-partial-registration rules as Windows.

#### Scenario: Linux AppImage release
- **WHEN** the selected release contains a verified Linux AppImage and the recipe has no Linux-unavailable requirement
- **THEN** the host installs it in the chosen folder, makes it executable, validates it and registers the DRM-free entry

#### Scenario: Linux zip release
- **WHEN** the selected Linux asset is a zip whose game binary has no execute permission recorded or whose archive format records none
- **THEN** after extraction the registered executable is executable and the install registers it instead of failing validation

#### Scenario: Windows-only release
- **WHEN** the selected release contains only Windows assets
- **THEN** the host refuses the Linux install before downloading and reports the Windows-only reason

### Requirement: Native Linux assets match the host architecture

On Linux the host SHALL install an asset only when its architecture can run on the host. An absent, `unknown` or `universal` architecture SHALL be eligible, and x86_64 SHALL also accept 32-bit x86. An asset built for another architecture SHALL be refused with a translated reason, and a release with several SHALL pick the host's build.

#### Scenario: ARM-only release

- **WHEN** the verified release only publishes a Linux ARM64 asset and the host is x86_64
- **THEN** the entry is blocked with the architecture reason and Install stays disabled

#### Scenario: Unknown architecture

- **WHEN** the Linux asset declares `unknown`
- **THEN** it is eligible on any host

#### Scenario: Mixed architectures

- **WHEN** the release publishes ARM64 and x86_64 Linux assets and the host is x86_64
- **THEN** the host picks the x86_64 asset

### Requirement: Linux recipe roots follow XDG
On Linux the recipe roots SHALL map `app` to the chosen install folder, `config` to `$XDG_CONFIG_HOME` (default `~/.config`), and `data` and `localData` to `$XDG_DATA_HOME` (default `~/.local/share`). Windows keeps its roaming and local application-data roots.

#### Scenario: Data root
- **WHEN** a recipe copies a supplied file to the `data` root on Linux
- **THEN** the file is placed under `$XDG_DATA_HOME`, or `~/.local/share` when it is unset

### Requirement: Linux launch validation tolerates in-place updates
The launch identity recorded for a Linux port SHALL identify the executable file without depending on its size, timestamps or permission bits, so that a port rewriting its own executable in place, a `touch` or a `chmod` keeps the entry launchable. A replaced executable (a different file) SHALL be handled by the existing repair flow.

#### Scenario: Port updates its executable in place
- **WHEN** a Linux port rewrites its executable in place and the user plays the entry
- **THEN** the launch is not refused as a changed target

### Requirement: Linux guided setup does not need a per-recipe review

On Linux, a guided recipe with required setup files SHALL be installable when every required slot accepts a direct file or folder. The host SHALL NOT require a separate review mark: the slot markers, the accepted hashes and the user's confirmation are the checks. A required slot that only the Windows console extractor can produce SHALL keep the console-extraction block.

#### Scenario: Windows-authored recipe

- **WHEN** an entry's recipe requires a game folder and accepts a direct folder pick
- **THEN** the entry is installable on Linux without a review mark

#### Scenario: Package-only slot

- **WHEN** a required slot can only be produced by the Windows console extractor
- **THEN** the entry stays blocked with the console-extraction reason

### Requirement: Linux fallback releases are explicit and temporary
On Linux, when the verified release has no installable asset, the app MAY offer the newest stable Linux build from the bundled one-time fallback table (`ports/fallback-releases.toml`). The user MUST explicitly confirm the unverified release, and each fallback asset MUST be verified against its SHA-256. A verified release with an installable Linux asset always wins over the fallback.

#### Scenario: Verified release has no Linux build
- **WHEN** the verified release publishes only a Windows asset and the bundled fallback table has a newer Linux build with a checksum
- **THEN** the detail pane offers the fallback, Install asks the user to accept the unverified release, and the confirmed install uses the fallback's Linux asset

#### Scenario: Catalog catches up with the fallback
- **WHEN** the catalog verifies a release that has an installable Linux asset
- **THEN** the install uses the catalog's verified release and ignores the bundled fallback

### Requirement: Windows-only recipes are never executed on Linux
A Linux install SHALL NOT fetch or execute the Windows PS4 PKG extractor, start Wine/Proton, or substitute a Windows executable. A required slot that can only be filled through the Windows extractor SHALL make the entry unavailable on Linux until a reviewed Linux tool and recipe exist; a slot that also accepts an extracted folder SHALL offer only the folder choice on Linux.

#### Scenario: Recipe requires console extraction
- **WHEN** a Linux catalog entry's only recipe requires the Windows PS4 PKG extractor
- **THEN** the entry remains blocked with an explicit unavailable reason and no extractor is fetched or run

#### Scenario: Package-capable slot on Linux
- **WHEN** a reviewed Linux recipe has a folder slot that can also be produced from packages
- **THEN** the Linux setup offers only the extracted-folder choice

#### Scenario: Future Proton path
- **WHEN** Proton/Wine support is proposed later
- **THEN** it is delivered by a separate change; this change does not install or launch Windows executables on Linux
