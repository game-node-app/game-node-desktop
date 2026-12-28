# desktop-app-updates Specification

## Purpose

Bring a new version of the app to the user from inside the app, and install only what GameNode signed and
published, never during a game and never without the choice of the user.

## Requirements

### Requirement: Updates need a public key
The app SHALL look for updates only when it was built with at least one public key for them. Without a key it
SHALL send no request for updates, and Settings SHALL say that this copy does not look for updates.

#### Scenario: Copy without a key
- **WHEN** a copy without a public key runs
- **THEN** no request for updates is made, and Settings has no button to check

### Requirement: Look for a new version
The app SHALL look some minutes after its start and then once a day, and when the user asks. The user SHALL be
able to turn the automatic look off. The request SHALL have only the name and the version of the app. After a
look that failed, the app SHALL try again some hours later. The look SHALL use the feed of the selected release
channel.

#### Scenario: Automatic look is off
- **WHEN** the user turned the automatic look off
- **THEN** the app looks only when the user chooses Check for updates

#### Scenario: No network
- **WHEN** the user checks for updates without a connection
- **THEN** Settings says that the server did not answer

### Requirement: Only a signed description counts
The app SHALL check the signature of the description of the new version with the public keys of the selected channel
before it uses anything of it. A description with a wrong signature, or one that cannot be read, SHALL be ignored, and
the app SHALL say why. Each channel SHALL use both its own Ed25519 public key set (`UPDATE_KEYS` for stable,
`NIGHTLY_UPDATE_KEYS` for nightly) and its own signature domain, so a description signed with the other channel's key
or domain is refused.

#### Scenario: Wrong signature
- **WHEN** the description was signed with another key (including the key of the other channel)
- **THEN** no version is offered, and Settings says that the update is not signed by GameNode

#### Scenario: Description of the other channel
- **WHEN** the selected channel receives a description signed for the other channel
- **THEN** no version is offered, and Settings says that the update is not signed by GameNode

### Requirement: Stable and nightly channels
Settings SHALL let the user choose the stable or nightly update channel. Stable SHALL be the default for a new
or existing copy. Nightly SHALL read the rolling `nightly` pre-release, verify only against the nightly public keys,
and use its own signature domain. Changing the channel SHALL forget the offer and the downloaded file of the old
channel, clear the hidden version, and look at the new channel (or disable update checks if the selected channel has
no public key). A copy SHALL NOT install an older version when it changes channel.

#### Scenario: Choose nightly
- **WHEN** the user selects Nightly in Settings > About
- **THEN** the preference is saved, the old offer is gone, and the next look uses the nightly feed and signature domain

#### Scenario: Choose stable again
- **WHEN** the user selects Stable again
- **THEN** the old nightly offer is gone, and only a stable version newer than the installed one is offered

#### Scenario: Installed nightly is newer than stable
- **WHEN** the installed version is a nightly newer than the latest stable version and the user selects Stable
- **THEN** the app says it is up to date and never installs the older stable version automatically

#### Scenario: Portable nightly copy
- **WHEN** a copy that is not installed opens the download page for an update on the nightly channel
- **THEN** the page is the nightly pre-release page

### Requirement: Never an older version
The app SHALL offer only a version that is newer than its own. An equal or older one SHALL NOT be offered or
installed, also when its signature is good.

#### Scenario: Old description
- **WHEN** the server gives an old description with a good signature
- **THEN** the app says that it is up to date

### Requirement: Only the published file runs
The app SHALL compare the size and the SHA-256 of the downloaded file with the signed description after the
download, and again right before it runs. A file that differs SHALL NOT run and SHALL be removed.

#### Scenario: File changed on the server
- **WHEN** the downloaded file has another hash than the description
- **THEN** it is not installed, and the app says that it is not the file that GameNode published

#### Scenario: File changed on the disk
- **WHEN** the file changes between the download and the installation
- **THEN** it does not run

### Requirement: The user decides
The app SHALL download and install only after the user chose to update. It SHALL show the version, the size and
what is new. The user SHALL be able to cancel the download, and to put the message off for three days. A newer
version SHALL show again before that.

#### Scenario: Later
- **WHEN** the user chooses Later for a version
- **THEN** its message is gone for three days, also after a restart, and Settings still offers the version

#### Scenario: Cancel
- **WHEN** the user cancels a download
- **THEN** it stops, and the version is offered again

### Requirement: Never in the way of a game
While a game runs, the app SHALL show no message about an update over its pages, SHALL NOT look for one by
itself, and SHALL NOT start a download, an installation or the restart that ends one. A look that the user asks
for SHALL work, and its answer SHALL show in Settings. A download that ends during a game SHALL wait, and the user
SHALL start the installation after the game. When the user asks for a step that must wait, Settings SHALL name
the game that runs and SHALL say why it must end first. A copy that was not installed SHALL still open its download
page.

#### Scenario: Game starts during a download
- **WHEN** the user starts a game while the update is downloaded
- **THEN** the game goes on, and after it the app says that the version is ready to install

#### Scenario: Check during a game
- **WHEN** the user chooses Check for updates while a game runs
- **THEN** the app looks, and Settings shows the result

#### Scenario: Update during a game
- **WHEN** the user chooses to update while a game runs
- **THEN** nothing is downloaded, and Settings names the game and says that the update closes the app

### Requirement: Other work ends first
An installation SHALL wait until work on the files of games ends, such as a copy of saves, a restore or the
installation of a game tool.

#### Scenario: Copy of saves runs
- **WHEN** the download ends while a copy of saves is made
- **THEN** the installation begins after the copy is done

### Requirement: Installation on each system
On Windows the app SHALL close, and SHALL open again in the new version. On Linux the app SHALL install the new
version in the same folder and then offer a restart. The data of the user SHALL stay. When the installation
fails, the app SHALL say so, and the present version SHALL still work.

#### Scenario: Windows
- **WHEN** the user updates an installed copy on Windows
- **THEN** the app closes and opens again in the new version, in the same folder

#### Scenario: Linux
- **WHEN** the installation on Linux is done
- **THEN** the app says that the version is installed and offers Restart now

#### Scenario: Strange archive
- **WHEN** the archive for Linux has a link or a path outside its folder
- **THEN** nothing is unpacked, and the app says that the version could not be installed

### Requirement: Copies that were not installed
A copy that no installer made SHALL NOT replace itself. It SHALL tell about the new version and SHALL offer its
download page.

#### Scenario: Unpacked folder
- **WHEN** a new version is there and the app runs from an unpacked folder
- **THEN** the message offers to open the download page, and nothing is downloaded by the app

### Requirement: Update of a copy from a package
A copy from a .deb or a .rpm SHALL download the package of its own kind after the user chose to update, and SHALL ask the system for
the permission of an administrator for each installation. Before the user chooses, the app SHALL say that the system asks for
the password. When no permission comes, the version that runs SHALL stay, and the user SHALL be able to try again without a
second download. On a system without `pkexec` or the package manager, the app SHALL only offer the download page.

#### Scenario: Update with the password
- **WHEN** the user chooses to update and gives the password
- **THEN** the package manager installs the new package, and the app offers a restart

#### Scenario: No password
- **WHEN** the user closes the question for the password
- **THEN** no file of the app changes, the app says why, and Install now asks again

### Requirement: The process of root trusts only GameNode
The process that runs as root SHALL take the public keys, its version and the kind of package from the installed program and not from
its caller. It SHALL copy the package to a folder that only root can open, and SHALL install that copy only when the description has a
signature of the named channel, its version is newer than the installed one, and the size and the SHA-256 of the copy are the
ones of the description. It SHALL remove its folder at the end.

#### Scenario: File changed after the check of the app
- **WHEN** another program changes the package or the description before the process of root reads it
- **THEN** nothing is installed

#### Scenario: Old package
- **WHEN** the description has a good signature and a version that is not newer than the installed one
- **THEN** nothing is installed
