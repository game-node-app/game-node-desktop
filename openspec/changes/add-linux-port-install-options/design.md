# Design

## Context

See `proposal.md` - Why. The relevant current state:

- `select_asset_for` in `crates/core/src/ports/plan.rs` chooses the asset for a platform. Its
  order is: platform filter, the entry's asset filter, the supported-format precondition, the
  host-architecture precondition (`asset_runs_on_host`), then `best_by_architecture`. The two
  preconditions decide whether an asset is installable at all; the ranking only orders what
  survives. This change inserts the user preference after both preconditions and before the
  ranking.
- `select_asset_for` has seven production call sites: `no_asset_reason` and the
  `selected_asset`/`release_view`/fallback filter in `crates/app/src/engine/pc_ports/view.rs`,
  `fallback_release` in `crates/app/src/engine/pc_ports.rs`, `select_release_for`,
  `newest_installable_release` and the Windows `select_asset` helper in `plan.rs`, and
  `plan_install`. The detail pane names the selected asset through `release_view`
  (`asset_name`/`asset_format`), so the pane and the plan agree only if both receive the same
  preference.
- `PortPreferences` (`crates/core/src/ports/store.rs`) is not a JSON blob. It is the row in
  `port_preferences(id, view_mode, filters_json, install_parent)` read and written by
  `crates/platform/src/ports_db.rs`; only the filter half is JSON (`StoredFilters`, which is
  `#[serde(default)]`). Schema changes follow the versioned migrations in
  `crates/platform/migrations` and the digest list in `crates/platform/src/db.rs`.
- `PortPreferencesView` (`crates/core/src/ports/view.rs`) is what reaches the UI, typed as
  `PortPreferences` in `ui/src/api/ports.ts`; the in-memory host used by `VITE_UI_MOCK` lives in
  `ui/src/mock/host.ts`.
- Guided setup validates a picked path in `crates/platform/src/ports/supplied.rs`
  (`check_choice`); `ports_pick_supplied` opens the native dialog and then calls
  `PortsService::check_supplied`. `setup_id` is a progress/job identifier; there is no
  per-setup cancellation today.
- Settings topics live in `ui/src/features/settings/topics.ts` as grouped `SETTINGS_NAV_GROUPS`,
  with the `SettingsTopic` union in `ui/src/store/uiStore.ts` and the panels under
  `ui/src/features/settings/panels/`. The navigation is grouped, not a flat list.
- `ports_set_preferences` is deliberately optimistic: `Engine::ports_set_preferences` spawns the
  write and returns before SQLite answers (`setting_preferences_returns_before_a_slow_database_answers`
  asserts it). It cannot report a persistence failure to the caller.
- Blocking file-system work must run off the UI thread (`AGENTS.md`).

## Goals / Non-Goals

**Goals**

- One asset-selection function that the detail pane and the plan share, so a preference can never
  make the UI disagree with the install.
- A search that is useful on a real disk while staying bounded, cancellable and obviously
  read-only.
- Settings that are safe by default and explain the fallback, so the preference is never mistaken
  for a requirement.
- Specs that stay valid against the archived base specs and against the pending grouped settings
  navigation.

**Non-Goals**

- Background scanning, indexing, watchers or a persistent search cache.
- Verifying found files during the search beyond what slot validation already does; the search
  lists candidates, it does not accept them.
- New archive formats or Flatpak installs (separate changes).
- Any Windows behavior change, including a Ports settings topic on Windows or a Windows search.
- Changing where an install places files, which release is chosen, or whether an entry is
  available.

## Decisions

### D1. The install format and copy-search settings live beside the existing port preferences

`PortPreferences` gains `install_format: InstallFormatPreference` and
`copy_search: Option<CopySearchPreferences>`. They are stored with the existing row, not in a new
JSON blob:

- A new migration adds `install_format TEXT NOT NULL DEFAULT 'automatic'` and
  `copy_search_json TEXT` to `port_preferences`. `NULL` means "never configured"; `filters_json`
  keeps only the filter half.
- `ports_db.rs` reads and writes both: an unknown `install_format` becomes `Automatic`, an
  unknown stored search mode becomes `Normal`, and an unreadable `copy_search_json` becomes
  `None` with a warning, matching how unreadable filters are handled today.
- Existing rows load through the migration default, and a downgraded build ignores the new
  columns, so there is no manual migration. `PortPreferences`'s exact-JSON round-trip test in
  `store.rs` is updated.
- `PortPreferencesView` gains both values, with the matching fields in `ui/src/api/ports.ts` and
  `ui/src/mock/host.ts`, so the panel reads them from the existing `PortsView`.

*Alternative considered:* storing the whole `PortPreferences` as one JSON column. Rejected: it
would change the storage of the fields the catalog already writes and force a second migration
path for no benefit.

### D2. The preference is applied inside `select_asset_for`, after both installability checks

`select_asset_for` gains the preference as an argument. After the platform, asset-filter and
supported-format checks, and **after** the host-architecture check
(`asset_runs_on_host`), the function partitions the remaining candidates:

- `Automatic`: no change.
- `AppImage`: keep assets whose detected format is `appimage`.
- `Archive`: keep every archive format the Linux installer extracts — `zip`, `7z`, `tar`,
  `tar.gz`/`tgz`, `tar.xz`/`xz`, `tar.zst`/`zst`, `tar.bz2`/`bz2` and `deb`. A bare executable
  (`bin`) is neither kind.

If the partition is empty, keep the full installable list. `best_by_architecture` then ranks
whatever list survived. Placing the partition before the architecture check would let a preferred
kind that only has other-architecture builds empty the list and return
`NoHostArchitecture`, blocking an entry that has a runnable asset of the other kind. The kind is
derived from the same `asset_format` helper the precondition uses.

Call sites:

| Call site | Argument |
| --- | --- |
| `no_asset_reason` | Stored preference; keeps one selector for availability |
| `build_detail`'s `selected_asset` and `release_view` | Stored preference, so the pane names the planned asset |
| Fallback-release filter in `view.rs` | Stored preference, so the fallback release shows the same asset |
| `plan_install` | Stored preference |
| `select_release_for`, `newest_installable_release` | `Automatic`: the preference must not change the release, and the chosen asset decides the checksum eligibility |
| Windows `select_asset` helper, `fallback_release` | `Automatic`; Windows never reads the preference |

*Alternative considered:* a ranking table where the preferred format gets a lower rank. Rejected:
it would also reorder assets on Windows and would let a preferred but unsupported format look
selectable before the precondition rejects it.

### D3. Copy search is a separate, cancellable command on a worker thread

A new host command searches for one slot (`setup_id`, `catalog_id`, `slot_id`) and returns
`Vec<FoundCopy>`; it never starts by itself. The service resolves the entry and slot from the
catalog, builds the search parameters from that slot, and runs the walk inside
`spawn_blocking`.

Cancellation is new, because guided setup has no cancellable session today: the service keeps a
map from a search id (the `setup_id` is reused as the key) to an `AtomicBool`. The walk checks the
flag at every directory boundary, stops, and returns the results found so far; the UI discards
them when the user cancelled. A second command, `ports_cancel_copy_search`, flips the flag, and
closing the search panel calls it. The map entry is removed when the search ends.

The command is deliberately separate from `ports_pick_supplied`: picking opens a native dialog and
returns one path, while searching enumerates candidates. Keeping them apart avoids a request
enum that both opens dialogs and walks disks.

*Alternative considered:* piggyback the search on the catalog worker. Rejected: the catalog worker
serialises network and merge work, and a slow disk search would delay catalog refreshes.

### D4. The walk lives in `crates/platform`, with a per-folder search mode

A `copy_search` module in `crates/platform/src/ports/` takes the slot's criteria, the enabled
roots with their own mode, and the cancel flag. Three modes map to the numeric bounds; the user
never types a number:

| Mode | Depth | Entry budget | Intended for |
| --- | --- | --- | --- |
| *Busca rápida* / *Quick search* | 2 | 10 000 | flat folders such as Downloads |
| *Busca normal* / *Normal search* (default) | 4 | 50 000 | most game libraries |
| *Busca profunda* / *Deep search* | 8 | 200 000 | Home, large ROM sets |

| Rule | Value | Reason |
| --- | --- | --- |
| Results | 20 per search, ranked across folders | A list the user can scan |
| Symbolic links | Never followed; reported as skipped | Avoids loops and escapes from the listed folder |
| Unreadable entries | Skipped, counted | A permission error must not fail the search |
| Writes | None | Read-only by construction; no temp files |
| Delivery partials | `.gamenode-partial` folders and `.gamenode-copy-*` files are skipped without being counted as matches | A partial is never a source (`add-plugin-file-delivery`) |
| Roots | At most 10, absolute, existing directories; duplicates are refused by lexical path and a root inside the app data folder is refused by the preference validation itself | The panel and a forged patch must both be unable to search a copy the app already placed |

Each folder is walked independently with its own mode, so hitting a limit in one never shortens
another. Matching follows the slot: a `file` slot matches by extension when it declares
extensions; a `folder` slot matches when it holds every `contains` marker. A slot with neither
cannot be searched, and the command returns an empty list with a reason the UI explains, instead
of walking everything.

Ranking: exact filename match first, then extension-only match, then shallower paths, then
alphabetical order. Duplicates are removed by canonical path.

*Alternative considered:* adding `walkdir` or `ignore`. Rejected: a manual bounded walk is ~100
lines, avoids a new dependency and makes the depth/budget rules explicit and testable.

### D5. Nested folders are excluded from the parent at walk time

Before walking, the search normalizes every enabled root to an absolute lexical path and computes,
for each root, the set of other enabled roots that are inside it. While descending, a directory
that equals one of those nested roots is skipped with its whole subtree. Because the nested root
is also walked as its own entry, each file is visited once, and the nested folder can use a
different search mode.

The rule is order-independent: adding the child after the parent or the parent after the child
gives the same exclusion set. Disabled roots are not excluded, so a listed-but-off folder is
covered by its parent. Comparison uses lexical prefixes after normalizing `.`/`..` and repeated
separators; symbolic links are not resolved for comparison, matching the walk's no-follow rule.
Two entries that normalize to the same path are walked once.

*Alternative considered:* sorting roots and stopping after the first top-level match. Rejected: it
would deny the nested folder its own limits, which is the point of listing it separately.

### D6. The settings list stores paths, enabled flags and the search mode; "Suggested" is derived

`PortPreferences` gains:

```
copy_search: Option<CopySearchPreferences> {
    enabled: bool,
    roots: Vec<CopySearchRoot { path: String, enabled: bool, mode: SearchMode }>,
}
// SearchMode = quick | normal | deep   (default normal)
```

The mode is stored, not the numeric limits, so the presets can be tuned without migrating stored
preferences. An unknown mode falls back to `normal` on load. The list is persisted in
`copy_search_json` (D1), and the maximum of ten and the app-data refusal are validated when the
patch is applied, not only in the panel.

`None` means "never configured": the panel shows the suggested defaults (the user's Downloads
folder and home folder, enabled, in *Busca normal*) without writing anything. An explicit empty
`roots` means the user removed them all. A root's *Suggested* badge is derived by comparing its
path with the two defaults, so no extra flag is persisted and re-adding an identical path keeps
the badge.

The defaults are computed once from the platform's home and download directories; when a default
cannot be resolved it is simply absent from the list.

*Alternative considered:* seeding the defaults on first read. Rejected: a read would write, and
the panel must be able to show the suggested state without side effects.

### D7. Accepted matches reuse the existing validation

The search returns candidates only. Selecting one sends its path to a separate acceptance command
that calls the existing `PortsService::check_supplied`, so it reuses the same slot validation,
checksum rules and placement checks as a manual pick and returns the same `PortSuppliedStatus`. No
acceptance logic is duplicated, and a rejected candidate produces the same translated reason as a
rejected manual pick.

*Alternative considered:* marking found candidates as accepted in the search response. Rejected:
it would let a list-style result bypass hashing and the package/folder checks.

### D8. One search-mode control per folder, and a way out of an empty quick search

Each root row shows its enabled checkbox, its path, a *Suggested* badge or the derived *inside
<folder>* note, a compact mode select (*Busca rápida* / *Busca normal* / *Busca profunda*), and a
remove action. There is no disclosure and no numeric field; the mode is the whole control, and
*Busca normal* is the default for a new row. The mode applies immediately and is persisted with
the root, the limit is announced as `10/10`, and adding is disabled at ten.

The row stays a single line at ten folders, and the mode names carry their meaning without a help
text. *Alternative considered:* a numeric depth and entry pair behind a *Limites* disclosure.
Rejected after review: it added a second interaction layer for a choice users make rarely, and the
numbers were the least understandable part.

When a search returns nothing and at least one enabled root is in *Busca rápida*, the empty state
offers to run the search again in *Busca profunda*; the user's action switches those roots and
re-runs, and the switch is persisted like any other mode change. It also offers to add another
folder while fewer than ten roots are listed. With ten roots listed, only the deeper-search action
is offered. When no enabled root is quick, the empty state offers only the manual picker; it does
not offer the add-folder action either, because the folders already searched are not the reason
for the empty result.

*Alternative considered:* raising every root automatically. Rejected: it would turn a suggestion
into a silent, persisted settings change, without the user's action.

### D9. Settings topic is Linux-only, lives in Biblioteca, and saves through a command that waits

The Ports topic is added to the grouped navigation in `topics.ts` (and the `SettingsTopic` union
in `uiStore.ts`) in the Biblioteca group, after Jogos DRM-free, only when the build reports a
Linux platform. It is the one explicit exception to the grouped navigation's rule that a topic
without platform support stays listed: Windows keeps today's navigation, because this change
scopes the panel to the Linux install flow. The panel shell owns its title and description, and
adding roots uses the native folder picker.

`ports_set_preferences` stays optimistic for the catalog, but the panel needs to revert a control
and show an inline error when the save fails. The panel therefore uses a new awaited command
(`ports_save_preferences`) that runs `set_preferences` on a worker and returns the result; a
failure leaves the stored value in place and the panel shows the error. The limit and the
nesting note are derived, not persisted.

*Alternative considered:* putting the controls in the ports catalog toolbar. Rejected: they are
global preferences, not view filters, and the catalog is not visible while a setup modal is open.

## Risks / Trade-offs

- **A large home folder makes a search slow** → the per-folder mode caps depth and entries
  (*normal* is 4 and 50 000), searches run on demand only, and the master switch defaults to off.
  A cancelled search stops at the next directory boundary.
- **Nested folders double the work** → the parent skips every enabled nested root, so each file is
  visited once even when Home and Downloads are both listed.
- **Games stored behind symlinks (Steam libraries, SD mounts) are not found** → symlinks are never
  followed; the empty state explains that the real folder should be added, and the manual picker
  remains.
- **Users expect the preference to be a requirement** → the panel's supporting text states the
  fallback, and the inventory shows the asset actually chosen.
- **A preferred kind could change the release or availability** → release selection and the
  fallback check keep `Automatic`, and the partition happens after both installability checks.
- **New columns break older builds** → the migration gives defaults, older builds ignore the
  columns, and an unreadable search row falls back to the unconfigured state.
- **A cancelled search leaks a worker or a map entry** → the search removes its entry when it
  ends, and cancellation only sets a flag.
- **Path leakage in logs** → search logs counts and root indexes only, never full paths, at info
  level.

## Migration Plan

One migration adds `install_format TEXT NOT NULL DEFAULT 'automatic'` and `copy_search_json TEXT`
to `port_preferences`, following the existing versioned migration and digest convention. Existing
rows read as *Automatic* with no configured search; the panel shows suggested defaults. Rolling
back keeps the old columns and ignores the extra JSON.

## Open Questions

None that change the specs or the task breakdown. Whether the search reports a live progress count
is a UI detail that can be decided during implementation.
