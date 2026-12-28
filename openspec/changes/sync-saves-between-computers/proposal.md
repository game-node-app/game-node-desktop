# Proposal

## Why

Save copies stay on one computer. A person who plays on a Windows PC and on a Steam Deck cannot continue a game on the other one, and loses the copies with the disk. On Linux the app also does not find the saves of store games that run with Proton, so these games have no protection at all.

## What Changes

- **Cloud saves.** The user connects Google Drive once. Each new save copy goes there by itself.
- **Continue on another computer.** The app shows newer saves of other computers on a page of its own and before a game starts. It replaces saves only after the user confirms.
- **Conflicts.** When both computers changed the saves, the user chooses. The other version stays in the history.
- **Windows and Proton.** Saves go between Windows and a Proton prefix in both directions, and between computers with other user names and game folders.
- **Ludusavi 0.32.1** replaces 0.31.0. The app uses its translation of Wine paths, its check of copies and its safe write of the history in place of own code. The own code for these parts goes away.
- **Saves of store games with Proton** are found on Linux: Steam, Heroic and Lutris tell the app the prefix of a game.
- **Saves on an SD card** below `/run/media` are accepted. Today the app refuses them.
- **File names on Linux.** One save with `:` or a control character in its name no longer stops the copy of the whole game.
- The privacy text names Google Drive. The statement that no save data leaves the computer is true only without a cloud connection.

## Out of scope

- OneDrive, Dropbox and other clouds, and a cloud of GameNode.
- A restore without a confirmation, and a merge of two saves.
- Translation between a native Linux version of a game and its Windows version. Such saves are kept in the cloud, but the app does not offer to restore them on the other system.
- Registry values between Windows and a prefix. Ludusavi does not translate them.
- Save states of emulators.

## Capabilities

### New Capabilities

- `desktop-cloud-saves`: the cloud connection, the upload of copies, saves of other computers, conflicts and the restore of a cloud version.

### Modified Capabilities

- `desktop-save-backups`: the scope is no longer only local; copies are written without a second copy of the whole history; a restore into another prefix is translated and not refused; saves in the prefix of a store game and on removable disks are found.
- `desktop-providers`: a store can name the prefix of a game.

## Impact

- Packages: a new `packages/drive` (sign-in and Google Drive over `gn.net`), `engine`, `contract`, `store` (one migration), `views`, `i18n`, `uikit` icons, `mock`, `demo`, `plugin`, `plugin_steam`, `plugin_heroic`, `plugin_lutris`, `devtool`.
- Packaging: `packaging/*/backup-inputs.json` and the notices for Ludusavi 0.32.1. The Linux program grows from 36 MB to 45 MB. There is no rclone.
- A Google Cloud project with an OAuth client of the type "Desktop app" is necessary for a release with this function. Without it, a build works as before and does not show the cloud.
- Apply and archive after `run-windows-games-with-proton` and `read-save-sizes-from-record`. This change modifies requirements and code that they add.
