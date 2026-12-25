# Proposal

## Why

The Windows setup program has two problems with folders.

- **Uninstall fails when the app is on another drive.** The uninstaller must first leave the folder that it removes. It does this with a rename to the folder for temporary files, and a rename cannot go to another drive. The result is ignored. The files are then removed until the uninstaller reaches itself, and it stops with an error. By then the entry in "Installed apps" and the shortcuts are gone, so the user has part of the app on the disk and no way to remove it.
- **`--dir` is used exactly as typed.** With `--dir D:\Games\GameNode\` the setup does not see that the app is open, puts its temporary folders inside the app folder, and writes a location that the uninstaller does not recognise later.

## What Changes

- The uninstaller first gets out of its folder, on any drive. It removes nothing before this worked.
- The entry in "Installed apps", the shortcuts and the start with Windows go last. If the removal fails, the entry stays and the user can try again.
- The setup program turns `--dir` into one clean form before it uses it, and refuses a folder that it cannot use safely, with a message.
- Locations that earlier versions wrote with a `\` at the end are recognised.

## Out of scope

- A page in the setup program where the user chooses the folder.
- Installation for all users, or with administrator rights.
- Removing the user's data in the uninstaller.
- Different exit codes for the different errors.

## Impact

- `packages/setup` (`main.blood`, `files.blood`, their tests), and one text in `packages/i18n/texts.json`.
- `packages/engine/updatework.blood` starts the setup with `--dir` and needs no change.
