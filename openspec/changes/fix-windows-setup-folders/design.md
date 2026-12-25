# Design

## Context

- `packages/setup/main.blood`, `uninstall`: it closes the app, then calls `forget(dir)`, `step_aside(dir, own)` and `take_away(dir)`, in this order.
- `forget` removes the shortcuts, the start with Windows, the sign-in address and the key in "Installed apps".
- `step_aside` renames the running program to `%TEMP%\gamenode-uninstall.exe` and ignores the result. A rename across drives fails on Windows. A native run on 2026-12-25 showed that the Blood function does not copy instead, also for a running program (`docs/windows-verification.md`).
- `packages/setup/files.blood:200`, `take_away`: it removes the known names one by one. `uninstall.exe` is almost the last, and only the mark file comes after it. Windows does not delete a program that runs, so `removed` gives up after about three seconds and the result is `Trouble.Disk`.
- `packages/setup/main.blood:30`, `wish`: `--dir` is stored as it came. It is then used in:
  - line 41, `running`: it looks for programs whose path starts with `$dir\`. With a `\` at the end there are two, and with `/` there is no match. The open app is not found and not closed.
  - line 89, `make_known`: writes it as `InstallLocation`. `forget` compares that with the folder of the uninstaller, and `same_path` only changes `/` to `\` and the case of letters.
  - `files.blood:185`, `place`: `$dir.new` and `$dir.old`. With a `\` at the end these are folders inside the app folder.

## Goals / Non-Goals

**Goals:** an uninstall works from any drive, and one that fails can be repeated; every accepted spelling of a folder gives the same installation.

**Non-Goals:** a new setup interface, a removal at the next start of Windows.

## Decisions

### D1. One function cleans the folder

`clean_dir(text) -> str fails { Trouble }` is pure, so it is tested on Linux. It changes `/` to `\`, joins repeated separators (not the two at the start of a network path) and removes the ones at the end. It accepts `X:\…` and `\\server\share\…`. It refuses with `Trouble.BadFolder`: a relative path, the root of a drive or of a share, the parts `.` and `..`, and the characters `"<>|?*`.

The quote matters: in `--dir "D:\Games\"` Windows reads `\"` as a quote in the value. The message then tells the user what to change; the program does not guess.

*Alternative considered:* ask Windows for the full path (`GetFullPathNameW`). It makes a relative path from the present folder, which is a guess, and it could not be tested on Linux.

### D2. The same function reads old locations

`same_path` compares cleaned forms, so an `InstallLocation` that an earlier version wrote with a `\` at the end matches. If the old value cannot be cleaned, the present simple comparison stays.

### D3. The uninstaller leaves first, and must succeed

1. Try the rename to the folder for temporary files, as today.
2. If it fails, rename to `gamenode-uninstall.exe` in the folder above the app folder. This is always the same drive. The user can write there, because the installation makes its temporary folders there.
3. If this also fails, stop with `Trouble.Disk`. Nothing was removed.

*Alternative considered:* start a copy from the temporary folder and let it do the whole removal. Programs that call `QuietUninstallString` and wait would get an answer before the removal is done, and no error.

### D4. The file beside the app folder is swept

After case 2 of D3 a file stays beside the former app folder. The uninstaller copies itself to the temporary folder and starts that copy with `--sweep <file>`. The copy waits until the file can be deleted, deletes it and ends. It accepts only a file with the exact name `gamenode-uninstall.exe`, so the option cannot delete anything else. If it fails, one unused file stays; the uninstall is still a success. The copy itself stays in the temporary folder as `gamenode-sweep.exe`, and the next sweep replaces it. The file may also be in the root of a drive, for an app folder such as `D:\GameNode`.

*Alternative considered:* deletion at the next start of Windows. That needs administrator rights.

### D5. The marks on the computer go last

The order becomes: leave, `take_away`, `forget`. If `take_away` fails, the uninstaller goes back to its place, so the entry in "Installed apps" works again. The mark file is the last file that goes, so a second try is allowed by the present check.

*Alternative considered:* write the entry again after a failure. This is another step that can fail at the worst moment.

## Risks / Trade-offs

- **For a moment, shortcuts point to files that are gone.** Accepted; it lasts for the time of the removal.
- **The return of the uninstaller can fail too.** Then the files that are left can be removed by hand, or the app can be installed again over them. This is no worse than today.
- **A person who used a relative `--dir` now gets an error.** The result was a wrong entry before.
