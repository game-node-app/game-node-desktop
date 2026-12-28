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
- A copy from a package updates itself from the app. The system asks for the password of an administrator each time.
- The text for a copy that cannot update itself no longer says that the copy was not installed.

## Out of scope

- A repository for `apt` and `dnf`, and GPG signatures.
- An update without a password. The files belong to root, and the AppImage has no such question.
- openSUSE, Arch and arm64. The AppImage stays the first choice and still updates itself.

## Impact

- `packages/devtool`, `packaging/linux/nfpm.yaml`, the workflows `Release` and `Nightly`.
- `packages/engine/updateroot.blood`, the start of `gamenode`, the contract and the screen of the update.
- `packages/plugin_packages`, `packages/i18n`.
- `update.json` also names the .deb and the .rpm. Older copies ignore these two names.
