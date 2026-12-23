# Tasks

## 1. Windows walk rules

- [ ] 1.1 Treat junctions, symbolic links and other reparse points as links in the walk: skip a
      directory whose `FileType::is_symlink()` is true or whose attributes carry
      `FILE_ATTRIBUTE_REPARSE_POINT`; refuse a root that is a link. Verify with a `#[cfg(windows)]`
      test that creates a junction loop in a temp tree, and with the existing Linux symlink test
      still passing.
- [ ] 1.2 Skip hidden and system directories by attribute (`FILE_ATTRIBUTE_HIDDEN`,
      `FILE_ATTRIBUTE_SYSTEM`) instead of the leading `.`, while a hidden root the player adds is
      still walked and its hidden children are skipped. Verify with a `#[cfg(windows)]` test for
      both attributes and the root exception.
- [ ] 1.3 Refuse the drive root (`C:\`), `C:\Windows` and anything below it, and the GameNode data
      folder (`%LOCALAPPDATA%\GameNode\Desktop`), in the folder validation and in the walk; keep
      the root a link, duplicate and ten-folder refusals. Compare the canonical `\\?\` form
      case-insensitively. Verify with a `#[cfg(windows)]` test for `C:\`, `C:\Windows`,
      `%LOCALAPPDATA%`, and a folder added with different case.
- [ ] 1.4 Record visited directories in a canonical, lowercased path set so nested enabled roots
      are read once and a junction loop that reaches a walked directory stops. Do not add a volume
      file index. Verify with a `#[cfg(windows)]` test for a nested root and a loop, and keep the
      Linux device/inode test passing.

## 2. Service, defaults and acceptance path

- [ ] 2.1 Confirm `downloads_root()` resolves the Known Folder on Windows and that the
      never-configured default is on with Download; the shared service, commands and limits need no
      second implementation. Verify with a store test and a settings panel test on Windows.
- [ ] 2.2 Use the same case-insensitive canonical comparisons in `accept_copy`'s re-check (link,
      app data, enabled root) as the walk. Verify with a `#[cfg(windows)]` test for an accepted
      candidate, a candidate replaced by a junction, and a candidate outside the enabled roots.
- [ ] 2.3 Document the happy path in the change: a folder the player adds, a file at its root and a
      few levels below, the dialog list editor, and no indexer. Keep the failure-path decisions for
      a later change if they become real.

## 3. UI and Settings

- [ ] 3.1 Show the Ports topic on Windows: filter it out only on macOS. Keep the grouped order
      (Biblioteca, after Jogos DRM-free). Verify with settings modal tests for Windows (present) and
      macOS (absent).
- [ ] 3.2 Hide the install format control on Windows and keep the copy-search controls; the format
      preference stays Linux-only. The panel description explains the search. Verify with a
      component test that the format control is absent on Windows and present on Linux.
- [ ] 3.3 Reuse the install-dialog folder editor on Windows: the list shows defaults and player
      folders with enable/remove/add and re-runs the search. Verify with a component test on a
      Windows snapshot.
- [ ] 3.4 Add en and pt-BR strings for the Windows-only wording (format hidden, search description)
      and keep the existing keys. Verify with the i18n parity test.

## 4. Documentation

- [ ] 4.1 Add the Windows copy-search behavior to `docs/pc-ports.md`: Known Folder default,
      junctions/reparse points, hidden/system attributes, refused roots, case-insensitive canonical
      paths, the shared list editor and no indexer.
- [ ] 4.2 Record the native acceptance in `docs/windows-verification.md`.

## 5. Verification

- [ ] 5.1 Run `cargo test --locked -p gamenode-core -p gamenode-platform -p gamenode-app` and
      `pnpm --dir ui test --run`; all pass with the Windows-only tests.
- [ ] 5.2 Run `cargo xwin test --workspace --target x86_64-pc-windows-msvc --locked`; the pure
      Windows rules and the workspace compile.
- [ ] 5.3 **Native Windows acceptance.** On a native Windows machine, check the Ports topic, the
      format control hidden, the editable list, a real search that finds a file at the root of a
      listed folder and below it, a junction loop, a hidden/system folder, the drive-root and
      `C:\Windows` refusals, and a cancelled search. This run also checks the grouped navigation and
      the Ports topic introduced by `redesign-desktop-settings`.

## Workflow follow-up

- This change archives after `add-linux-port-install-options` and `redesign-desktop-settings`; it
  edits their navigation and panel text.
- `add-plugin-file-delivery` stays after both; the search keeps skipping `.gamenode-partial` and
  `.gamenode-copy-*`.
- A volume file index is deliberately not a task; revisit only if the happy path proves
  insufficient.
