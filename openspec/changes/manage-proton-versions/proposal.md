# Proposal

## Why

The change `run-windows-games-with-proton` lets the user choose a Proton version, but only one that is already on the computer.
To get GE-Proton or Proton-CachyOS, and to remove old versions of 1 GB and more, the user still needs ProtonUp-Qt or a terminal.

## What Changes

- **Install a version** from the page "Proton" in Settings: GE-Proton and Proton-CachyOS, from their releases on GitHub, with
  progress, Cancel and a check of the SHA-256.
- **For Steam too.** A version goes to the folder of Steam for compatibility tools, so Steam, umu and GameNode use one copy.
  Without Steam, it goes to a folder of GameNode.
- **Remove a version**, after a window that names the games that use it, those of Steam included.
- **See what is there**: size, folder, and how many games use each version.
- **Choose the new version**: after an installation, one action makes it the default for DRM-free games.

## Out of scope

- Updating by itself, and moving games from one version to a newer one.
- Installing in the folders of Heroic, Lutris or Bottles, Wine-GE, Luxtorpeda, DXVK or VKD3D.
- The builds of Proton-CachyOS for newer processors (`x86_64_v3`), LLVM builds, and ARM.
- Changing which version a Steam game uses: the detail pane does this already.
- Proton of Valve: Steam installs and removes it.
- Windows.

## Capabilities

### New Capabilities

- `desktop-proton-versions`: where versions come from, how they are installed, checked and removed, and who uses them.

### Modified Capabilities

- `desktop-settings`: the page "Proton" can install and remove.

## Impact

- **Needs `run-windows-games-with-proton` first**: the package `gn.proton`, the list of versions, `compat_folders` and the page.
- `packages/proton`, `packages/engine` (new `protonwork.blood`), `packages/contract`, `packages/views`, `packages/i18n`, `packages/demo`.
- No change of the database, of the plugin messages or of the manifest.
- Network: `api.github.com` and the download servers of GitHub, only when the user opens the list or installs. `README.md` says it.
- Needs `tar`, and `xz` for Proton-CachyOS, on the computer.
- Guides: `docs/proton.md`, `docs/linux-verification.md`.
