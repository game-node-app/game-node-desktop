# Proposal

**What happened:** dropped by user decision. As with the Linux change, this build has no PC ports
feature: no Ports topic exists in Settings and `packages/` holds no port installation.

## Why

The Linux copy search and the Ports settings topic are implemented and proven: the search finds a
game copy in the folders the player lists, on demand, and the install dialog can edit that list.
Windows installs native ports from the same catalog but still asks for an exact path, hides the
Ports topic, and cannot use the search. The Windows build should offer the same happy path.

The Windows implementation can reuse the Linux change's commands, service, candidate ids and UI.
Only the walk and the platform gates differ. The happy path is a folder the player adds and a file
at its root or a few levels below; that already works on Linux and is all this change targets.

## What Changes

- **Ports topic on Windows.** Settings shows Ports on Windows with the copy-search controls. The
  install format preference stays Linux-only and is hidden there, because Windows installs `zip`,
  `7z` and `exe` only.
- **Search is on by default.** The suggested folder is the user's Downloads folder from the Windows
  Known Folder. The same editable list (defaults and player folders, enable/remove/add) appears in
  Settings and in the install dialog, exactly as on Linux.
- **Windows folder rules.** Junctions, symbolic links and reparse points are links and are never
  followed; hidden and system directories are skipped unless the player added the folder itself;
  the drive root and `C:\Windows` are refused; the GameNode data folder is skipped; `\\?\` canonical
  paths are compared case-insensitively; each canonical directory is walked once.
- **No background work.** No indexer, no watcher, no persisted results; the search runs only on the
  player's request and reads only the listed folders.

## Capabilities

### Modified Capabilities

- `desktop-port-install`: adds the Windows copy search, reusing the Linux rules with Windows link,
  attribute, root and path handling.
- `desktop-settings`: shows the Ports topic on Windows with the search controls; the install
  format stays Linux-only.

## Impact

- `crates/platform/src/ports/copy_search.rs`: Windows directory classification (links, hidden and
  system attributes, refused roots, canonical keys). The existing command, service, limits and
  result shape are reused.
- `crates/app`: `downloads_root` already resolves the Known Folder on Windows; the service default
  and the accept-by-id re-check need the same Windows path comparisons.
- `ui`: the Ports topic is filtered out only on macOS, not Windows; the format control is hidden on
  Windows; the dialog list editor is shared.
- `docs/pc-ports.md` and `docs/windows-verification.md`: Windows behavior and the native acceptance
  record.
- No new dependency for the happy path.
