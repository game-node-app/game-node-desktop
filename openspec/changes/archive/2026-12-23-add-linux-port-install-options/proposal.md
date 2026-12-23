# Proposal

**What happened:** dropped by user decision. This build has no PC ports feature: there is no Ports
topic in the settings (`packages/views/app.blood` names Account, Stores, DrmFree, Backups, General,
Tools, Plugins, About) and no port installation in `packages/`.

## Why

Native Linux ports install today, but the user has no say in two routine decisions. When a
release publishes an AppImage, an archive and (later) a Flatpak of the same build, the asset
ranking decides alone; and guided setup only works if the player already knows the exact path of
their own game copy. Comparing the Linux flow with Quiver Launcher showed both gaps as the most
common sources of friction.

Copy discovery was first evaluated as an automatic crawl of the user's home folders and rejected
as invasive. This change brings it back in a narrower form: **on by default with the suggested
Downloads folder, only in folders the list holds, and only when the user asks for it**. Only
Downloads is pre-listed; the home folder is not suggested, and the user can add it. Nothing is
scanned in the background, nothing is written when the player does not search, and the player can
always pick the file manually instead.

## What Changes

- **Linux install format preference.** Settings → Ports offers *Automatic*, *AppImage* and
  *Extracted files* (archive). The preference is remembered and used by the asset selection that
  the detail pane and the install plan share, so both always agree. It only breaks ties between
  installable assets that carry a checksum: when the chosen kind is absent, not runnable, or without
  a checksum, selection falls back to today's ranking instead of blocking the install.
- **Settings → Ports panel.** One new topic in the settings modal, in the Biblioteca group and on
  Linux builds only, holding the install format and the copy-search controls: a master switch (on
  by default) and a list of up to ten folders the search may read. Downloads is listed as
  *Suggested* and checked. Each folder can be checked, unchecked, removed or added. An unchecked
  folder is never read, even inside a checked one, which is how the user excludes a subfolder. A
  folder that is a symbolic link, inside or equal to the app data folder, inside `/proc`, `/sys` or
  `/dev`, or the filesystem root `/` is refused. The player can always choose the file manually
  instead.
- **Find my copy in guided setup.** A file or folder slot offers *Search my folders*. The search
  runs on demand, on a worker thread, inside the enabled folders only, using the slot's extensions
  and `contains` markers and one fixed bound per folder (depth 6, 100 000 entries). It is
  read-only, does not follow symlinks, skips hidden directories and the app-data folder, reads each
  directory once, never logs paths, and returns a short ranked list with the path, source folder
  and, for files, size. One search runs at a time in the whole app; a new request cancels the
  running one. The player chooses a candidate by its id, never by path; the host re-checks it, and
  the existing slot validation and checksum rules still decide whether it is accepted. Cancelling
  or picking manually is always available.
- **No background work.** No indexing, no watcher, no persisted search results, and no scan while
  the master switch is off.
- **No external suggestion.** The search only reads the folders the list holds — the suggested
  Downloads folder and the ones the player adds — and never contacts
  a source to find game content. The guided-setup requirement that forbids searching for content is
  amended to allow exactly this requested, local read.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `desktop-port-install`: adds the Linux install format preference used by asset selection, where
  only checksummed assets of the preferred kind are eligible and selection falls back to
  *Automatic* otherwise, plus the folder-scoped copy search with its bounds, safety,
  accept-by-id and one-search-at-a-time rules; amends the guided-setup rule so the requested local search is
  allowed while external suggestions stay forbidden.
- `desktop-settings`: adds the Ports topic to the settings navigation, with the install format and
  the copy-search switch and folders, with Downloads suggested and enabled and unchecked folders
  never read.

Both capabilities already have main specs: `add-pc-port-catalog` and `add-linux-pc-port-catalog`
are archived, and their requirements live in `desktop-port-catalog` and `desktop-port-install`.
The deltas below modify those main specs. `desktop-settings` is also being restructured by
`redesign-desktop-settings` (grouped navigation); this change archives **after** that one, so its
navigation delta is written against the grouped requirement. Until that change is archived, the
main spec still holds the flat list, and `openspec validate` cannot detect the divergence because
it only compares requirement names.

## Impact

- `crates/core/src/ports/plan.rs`: `select_asset_for` gains the install preference as an input;
  the detail pane, the availability check and the plan pass the stored preference, while release
  selection keeps `Automatic`.
- `crates/core/src/ports/store.rs`: `PortPreferences` gains the format preference and the
  copy-search settings (folders and their enabled flags).
- `crates/platform/src/ports_db.rs` + `crates/platform/migrations`: one migration adds the
  `install_format` and `copy_search_json` columns, and the store reads and writes them.
- `crates/app`/`crates/core`: new commands to search for a slot's copy, cancel that search, accept
  a found candidate by id, and save the settings panel's preferences while reporting failure; plus the view
  fields and search types. Preference writes are serialized so the catalog and the panel cannot
  drop each other's fields.
- `crates/platform`: a read-only search module (roots, fixed bound, visited set, skip list,
  symlinks, app data and delivery partials). The walk skips the app-data subtree and every
  disabled folder even when an enabled root contains them.
- `ui`: new Settings → Ports panel in the Biblioteca group, the search entry point and its states
  in the setup modal, the preferences in the view/mock types, i18n and tests. The Ports topic is
  filtered out of the navigation on non-Linux builds. The mock needs a Linux ports fixture so the
  panel and the search states can be checked with `?platform=linux`, and
  `docs/development.md` no longer describes PC ports as Windows-only.
- Windows behavior is unchanged: the preference and the search UI are Linux-only, and Windows
  keeps today's asset ranking and navigation.
- No new dependency, no network access, no change to the download or install safety model.
