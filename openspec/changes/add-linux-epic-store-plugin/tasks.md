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

## 3. Linux discovery adapter

- [ ] 3.1 Extend `packages/plugin_epic/scan.blood` with the Linux source from the spike, keeping
  the add-on, incomplete-install and engine-build filters, stable `epic:<appName>` ids and install
  locations.
- [ ] 3.2 Cover a valid installed game, missing launcher (empty success) and an unknown layout
  (explicit failure that keeps previous records) with fixtures in `epic_tests.blood`.

## 4. Account, catalogue and play time

- [ ] 4.1 Verify the generic WebView sign-in on Linux, the provider secret slot, cancel/close,
  restart restore and sign-out without reading launcher cookies.
- [ ] 4.2 Verify owned-catalogue sync, namespace matching and the `epicgames` play-time totals on
  Linux, including the unknown-last-played case; verify the Windows flow still passes.

## 5. Launcher actions

- [ ] 5.1 Verify Play and Install open the registered `com.epicgames.launcher://` handler; the
  launcher owns Proton execution.
- [ ] 5.2 Verify the missing-handler path shows actionable integration guidance and starts no
  process. Document the AppImage/desktop-entry integration requirement in `docs/plugins.md`.

## 6. Acceptance

- [ ] 6.1 Run the focused plugin, engine and package checks, `scripts/gnb plugin-test` and
  `openspec validate --strict`.
- [ ] 6.2 On a packaged Linux host with the launcher AppImage integrated and one installed Epic
  game, record sign-in, library, install/play through the launcher, play time and the
  missing-handler failure in `docs/linux-verification.md`.
