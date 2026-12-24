# Tasks

## 1. Native launcher discovery spike

- [x] 1.1 With the native Epic Games Launcher AppImage preview installed, locate where it records
  installed games, install locations, completion state, add-ons and engine builds. Record the
  observed launcher version, exact paths and file format. Do not read cookies, tokens,
  IndexedDB/localStorage or other private WebView state.
  - Completion: observed on Arch Linux rolling with launcher `0.139.0+g4a988bb` and Torchlight II.
    The source is `~/.local/share/com.epicgames.eglv2/installations.jsonl` (append-only JSONL, last
    record per `installationId`), not Windows `Manifests/*.item`. The install folder carries
    `.egstore/<installationId>.manifest`; the cache has a manifest summary; the name comes from the
    account `library-cache.json`. `settings/app-settings.json` is not the installed list. Full
    record in `docs/epic-games-store.md`.
- [x] 1.2 Decide the Linux roots and failure model. Missing launcher data is a successful empty
  scan; an unknown or changed layout is an explicit provider error that preserves previous
  records; no arbitrary folder guessing. Record entry, record and file-size bounds.
  - Completion: root `~/.local/share/com.epicgames.eglv2`; accept only the last record per
    `installationId` with `complete: true` and an existing `dir`; stable id `epic:<artifactId>`;
    project `namespace` and `itemId`; take the name/categories from the Epic catalogue. Bounds:
    8 MiB and 10 000 records for `installations.jsonl`, paths up to 4 096 bytes. The reference
    launcher was not registered as the `com.epicgames.launcher` handler.

## 2. Target, roots and packaging

- [ ] 2.1 Add a `linux x86_64 gnu` target and the confirmed Linux roots to
  `packages/plugin_epic/plugin.json`, keeping the Windows target and registry/ProgramData roots
  unchanged.
- [ ] 2.2 Verify `scripts/gnb stage` puts `gamenode-plugin-epic` in the Linux layout beside the
  host; keep the Windows layout unchanged.
- [ ] 2.3 Add the Linux `provider.process_rules` for the Proton wrapper: the wrapper programs,
  `/compat/runtime/` path, `waitforexitandrun` marker and `-epicapp=` argument, with `digits: 0`
  for the 32-character id (or a reviewed hexadecimal field if one is added). Do not change the
  Windows rules.

## 3. Linux discovery adapter

- [ ] 3.1 Extend `packages/plugin_epic/scan.blood` with the Linux source from the spike, keeping
  the add-on, incomplete-record and engine-build filters, stable `epic:<artifactId>` ids and
  install locations.
- [ ] 3.2 Cover a valid installed game, missing launcher (empty success) and an unknown layout
  (explicit failure that keeps previous records) with fixtures in `epic_tests.blood`.

## 4. Account, catalogue and play time

- [ ] 4.1 Verify the generic WebView sign-in on Linux, the provider secret slot, cancel/close,
  restart restore and sign-out without reading launcher cookies.
- [ ] 4.2 Verify owned-catalogue sync, namespace matching and the `epicgames` play-time totals on
  Linux, including the unknown-last-played case. Windows is not exercised by this change.

## 5. Launcher actions

- [ ] 5.1 Verify Play and Install open the registered `com.epicgames.launcher://` handler; the
  launcher owns Proton execution.
- [ ] 5.2 Verify the missing-handler path shows actionable integration guidance and starts no
  process. Document the AppImage/desktop-entry integration requirement in
  `docs/epic-games-store.md`.

## 6. Running game and elapsed time

- [ ] 6.1 With the Linux `process_rules`, verify a running Torchlight II is recognised from the
  `proton waitforexitandrun ... -epicapp=<artifactId>` wrapper and that the window/game processes
  inherit the attribution through the parent chain despite `wine-preloader` being their `exe`.
- [ ] 6.2 Verify the session starts at the earliest process start, the live elapsed timer advances,
  the session ends when the tree exits, and an unrelated `/usr/bin` program starts no Epic
  session. Record whether the Epic counter total agrees after the session.

## 7. AppImage handler repair

- [ ] 7.1 Add the generic `provider.linux_appimage` manifest field (`scheme`, `process`, `name`,
  `icon`) with validation, and set the Epic values (`com.epicgames.launcher`, `EpicGamesLauncher`,
  `Epic Games Launcher`, `EpicGamesLauncher`). Keep the field optional and Linux-only in behaviour.
- [ ] 7.2 Detect the running AppImage from the process table: executable base name contains
  `process` and ends in `.appimage`, exact path from the process, existing and executable. Verify a
  non-matching `.appimage` and an unrelated process produce no offer.
- [ ] 7.3 Treat a missing handler, or a desktop `Exec` that does not name the detected AppImage, as
  not correctly installed. On Play/Install, return a generic fix offer carrying the scheme, path,
  name and icon; do not register anything automatically.
- [ ] 7.4 Show the warning with the detected path and a confirmation. On confirm, write
  `~/.local/share/applications/gamenode-<provider>.desktop` with the quoted AppImage `Exec`, the
  scheme `MimeType`, register it with `xdg-mime default`, revalidate, and retry the launch. Cancel
  changes nothing; never spawn the AppImage or Proton.
- [ ] 7.5 Cover handler missing, handler pointing elsewhere, successful registration, cancel, a path
  with spaces and a vanished AppImage with host and view tests.

## 8. Acceptance

- [ ] 8.1 Run the focused Linux plugin, engine and package checks, `scripts/gnb plugin-test` and
  `openspec validate --strict`. Do not run or require Windows acceptance for this change.
- [ ] 8.2 On a packaged Linux host with the launcher AppImage running and one installed Epic game,
  record sign-in, library, install/play through the launcher, the handler warning and repair, the
  running title, elapsed time, play time and the missing-handler failure in
  `docs/linux-verification.md`.
