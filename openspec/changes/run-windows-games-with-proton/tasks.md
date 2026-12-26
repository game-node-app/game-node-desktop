# Tasks

## 1. Runner catalog and pure rules

- [ ] 1.1 Create `packages/runner` (`gn.runner`) with a pinned catalog of UMU, standalone Python
  and Proton assets: version, source, URL, size, SHA-256, license/source link and target selector.
  Add tests in `runner_tests.blood` that reject non-HTTPS URLs, missing hashes, duplicate keys and
  invalid target selectors; verify with `scripts/gnb test gn.runner`.
- [ ] 1.2 Add pure `gn.runner` rules for toolchain resolution order, Linux target matching,
  profile defaults, launch environment/argument composition and environment-name validation.
  Cover system UMU, system Python, managed Python, unsupported arch/libc, default profile and
  overrides in `runner_tests.blood`; verify with `scripts/gnb test gn.runner`.
- [ ] 1.3 Document the catalog format, pinned asset update process and license sources in
  `docs/windows-games-linux.md`; verify every catalog entry has a corresponding license/source
  note and no test performs a network request.

## 2. OS capabilities

- [ ] 2.1 Add owner-only runtime, prefix and staging path helpers to `packages/os/paths.blood`
  (`gn.os.DataPaths`), keeping existing data paths unchanged. Cover path shapes and permissions
  in `setup_tests.blood`/path tests; verify with `scripts/gnb test gn.os`.
- [ ] 2.2 Add Linux architecture/libc detection (glibc/musl and CPU architecture) to the `gn.os`
  adapter with an injectable test value. Test glibc x86-64, musl and an unsupported target; verify
  with `scripts/gnb test gn.os`.
- [ ] 2.3 Extend the `gn.os` archive layer to unpack `.tar`, `.tar.gz` and `.tar.xz` with path,
  symlink, device and size limits equivalent to the existing 7z/zip checks. Add tests for a valid
  archive, `..`, absolute path, symlink, oversized archive and corrupt compression; verify with
  `scripts/gnb test gn.os`.
- [ ] 2.4 Add a bounded Linux Windows-game folder scan that finds `.exe` files even without the
  POSIX execute bit, ignores symlink escapes and maintenance names, and returns file facts for
  candidate selection. Test nested `.exe`, non-executable `.exe`, no `.exe`, depth/entry limits
  and a link outside the folder; verify with `scripts/gnb test gn.os`.

## 3. Database and storage

- [ ] 3.1 Add an ordered migration in `packages/store/schema.blood` for per-game runner profiles,
  environment override rows, managed runtime records and default selection. Use STRICT tables,
  CHECKs and foreign keys; add migration tests that preserve existing data; verify with
  `scripts/gnb test gn.store`.
- [ ] 3.2 Add `gn.store.Change` cases and save/load support for runner profiles, ordered
  environment rows and managed runtimes in `packages/store/local.blood` and related store files.
  Add round-trip, cascade-delete, default-selection and older-database tests in `store_tests.blood`;
  verify with `scripts/gnb test gn.store`.

## 4. Contract and engine runtime

- [ ] 4.1 Add contract types and commands for runtime views/input, runner profiles, download
  consent/progress, launch preparation status and `LocalView` capability flags. Keep screens free
  of I/O and store names; verify compilation with `scripts/gnb check gn.contract` and contract
  tests.
- [ ] 4.2 Add engine `Runtime` state and `Core` input handling for tool/runtime detection,
  catalog selection, profile edits, installation/removal/default choice, consent and cancellation.
  Cover running-game blocks and busy/revision rules in engine tests; verify with
  `scripts/gnb test gn.engine`.
- [ ] 4.3 Add the runtime worker for system `umu-run` validation, system Python validation,
  managed UMU/Python downloads, arch/libc target selection, SHA-256 verification, safe extraction,
  atomic installation, staging cleanup and cancellation/progress events. Test each path and
  failure mode with temporary directories and the lab HTTP server; verify with
  `scripts/gnb test gn.engine`.
- [ ] 4.4 Add managed Proton catalog download, extraction, default selection and removal,
  including refusal while a game using it runs. Test download success, bad checksum, unsafe
  archive, removal block and offline reuse; verify with `scripts/gnb test gn.engine`.
- [ ] 4.5 Add launch preparation and execution: resolve toolchain, download only after consent,
  create prefix, compose environment/arguments with `PROTONPATH`, `WINEPREFIX`, `GAMEID`, `STORE`,
  overrides and the non-secret marker, spawn absolute `umu-run`/Python without shell, report
  stages/cancel/failure and clear status on success. Test with fake Desk/HTTP lab responses and
  early runner exit; verify with `scripts/gnb test gn.engine`.
- [ ] 4.6 Add the Linux manual process rule for marked Wine/Proton processes and route manual
  games through it so sessions, diary and measured playtime attribute only marked processes. Add
  tests for marked game, unrelated Wine process, game exit and failed launch in `play_tests.blood`
  and `engine_tests.blood`; verify with `scripts/gnb test gn.engine`.

## 5. Linux manual games integration

- [ ] 5.1 Enable manual add/edit/repair/remove/matching/covers on Linux while keeping watched
  folders, folder checks, backups and game tools Windows-only. Add Linux folder-add flow with one
  candidate auto-add, multiple-candidate confirmation and no-candidate error; test in
  `local_tests.blood` and `engine_tests.blood`; verify with `scripts/gnb test gn.engine`.
- [ ] 5.2 Route Play for Linux manual games through runtime preparation, preserve existing
  Windows launch behavior, and make manual records visible in the Linux library and provider scan.
  Cover unmatched game, moved executable, repair preserving profile and launch failure in engine
  tests; verify with `scripts/gnb test gn.engine`.
- [ ] 5.3 Extend Linux title inference from executable/folder names without PE metadata and test
  `~/Age of Empires II/Empires2.exe` style evidence in `local_tests.blood`; verify with
  `scripts/gnb test gn.engine`.

## 6. Screens, texts and notices

- [ ] 6.1 Update the Jogos DRM-free settings panel for Linux: Add game, toolchain status,
  catalog/installed Proton runtimes, download/remove/default controls, progress and refusal when a
  runtime is in use; keep Windows watch-folder/discovery controls unchanged. Add view/screen tests;
  verify with `scripts/gnb test gn.views`.
- [ ] 6.2 Add the game settings runner section (runtime, `GAMEID`, `STORE`, prefix, environment
  overrides), launch consent/progress/cancel dialog and localized failure display using
  `gn.uikit` controls; no file/network/process work in `draw`/`on`. Cover keyboard/focus,
  cancellation and error states in screen tests; verify with `scripts/gnb test gn.views`.
- [ ] 6.3 Show managed component license/source/size before download and installed components in
  Settings › About; update `packages/gamenode/assets/notices.txt`/`licenses/README.md` metadata
  as applicable and test the About and consent views; verify with `scripts/gnb test gn.views`.
- [ ] 6.4 Add English and Brazilian Portuguese texts for all new labels, errors and progress
  stages and any needed icons; run `scripts/gnb texts`, then verify
  `scripts/gnb texts --check` and `scripts/gnb icons --check`.

## 7. Documentation and acceptance

- [ ] 7.1 Finish `docs/windows-games-linux.md` (toolchain order, storage layout, Proton catalog,
  Steam Runtime ownership, profiles, process marker, offline behavior, licenses and how to add
  `~/aoe2`), and update `README.md`, `docs/development.md`, `docs/linux-verification.md` and
  `openspec/config.yaml` so platform scope and DRM-free/Runtime statements are accurate. Verify by
  reviewing every changed statement against the implementation and specs.
- [ ] 7.2 Add a bilingual `.changeset` note for the user-visible Linux Windows-game feature and
  verify with `scripts/gnb change-check main` (or the repository's change check command).
- [ ] 7.3 Run the focused checks: `scripts/gnb test gn.runner`, `scripts/gnb test gn.os`,
  `scripts/gnb test gn.store`, `scripts/gnb test gn.engine`, `scripts/gnb test gn.views`,
  `scripts/gnb check gamenode`, `scripts/gnb texts --check`, `scripts/gnb icons --check` and
  `openspec validate run-windows-games-with-proton --strict`.
- [ ] 7.4 On a Linux machine with a real Windows game folder (for example `~/aoe2` with the
  copied installation), verify first-launch consent/download, runtime selection, profile edit,
  process tracking, playtime session and offline subsequent launch; record actual results in
  `docs/linux-verification.md` and do not claim checks that were not run.

## Workflow follow-up

- Archive the OpenSpec change after the project's review requirements are satisfied.
- Sync the delta specs into `openspec/specs/` and verify the archived specs describe the implemented behavior.
