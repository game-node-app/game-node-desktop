# Design

## Context

See `proposal.md` - Why. The relevant current state:

- `select_asset_for` in `crates/core/src/ports/plan.rs` chooses the asset for a platform. Its
  order is: platform filter, the entry's asset filter, the supported-format precondition, the
  host-architecture precondition (`asset_runs_on_host`), then `best_by_architecture`. The two
  preconditions decide whether an asset is installable at all; the ranking only orders what
  survives. This change inserts the user preference after both preconditions and before the
  ranking.
- `select_asset_for` has nine production call sites in eight functions: `no_asset_reason` and the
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
- `PortPreferencesView` (`crates/core/src/ports/view.rs`) is what reaches the UI, mirrored by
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
- Per-folder search depths, an exclusion list separate from the folder list, or a "search deeper"
  action; one fixed bound and the enabled flag cover the goal.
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
- `ports_db.rs` reads and writes both: an unknown `install_format` becomes `Automatic`, and an unreadable `copy_search_json` becomes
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

Only assets that carry a checksum — `verified_sha256` or `unverified_sha256` — are eligible for
the preferred kind. `plan_install` refuses an asset without any checksum, while release selection
keeps `Automatic`; without this rule a preferred AppImage without a checksum would replace a
checksummed zip, the entry would look installable, and the install would then fail with
`NoChecksum`.

If the partition is empty — the kind is absent, not runnable on the host, or has no checksummed
asset — prefer the installable assets that carry a checksum; when none does, keep the full
installable list. `best_by_architecture` then ranks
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

### D3. Copy search is a separate, cancellable command on a worker thread, one at a time

A new host command searches for one slot (`setup_id`, `catalog_id`, `slot_id`) and never starts by
itself. It returns
`CopySearchOutcome { search_id, matches: Vec<FoundCopy>, reason: Option<CopySearchReason> }`,
so a slot without a searchable criterion returns no matches and a reason instead of walking. A
disabled switch or an empty enabled-root set is refused as an error, because the UI already shows
that state. The service resolves the entry and slot from the catalog, builds the search parameters
from that slot, and runs the walk inside `spawn_blocking`.

The service holds **one** search slot for the whole application, not one per setup: the
`setup_id` comes from the UI, so a per-setup limit could be bypassed with fresh ids and run many
walks at once. Starting a search sets the running search's `AtomicBool` cancel flag, waits for
nothing, and installs the new search. The walk checks its flag at every directory boundary and,
when cancelled, returns no candidate; the service discards anything a cancelled walk produced. A
second command, `ports_cancel_copy_search`, sets the flag, and closing the search panel calls it.
The slot is cleared when that search ends, and only if the slot still holds that search's id, so a
walk that finishes after being replaced cannot clear the search that replaced it.

While a search runs, the panel shows an indeterminate busy state and keeps Cancel available. A
live progress count or a percentage bar is out of scope: the walk's budget is per folder, so there
is no total to divide by, and the search is short and cancellable.

The command is deliberately separate from `ports_pick_supplied`: picking opens a native dialog and
returns one path, while searching enumerates candidates. Keeping them apart avoids a request
enum that both opens dialogs and walks disks.

*Alternative considered:* refusing a second search with `SearchInProgress` and asking the user to
cancel or wait. Rejected: a second dialog for a rare case, and the newest request is what the user
wants. *Alternative considered:* piggyback the search on the catalog worker. Rejected: the catalog
worker serialises network and merge work, and a slow disk search would delay catalog refreshes.

### D4. The walk lives in `crates/platform`, with one fixed bound

A `copy_search` module in `crates/platform/src/ports/` takes the slot's criteria, the enabled and
disabled roots, the app-data path and the cancel flag. There are no search modes; the user never
chooses a depth.

| Rule | Value | Reason |
| --- | --- | --- |
| Depth | 6 per folder | Reaches `Games/<store>/<title>/<sub>` without crawling a whole profile |
| Entry budget | 100 000 per folder; one folder's budget never stops another | A large folder cannot starve the others |
| Results | 20 per search, ranked across folders; only the best 20 are kept while walking, and the cap never stops a walk | A list the user can scan without unbounded memory |
| Symbolic links | Never followed below a root; a root that is a symbolic link is refused (D6) | Avoids loops and escapes from the listed folder |
| Hidden directories | A name starting with `.` is never descended. A hidden folder the user adds as a root is walked; only its hidden children are skipped | Keeps `.ssh`, `.config` and `.cache` out of a search of the home folder, while an explicit `~/.steam/...` root still works |
| Disabled roots | A listed, disabled folder is skipped with its subtree by every walk | Unchecking a folder is how the user excludes a subfolder; no separate exclusion list |
| Visited directories | Each directory is recorded by device and inode; one already visited is skipped | An enabled folder inside another enabled folder is read once, with no nesting rules |
| Walk order | Enabled roots walked from the deepest canonical path to the shallowest | A nested enabled folder gets its full depth before its parent reaches it |
| Unreadable entries | Skipped, counted | A permission error must not fail the search |
| Writes | None | Read-only by construction; no temp files |
| Delivery partials | `.gamenode-partial` folders and `.gamenode-copy-*` files are skipped without being counted as matches | A partial is never a source (`add-plugin-file-delivery`) |
| App data | Every walk skips the app data folder and its children, compared by canonical path, even when a listed root contains it | The app data folder lives under the home folder (`~/.local/share/gamenode-desktop`) |
| Logs | Counts and root indexes only, at every level; never a path | Paths name the user's files |

Matching follows the slot: a `file` slot matches by extension when it declares extensions; a
`folder` slot matches when it holds every `contains` marker. A slot with neither cannot be
searched, and the command returns an empty list with a reason the UI explains, instead of walking
everything. Files report their size; folders do not, because sizing a folder means walking it.

Ranking: shallower paths first, then alphabetical order. Duplicates are removed by canonical path.

*Alternative considered:* per-folder quick/normal/deep modes with nested-root exclusion. Rejected
after review: three modes, a nesting rule and a "search deeper" offer added settings, a requirement
and several tasks for a choice users rarely make, and the nested exclusion conflicted with the rule
that an unchecked folder is never read. *Alternative considered:* adding `walkdir` or `ignore`.
Rejected: a manual bounded walk is ~100 lines and keeps the rules explicit and testable.

### D5. Candidates are accepted by id, and re-checked

The service keeps the latest search's candidates, keyed by `search_id`, each with an opaque
candidate id. Selecting one sends `(search_id, candidate_id)` to a separate acceptance command; the
request never carries a path. The command refuses an id that is not from the latest search for
that slot, then re-checks with `symlink_metadata` and `canonicalize` that the candidate is not a
symbolic link, is not inside the app-data folder and is still inside an enabled root, closing the
window in which a file could be swapped for a link after the search. It then calls the existing
`PortsService::check_supplied`, so it reuses the same slot validation and checksum rules as a
manual pick and returns the same `PortSuppliedStatus`. Placement stays in the install job, so the
acceptance command does not move files.

*Alternative considered:* accepting a path. Rejected: the command would let the webview feed any
path into hashing and later placement, bypassing both the native dialog that a manual pick goes
through and every folder rule of the search. *Alternative considered:* marking candidates accepted
in the search response. Rejected: it would bypass hashing and the package/folder checks.

### D6. The settings list stores paths and enabled flags; "Suggested" is derived

`PortPreferences` gains:

```
copy_search: Option<CopySearchPreferences> {
    enabled: bool,
    roots: Vec<CopySearchRoot { path: String, enabled: bool }>,
}
```

The list is persisted in `copy_search_json` (D1). The patch is validated in the service, not only
in the panel: at most ten roots; duplicates refused by canonical path; a root refused when it is a
symbolic link, when its canonical path is inside or equal to the app-data folder, when it is the
filesystem root `/`, or when it is inside `/proc`, `/sys` or `/dev`. Roots outside the home folder
are otherwise allowed, because libraries on other disks are common. The walk repeats the canonical
checks before reading, so a stored root that later became a link is skipped.

`None` means "never configured": the panel shows the suggested default without writing anything —
the search is on, with the user's Downloads folder enabled. The home folder is not suggested: it is
the whole profile, and the automatic crawl of home folders was rejected as invasive; the user can
add it. An explicit
empty `roots` means the user removed them all. The *Suggested* badge is derived by comparing a
root's path with the default, so no extra flag is persisted and re-adding Downloads keeps the
badge. The first change the user makes to the list writes the explicit list, materializing the
default if it is still shown. When Downloads cannot be resolved, the default list is empty.

The search being on by default is what makes the install dialog offer it without a first visit to
Settings; the switch still turns it off, and a search only runs on the player's request.

*Alternative considered:* seeding the defaults on first read. Rejected: a read would write, and
the panel must be able to show the suggested state without side effects.

### D7. Panel rows and the search panel

Each root row shows its enabled checkbox, its path, a *Suggested* badge when it is the default, and
a remove action. A disabled row inside an enabled one carries a derived note that the folder is
left out of the search. The limit is announced as `10/10`, and adding is disabled at ten.

The install dialog's search panel shows the same effective list — the GameNode defaults and the
folders the player added — with an enable toggle, a remove action and *Add folder*. A change saves
the list and re-runs the search in place, so the player never has to visit Settings; the panel in
Settings keeps the same editing. The result always offers the manual picker, and the empty state
explains that symbolic links are not followed, so a library behind a link needs its real folder
listed.

### D8. Settings topic is Linux-only, lives in Biblioteca, and saves through a command that waits

The Ports topic is added to the grouped navigation in `topics.ts` (and the `SettingsTopic` union
in `uiStore.ts`) in the Biblioteca group, after Jogos DRM-free, only when the build reports a
Linux platform. It is the one explicit exception to the grouped navigation's rule that a topic
without platform support stays listed: Windows keeps today's navigation, because this change
scopes the panel to the Linux install flow. Because the `available` hook only annotates a topic
and the shell does not consult `isSettingsTopicAvailable`, hiding Ports means filtering the topic
out of the navigation list for non-Linux builds, not returning `false` from `available`. The panel
shell owns its title and description, and adding roots uses the native folder picker.

`ports_set_preferences` stays optimistic for the catalog, but the panel needs to revert a control
and show an inline error when the save fails. The panel therefore uses a new awaited command
(`ports_save_preferences`) that runs `set_preferences` on a worker and returns the result; a
failure leaves the stored value in place and the panel shows the error. Both commands read, patch
and write the same row, so they go through one serialized read-modify-write in the service; a
catalog filter save and a panel save can then never drop each other's fields. The limit and the
exclusion note are derived, not persisted.

*Alternative considered:* putting the controls in the ports catalog toolbar. Rejected: they are
global preferences, not view filters, and the catalog is not visible while a setup modal is open.

## Risks / Trade-offs

- **A large home folder makes a search slow** → each folder is capped at depth 6 and 100 000
  entries, searches run on demand only, the default list is just Downloads, and the home folder is
  not suggested. A cancelled search stops at the next directory boundary.
- **The fixed bound misses a copy deeper than six levels** → the user can list the deeper folder
  itself, which is walked with its own full depth, or pick the file manually.
- **Overlapping folders double the work** → directories are recorded by device and inode, so each
  is read once.
- **Games stored behind symlinks (Steam libraries, SD mounts) are not found** → symlinks are never
  followed; the empty state explains that the real folder should be added, and the manual picker
  remains.
- **The webview could feed arbitrary paths to acceptance** → acceptance takes a candidate id from
  the latest search and re-checks the path; it never takes a path.
- **A link could point a root or a candidate at the app data** → roots that are links are refused,
  all app-data comparisons use canonical paths, and acceptance re-checks the candidate.
- **Fresh `setup_id`s could start many walks** → one search runs per application; a new one
  cancels the old.
- **Users expect the preference to be a requirement** → the panel's supporting text states the
  fallback, and the inventory shows the asset actually chosen.
- **A preferred kind could change the release or availability** → release selection and the
  fallback check keep `Automatic`, and the partition happens after both installability checks.
- **A preferred asset without a checksum could block an entry** → only checksummed assets are
  eligible for the preference, and selection falls back to *Automatic* when none of the preferred
  kind is.
- **Two preference writers could drop a field** → both commands share one serialized
  read-modify-write in the service.
- **New columns break older builds** → the migration gives defaults, older builds ignore the
  columns, and an unreadable search row falls back to the unconfigured state.
- **A cancelled search leaks a worker or the search slot** → the search clears the slot only if it
  still holds its own id, so a replaced search cannot clear the new one, and cancellation only sets
  a flag.
- **Path leakage in logs** → search logs counts and root indexes only, at every level.

## Migration Plan

One migration adds `install_format TEXT NOT NULL DEFAULT 'automatic'` and `copy_search_json TEXT`
to `port_preferences`, following the existing versioned migration and digest convention. Existing
rows read as *Automatic* with no configured search; the panel shows the suggested default
(Downloads). Rolling back keeps the old columns and ignores the extra JSON.

## Open Questions

- How the navigation delta is re-based when `redesign-desktop-settings` is archived. This change
  copies that change's grouped text, so archiving this one first would bring the groups, the new
  topics and the footer into the main spec through this change. `openspec validate` only compares
  requirement names and cannot catch a stale copy.
- Whether depth 6 and 100 000 entries need tuning after native acceptance on a real profile.
