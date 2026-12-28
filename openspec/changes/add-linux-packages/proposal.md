# Proposal

## Why

On Linux the app was only an AppImage. It needs FUSE, puts no entry in the menu of the system, and does not install the libraries
that it needs. People on Debian, Ubuntu and Fedora expect a package.

Flatpak was considered first. Its sandbox stops the start of emulators of the system and hides the processes of games, and Flathub gives
the permission to leave the sandbox only to other kinds of apps.

## What Changes

- Each stable and nightly release also has a .deb and a .rpm for x86-64.
- The plugin of the Linux package manager leaves out the package of the app. Without this, GameNode Desktop would be a game in its own
  library that always runs.
- The text for a copy that cannot update itself no longer says that the copy was not installed.

## Out of scope

- A repository for `apt` and `dnf`, and GPG signatures. The user installs each new package by hand.
- openSUSE, Arch and arm64. The AppImage stays the first choice and still updates itself.

## Impact

- `packages/devtool`, `packaging/linux/nfpm.yaml`, the workflows `Release` and `Nightly`.
- `packages/plugin_packages`, `packages/i18n`.
- `update.json` does not change: it still names only the setup program and the AppImage.
