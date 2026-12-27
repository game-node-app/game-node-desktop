# Spec Delta

## Purpose

Install, inspect and remove Proton versions from GameNode on Linux, in one place that Steam and the DRM-free games share, so that no other version manager is needed.

## ADDED Requirements

### Requirement: Versions come from known projects
On Linux the application SHALL offer the recent releases of GE-Proton and Proton-CachyOS, with version, date, download size and a link to the project. It SHALL offer only a release with one file for this kind of computer and with a published SHA-256. It SHALL ask GitHub only when the user opens the page, refreshes or installs.

#### Scenario: Recent releases
- **WHEN** the user opens the page with a network
- **THEN** each project shows its newest release, its other recent releases are listed on request, newest first, and installed ones are marked

#### Scenario: Files for other computers
- **WHEN** a release has files for `aarch64` and `x86_64`
- **THEN** only the one for `x86_64` is used

#### Scenario: Offline
- **WHEN** GitHub cannot be reached
- **THEN** the installed versions are still listed and the page offers to try again

#### Scenario: Too many questions
- **WHEN** GitHub refuses because of its limit of questions
- **THEN** the page says so and that it works again later

### Requirement: Versions are shared with Steam
A version SHALL be installed in the folder that an installed store names for compatibility tools, so that Steam and DRM-free games use the same copy. When there is more than one such folder, the user SHALL choose. Without one, it SHALL go to a folder of the application.

#### Scenario: Steam is installed
- **WHEN** the user installs GE-Proton11-20 and Steam is on the computer
- **THEN** it is in the compatibility tools folder of Steam, DRM-free games can use it at once, and the page says to restart Steam to see it there

#### Scenario: Steam is not installed
- **WHEN** no store names a folder
- **THEN** the version goes to the folder of the application, and no Steam folder is made

#### Scenario: Two Steam installations
- **WHEN** a native and a Flatpak Steam are on the computer
- **THEN** the user chooses which of the two gets the version

### Requirement: An installation is whole or absent
A version SHALL appear in its folder only after its size, SHA-256 and content were checked. A failure, a cancel or a crash SHALL leave no folder that Steam or the application takes for a version. An existing version SHALL NOT be replaced.

#### Scenario: Wrong checksum
- **WHEN** the download does not have the published SHA-256
- **THEN** nothing is installed, the download is deleted and the page says why

#### Scenario: Unsafe archive
- **WHEN** the archive has a path that leaves its folder
- **THEN** nothing is unpacked and the installation fails

#### Scenario: Crash while unpacking
- **WHEN** the computer stops while a version is unpacked
- **THEN** the version is not listed afterwards, and the leftover is deleted later

#### Scenario: Not enough room
- **WHEN** the disk has not enough room for the download and the unpacked files
- **THEN** the download does not begin and the page says how much is needed

#### Scenario: Missing program
- **WHEN** the program that opens the archive is not on the computer
- **THEN** the download does not begin and the page names what to install

### Requirement: Progress and cancel
The application SHALL show the progress of an installation and whether it downloads, checks or unpacks, SHALL let the user cancel it, and SHALL go on when the page is closed. Several installations SHALL run one after the other. The interface SHALL keep responding.

#### Scenario: Cancel a download
- **WHEN** the user cancels at 40%
- **THEN** the download stops and its files are deleted

#### Scenario: Close the page
- **WHEN** the user closes Settings during an installation
- **THEN** it goes on, and a notice tells its result

### Requirement: Who uses a version
For each installed version the application SHALL show where it is, its size on disk and the games that use it: DRM-free games by their choice or the default, and store games by the last scan.

#### Scenario: Version in use
- **WHEN** two DRM-free games and one Steam game use GE-Proton11-20
- **THEN** the page shows three games and can list them

### Requirement: Remove a version
The user SHALL be able to remove a version from a folder where the application may install, also one that another program put there. A confirmation SHALL name the games that use it, the first three and the number of the others, and say that the list of a store can be incomplete. A version in use by a running program or by a game that is being prepared, or in another folder, SHALL NOT be removed. Prefixes SHALL stay.

#### Scenario: Version used by games
- **WHEN** the user removes a version that a Steam game and a DRM-free game use
- **THEN** the confirmation names both before anything is deleted

#### Scenario: Game is running
- **WHEN** a game runs or is being prepared with that version
- **THEN** it is not removed and the reason is shown

#### Scenario: Version of the system
- **WHEN** a version is in a folder of the system or was installed by Steam itself
- **THEN** it is listed without the action to remove it

#### Scenario: Default version removed
- **WHEN** the default version is removed
- **THEN** the page says that the default is missing, and games that use it ask for another version instead of starting
