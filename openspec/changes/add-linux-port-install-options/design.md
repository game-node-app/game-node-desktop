# Design

## Context

See `proposal.md` - Why. The relevant current state:

- `select_asset_for` in `crates/core/src/ports/plan.rs` chooses the asset for a platform and is
  called by both `no_asset_reason` (detail pane, `crates/app/src/engine/pc_ports/view.rs`) and
  `plan_install`. Its order is filter, platform, supported format (a precondition), then
  architecture. This change inserts the user preference between the format precondition and the
  architecture ranking.
- `PortPreferences` (`crates/core/src/ports/store.rs`) is a JSON value in the settings store,
  written through `ports_set_preferences` and `PortPreferencesPatch`, with `#[serde(default)]`.
  There is no schema migration for it.
- Guided setup validates a picked path in `crates/platform/src/ports/supplied.rs` and reports
  `PortSuppliedStatus`; the UI sends picks through `ports_pick_supplied`.
- Settings panels live in `ui/src/features/settings/panels/`, and the topic list and order are
  fixed in `SettingsModal.tsx`.
- Blocking file-system work must run off the UI thread (`AGENTS.md`).

## Goals / Non-Goals

**Goals**

- One asset-selection function that the detail pane and the plan share, so a preference can never
  make the UI disagree with the install.
- A search that is useful on a real disk while staying bounded, cancellable and obviously
  read-only.
- Settings that are safe by default and explain the fallback, so the preference is never mistaken
  for a requirement.

**Non-Goals**

- Background scanning, indexing, watchers or a persistent search cache.
- Verifying found files during the search beyond what slot validation already does; the search
  lists candidates, it does not accept them.
- New archive formats or Flatpak installs (separate changes).
- Any Windows behavior change, including a Ports settings topic on Windows.
- Changing where an install places files.

## Decisions

### D1. The install format preference lives in `PortPreferences`, not in app settings

`PortPreferences` already owns the ports view, filters and last parent folder, and is read by the
service next to the catalog. Adding `install_format: InstallFormatPreference` there keeps one
reader and one writer. A new enum with `#[serde(default)]` and `#[serde(rename_all = "camelCase")]`
keeps existing rows loading; an unknown or missing value becomes `Automatic`, so downgrading is
safe without a migration.

*Alternative considered:* storing it in `AppPreferences`. Rejected because the ports service reads
`PortPreferences` and `AppPreferences` is not available where selection runs, which would force a
second parameter through unrelated code.

### D2. The preference is applied inside `select_asset_for`, after the format precondition

`select_asset_for` gains the preference as an argument. After the existing `installable` filter,
the function partitions the candidates by the requested kind:

- `Automatic`: no change.
- `AppImage`: keep assets whose detected format is `appimage`.
- `Archive`: keep `zip`, `7z`, `tar`, `tar.gz` and `tgz`.

If the partition is empty, keep the full candidate list. The architecture ranking then runs on
whatever list survived. Because the function is the single selector used by availability and the
plan, the detail pane and the install cannot disagree, and the preference can only reorder
already-installable assets — it cannot turn an entry into `blocked`.

The kind is derived from the same `asset_format` helper the precondition uses, so the two cannot
drift apart.

*Alternative considered:* a ranking table where the preferred format gets a lower rank. Rejected:
it would also reorder assets on Windows and would let a preferred but unsupported format look
selectable before the precondition rejects it.

### D3. Copy search is a separate, cancellable command on a worker thread

A new host command searches for one slot (`setup_id`, `catalog_id`, `slot_id`) and returns
`Vec<FoundCopy>`; it never starts by itself. The service resolves the entry and slot from the
catalog, builds the search parameters from that slot, and runs the walk inside
`spawn_blocking`. Cancellation uses the existing per-setup session id and an `AtomicBool` checked
at every directory boundary; the command returns the results found so far, and the UI discards
them when the user cancelled.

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
| Roots | At most 10, absolute, existing directories; a root inside the app data folder is refused when added | Prevents searching a copy the app already placed |

Each folder is walked independently with its own mode, so hitting a limit in one never shortens
another. Matching follows the slot: a `file` slot matches by extension when it declares
extensions; a `folder` slot matches when it holds every `contains` marker. A slot with neither
cannot be searched, and the command returns an empty list with a reason the UI explains, instead
of walking everything.

Ranking: exact filename match first, then extension-only match, then shallower paths, then
alphabetical order. Duplicates are removed by canonical path.

*Alternative considered:* adding `walkdir` or `ignore`. Rejected: a manual bounded walk is ~100
lines, avoids a new dependency and makes the depth/budget rules explicit and testable.

*Alternative considered:* free numeric depth and entry fields. Rejected after review: three named
modes are easier to choose, cover the real cases and keep the row readable with ten folders.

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
preferences. An unknown mode falls back to `normal` on load.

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
that reuses the same slot validation, checksum rules and placement checks as a manual pick and
returns the same `PortSuppliedStatus`. No acceptance logic is duplicated, and a rejected candidate
produces the same translated reason as a rejected manual pick.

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
is offered. When no enabled root is quick, the empty state offers only the manual picker (and the
add-folder action while under the limit).

*Alternative considered:* raising every root automatically. Rejected: it would turn a suggestion
into a silent, persisted settings change, without the user's action.

### D9. Settings topic is Linux-only and reuses the existing preference command

The Ports topic is added to `SettingsModal.tsx` only when the build reports a Linux platform.
The panel uses `ports_set_preferences` with two new patch fields and the native folder picker for
adding roots. It applies changes immediately, like the rest of the modal, and reverts the control
with an inline error if persistence fails. The add action is disabled once ten roots are listed,
and a root that is inside another carries a derived *inside <folder>* note; neither the limit nor
the nesting note is persisted.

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
- **Path leakage in logs** → search logs counts and root indexes only, never full paths, at info
  level.
- **`PortPreferences` growth breaks older builds** → new fields are optional and defaulted; an
  older build ignores them.

## Migration Plan

No data migration. Existing preferences load with the search off and no configured roots; the
panel shows suggested defaults. Rolling back removes the panel and ignores the extra JSON fields.

## Open Questions

None that change the specs or the task breakdown. Whether the search reports a live progress count
is a UI detail that can be decided during implementation.
