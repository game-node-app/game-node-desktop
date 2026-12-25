# Tasks

## 1. Native launcher discovery spike

- [x] 1.1 With the native Epic Games Launcher AppImage preview installed, locate where it records
  installed games, install locations, completion state, add-ons and engine builds. Record the
  observed launcher version, exact paths and file format. Do not read cookies, tokens,
  IndexedDB/localStorage or other private WebView state.
  - Completion: observed on Arch Linux rolling with launcher `0.139.0+g4a988bb` and Torchlight II.
    The source is `~/.local/share/com.epicgames.eglv2/installations.jsonl` (JSONL, last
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
- [x] 1.3 Install an Epic game whose `appName` is readable text, and compare `artifactId` with it.
  - Completion: on 2026-12-25 Into the Breach had `Blobfish` in both. All three checked games are equal.
- [x] 1.3a Install one add-on, and record how `installations.jsonl` shows it without an Epic account.
  - Completion: on 2026-12-25 The Musketeer of Darkest Dungeon had a record of its own with
    `parentInstallationId`, and the `dir` of its game.
- [ ] 1.3c Uninstall a game, and record how `installations.jsonl` shows it.
- [ ] 1.3b Run a game with a readable id, and check that the last folder of `STEAM_COMPAT_DATA_PATH` is that id
  with the same letters. The launcher's log and the folder `compatdata/Blobfish` already say so; only the
  variable of the running process is left.
- [x] 1.4 Open `com.epicgames.launcher://apps/<artifactId>?action=launch` and record whether it works.
  - Completion: on 2026-12-25 the short form started Prison Architect, with the address given to the
    AppImage while the launcher was open. The launcher completed the three ids itself.
- [x] 1.4a Try the short form with `action=install` for a game that is not installed.
  - Completion: on 2026-12-25 it opened the launcher's window to install Into the Breach (`Blobfish`).
- [x] 1.4b Try `action=launch` while the launcher is in the tray and while it is closed.
  - Completion: on 2026-12-25 both started Prison Architect without a click. With the launcher closed, the
    new process became the launcher. Ending it did not end the game.
- [x] 1.5 With the launcher and a game running, record from `/proc`: the process whose `exe` is the
  AppImage file, the `exe` of each process of the game, and which of them have
  `STEAM_COMPAT_DATA_PATH`. Record only this variable, not the whole environment.
  - Completion: on 2026-12-25 with Prison Architect; the result is in `docs/epic-games-store.md`.

## 2. Target, roots and packaging

- [ ] 2.1 Add a `linux x86_64 gnu` target and the confirmed Linux roots to
  `packages/plugin_epic/plugin.json`, keeping the Windows target and registry/ProgramData roots
  unchanged.
- [ ] 2.2 Verify `scripts/gnb stage` puts `gamenode-plugin-epic` in the Linux layout beside the
  host; keep the Windows layout unchanged.
- [ ] 2.3 Add `provider.process_rules` as in D7: the path `/com.epicgames.eglv2/compat/runtime/`, the path
  variable `STEAM_COMPAT_DATA_PATH`, `digits: 0` and `priority: 10`. Windows ignores these rules.

## 3. Linux discovery adapter

- [ ] 3.1 Extend `packages/plugin_epic/scan.blood` with the Linux source from the spike, keeping
  the add-on, incomplete-record and engine-build filters, stable `epic:<artifactId>` ids and
  install locations. Accept the header line, and ignore a last line that is still being written.
  Leave out a record with a `parentInstallationId`.
- [ ] 3.1a Keep the names of the account's games in the private storage during `owned`, and use them in
  `scan`; without one, use the title in the launcher's `library-cache.json`, then the name of the
  install folder. Verify that no title is an id, and that a missing, large or changed cache only
  leaves the folder name.
- [ ] 3.2 Cover a valid installed game, the header, a replaced record, a half-written last line, an
  add-on in the folder of its game with and without an account, a game
  with and without a known name, missing launcher (empty success) and an unknown layout or version
  (explicit failure that keeps previous records) with fixtures in `epic_tests.blood`.

## 4. Account, catalogue and play time

- [ ] 4.1 Verify the generic WebView sign-in on Linux, the provider secret slot, cancel/close,
  restart restore and sign-out without reading launcher cookies.
- [ ] 4.2 Verify owned-catalogue sync, namespace matching and the `epicgames` play-time totals on
  Linux, including the unknown-last-played case. Windows is not exercised by this change.

## 5. Launcher actions

- [ ] 5.1 Verify Play and Install open the registered `com.epicgames.launcher://` handler; the
  launcher owns Proton execution.
- [ ] 5.2 Ask `xdg-mime` for the handler before a store address is opened on Linux, and answer
  `LaunchError.NoHandler` when there is none. Without `xdg-mime`, open the address as before. Cover the
  three cases with tests, and check that Steam, Heroic and Lutris still open.
- [ ] 5.3 Verify the missing-handler path shows actionable integration guidance and starts no
  process. Document the AppImage/desktop-entry integration requirement in
  `docs/epic-games-store.md`.

- [ ] 5.4 Start `xdg-open` in its own session and wait at most five seconds, as in D3. Test with a program
  in the place of `xdg-open` that ends with 0, ends with an error, and does not end; the last one is a success
  and goes on running.

## 6. Running game and elapsed time

- [ ] 6.1 With the Linux `process_rules`, verify a running Torchlight II is recognised from the
  `STEAM_COMPAT_DATA_PATH` of its Wine processes, and that a Steam game in Proton at the same time stays
  a Steam game. Add a test of the rule in `packages/os/desk_tests.blood` with an id of 32 letters and
  digits.
- [ ] 6.2 Verify the session starts at the earliest process start, the live elapsed timer advances,
  the session ends when the tree exits, and an unrelated `/usr/bin` program starts no Epic
  session. Record whether the Epic counter total agrees after the session.
  Also end the launcher while the game runs, and verify that the session goes on.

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
  `applications/gamenode-<provider>.desktop` below `XDG_DATA_HOME` with the quoted AppImage `Exec`, the
  scheme `MimeType`, register it with `xdg-mime default`, revalidate, and retry the launch. Cancel
  changes nothing; never spawn the AppImage or Proton. A failed step is shown. When a handler exists but
  names another program, the user can also open the address with it. Texts in English and
  Portuguese.
- [ ] 7.5 Cover handler missing, handler pointing elsewhere, successful registration, cancel, a path
  with spaces and a vanished AppImage with host and view tests.

## 8. Documents

- [ ] 8.1 Document `linux_appimage` in `docs/plugins.md`, and correct the places that say Epic works only
  on Windows: `README.md`, `docs/development.md` and `openspec/config.yaml`.

- [ ] 8.2 Say in `docs/epic-games-store.md` and in the release notes that Epic's total can be too short for a
  game with a launcher of its publisher, and that Internal shows the measured time.

## 9. Acceptance

- [ ] 9.1 Run the focused Linux plugin, engine and package checks, `scripts/gnb plugin-test` and
  `openspec validate --strict`. Do not run or require Windows acceptance for this change.
- [ ] 9.2 On a packaged Linux host with the launcher AppImage running and one installed Epic game,
  record sign-in, library, install/play through the launcher, the handler warning and repair, the
  running title, elapsed time, play time and the missing-handler failure in
  `docs/linux-verification.md`.
