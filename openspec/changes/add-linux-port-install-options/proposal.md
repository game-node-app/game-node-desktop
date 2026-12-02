# Proposal

## Why

Native Linux ports install today, but the user has no say in two routine decisions. When a
release publishes an AppImage, an archive and (later) a Flatpak of the same build, the asset
ranking decides alone; and guided setup only works if the player already knows the exact path of
their own game copy. Comparing the Linux flow with Quiver Launcher showed both gaps as the most
common sources of friction.

Copy discovery was first evaluated as an automatic crawl of the user's home folders and rejected
as invasive. This change brings it back in a narrower form: **off by default, only in folders the
user lists, and only when the user asks for it**. Nothing is scanned in the background, nothing is
written, and the player can always pick the file manually instead.

## What Changes

- **Linux install format preference.** Settings → Ports offers *Automatic*, *AppImage* and
  *Extracted files* (archive). The preference is remembered and used by the asset selection that
  the detail pane and the install plan share, so both always agree. It only breaks ties between
  installable assets: when the chosen kind is absent for a release, architecture, or asset
  filter, selection falls back to today's ranking instead of blocking the install.
- **Settings → Ports panel.** One new topic in the settings modal, in the Biblioteca group and on
  Linux builds only, holding the install format and the copy-search controls: a master switch (off
  by default) and a list of up to ten folders the search may read. Downloads and Home are listed
  as *Suggested* and checked until the user changes them; each can be unchecked or removed, others
  can be added, and every folder carries
  its own search mode (quick, normal or deep). When one listed folder is inside another, the
  parent's search skips it and the nested folder is searched by its own entry, so no file is
  visited twice. The player can always choose the file manually instead.
- **Find my copy in guided setup.** A file or folder slot offers *Search my folders*. The search
  runs on demand, on a worker thread, inside the enabled folders only, using the slot's extensions
  and `contains` markers and each folder's own mode. It is read-only, does not follow symlinks, and
  returns a short ranked list with the folder each match came from. The player chooses one; the
  existing slot validation and checksum rules still decide whether it is accepted. Cancelling or
  picking manually is always available.
- **No background work.** No indexing, no watcher, no persisted search results, and no scan while
  the master switch is off.
- **No external suggestion.** The search only reads the folders the user listed and never contacts
  a source to find game content. The guided-setup requirement that forbids searching for content is
  amended to allow exactly this requested, local read.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `desktop-port-install`: adds the Linux install format preference used by asset selection, and
  the opt-in, folder-scoped copy search with its confirmation and safety rules; amends the
  guided-setup rule so the requested local search is allowed while external suggestions stay
  forbidden.
- `desktop-settings`: adds the Ports topic to the settings navigation, with the install format and
  the copy-search switch and folders, including the suggested Downloads and Home entries.

Both capabilities already have main specs: `add-pc-port-catalog` and `add-linux-pc-port-catalog`
are archived, and their requirements live in `desktop-port-catalog` and `desktop-port-install`.
The deltas below modify those main specs. `desktop-settings` is also being restructured by
`redesign-desktop-settings` (grouped navigation); this change archives **after** that one, so its
navigation delta is written against the grouped requirement.

## Impact

- `crates/core/src/ports/plan.rs`: `select_asset_for` gains the install preference as an input;
  the detail pane, the availability check and the plan pass the stored preference, while release
  selection keeps `Automatic`.
- `crates/core/src/ports/store.rs`: `PortPreferences` gains the format preference and the
  copy-search settings, including each folder's search mode.
- `crates/platform/src/ports_db.rs` + `crates/platform/migrations`: one migration adds the
  `install_format` and `copy_search_json` columns, and the store reads and writes them.
- `crates/app`/`crates/core`: new commands to search for a slot's copy, cancel that search, accept
  a found path, and save the settings panel's preferences while reporting failure; plus the view
  fields and search types.
- `crates/platform`: a read-only search module (roots, per-folder modes, skip list, symlinks).
- `ui`: new Settings → Ports panel in the Biblioteca group, the search entry point and its states
  in the setup modal, the preferences in the view/mock types, i18n and tests.
- Windows behavior is unchanged: the preference and the search UI are Linux-only, and Windows
  keeps today's asset ranking and navigation.
- No new dependency, no network access, no change to the download or install safety model.
