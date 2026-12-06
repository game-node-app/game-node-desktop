# Tasks

## 1. Install format preference

- [x] 1.1 Add the install format preference to the ports model and its storage: an
      `InstallFormatPreference` enum (`Automatic` default, `AppImage`, `Archive`) in
      `crates/core/src/ports/store.rs`, a field on `PortPreferences`, a matching optional field on
      `PortPreferencesPatch` and `apply_preferences`, plus a new migration adding
      `install_format` and `copy_search_json` to `port_preferences` and the read/write in
      `crates/platform/src/ports_db.rs` (an unknown stored value becomes `Automatic`, and an
      unreadable `copy_search_json` becomes `None`). Update the migration digest test and the exact
      JSON round-trip test in `store.rs`. Verify with serde and store tests: a row written before
      the migration loads as `Automatic`, an unknown value falls back to `Automatic`, and the patch
      only changes the field when present.
- [x] 1.2 Apply the preference inside `select_asset_for` in `crates/core/src/ports/plan.rs`, after
      the supported-format check **and after** `asset_runs_on_host`, before
      `best_by_architecture`, falling back to the full installable list when the preferred kind has
      no eligible asset. Only assets with a checksum (`verified_sha256` or `unverified_sha256`)
      are eligible for the preferred kind; without that rule a preferred asset without a checksum
      would replace a checksummed one and the install would fail with `NoChecksum`. Define
      *Archive* as every archive format `SUPPORTED_LINUX_FORMATS` extracts (zip,
      7z, tar, tar.gz/tgz, tar.xz/xz, tar.zst/zst, tar.bz2/bz2, deb); a bare `bin` is neither kind.
      Pass the stored preference from `no_asset_reason`, `build_detail` (`selected_asset` and
      `release_view`), the fallback-release filter in `view.rs`, and `plan_install`; keep
      `select_release_for`, `newest_installable_release`, `fallback_release` and the Windows
      `select_asset` helper on `Automatic` so the release and availability do not change. Verify
      with unit tests for: automatic unchanged, AppImage preferred over a tar.gz, archive preferred
      over an AppImage, fallback when the preferred kind is absent, filter/architecture still
      winning within the same kind, a preferred kind that only has other-architecture builds falling
      back to the runnable kind, a preferred asset without a checksum falling back to the
      checksummed asset instead of failing with `NoChecksum`, the detail pane and the plan naming
      the same asset, and Windows selection unchanged.
- [x] 1.3 Record the preference in `docs/pc-ports.md` (what it does, that it only breaks ties
      between checksummed assets and falls back, the archive formats it covers, and that Windows
      ignores it). Verify the doc matches the tests added in 1.2.

## 2. Copy search backend

- [x] 2.1 Add `crates/platform/src/ports/copy_search.rs`: a read-only walk over the enabled roots
      with one fixed bound per folder (depth 6, 100 000 entries; one folder's budget never stops
      another), a cap of 20 ranked results for the whole search that keeps only the best candidates
      while walking and never stops a walk, no symlink following, unreadable entries skipped,
      dot-prefixed children skipped while a hidden root the user listed is still walked, every
      disabled listed root skipped with its subtree, directories recorded by device and inode so
      each is read once, enabled roots walked
      from the deepest canonical path to the shallowest, the app-data folder skipped by canonical
      path even when an enabled root contains it, `.gamenode-partial` folders and
      `.gamenode-copy-*` files skipped (see `add-plugin-file-delivery`), matching by the slot's
      extensions (file) or all `contains` markers (folder), size reported for files only, ranking
      by depth then alphabetical, duplicates removed by canonical path, and no path in any log
      line. A slot with neither criterion returns no walk and a reason. A cancelled walk returns
      no candidate. Verify with unit tests on temp trees for the depth and budget, one folder's
      budget not stopping another, the cap keeping the best list without stopping a walk, symlink
      loop, unreadable directory, a hidden child and a hidden root, a disabled folder inside an
      enabled one not read, an enabled folder inside another read once and to its full depth,
      app data under an enabled root, a partial and a promotion copy never returned, ranking,
      no size on folder matches, cancellation returning nothing, and the no-criterion case.
- [x] 2.2 Add the copy-search preferences: `copy_search: Option<CopySearchPreferences>` with
      `enabled` and `roots: Vec<CopySearchRoot { path, enabled }>` on `PortPreferences`, stored in
      the `copy_search_json` column added in 1.1 and read/written by `ports_db.rs`. Validate the
      patch in the service: at most ten roots; duplicates refused by canonical path; a root
      refused when it is a symbolic link, when its canonical path is inside or equal to the app
      data folder, when it is `/`, or when it is inside `/proc`, `/sys` or `/dev`; other roots
      outside the home folder allowed. Compute the default on read without writing — Downloads,
      enabled — and store an explicit list (including an empty one) on the first change,
      materializing the default if still shown. Verify with serde and store tests for `None` versus
      empty list, the eleven-root refusal, the app-data refusal (inside, equal, and through a
      symlink), a symlink root, a `/`, `/proc` or `/dev` root, a root on another mount accepted,
      the default list, the materialized list after the first change, and an empty default when
      Downloads cannot be resolved.
- [x] 2.3 Add the host command that searches for one slot's copy (`setup_id`, `catalog_id`,
      `slot_id`), resolving the slot from the catalog, refusing when the switch is off or no root
      is enabled, re-checking stored roots by canonical path, running the walk on a blocking
      worker, and returning `CopySearchOutcome { search_id, matches, reason }`. The service holds
      one search for the whole application: a new request sets the running search's cancel flag,
      discards its results and starts; `ports_cancel_copy_search` sets the flag; the walk checks
      it at every directory boundary; the slot is cleared only if it still holds that search's id,
      so a replaced walk cannot clear the new one. Keep the latest
      candidates per search with opaque ids. Verify with tests for: switch off, no roots, all
      roots disabled, unknown slot, no criterion returning a reason, a second request (same and
      different setup) cancelling the first and discarding its results, a cancelled search
      returning no results, a replaced search finishing without clearing the new slot, matches
      from two roots, and no slot left after a cancelled search.
- [x] 2.4 Add the acceptance command taking `(search_id, candidate_id)`, never a path. Refuse an id
      not from the latest search for that slot; re-check with `symlink_metadata` and
      `canonicalize` that the candidate is not a symbolic link, not inside the app data folder and
      inside an enabled root; then call the existing `PortsService::check_supplied` beside it,
      building the `PortPickSuppliedRequest` (including the slot's `kind`) and returning the same
      `PortSuppliedStatus`. Placement is unchanged. Verify with tests for an accepted file, an
      accepted folder, a checksum rejection producing the same reason as a manual pick, an unknown
      or stale id refused without reading, and a candidate replaced by a symlink refused.
- [x] 2.5 Document the search limits and privacy behavior (enabled roots only, ten folders, depth 6
      and 100 000 entries per folder, the 20-result cap as a bounded list, unchecked folders never
      read, each directory read once, no symlinks, no hidden directories, no writes, no persisted
      results, no paths in logs, app-data subtree skipped, refused roots including `/` and the
      virtual filesystems, accept by id, on by default with the suggested Downloads folder, one
      search at a time) in `docs/pc-ports.md`. Verify the document matches the constants and rules implemented in
      2.1–2.4.

## 3. Ports settings panel

- [x] 3.1 Add the Ports topic to the settings navigation on Linux builds only, through
      `ui/src/features/settings/topics.ts` (Biblioteca group, after Jogos DRM-free) and the
      `SettingsTopic` union in `ui/src/store/uiStore.ts`, with a panel shell that owns its title and
      description. Hiding it means filtering it out of the navigation list on non-Linux builds;
      returning `false` from the existing `available` hook does not hide a topic, because the shell
      does not consult it. Verify with a settings modal test that the topic appears on Linux, is
      absent on Windows, keeps the grouped order otherwise, and that Ports is the single documented
      exception to the "unsupported topics stay listed" rule.
- [x] 3.2 Add the install format segmented control (`Automatic`, `AppImage`, `Extracted files`)
      wired to the ports preferences. Add the awaited save command (`ports_save_preferences`) that
      runs `set_preferences` on a worker and returns the result, so the control can apply
      immediately, revert to the saved value and show an inline error when persistence fails; keep
      the existing optimistic `ports_set_preferences` for the catalog, and serialize both
      read-modify-write paths in the service so neither drops the other's fields. Expose
      `installFormat` (Rust `install_format`) in `PortPreferencesView`, `ui/src/api/ports.ts` and
      `ui/src/mock/host.ts`, and add the supporting text about the fallback and the checksum rule.
      Verify with component tests for the default state, a successful change, and a failed save
      that reverts the control.
- [x] 3.3 Add the copy-search switch (on by default) and the root list: Downloads suggested and
      enabled, check and uncheck per root, remove, add through the native folder picker, the
      ten-root limit with the add action disabled, refusal of duplicates, symlinks, app-data
      folders and system folders with the reason shown, the derived note on an unchecked folder
      inside a checked one, and the empty and no-enabled-folder states. The first change writes
      the explicit list. A *Suggested* badge appears only for the Downloads path. Expose
      `copySearch` (Rust `copy_search`) in `PortPreferencesView`, `ui/src/api/ports.ts` and
      `ui/src/mock/host.ts`. Verify with component tests for the first-open default without a
      write, the materialized list after the first change, unchecking a root, the exclusion note,
      adding and removing a root, re-adding Downloads with the badge, the disabled add at ten, each
      refusal, and the empty list message.
- [x] 3.4 Add en and pt-BR strings for the topic, controls, badge, limit, exclusion note, refusal
      reasons and the privacy explanation. Verify with the existing i18n parity test that both
      locales define the same keys and that no hardcoded text remains.

## 4. Search in guided setup

- [x] 4.1 Add a *Search my folders* action to eligible file and folder slots in the setup modal,
      visible when the copy-search switch is on and the slot is searchable, including when no
      folder is enabled or listed (the search then reports that state and offers to open Settings).
      Because the switch is on by default, the action appears on the first install without a
      prior visit to Settings. With the switch off the slot keeps only the manual picker. Render
      the ranked results with
      path, source folder and, for files, size. Starting a search from another slot replaces the
      running one. While the command runs, show an indeterminate busy state and keep Cancel
      available; do not add a progress counter or bar. Verify with component tests for the
      visible/hidden gating, the switch-off case, the no-folder state, results in rank order, the
      busy state while a search runs, and a second search replacing the first.
- [x] 4.2 Wire selecting a result to the acceptance command by candidate id and render its status
      exactly like a manual pick, including a checksum rejection; closing the search or cancelling
      calls the cancel command and leaves the slot's previous selection untouched. Verify with
      component tests for accepted, rejected and cancelled flows.
- [x] 4.3 Add the explanatory states: search disabled (with a shortcut to open Settings), no
      enabled folder, slot with no searchable criterion, root that no longer exists or was
      refused, and no match. The search panel also lists the effective folders (defaults and the
      ones the player added) with an enable toggle, a remove action and add-folder, and re-runs
      the search after a change; Settings keeps the same editing. It explains that symbolic links
      are not followed and keeps the manual picker. Verify each state has a test, including the
      ten-root case, add-from-results, remove-from-dialog, and that the manual picker remains
      available in all of them.
- [x] 4.4 Add en and pt-BR strings for the search action, states and result labels. Verify with
      the i18n parity test and a pt-BR render test of the setup modal.

## 5. Integration verification

- [x] 5.1 Run `cargo test --locked -p gamenode-core -p gamenode-platform -p gamenode-app` and
      `pnpm --dir ui test --run`; all pass with the new tests included.
- [x] 5.2 Extend the UI mock with a Linux ports fixture (Linux assets and a guided setup entry) and
      run `VITE_UI_MOCK=1 pnpm --dir ui dev` with `?platform=linux`: check the Ports topic (format
      change, Downloads suggested and enabled, adding/removing a folder, unchecking a subfolder and
      its exclusion note, the ten-root limit and a refused folder) and the setup modal search
      states, including the empty result and a second search replacing the first. Update the stale PC-ports text in `docs/development.md` (it still says
      `?platform=linux` hides the destination) and the mock comment that calls PC ports
      Windows-only. Record what was checked and any gap in `docs/pc-ports.md`.
- [x] 5.3 Confirm `cargo fmt --all --check` and `cargo clippy --locked -p gamenode-core
      -p gamenode-platform -p gamenode-app` are clean for the touched crates.

## Workflow follow-up

- `add-pc-port-catalog` and `add-linux-pc-port-catalog` are archived, so `desktop-port-catalog`,
  `desktop-port-install` and `desktop-settings` exist as main specs; this delta modifies them.
- Archive this change **after** `redesign-desktop-settings`: both modify the grouped navigation
  requirement, and this delta assumes the redesign's grouped text plus the Ports topic. Until that
  archive happens the main spec still has the flat list, so re-read its text when archiving and do
  not trust `openspec validate` to catch the difference.
- `add-plugin-file-delivery` stays after this change in the queue. If it lands first, keep the
  `.gamenode-partial`/`.gamenode-copy-*` skip here and the cross-reference there.
- The native packaged Linux acceptance of the search (a real Downloads folder and a real game copy
  on a packaged build) belongs to that later acceptance record, not to this change.
- Copy search on Windows is out of scope here and belongs to a separate change (for example
  `add-windows-port-install-options`), to be done by a developer with a native Windows environment.
  It can reuse this change's search and cancel commands, the accept-by-id flow, the folder model,
  the settings panel and the install-dialog folder editor, but needs Windows rules for:
  - **Defaults:** the search is on by default and suggests the user's Downloads folder from the
    Known Folder (`FOLDERID_Downloads`), not a hard-coded path; the same list is editable in
    Settings and in the install dialog.
  - **Links:** treat junctions, symbolic links and other reparse points as links. The Windows
    profile has legacy junctions that loop (`Application Data`, `Dados de Aplicativos`).
  - **Hidden folders:** use the hidden and system attributes instead of a leading `.`; a hidden
    folder the user adds explicitly is still walked.
  - **Refused roots:** refuse the drive root (`C:\`) like `/`, plus `C:\Windows`, and decide
    whether `Program Files`, `ProgramData` and the profile root are refused; Windows has no
    `/proc`, `/sys` or `/dev`.
  - **App data:** `%APPDATA%` and `%LOCALAPPDATA%` (the GameNode data folder) instead of
    `~/.local/share`.
  - **Visited directories:** Windows has no inode; use the volume file index (a Windows API call or
    a new dependency) or a set of canonical paths, and close junction loops.
  - **Paths:** `canonicalize` returns `\\?\C:\...`; compare one form, case-insensitively, and
    handle long paths and UNC roots.
  - **Navigation:** show the Ports topic on Windows with only the search controls, which removes
    this change's navigation exception. The install format preference stays Linux-only, because
    Windows installs only `zip`, `7z` and `exe`.
  - **Acceptance:** cross-compiled tests are not enough; record a native run in
    `docs/windows-verification.md`, including the topic, the dialog list editor and a real search.
