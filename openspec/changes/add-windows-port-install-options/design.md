# Design

## Context

`add-linux-port-install-options` adds the copy search command, the service state, the candidate ids,
the limits and the whole UI: the Ports settings topic, the install-dialog folder editor, the search
panel and its states. This change reuses all of it and changes only the platform rules and the
platform gates.

Current Windows state:
- `copy_search` compiles on Windows but its rules are Linux rules: `.` for hidden folders,
  `/proc`, `/sys`, `/dev`, device and inode for visited directories, and `canonicalize` compared
  with plain `starts_with`.
- The Ports settings topic is filtered out on non-Linux builds, so the player cannot configure the
  search there.
- The install format preference is Linux-only by design; Windows installs `zip`, `7z` and `exe`.

## Goals / Non-Goals

**Goals**

- The same happy path as Linux: add a folder, search on demand, pick a candidate, install.
- Windows rules that a native player would expect: profile junctions are not followed, hidden and
  system folders are skipped, system roots are refused, paths compare like Windows paths.
- One UI and one host contract; no second search implementation.

**Non-Goals**

- A volume file indexer or any background index. The happy path is covered by canonical paths; if
  junction loops or repeated subtrees become a real problem, a volume file index can be added in a
  later change.
- Following links, searching `C:\Windows` or the GameNode data folder, or scanning without the
  player's request.
- Changing the install format preference or the Windows archive formats.
- A new dependency.

## Decisions

### D1. Reuse the Linux command, service and UI; change only the walk and the gates

The Windows build uses `ports_search_copy`, `ports_cancel_copy_search` and `ports_accept_copy`
as they are. The walk keeps the same depth, entry budget, result cap, one-search-at-a-time rule,
candidate ids and no-path logging. The UI is the same, so the dialog and Settings show the same
list. The format control is hidden on Windows.

### D2. Junctions, symbolic links and reparse points are links

Below a root, a directory is skipped when `FileType::is_symlink()` is true or its attributes carry
`FILE_ATTRIBUTE_REPARSE_POINT` (0x400), whichever the entry exposes; this covers junctions,
symbolic links and other reparse points. A root that is a link is refused by the existing folder
validation. The profile's legacy junction loops (`Application Data`, `Dados de Aplicativos`) are
therefore never entered.

### D3. Hidden and system directories use the Windows attributes

A directory is skipped when its attributes carry `FILE_ATTRIBUTE_HIDDEN` (0x2) or
`FILE_ATTRIBUTE_SYSTEM` (0x4). The rule applies to children, not to a root the player adds
explicitly: a hidden folder the player picks is walked, and its hidden children are still skipped.
This mirrors the Linux `.` rule and keeps `~/.steam/...`-style roots working on both platforms.

### D4. Refused roots are the drive root, `C:\Windows` and the GameNode data folder

The folder validation refuses:
- a drive root such as `C:\` (the Linux `/`);
- `C:\Windows` and anything below it;
- the GameNode data folder (`%LOCALAPPDATA%\GameNode\Desktop`) and anything below it;
- a link, a duplicate canonical path, and more than ten folders, as on Linux.

`Program Files`, `ProgramData` and the profile root are allowed when the player adds them
explicitly: the list is the player's choice, the walk is read-only and on demand. Windows has no
`/proc`, `/sys` or `/dev`; the drive-root and `C:\Windows` refusals are the equivalent guard.

### D5. Visited directories are a canonical-path set

The walk records each directory's canonical path, lowercased, in a `HashSet<String>`. A directory
already in the set is skipped. This keeps each directory read once when a player lists nested
folders and closes junction loops that point back into a walked tree. A volume file index is not
added: the happy path does not need it, and it would bring a Windows API dependency for a problem
that has not appeared. If repeated subtrees or long paths become a real performance issue, that is
a later change.

`canonicalize` returns `\\?\C:\...`; every comparison (app data, refused roots, enabled roots,
candidates) uses that one canonical form, compared case-insensitively.

### D6. Defaults and navigation match the Linux behavior

The suggested root is `dirs::download_dir()` (the Known Folder `FOLDERID_Downloads` on Windows), so
`downloads_root` already resolves it cross-platform. The search is on by default, and the same list
is editable in Settings and in the install dialog. The Ports topic appears on Windows with the
search controls; the install format control is hidden because the preference is Linux-only. macOS
still does not list Ports.

The `desktop-settings` delta modifies the grouped navigation requirement: Ports is shown on Linux
and Windows, and the single platform exception is gone. This change archives after
`add-linux-port-install-options` and `redesign-desktop-settings`, because it edits their text.

### D7. Acceptance needs a native Windows run

Cross-compiled tests prove the code compiles and the pure rules pass, but not Credential Manager,
the native file picker, long paths or a real profile. Record the native run in
`docs/windows-verification.md`: the Ports topic, the editable list, a real search that finds a file
at the root of a listed folder and below it, a junction loop, a hidden folder, the drive-root
refusal and a cancelled search. The native Windows acceptance task also covers the settings shell
and the grouped navigation that `redesign-desktop-settings` deferred.

## Risks / Trade-offs

- **Long paths** → canonical `\\?\` paths are used throughout; the walk uses them as keys, and the
  native acceptance checks a deep path.
- **Junctions that loop** → reparse points are never followed, and the canonical set stops a loop
  that still reaches a walked directory.
- **A root on a slow drive** → the existing per-folder depth and entry budget apply; the search is
  cancellable and on demand.
- **Hidden or system folders the player wants** → a root the player adds explicitly is walked; the
  attributes only protect children.
- **The GameNode data folder under a listed profile root** → validation refuses it and the walk
  skips the subtree.
- **No volume index** → the happy path is covered; a pathological tree can still be slow, but the
  per-folder budget bounds it and the player can cancel.
