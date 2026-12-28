# desktop-linux-packages Specification

## Purpose

Give people on Debian, Ubuntu and Fedora the app as a package of their system, beside the AppImage.

## Requirements

### Requirement: Packages for Debian, Ubuntu and Fedora
Each stable and nightly release SHALL have a .deb and a .rpm for x86-64 with the same files as the AppImage. Both SHALL have
the name `gamenode-desktop`, put the app in `/opt/gamenode`, and give the command `gamenode`, a desktop entry and an icon to
the system. Their files SHALL belong to root. `SHA256SUMS.txt` SHALL cover both, and a release SHALL NOT be published
without one of them.

#### Scenario: Install and start
- **WHEN** the user installs the package on Debian 13, Ubuntu 24.04 or Fedora
- **THEN** the package manager installs the libraries that the app needs, and `gamenode` or the entry in the menu opens the app

#### Scenario: Remove
- **WHEN** the user removes the package
- **THEN** the program, the command and the desktop entry are gone, and the data in the home folder stays

### Requirement: Dependencies of the Linux packages
The packages SHALL require glibc 2.38 or newer and each library that the app needs to start or to copy saves. WebKitGTK 4.1 SHALL be only
recommended, because only the sign-in to a store uses it.

#### Scenario: Old distribution
- **WHEN** the user installs the package on a system with an older glibc
- **THEN** the package manager refuses it and names the dependency

### Requirement: Order of package versions
The package version of a nightly SHALL be lower than the one of the stable release with the same three numbers.

#### Scenario: From nightly to stable
- **WHEN** `0.10.0-nightly.20261229000000` is installed and the user installs the package of `0.10.0`
- **THEN** the package manager makes an upgrade
