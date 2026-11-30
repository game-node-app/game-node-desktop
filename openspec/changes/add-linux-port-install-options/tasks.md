# Tasks

## 1. Install format preference

- [ ] 1.1 Add the install format preference to the ports model: an `InstallFormatPreference`
      enum (`Automatic` default, `AppImage`, `Archive`) in `crates/core/src/ports/store.rs`, a
      field on `PortPreferences`, and a matching optional field on `PortPreferencesPatch` and
      `apply_preferences`. Verify with serde tests: a stored row without the field loads as
      `Automatic`, an unknown value falls back to `Automatic`, and the patch only changes the
      field when present.
- [ ] 1.2 Apply the preference inside `select_asset_for` in `crates/core/src/ports/plan.rs`, after
      the supported-format filter and before the architecture ranking, falling back to the full
      candidate list when the preferred kind has no asset. Pass the stored preference from both
      `no_asset_reason` and `plan_install` so the detail pane and the plan share one selector.
      Verify with unit tests for: automatic unchanged, AppImage preferred over a tar.gz, archive
      preferred over an AppImage, fallback when the preferred kind is absent, filter/architecture
      still winning within the same kind, and Windows selection unchanged.
- [ ] 1.3 Record the preference in `docs/pc-ports.md` (what it does, that it only breaks ties and
      falls back, and that Windows ignores it). Verify the doc matches the tests added in 1.2.

## 2. Copy search backend

- [ ] 2.1 Add `crates/platform/src/ports/copy_search.rs`: a read-only walk over the enabled roots,
      each with its own mode — *Quick* (depth 2, 10 000 entries), *Normal* (depth 4, 50 000) and
      *Deep* (depth 8, 200 000) — a cap of 20 ranked results per search, no symlink following,
      unreadable entries skipped, `.gamenode-partial` folders and `.gamenode-copy-*` files skipped
      (plugin delivery partials, see `add-plugin-file-delivery`), and matching by the slot's
      extensions (file) or all `contains` markers (folder). A slot with neither criterion returns no walk and a reason. Verify with
      unit tests on temp trees for each mode's depth and budget, symlink loop, unreadable
      directory, a delivery partial and a promotion copy never returned, ranking order, duplicate removal, and the no-criterion case.
- [ ] 2.2 Implement nested-root exclusion before the walk: normalize enabled roots to absolute
      lexical paths, and make each walk skip any other enabled root that is inside it. Verify with
      unit tests for the default Home/Downloads pair, a child added after the parent, a nested
      root that is disabled (parent covers it), three levels, and order independence.
- [ ] 2.3 Add the copy-search preferences: `copy_search: Option<CopySearchPreferences>` with
      `enabled` and `roots: Vec<CopySearchRoot { path, enabled, mode }>` on `PortPreferences`, a
      maximum of ten roots enforced by validation, `mode` defaulting to *Normal* and an unknown
      stored mode falling back to *Normal*, defaults computed from the user's home and Downloads
      folders without writing on read, and a patch field that stores an explicit list (including
      an empty one). Verify with serde tests for `None` versus empty list, an unknown mode, the
      eleven-root refusal, and the computed defaults when a default folder does not exist.
- [ ] 2.4 Add the host command that searches for one slot's copy (`setup_id`, `catalog_id`,
      `slot_id`), resolving the slot from the catalog, refusing when the switch is off or no root
      is enabled, running the walk on a blocking worker, and stopping at the next directory
      boundary when the setup session is cancelled. Verify with tests for: switch off, no roots,
      unknown slot, cancelled search returning no results, a search that returns matches from two
      roots with different modes, and a parent search that does not return a match inside an
      enabled nested root.
- [ ] 2.5 Add the host command that accepts a chosen found path, reusing the existing slot
      validation, accepted checksums and placement rules from `supplied.rs` and returning the
      same `PortSuppliedStatus`. Verify with tests for an accepted file, an accepted folder, and a
      checksum rejection producing the same reason as a manual pick.
- [ ] 2.6 Document the search limits and privacy behavior (roots only, ten folders, per-folder
      depth and budget, nesting rule, no symlinks, no writes, no persisted results, off by
      default) in `docs/pc-ports.md`. Verify the document matches the constants and rules
      implemented in 2.1–2.5.

## 3. Ports settings panel

- [ ] 3.1 Add the Ports topic to the settings navigation on Linux builds only, with a panel shell
      that owns its title and description. Verify with a settings modal test that the topic
      appears on Linux, is absent on Windows, and keeps the existing order otherwise.
- [ ] 3.2 Add the install format segmented control (`Automatic`, `AppImage`, `Extracted files`)
      wired to the ports preferences, applying immediately and reverting with an inline error
      when persistence fails, plus the supporting text about the fallback. Verify with component
      tests for the default state, a successful change, and a failed save.
- [ ] 3.3 Add the copy-search switch (off by default) and the root list: suggested Downloads and
      home entries enabled until changed, uncheck and remove per root, add through the native
      folder picker, the ten-root limit with the add action disabled, duplicate and app-data
      folder refusal, and the empty and missing-folder states. Verify with component tests for the
      first-open defaults, unchecking a suggested root, adding and removing a root, the disabled
      add at ten, a refused duplicate and a refused app-data folder, and the empty list message.
- [ ] 3.4 Add the per-root mode select (*Busca rápida* / *Busca normal* / *Busca profunda*, default
      *Busca normal*) to each row, with no numeric fields, and the derived nesting note. Verify
      with component tests for the default on a new root, changing one root without touching
      another, persistence, the absence of depth/entry inputs, and the nesting note appearing for
      the child only.
- [ ] 3.5 Add en and pt-BR strings for the topic, controls, badges, mode names, limit, nesting note
      and the privacy explanation. Verify with the existing i18n parity test that both locales
      define the same keys and that no hardcoded text remains.

## 4. Search in guided setup

- [ ] 4.1 Add a *Search my folders* action to eligible file and folder slots in the setup modal,
      using the copy-search command and rendering the ranked results with path, size and source
      folder. Verify with component tests that the action appears only when the switch is on, a
      root is enabled and the slot is searchable, and that results render in rank order.
- [ ] 4.2 Wire selecting a result to the acceptance command and render its status exactly like a
      manual pick, including a checksum rejection; closing the search or cancelling leaves the
      slot's previous selection untouched. Verify with component tests for accepted, rejected and
      cancelled flows.
- [ ] 4.3 Add the explanatory states: search disabled (with a shortcut to open Settings), no
      enabled folder, slot with no searchable criterion, no match, and root that no longer exists.
      In the empty state, offer *Search deeper* when an enabled root is in *Busca rápida* (switches
      those roots to *Busca profunda* and re-runs) and the add-folder action while fewer than ten
      roots are listed; with ten roots, offer only *Search deeper*. Verify each state has a test,
      including the ten-root case, and that the manual picker remains available in all of them.
- [ ] 4.4 Add en and pt-BR strings for the search action, states and result labels. Verify with
      the i18n parity test and a pt-BR render test of the setup modal.

## 5. Integration verification

- [ ] 5.1 Run `cargo test --locked -p gamenode-core -p gamenode-platform -p gamenode-app` and
      `pnpm --dir ui test --run`; all pass with the new tests included.
- [ ] 5.2 With `VITE_UI_MOCK=1 pnpm --dir ui dev`, check the Ports panel (format change, suggested
      roots, adding/removing a folder, the ten-root limit, per-root search modes and the nesting
      note) and the setup modal search states, including the empty quick-search suggestion.
      Record what was checked and any gap in `docs/pc-ports.md`.
- [ ] 5.3 Confirm `cargo fmt --all --check` and `cargo clippy --locked -p gamenode-core
      -p gamenode-platform -p gamenode-app` are clean for the touched crates.

## Workflow follow-up

- Archive this change only after `add-pc-port-catalog` and `add-linux-pc-port-catalog` are
  archived, so `desktop-port-install` exists as a main spec and the MODIFIED delta applies.
- The native packaged Linux acceptance of the search (a real Downloads folder and a real game
  copy on a packaged build) belongs to that later acceptance record, not to this change.
